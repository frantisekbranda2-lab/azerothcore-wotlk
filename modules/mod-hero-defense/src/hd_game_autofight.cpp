/*
 * Hero Defense - Auto boj hrdiny.
 * Cast tridy HdGame (hd_game.h).
 */

#include "hd_compat.h"
#include "Chat.h"
#include "Bag.h"
#include "Corpse.h"
#include "Group.h"
#include "hd_game.h"
#include "hd_game_internal.h"
#include "hd_talent.h"
#include "hd_spellbook.h"
#include "hd_items.h"
#include "hd_enemy.h"
#include "hd_boss.h"
#include "hd_log.h"
#include "hd_shaman.h"

using namespace HeroDefense;

// ---- Auto boj ------------------------------------------------------------------------------
// Hrdina se zapnutym Auto bojem (tlacitko na spodni liste, addon "F") sam utoci a sesila na
// nejblizsiho nepritele do HD_AUTO_RADIUS yd ve sve arene (v boss kole i na bosse). Nechodi:
// hodi se, kdyz se hrac rozhlizi Ocickem. Melee bojuje s tim, co k nemu prijde (nepratele hrdinu
// v dosahu aggra napadnou), Ranged, Spell a DoT strili na dalku. Kouzla bere z katalogu knizek
// (hd_hero_spells.h): ta, ktera hrdina umi, v poradi obrana, podpora, plosna, jeden cil.

namespace
{
    // Kouzla hrdinu jsou v katalogu knizek (hd_hero_spells.h, sloupec auto v tools/heroes/spells.csv),
    // podminky HdAutoCond tamtez. Poradi: obrana, podpora, plosna, jeden cil; v kategorii poradi tabulky.
    HdBookCategory const HD_AUTO_ORDER[] = { HD_BOOK_DEFENSE, HD_BOOK_SUPPORT, HD_BOOK_AOE, HD_BOOK_SINGLE };

    uint32 HdCountNear(std::vector<Creature*> const& enemies, Unit* pCenter, float yd)
    {
        uint32 n = 0;
        for (Creature* pEnemy : enemies)
            if (pEnemy->IsWithinDist2d(pCenter->GetPositionX(), pCenter->GetPositionY(), yd))
                ++n;
        return n;
    }

    // Cil: nepritel, se kterym hrdina uz bojuje (nebo ho ma v cili), jinak nejblizsi.
    Creature* HdAutoTarget(Player* pPlayer, std::vector<Creature*> const& enemies)
    {
        Creature* pTarget = nullptr;
        for (Creature* pEnemy : enemies)
            if (pEnemy->GetGUID() == pPlayer->GetTarget() || pEnemy == pPlayer->GetVictim())
                pTarget = pEnemy;
        if (!pTarget)
        {
            float best = HD_AUTO_RADIUS * 2.0f;
            for (Creature* pEnemy : enemies)
            {
                float const dist = pPlayer->GetDistance(pEnemy);
                if (dist < best)
                {
                    best = dist;
                    pTarget = pEnemy;
                }
            }
        }
        return pTarget;
    }

    // Jadro okamzite kouzlo, ktere sesle server, jen pripravi a provede ho az v pristim kroku hrace
    // (Spell::ShouldExecuteCastInstantly: hned jen kouzla od klienta). Do te doby je rozpracovane a kazde
    // dalsi kouzlo skonci chybou "Another action is in progress" (Spell::prepare): dalsi pripravene kouzlo
    // v tomtez kroku Auto boje i kouzlo, ktere hrac mezitim zmackne sam. Proto ho Auto boj provede hned,
    // stejne jako jadro kouzlo od klienta (changelog 127).
    void HdCastNow(Player* pPlayer, SpellInfo const* entry)
    {
        Spell* pSpell = pPlayer->GetCurrentSpell(CURRENT_GENERIC_SPELL);
        if (pSpell && pSpell->m_spellInfo == entry && pSpell->getState() == SPELL_STATE_PREPARING && !pSpell->GetCastTime())
            pSpell->cast(true);
    }
}

void HdGame::SendAutoFight(Player* pPlayer, HdPlayerSlot const& slot) const
{
    HdSendAddon(pPlayer, slot.autoFight ? "F;1" : "F;0");
}

void HdGame::UpdateAutoFight()
{
    // Kouzlo Auto boje se provede hned (HdCastNow) a muze hru ukoncit (posledni boss): EndGame seznam hracu
    // vyprazdni. Proto se neprochazi m_players primo.
    std::vector<ObjectGuid> guids;
    for (HdPlayerSlot const& slot : m_players)
        if (slot.autoFight || slot.autoAttacking)
            guids.push_back(slot.guid);
    for (ObjectGuid const& guid : guids)
    {
        HdPlayerSlot* pSlot = FindSlot(guid);
        Player* pPlayer = pSlot ? FindPlayer(guid) : nullptr;
        if (pPlayer)
            AutoFight(pPlayer, *pSlot);
    }
}

void HdGame::AutoFight(Player* pPlayer, HdPlayerSlot& slot)
{
    auto stopAttack = [&]()
    {
        if (slot.autoAttacking)
        {
            pPlayer->AttackStop();
            slot.autoAttacking = false;
        }
    };

    if (!slot.autoFight || !IsRunning() || slot.arena == HD_ARENA_NONE || !pPlayer->IsAlive() || pPlayer->IsInFlight())
    {
        stopAttack();
        return;
    }

    // Nepratele kolem hrdiny: jeho arena, finalni cesta k hradu (vsechny areny), v boss kole
    // i linka bosse (HeroEnemiesNear, jako pravidla poskozeni).
    float const x = pPlayer->GetPositionX();
    float const y = pPlayer->GetPositionY();
    std::vector<Creature*> enemies = HeroEnemiesNear(pPlayer, x, y, HD_AUTO_RADIUS);
    if (enemies.empty())
    {
        stopAttack();
        return;
    }

    Creature* pTarget = HdAutoTarget(pPlayer, enemies);
    if (!pTarget)
        return;
    // Jediny zivy nepritel v dosahu Auto boje.
    uint32 alive = 0;
    for (Creature* pEnemy : enemies)
        if (pEnemy->IsAlive())
            ++alive;
    bool const alone = alive <= 1;
    // Nejblizsi zivy nepritel (HeroEnemiesNear radi od nejblizsiho): plosna kouzla kolem hrdiny.
    Creature* pNearest = pTarget;
    for (Creature* pEnemy : enemies)
        if (pEnemy->IsAlive())
        {
            pNearest = pEnemy;
            break;
        }

    // Normalnim utokem zbrani hrdina neutoci (changelog 126, HeroDefense_NoAutoAttack): Auto boj jen sesila.
    // Driv tu Warrior a Shaman se sekerou zapinali auto utok.
    stopAttack();

    // Kouzla: vsechna jsou okamzita a bez GCD (jako v Azeroth Survivors), kazde ma jen svuj cooldown.
    // V jednom kroku sesle vsechna, ktera jsou pripravena (i za behu): kazde se provede hned (HdCastNow).
    if (pPlayer->IsNonMeleeSpellCast(false))
        return;

    for (HdBookCategory cat : HD_AUTO_ORDER)
    {
        for (HdBookSpell const& s : HD_BOOK_SPELLS)
        {
            if (s.cls != pPlayer->getClass() || s.cat != cat || s.autoCond == HD_AC_NONE || !pPlayer->HasSpell(s.spell))
                continue;
            SpellInfo const* entry = sSpellMgr->GetSpellInfo(s.spell);
            if (!entry || !HdSpellReady(pPlayer, entry))
                continue;
            // Cena v energii hrdiny: mana, u Warriora rage (changelog 111).
            if (uint32(entry->CalcPowerCost(pPlayer, entry->GetSchoolMask())) > pPlayer->GetPower(pPlayer->getPowerType()))
                continue;

            // Shaman: Quick Strike a ocarovani jen se sekerou.
            if (s.cls == CLASS_SHAMAN && !HdShaman::CanCast(pPlayer, s.spell))
                continue;

            // Kouzla na sebe (obrana, podpora jednotek, plosna kolem sebe) dosah nekontroluji.
            // HD_AC_SHAMAN: podpora Shamana, cile vybira server (HdShaman::OnCast).
            bool const self = s.autoCond == HD_AC_NEAR || s.autoCond == HD_AC_LOW || s.autoCond == HD_AC_MANA
                || s.autoCond == HD_AC_UNITS || s.autoCond == HD_AC_SELF || s.autoCond == HD_AC_SHAMAN;
            // Dosah vcetne talentu (Sniper) a delsiho dosahu Quick Strike, zblizka jako ho pocita jadro pri seslani.
            auto inRange = [&](Creature* pEnemy) { return HdSpellbook::InRange(pPlayer, entry, pEnemy); };
            // DoT a kletba (Corruption, Rend, Hunter's Mark...): na cil, ktery ji jeste nema, jinak na
            // nejblizsiho nepritele v dosahu bez ni (necekat, az na cili vyprsi).
            // Jedova strela (HD_AC_HAS_AURA): naopak na cil, ktery auru arg od hrdiny ma (Serpent Sting).
            Creature* pCastTarget = pTarget;
            if (s.autoCond == HD_AC_NO_AURA || s.autoCond == HD_AC_NO_AURA_ANY || s.autoCond == HD_AC_HAS_AURA)
            {
                auto lacks = [&](Creature* pEnemy)
                {
                    if (s.autoCond == HD_AC_HAS_AURA)
                        return pEnemy->GetAura(s.autoArg, pPlayer->GetGUID()) != nullptr;
                    return s.autoCond == HD_AC_NO_AURA ? !pEnemy->GetAura(s.spell, pPlayer->GetGUID())
                                                       : !pEnemy->HasAura(s.spell);
                };
                pCastTarget = nullptr;
                if (lacks(pTarget) && inRange(pTarget))
                    pCastTarget = pTarget;
                else
                    for (Creature* pEnemy : enemies)    // nejblizsi prvni (HeroEnemiesNear)
                        if (pEnemy->IsAlive() && lacks(pEnemy) && inRange(pEnemy))
                        {
                            pCastTarget = pEnemy;
                            break;
                        }
                if (!pCastTarget)
                    continue;
            }
            else if (!self && !inRange(pTarget))
            {
                // Cil hrdiny (vybrany nepritel) je mimo dosah kouzla: nejblizsi nepritel, na ktereho kouzlo
                // dosahne. Hlavne udery zblizka: hrac ma v cili nepritele opodal a hrdina by jinak nebil
                // ty, kteri stoji u nej (changelog 127).
                pCastTarget = nullptr;
                for (Creature* pEnemy : enemies)
                    if (pEnemy->IsAlive() && inRange(pEnemy))
                    {
                        pCastTarget = pEnemy;
                        break;
                    }
                if (!pCastTarget)
                    continue;
            }

            bool ok = true;
            switch (s.autoCond)
            {
                case HD_AC_NO_AURA:
                case HD_AC_NO_AURA_ANY:
                case HD_AC_HAS_AURA:    ok = true; break;   // cil (bez aury, s aurou) vybran vyse
                // Stejna mira jako plosne kouzlo kolem hrdiny (Spell.cpp, WorldObjectSpellAreaTargetCheck):
                // dosah + velikost nepritele, bez velikosti hrdiny. S ni (IsWithinDist bez parametru) se
                // kouzlo sesilalo o 1,5 yd driv, nez na nepritele dosahlo, a padlo do prazdna (zkouska
                // vsech kouzel 29. 11. 2026: Demoralizing a Challenging Shout bez jedineho zasahu).
                case HD_AC_NEAR:        ok = pPlayer->IsWithinDist(pNearest, float(s.autoArg), true, false, true); break;
                case HD_AC_EXECUTE:     ok = pCastTarget->GetHealthPct() < 20.0f; break;
                case HD_AC_NEXT_SWING:  ok = pPlayer->IsWithinMeleeRange(pCastTarget); break;   // zadne kouzlo ho ted nema
                // Plosna kouzla: aspon 2 nepratele u cile, nebo je cil v dosahu Auto boje jediny (boss,
                // posledni nepritel v arene): pak je sesle i na nej (backlog 53).
                case HD_AC_MULTI:       ok = alone || HdCountNear(enemies, pCastTarget, 10.0f) >= 2; break;
                case HD_AC_GROUND:      ok = alone || HdCountNear(enemies, pCastTarget, 8.0f) >= 2; break;
                case HD_AC_LOW:         ok = pPlayer->GetHealthPct() < float(s.autoArg) && !pPlayer->HasAura(s.spell); break;
                case HD_AC_MANA:        ok = pPlayer->GetPower(POWER_MANA) * 100 < pPlayer->GetMaxPower(POWER_MANA) * s.autoArg; break;
                case HD_AC_SELF:        ok = !pPlayer->HasAura(s.spell); break;
                case HD_AC_SHAMAN:      ok = HdShaman::AutoReady(this, pPlayer, s); break;
                case HD_AC_UNITS:
                    ok = !pPlayer->HasAura(s.spell) && !PlayerUnitsNear(pPlayer->GetGUID(), x, y,
                        float(s.radius) * (100 + HdSpellbook::RadiusPct(pPlayer, s.spell)) / 100.0f).empty();
                    break;
                case HD_AC_EPIDEMIC:
                {
                    bool dot = false;
                    for (uint32 id : HD_HERO_SPREAD_SPELLS)
                        if (pCastTarget->GetAura(id, pPlayer->GetGUID()))
                            dot = true;
                    ok = dot && HdCountNear(enemies, pCastTarget, 10.0f) >= 2;
                    break;
                }
                default: break;
            }
            if (!ok)
                continue;

            SpellCastResult result;
            // Hrdina se k cili neotaci (hrac s nim muze behat kamkoli), kouzla natoceni nevyzaduji
            // (Spell::CheckRange, Unit::CanAutoAttackTarget).
            if (s.autoCond == HD_AC_GROUND)
                result = pPlayer->CastSpell(pCastTarget->GetPositionX(), pCastTarget->GetPositionY(), pCastTarget->GetPositionZ(), entry->Id, false);
            else if (self)
                result = pPlayer->CastSpell(pPlayer, entry, false);
            else
                result = pPlayer->CastSpell(pCastTarget, entry, false);
            if (result != SPELL_CAST_OK)
                continue;
            HdCastNow(pPlayer, entry);
            // Po seslani pokracuje dalsim kouzlem (zadny GCD), dokud hra bezi a hrdina i cil ziji. Kouzlo
            // uz probehlo: mohlo cil zabit, vlnu ukoncit, nebo (posledni boss) ukoncit celou hru.
            if (!IsRunning() || !pPlayer->IsInWorld() || !pPlayer->IsAlive() || !pTarget->IsAlive()
                || pPlayer->IsNonMeleeSpellCast(false))
                return;
        }
    }
}
