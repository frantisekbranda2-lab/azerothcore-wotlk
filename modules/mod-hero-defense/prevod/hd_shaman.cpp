/*
 * Hero Defense - Shaman (hd_shaman.h): ocarovani zbrani, Quick Strike, Healing Wave, totemy, stity,
 * Bloodlust a buffy hrdinu.
 */

#include "scriptPCH.h"
#include "Chat.h"
#include "SpellModifier.h"
#include "hd_shaman.h"
#include "hd_enemy.h"
#include "hd_game.h"
#include "hd_items.h"
#include "hd_spellbook.h"
#include "hd_talent.h"

using namespace HeroDefense;

namespace
{
    uint32 const HD_SPELL_WHIRL_VISUAL = 1680;      // Whirlwind: animace viru Windfury
    uint32 const HD_SPELL_AXES = 196, HD_SPELL_STAVES_SKILL = 227, HD_SPELL_DUAL_WIELD = 674;

    uint32 Now() { return WorldTimer::getMSTime(); }
    bool Active(uint32 until) { return until && int32(until - Now()) > 0; }

    struct HdTotem
    {
        ObjectGuid creature;
        float x = 0.0f, y = 0.0f;
        uint32 until = 0;
        uint32 pct = 0;
        float radius = 0.0f;
        bool legend = false;
    };

    struct ShamanState
    {
        HdTotem power, wind;
        uint32 maelstromUntil = 0;          // talent Maelstrom: pristi sok ma cile navic
        bool reincarnUsed = false;          // talent Reincarnation: v tomto kole uz zabrala
        std::vector<ObjectGuid> raise;      // padle jednotky, ktere Update ozivi
    };

    struct Shield
    {
        ObjectGuid caster;
        uint32 until = 0;
        uint32 value = 0;       // Lightning: poskozeni vyboje; Earth a preleceni: kolik jeste pohlti
        uint32 nextZap = 0;
        bool legend = false;
    };

    // Buffy Shamana na hrdinovi (kteremkoli): poskozeni z Totem of Power, rychlost utoku a cooldown
    // z Windfury Totemu a Bloodlustu, rychlost z talentu Flurry.
    struct HeroBuff
    {
        uint32 damagePct = 0, damageUntil = 0;
        uint32 totemPct = 0, totemUntil = 0;
        uint32 lustPct = 0, lustUntil = 0;
        uint32 lustDamagePct = 0;           // Bloodlust s Legendary kartou: + % poskozeni (po dobu lustUntil)
        uint32 flurryPct = 0, flurryUntil = 0;
        Player* appliedTo = nullptr;
        uint32 appliedHaste = 0;
        uint32 appliedCd = 0;
        SpellModifier* cdMod = nullptr;
        uint32 appliedQuick = 0;            // Shaman: o kolik % rychlost utoku zkracuje Quick Strike
        SpellModifier* quickMod = nullptr;
    };

    std::unordered_map<uint64, ShamanState> s_shamans;
    std::unordered_map<uint64, Shield> s_lightning, s_earth, s_tide;
    std::unordered_map<uint64, HeroBuff> s_heroBuffs;

    hd_enemyAI* EnemyAI(Unit* pUnit)
    {
        Creature* pCreature = pUnit ? pUnit->ToCreature() : nullptr;
        return pCreature ? dynamic_cast<hd_enemyAI*>(pCreature->AI()) : nullptr;
    }

    // Zakladni hodnota kouzla (e1 v spells.csv).
    uint32 Base(uint32 spellId)
    {
        SpellEntry const* entry = sSpellMgr.GetSpellEntry(spellId);
        return entry ? uint32(std::max<int32>(0, entry->CalculateSimpleValue(EFFECT_INDEX_0))) : 0;
    }

    // Sila kouzel z predmetu jako u kouzel Mage a Warlocka: kazdy bod + HD_SPELL_POWER_PCT_OF_BASE % zakladu.
    float SpellPowerMult(Player* pPlayer)
    {
        return 1.0f + float(std::max<int32>(0, HdItems::Affix(pPlayer, HD_AF_SPELL_POWER))) * HD_SPELL_POWER_PCT_OF_BASE / 100.0f;
    }

    // Leceni a pohlceni rostou s levelem jako poskozeni hrdiny (hd_config.hero_damage_level_pct).
    float LevelMult(HdGame* pGame, Player* pPlayer)
    {
        return 1.0f + float(pGame ? pGame->HeroLevelBonusPct(pPlayer) : 0) / 100.0f;
    }

    uint32 Scaled(uint32 base, uint32 pct, float mult)
    {
        return uint32(float(base) * float(100 + pct) / 100.0f * mult + 0.5f);
    }

    std::vector<Player*> HeroesNear(HdGame* pGame, float x, float y, float r)
    {
        std::vector<Player*> out;
        for (HdPlayerSlot const& slot : pGame->GetPlayers())
            if (Player* pHero = pGame->FindPlayer(slot.guid))
                if (pHero->IsAlive() && pHero->IsWithinDist2d(x, y, r))
                    out.push_back(pHero);
        return out;
    }

    // Jednotky hrace a hrdinove do r yd od Shamana (kandidati podpory).
    std::vector<Unit*> AlliesNear(HdGame* pGame, Player* pPlayer, float r)
    {
        std::vector<Unit*> out;
        for (Creature* pUnit : pGame->PlayerUnitsNear(pPlayer->GetObjectGuid(), pPlayer->GetPositionX(), pPlayer->GetPositionY(), r))
            out.push_back(pUnit);
        for (Player* pHero : HeroesNear(pGame, pPlayer->GetPositionX(), pPlayer->GetPositionY(), r))
            out.push_back(pHero);
        return out;
    }

    float BookRadius(Player* pPlayer, uint32 spellId)
    {
        HdBookSpell const* book = HdFindBookSpell(spellId);
        return float(book ? book->radius : 0) * float(100 + HdSpellbook::RadiusPct(pPlayer, spellId)) / 100.0f;
    }

    uint32 BookDuration(Player* pPlayer, uint32 spellId)
    {
        HdBookSpell const* book = HdFindBookSpell(spellId);
        return (book ? book->durationMs : 0) * (100 + HdSpellbook::DurationPct(pPlayer, spellId)) / 100;
    }

    bool Legend(Player* pPlayer, uint32 spellId)
    {
        return HdSpellbook::Legend(pPlayer, spellId) != nullptr;
    }

    void Heal(Player* pCaster, Unit* pTarget, uint32 amount, uint32 spellId)
    {
        if (!pTarget->IsAlive() || !amount || pTarget->GetHealth() >= pTarget->GetMaxHealth())
            return;
        amount = std::min(amount, pTarget->GetMaxHealth() - pTarget->GetHealth());
        pTarget->SetHealth(pTarget->GetHealth() + amount);
        pCaster->SendHealSpellLog(pTarget, spellId, amount);
    }

    // ---- buffy hrdinu ---------------------------------------------------------------------------

    // Vsechna kouzla hrdinu class (bity rodiny) a jedno z nich jako kotva modifikatoru.
    bool ClassMods(uint8 cls, uint32& anchor, uint64& mask)
    {
        anchor = 0;
        mask = 0;
        for (HdBookSpell const& s : HD_BOOK_SPELLS)
            if (s.cls == cls && s.familyBit < 64)
            {
                mask |= uint64(1) << s.familyBit;
                if (!anchor)
                    anchor = s.spell;
            }
        return anchor && mask && sSpellMgr.GetSpellEntry(anchor);
    }

    // Co ma hrdina prave mit (rychlost utoku, cooldown) proti tomu, co na nem je. Novy objekt hrace
    // (prihlaseni) nema nic, proto se pamatuje, na kom je to pouzite.
    void RefreshHero(Player* pPlayer, HeroBuff& buff)
    {
        if (buff.appliedTo != pPlayer)
        {
            buff.appliedTo = pPlayer;
            buff.appliedHaste = 0;
            buff.appliedCd = 0;
            buff.cdMod = nullptr;
            buff.appliedQuick = 0;
            buff.quickMod = nullptr;
        }
        uint32 const totem = Active(buff.totemUntil) ? buff.totemPct : 0;
        uint32 const lust = Active(buff.lustUntil) ? buff.lustPct : 0;
        uint32 const haste = totem + lust + (Active(buff.flurryUntil) ? buff.flurryPct : 0);
        uint32 const cd = std::min(totem + lust, HD_SHAMAN_HERO_CD_MAX_PCT);
        if (haste != buff.appliedHaste)
        {
            // I zbran na dalku: Hunter jinak z Windfury Totemu a Bloodlustu rychlost utoku nemel (changelog 125).
            for (WeaponAttackType type : { BASE_ATTACK, OFF_ATTACK, RANGED_ATTACK })
            {
                if (buff.appliedHaste)
                    pPlayer->ApplyAttackTimePercentMod(type, float(buff.appliedHaste), false);
                if (haste)
                    pPlayer->ApplyAttackTimePercentMod(type, float(haste), true);
            }
            buff.appliedHaste = haste;
        }
        if (cd != buff.appliedCd)
        {
            if (buff.cdMod && pPlayer->HasSpellMod(buff.cdMod))
                pPlayer->AddSpellMod(buff.cdMod, false);    // smaze ho
            buff.cdMod = nullptr;
            uint32 anchor;
            uint64 mask;
            if (cd && ClassMods(pPlayer->GetClass(), anchor, mask) && (mask &= ~HdShaman::FixedCooldownMask(pPlayer->GetClass())))
            {
                buff.cdMod = new SpellModifier(SPELLMOD_COOLDOWN, SPELLMOD_PCT, -int32(cd), anchor, mask);
                pPlayer->AddSpellMod(buff.cdMod, true);
            }
            buff.appliedCd = cd;
        }
        // Quick Strike nema modifikatory cooldownu classy (FixedCooldownMask). Je to utok Shamana (normalni
        // utok zbrani hrdina nema), proto ho zkracuje rychlost utoku: cooldown / (1 + rychlost).
        uint64 const quickMask = HdShaman::FixedCooldownMask(pPlayer->GetClass());
        uint32 const quick = quickMask && haste
            ? std::min(100 - (10000 + (100 + haste) / 2) / (100 + haste), HD_SHAMAN_QUICK_HASTE_CD_MAX_PCT) : 0;
        if (quick != buff.appliedQuick)
        {
            if (buff.quickMod && pPlayer->HasSpellMod(buff.quickMod))
                pPlayer->AddSpellMod(buff.quickMod, false);     // smaze ho
            buff.quickMod = nullptr;
            if (quick && sSpellMgr.GetSpellEntry(HD_SPELL_QUICK_STRIKE))
            {
                buff.quickMod = new SpellModifier(SPELLMOD_COOLDOWN, SPELLMOD_PCT, -int32(quick), HD_SPELL_QUICK_STRIKE, quickMask);
                pPlayer->AddSpellMod(buff.quickMod, true);
            }
            buff.appliedQuick = quick;
        }
    }

    void ClearHero(Player* pPlayer)
    {
        auto itr = s_heroBuffs.find(pPlayer->GetObjectGuid().GetRawValue());
        if (itr == s_heroBuffs.end())
            return;
        HeroBuff& buff = itr->second;
        buff.damageUntil = buff.totemUntil = buff.lustUntil = buff.flurryUntil = 0;
        RefreshHero(pPlayer, buff);
        s_heroBuffs.erase(itr);
    }

    // ---- stity ----------------------------------------------------------------------------------

    void EndEarth(HdGame* pGame, Unit* pTarget, Shield const& shield)
    {
        pTarget->RemoveAurasDueToSpell(HD_VISUAL_EARTH_SHIELD);
        // Legendary karta: po skonceni (i prorazeni) vyleci cil.
        if (shield.legend && pTarget->IsAlive())
            if (Player* pCaster = pGame ? pGame->FindPlayer(shield.caster) : nullptr)
                Heal(pCaster, pTarget, pTarget->GetMaxHealth() * HD_SL_EARTH_HEAL_PCT / 100, HD_SPELL_EARTH_SHIELD);
    }

    // Spojenec, na ktereho utoci nejvic nepratel (do HD_SHAMAN_ATTACKED_YD) a stit jeste nema. Pri shode
    // ten s mensim podilem zivotu. skip: uz vybrani (karta Cile).
    Unit* PickAttacked(HdGame* pGame, Player* pPlayer, float radius, std::unordered_map<uint64, Shield> const& shields,
        std::vector<Unit*> const& skip)
    {
        Unit* pBest = nullptr;
        size_t bestCount = 0;
        for (Unit* pAlly : AlliesNear(pGame, pPlayer, radius))
        {
            if (std::find(skip.begin(), skip.end(), pAlly) != skip.end())
                continue;
            auto has = shields.find(pAlly->GetObjectGuid().GetRawValue());
            if (has != shields.end() && Active(has->second.until))
                continue;
            size_t const count = pGame->EnemiesNear(pAlly->GetPositionX(), pAlly->GetPositionY(), HD_SHAMAN_ATTACKED_YD).size();
            if (!count)
                continue;
            if (!pBest || count > bestCount || (count == bestCount && pAlly->GetHealthPercent() < pBest->GetHealthPercent()))
            {
                pBest = pAlly;
                bestCount = count;
            }
        }
        return pBest;
    }

    // Cil stitu: nejdriv spojenec, na ktereho utoci nejvic nepratel (PickAttacked). Kdyz na nikoho nikdo
    // neutoci (nebo uz vsichni napadeni stit maji), jednotka hrace s nejvic zivoty v dosahu, ktera stit
    // jeste nema (zadani Adam 22. 11. 2026: stit dopredu na tanka). Bez jednotek hrdina s nejvic zivoty.
    // Pri shode maxima ten, kdo ma ted zivotu vic.
    // Boss kolo (bojuji jen hrdinove): vzdy spoluhrac s nejvic zivoty v dosahu, ktery stit jeste nema, i kdyz
    // ma Shaman sam zivotu vic a i kdyz boss bije nekoho jineho. Shaman sam az kdyz zadny takovy spoluhrac neni.
    Unit* PickShieldTarget(HdGame* pGame, Player* pPlayer, float radius, std::unordered_map<uint64, Shield> const& shields,
        std::vector<Unit*> const& skip)
    {
        auto free = [&](Unit* pAlly)
        {
            if (std::find(skip.begin(), skip.end(), pAlly) != skip.end())
                return false;
            auto has = shields.find(pAlly->GetObjectGuid().GetRawValue());
            return has == shields.end() || !Active(has->second.until);
        };
        if (pGame->IsBossFight())
        {
            Unit* pMate = nullptr;
            for (Player* pHero : HeroesNear(pGame, pPlayer->GetPositionX(), pPlayer->GetPositionY(), radius))
                if (pHero != pPlayer && free(pHero) && (!pMate || pHero->GetMaxHealth() > pMate->GetMaxHealth()
                    || (pHero->GetMaxHealth() == pMate->GetMaxHealth() && pHero->GetHealth() > pMate->GetHealth())))
                    pMate = pHero;
            if (pMate)
                return pMate;
            return free(pPlayer) ? pPlayer : nullptr;
        }
        if (Unit* pAttacked = PickAttacked(pGame, pPlayer, radius, shields, skip))
            return pAttacked;
        Unit* pBest = nullptr;
        bool bestIsUnit = false;
        for (Unit* pAlly : AlliesNear(pGame, pPlayer, radius))
        {
            if (!free(pAlly))
                continue;
            bool const isUnit = !pAlly->IsPlayer();
            bool better = !pBest || (isUnit && !bestIsUnit);
            if (!better && isUnit == bestIsUnit)
                better = pAlly->GetMaxHealth() > pBest->GetMaxHealth()
                    || (pAlly->GetMaxHealth() == pBest->GetMaxHealth() && pAlly->GetHealth() > pBest->GetHealth());
            if (better)
            {
                pBest = pAlly;
                bestIsUnit = isUnit;
            }
        }
        return pBest;
    }

    void CastShield(HdGame* pGame, Player* pPlayer, uint32 spellId)
    {
        bool const lightning = spellId == HD_SPELL_LIGHTNING_SHIELD;
        std::unordered_map<uint64, Shield>& shields = lightning ? s_lightning : s_earth;
        uint32 const ms = BookDuration(pPlayer, spellId);
        uint32 const count = 1 + HdSpellbook::OpSum(pPlayer, spellId, HD_OP_TARGETS);
        std::vector<Unit*> done;
        for (uint32 i = 0; i < count; ++i)
        {
            Unit* pTarget = PickShieldTarget(pGame, pPlayer, BookRadius(pPlayer, spellId), shields, done);
            if (!pTarget)
                break;
            done.push_back(pTarget);
            Shield& shield = shields[pTarget->GetObjectGuid().GetRawValue()];
            shield = Shield();
            shield.caster = pPlayer->GetObjectGuid();
            shield.until = Now() + ms;
            shield.legend = Legend(pPlayer, spellId);
            // Vyboj roste se silou kouzel (level a ostatni bonusy hrdiny prida zasah, hd_enemyAI::DamageTaken),
            // pohlceni se silou kouzel a s levelem. Talent Elemental wards sili oba (Sila, HD_TE_SPELL_POWER_PCT).
            shield.value = lightning
                ? Scaled(Base(spellId), HdSpellbook::DamagePct(pPlayer, spellId) + HdSpellbook::PowerPct(pPlayer, spellId), SpellPowerMult(pPlayer))
                : Scaled(Base(spellId), HdSpellbook::PowerPct(pPlayer, spellId), SpellPowerMult(pPlayer) * LevelMult(pGame, pPlayer));
            HdShowAura(pTarget, lightning ? HD_VISUAL_LIGHTNING_SHIELD : HD_VISUAL_EARTH_SHIELD, ms);
            pPlayer->SendSpellGo(pTarget, spellId);
        }
    }

    // ---- Healing Wave ---------------------------------------------------------------------------

    std::vector<Unit*> HurtAllies(HdGame* pGame, Player* pPlayer, float radius, uint32 minMissingPct)
    {
        std::vector<Unit*> hurt;
        for (Unit* pAlly : AlliesNear(pGame, pPlayer, radius))
            if (pAlly->GetHealth() * 100 <= uint64(pAlly->GetMaxHealth()) * (100 - minMissingPct) && pAlly->GetHealth() < pAlly->GetMaxHealth())
                hurt.push_back(pAlly);
        std::sort(hurt.begin(), hurt.end(), [](Unit* a, Unit* b) { return a->GetHealthPercent() < b->GetHealthPercent(); });
        return hurt;
    }

    void HealingWave(HdGame* pGame, Player* pPlayer)
    {
        uint32 const spell = HD_SPELL_HEALING_WAVE;
        bool const tide = HdItems::HasLegendary(pPlayer, HD_LG_TIDE);
        uint32 const count = HD_SHAMAN_HEAL_TARGETS + HdSpellbook::OpSum(pPlayer, spell, HD_OP_TARGETS) + (tide ? HD_LG_TIDE_TARGETS : 0);
        uint32 const base = Scaled(Base(spell), HdSpellbook::DamagePct(pPlayer, spell), SpellPowerMult(pPlayer) * LevelMult(pGame, pPlayer));
        bool const legend = Legend(pPlayer, spell);
        std::vector<Unit*> hurt = HurtAllies(pGame, pPlayer, BookRadius(pPlayer, spell), 0);
        for (size_t i = 0; i < hurt.size() && i < count; ++i)
        {
            Unit* pTarget = hurt[i];
            uint32 const amount = base + (legend ? pTarget->GetMaxHealth() * HD_SL_HEAL_MAX_HEALTH_PCT / 100 : 0);
            uint32 const missing = pTarget->GetMaxHealth() - pTarget->GetHealth();
            Heal(pPlayer, pTarget, amount, spell);
            pPlayer->SendSpellGo(pTarget, spell);
            // Hul prilivu: preleceni zustane jako stit.
            if (tide && amount > missing)
            {
                Shield& shield = s_tide[pTarget->GetObjectGuid().GetRawValue()];
                shield = Shield();
                shield.caster = pPlayer->GetObjectGuid();
                shield.until = Now() + HD_LG_TIDE_SHIELD_MS;
                shield.value = std::min(amount - missing, amount * HD_LG_TIDE_SHIELD_PCT / 100);
                HdShowAura(pTarget, HD_VISUAL_EARTH_SHIELD, HD_LG_TIDE_SHIELD_MS);
            }
        }
    }

    // ---- totemy ---------------------------------------------------------------------------------

    void PlaceTotem(HdGame* pGame, Player* pPlayer, uint32 spellId)
    {
        bool const power = spellId == HD_SPELL_TOTEM_POWER;
        ShamanState& st = s_shamans[pPlayer->GetObjectGuid().GetRawValue()];
        HdTotem& totem = power ? st.power : st.wind;
        if (Creature* pOld = pGame->FindCreature(totem.creature))
            pOld->DespawnOrUnsummon();
        // Vedle hrdiny: Totem of Power vlevo pred nim, Windfury Totem vpravo.
        float const angle = pPlayer->GetOrientation() + (power ? 0.7f : -0.7f);
        totem = HdTotem();
        totem.x = pPlayer->GetPositionX() + 2.0f * cos(angle);
        totem.y = pPlayer->GetPositionY() + 2.0f * sin(angle);
        totem.until = Now() + BookDuration(pPlayer, spellId);
        totem.radius = BookRadius(pPlayer, spellId);
        // Zaklad x karty Sila (se stropem, HdShaman::PowerCap) + procentni body z talentu.
        totem.pct = Base(spellId) * (100 + HdSpellbook::PowerPct(pPlayer, spellId)) / 100
            + HdTalents::SpellValue(pPlayer->GetObjectGuid(), HD_TE_SPELL_POWER, spellId);
        totem.legend = Legend(pPlayer, spellId);
        if (Creature* pTotem = pPlayer->SummonCreature(power ? NPC_HD_TOTEM_POWER : NPC_HD_TOTEM_WINDFURY, totem.x, totem.y,
                pPlayer->GetPositionZ(), pPlayer->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, BookDuration(pPlayer, spellId)))
            totem.creature = pTotem->GetObjectGuid();
    }

    void UpdateTotem(HdGame* pGame, ObjectGuid owner, HdTotem& totem, bool power)
    {
        if (!totem.until)
            return;
        if (!Active(totem.until))
        {
            if (Creature* pOld = pGame->FindCreature(totem.creature))
                pOld->DespawnOrUnsummon();
            totem = HdTotem();
            return;
        }
        for (Creature* pUnit : pGame->PlayerUnitsNear(owner, totem.x, totem.y, totem.radius))
        {
            if (power)
            {
                HdUnitHeroBuff(pUnit, false, totem.pct, HD_SHAMAN_BUFF_MS);
                if (totem.legend)
                    HdUnitHeroBuff(pUnit, true, HD_SL_TOTEM_ARMOR_PCT, HD_SHAMAN_BUFF_MS);
            }
            else
                HdUnitShamanHaste(pUnit, 0, totem.pct, totem.pct, HD_SHAMAN_BUFF_MS);
        }
        for (Player* pHero : HeroesNear(pGame, totem.x, totem.y, totem.radius))
        {
            HeroBuff& buff = s_heroBuffs[pHero->GetObjectGuid().GetRawValue()];
            if (power)
            {
                // Plati nejsilnejsi totem (vic Shamanu).
                if (!Active(buff.damageUntil) || totem.pct >= buff.damagePct)
                    buff.damagePct = totem.pct;
                buff.damageUntil = Now() + HD_SHAMAN_BUFF_MS;
                HdShowAura(pHero, HD_VISUAL_HERO_DAMAGE, HD_SHAMAN_BUFF_MS);
            }
            else
            {
                if (!Active(buff.totemUntil) || totem.pct >= buff.totemPct)
                    buff.totemPct = totem.pct;
                buff.totemUntil = Now() + HD_SHAMAN_BUFF_MS;
            }
        }
        // Legendary karta Windfury Totemu: nepratele v dosahu pomalejsi.
        if (!power && totem.legend)
            for (Creature* pEnemy : pGame->EnemiesNear(totem.x, totem.y, totem.radius))
                if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                    if (!pAI->IsBoss())
                        pAI->ApplySlow(HD_SL_TOTEM_SLOW_PCT, HD_SHAMAN_BUFF_MS, 0);
    }

    bool TotemCovers(HdTotem const& totem, Player* pPlayer)
    {
        return Active(totem.until) && pPlayer->IsWithinDist2d(totem.x, totem.y, totem.radius);
    }

    // ---- Bloodlust ------------------------------------------------------------------------------

    // Nejsilnejsi jednotka hrace v dosahu (poskozeni za sekundu podle statu).
    Creature* StrongestUnit(HdGame* pGame, Player* pPlayer, float radius)
    {
        Creature* pBest = nullptr;
        float bestDps = -1.0f;
        for (Creature* pUnit : pGame->PlayerUnitsNear(pPlayer->GetObjectGuid(), pPlayer->GetPositionX(), pPlayer->GetPositionY(), radius))
        {
            HdTowerStats const* stats = pGame->GetUnitStats(pUnit);
            if (!stats || !stats->targets)
                continue;
            float const dps = float(stats->damageMin + stats->damageMax) * 0.5f * float(stats->targets)
                * 1000.0f / float(std::max<uint32>(100, stats->intervalMs));
            if (dps > bestDps)
            {
                bestDps = dps;
                pBest = pUnit;
            }
        }
        return pBest;
    }

    // Hrdina pro Bloodlust, kdyz v dosahu neni jednotka (boss kolo): nejblizsi spoluhrac, jinak Shaman sam.
    Player* LustHero(HdGame* pGame, Player* pPlayer, float radius)
    {
        Player* pBest = nullptr;
        for (Player* pHero : HeroesNear(pGame, pPlayer->GetPositionX(), pPlayer->GetPositionY(), radius))
            if (pHero != pPlayer && (!pBest || pPlayer->GetDistance(pHero) < pPlayer->GetDistance(pBest)))
                pBest = pHero;
        return pBest ? pBest : pPlayer;
    }

    void CastBloodlust(HdGame* pGame, Player* pPlayer)
    {
        uint32 const spell = HD_SPELL_BLOODLUST;
        bool const ring = HdItems::HasLegendary(pPlayer, HD_LG_ANCESTOR);
        uint32 const pct = Base(spell) * (100 + HdSpellbook::PowerPct(pPlayer, spell)) / 100;
        uint32 const ms = BookDuration(pPlayer, spell) + (ring ? HD_LG_ANCESTOR_MS : 0);
        bool const legend = Legend(pPlayer, spell);
        auto onUnit = [&](Creature* pUnit)
        {
            HdUnitShamanHaste(pUnit, 1, pct, pct, ms);
            if (legend)
                HdUnitShamanDamage(pUnit, HD_SL_BLOODLUST_DAMAGE_PCT, ms);
            HdShowAura(pUnit, HD_VISUAL_HASTE, ms);
            pPlayer->SendSpellGo(pUnit, spell);
        };
        float const radius = BookRadius(pPlayer, spell);
        if (Creature* pUnit = StrongestUnit(pGame, pPlayer, radius))
        {
            onUnit(pUnit);
            // Pecet predku: i dve nejblizsi jednotky u cile.
            if (ring)
            {
                std::vector<Creature*> around = pGame->PlayerUnitsNear(pPlayer->GetObjectGuid(), pUnit->GetPositionX(), pUnit->GetPositionY(), HD_LG_ANCESTOR_YD);
                std::sort(around.begin(), around.end(), [pUnit](Creature* a, Creature* b) { return pUnit->GetDistance(a) < pUnit->GetDistance(b); });
                uint32 extra = 0;
                for (Creature* pOther : around)
                    if (pOther != pUnit && extra < HD_LG_ANCESTOR_TARGETS)
                    {
                        onUnit(pOther);
                        ++extra;
                    }
            }
            return;
        }
        Player* pHero = LustHero(pGame, pPlayer, radius);
        HeroBuff& buff = s_heroBuffs[pHero->GetObjectGuid().GetRawValue()];
        buff.lustPct = pct;
        buff.lustUntil = Now() + ms;
        buff.lustDamagePct = legend ? HD_SL_BLOODLUST_DAMAGE_PCT : 0;
        RefreshHero(pHero, buff);
        HdShowAura(pHero, HD_VISUAL_HASTE, ms);
        pPlayer->SendSpellGo(pHero, spell);
    }

    // ---- ocarovani zbrani -----------------------------------------------------------------------

    void Whirl(HdGame* pGame, Player* pPlayer, uint32 raw, bool crit)
    {
        uint32 const spell = HD_SPELL_WINDFURY_WEAPON;
        bool const axe = HdItems::HasLegendary(pPlayer, HD_LG_STORM);
        HdBookSpell const* book = HdFindBookSpell(spell);
        float const radius = (axe ? HD_LG_STORM_RADIUS : float(book ? book->radius : 5))
            * float(100 + HdSpellbook::RadiusPct(pPlayer, spell)) / 100.0f;
        uint32 const targets = HD_SHAMAN_WINDFURY_TARGETS + (axe ? HD_LG_STORM_TARGETS : 0);
        uint32 const damage = (raw + Base(spell)) * (100 + HdSpellbook::DamagePct(pPlayer, spell)) / 100;
        bool const slow = Legend(pPlayer, spell);
        pPlayer->SendSpellGo(pPlayer, HD_SPELL_WHIRL_VISUAL);
        uint32 hit = 0;
        for (Creature* pEnemy : pGame->HeroEnemiesNear(pPlayer, pPlayer->GetPositionX(), pPlayer->GetPositionY(), radius))
        {
            if (hit >= targets)
                break;
            if (!pEnemy->IsAlive())
                continue;
            ++hit;
            hd_enemyAI* pAI = EnemyAI(pEnemy);
            if (slow && pAI && !pAI->IsBoss())
                pAI->ApplySlow(HD_SL_WINDFURY_SLOW_PCT, HD_SL_WINDFURY_SLOW_MS);
            HdDealDamage(pPlayer, pEnemy, damage, spell, crit, false, HD_DMG_PHYSICAL);
        }
        // Sekera bouri: kazdy vir zkrati cooldown soku.
        if (axe)
            for (uint32 shock : { HD_SPELL_ICE_SHOCK, HD_SPELL_EARTH_SHOCK })
                pPlayer->ShortenSpellCooldown(shock, HD_LG_STORM_SHOCK_CUT_MS);
        // Talent Maelstrom: obnovi cooldown soku a pristi sok ma cile navic.
        if (HdTalents::Pct(pPlayer->GetObjectGuid(), HD_TE_MAELSTROM))
        {
            for (uint32 shock : { HD_SPELL_ICE_SHOCK, HD_SPELL_EARTH_SHOCK })
                if (SpellEntry const* entry = sSpellMgr.GetSpellEntry(shock))
                    if (pPlayer->HasSpell(shock) && !pPlayer->IsSpellReady(entry))
                        pPlayer->RemoveSpellCooldown(entry, true);
            s_shamans[pPlayer->GetObjectGuid().GetRawValue()].maelstromUntil = Now() + HD_TALENT_MAELSTROM_MS;
        }
    }

    // Zasah sekerou (jeden uder Quick Strike). raw = poskozeni uderu pred brnenim cile a bonusy hrdiny.
    // Ocarovani jsou na obou sekerach a scitaji se: kazdy uder spousti Fiery i Windfury Weapon
    // (zadani Adam 24. 11. 2026; do changelogu 125 Windfury jen hlavni ruka a Fiery vedlejsi).
    void WeaponProcs(Player* pPlayer, Unit* pVictim, uint32 raw, bool crit)
    {
        HdGame* pGame = HdGameNear(pPlayer);
        if (!pGame || !raw || !pPlayer->IsAlive() || !HdShaman::HasAxe(pPlayer))
            return;
        bool const fieryHere = pPlayer->HasAura(HD_SPELL_FIERY_WEAPON);
        bool const windHere = pPlayer->HasAura(HD_SPELL_WINDFURY_WEAPON);
        Creature* pEnemy = pVictim ? pVictim->ToCreature() : nullptr;
        hd_enemyAI* pAI = EnemyAI(pEnemy);
        if (fieryHere && pAI && pEnemy->IsAlive())
        {
            uint32 const spell = HD_SPELL_FIERY_WEAPON;
            uint32 const fire = Scaled(Base(spell), HdSpellbook::DamagePct(pPlayer, spell), SpellPowerMult(pPlayer));
            // Zapaleni: zaklad x karty Sila + procentni body z talentu Searing flames.
            uint32 ignitePct = HD_SHAMAN_FIERY_IGNITE_PCT * (100 + HdSpellbook::PowerPct(pPlayer, spell)) / 100
                + HdTalents::SpellValue(pPlayer->GetObjectGuid(), HD_TE_SPELL_POWER, spell);
            if (HdItems::HasLegendary(pPlayer, HD_LG_CORE))
                ignitePct = ignitePct * (100 + HD_LG_CORE_IGNITE_PCT) / 100;
            // Zapaleni se pocita ze zasahu pred bonusy hrdiny, ty dostane az tik (jako Ignite maga).
            pAI->ApplyDot(pPlayer, spell, (raw + fire) * ignitePct / 100, HD_SHAMAN_FIERY_IGNITE_MS, nullptr, true);
            // Legendary karta: ohen popali i nepratele vedle cile.
            if (Legend(pPlayer, spell))
            {
                uint32 extra = 0;
                for (Creature* pOther : pGame->HeroEnemiesNear(pPlayer, pEnemy->GetPositionX(), pEnemy->GetPositionY(), HD_SL_FIERY_SPLASH_YD))
                    if (pOther != pEnemy && pOther->IsAlive() && extra < HD_SL_FIERY_SPLASH_TARGETS)
                    {
                        HdDealDamage(pPlayer, pOther, std::max<uint32>(1, fire * HD_SL_FIERY_SPLASH_PCT / 100), spell);
                        ++extra;
                    }
            }
            HdDealDamage(pPlayer, pEnemy, fire, spell);
        }
        if (windHere)
        {
            uint32 const chance = std::min(HD_SHAMAN_WINDFURY_CHANCE * (100 + HdSpellbook::PowerPct(pPlayer, HD_SPELL_WINDFURY_WEAPON)) / 100,
                HD_SHAMAN_WINDFURY_CHANCE_MAX);
            if (roll_chance_i(int32(chance)))
                Whirl(pGame, pPlayer, raw, crit);
        }
    }

    void Flurry(Player* pPlayer)
    {
        uint32 const pct = HdTalents::Pct(pPlayer->GetObjectGuid(), HD_TE_FLURRY);
        if (!pct)
            return;
        HeroBuff& buff = s_heroBuffs[pPlayer->GetObjectGuid().GetRawValue()];
        buff.flurryPct = pct;
        buff.flurryUntil = Now() + HD_TALENT_FLURRY_MS;
        RefreshHero(pPlayer, buff);
    }

    // Druhy cil Quick Strike: nejblizsi zivy nepritel na dosah uderu (jako prvni uder, HdSpellbook::InRange)
    // krome cile prvniho uderu. Kdyz tam zadny neni, cil prvniho uderu (pokud ho prvni uder nezabil).
    Creature* SecondTarget(HdGame* pGame, Player* pPlayer, Creature* pFirst)
    {
        SpellEntry const* quick = sSpellMgr.GetSpellEntry(HD_SPELL_QUICK_STRIKE);
        Creature* pBest = nullptr;
        float bestDist = 0.0f;
        for (Creature* pEnemy : pGame->HeroEnemiesNear(pPlayer, pPlayer->GetPositionX(), pPlayer->GetPositionY(), HD_SHAMAN_QUICK_SECOND_YD))
        {
            if (pEnemy == pFirst || !pEnemy->IsAlive() || !EnemyAI(pEnemy) || !quick || !HdSpellbook::InRange(pPlayer, quick, pEnemy))
                continue;
            float const dist = pPlayer->GetDistance(pEnemy);
            if (!pBest || dist < bestDist)
            {
                pBest = pEnemy;
                bestDist = dist;
            }
        }
        if (pBest)
            return pBest;
        return pFirst && pFirst->IsAlive() ? pFirst : nullptr;
    }

    // Quick Strike po zasahu hlavni rukou (hooky jadra bezi pred zasahem, uprostred vypoctu kouzla:
    // poskozeni z ocarovani by cil zabilo driv, nez ho uder zasahne). Ocarovani prvniho uderu, pak druhy
    // uder vedlejsi rukou a jeho ocarovani. Cil muze uderem padnout, vir kolem hrdiny zasahne ostatni.
    // mainRaw, offRaw = poskozeni uderu pred brnenim cile a bonusy hrdiny (offRaw 0 = bez druhe sekery).
    class QuickStrikeFollow : public BasicEvent
    {
    public:
        QuickStrikeFollow(Player& player, ObjectGuid victim, uint32 mainRaw, uint32 offRaw, bool crit)
            : m_player(player), m_victim(victim), m_main(mainRaw), m_off(offRaw), m_crit(crit) {}
        bool Execute(uint64, uint32) override
        {
            if (!m_player.IsInWorld() || !m_player.IsAlive())
                return true;
            HdGame* pGame = HdGameNear(&m_player);
            if (!pGame)
                return true;
            Creature* pVictim = m_player.GetMap()->GetCreature(m_victim);
            if (m_main)
                WeaponProcs(&m_player, pVictim, m_main, m_crit);
            if (m_off && HdShaman::HasAxe(&m_player, true))
                if (Creature* pSecond = SecondTarget(pGame, &m_player, pVictim))
                {
                    HdDealDamage(&m_player, pSecond, m_off, HD_SPELL_QUICK_STRIKE, m_crit, false, HD_DMG_PHYSICAL);
                    WeaponProcs(&m_player, pSecond, m_off, m_crit);
                }
            if (m_crit)
                Flurry(&m_player);
            return true;
        }
    private:
        Player& m_player;
        ObjectGuid m_victim;
        uint32 m_main, m_off;
        bool m_crit;
    };

    // Legendary karta Quick Strike: cooldown pryc az po seslani (jadro ho zapisuje behem nej).
    class QuickStrikeAgain : public BasicEvent
    {
    public:
        explicit QuickStrikeAgain(Player& player) : m_player(player) {}
        bool Execute(uint64, uint32) override
        {
            if (m_player.IsInWorld())
                if (SpellEntry const* entry = sSpellMgr.GetSpellEntry(HD_SPELL_QUICK_STRIKE))
                    m_player.RemoveSpellCooldown(entry, true);
            return true;
        }
    private:
        Player& m_player;
    };

    void GiveWeapon(Player* pPlayer, uint32 item, uint8 slot)
    {
        if (!sObjectMgr.GetItemPrototype(item))
        {
            sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "HeroDefense: startovni zbran Shamana %u chybi (hero_defense_shaman.sql)", item);
            return;
        }
        uint16 dest = 0;
        if (!pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, slot) && pPlayer->CanEquipNewItem(slot, dest, item, false) == EQUIP_ERR_OK)
            pPlayer->EquipNewItem(dest, item, true);
        else
            pPlayer->AddItem(item, 1);
    }
}

// ---- verejne ------------------------------------------------------------------------------------

void HdShaman::Reset(HdGame* pGame)
{
    for (auto& entry : s_shamans)
        for (HdTotem* totem : { &entry.second.power, &entry.second.wind })
            if (Creature* pTotem = pGame ? pGame->FindCreature(totem->creature) : nullptr)
                pTotem->DespawnOrUnsummon();
    s_shamans.clear();
    s_lightning.clear();
    s_earth.clear();
    s_tide.clear();
    if (pGame)
        for (HdPlayerSlot const& slot : pGame->GetPlayers())
            if (Player* pHero = pGame->FindPlayer(slot.guid))
                ClearHero(pHero);
    s_heroBuffs.clear();
}

void HdShaman::ResetHero(Player* pPlayer)
{
    ClearHero(pPlayer);
    s_shamans.erase(pPlayer->GetObjectGuid().GetRawValue());
    EnsureSkills(pPlayer);
}

void HdShaman::EnsureSkills(Player* pPlayer)
{
    if (pPlayer->GetClass() != CLASS_SHAMAN)
        return;
    for (uint32 spellId : { HD_SPELL_AXES, HD_SPELL_STAVES_SKILL, HD_SPELL_DUAL_WIELD })
        if (!pPlayer->HasSpell(spellId) && sSpellMgr.GetSpellEntry(spellId))
            pPlayer->LearnSpell(spellId, false);
    if (!pPlayer->CanDualWield())
        pPlayer->SetCanDualWield(true);
}

void HdShaman::OnRoot(Player* pPlayer, uint32 spellId)
{
    if (pPlayer->GetClass() != CLASS_SHAMAN)
        return;
    EnsureSkills(pPlayer);
    if (spellId == HD_SPELL_QUICK_STRIKE)
    {
        GiveWeapon(pPlayer, ITEM_HD_START_AXE, EQUIPMENT_SLOT_MAINHAND);
        GiveWeapon(pPlayer, ITEM_HD_START_AXE, EQUIPMENT_SLOT_OFFHAND);
    }
    else if (spellId == HD_SPELL_HEALING_WAVE)
    {
        GiveWeapon(pPlayer, ITEM_HD_START_STAFF, EQUIPMENT_SLOT_MAINHAND);
        HdNotice(pPlayer, "Restoration neni pro solo hru: lecis a posilujes jednotky a spoluhrace, bosse sam neporazis.", 'W');
        ChatHandler(pPlayer).SendSysMessage("|cffffd100Restoration:|r neni pro solo hru. Sam poskozeni nedavas, lecis a posilujes "
            "jednotky a spoluhrace. V boss kole bojuji jen hrdinove.");
    }
}

char const* HdShaman::RootNote(uint32 spellId)
{
    return spellId == HD_SPELL_HEALING_WAVE ? "POZOR: neni pro solo hru (sam poskozeni nedavas)" : "";
}

bool HdShaman::HasAxe(Player* pPlayer, bool offhand)
{
    Item* pItem = pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, offhand ? EQUIPMENT_SLOT_OFFHAND : EQUIPMENT_SLOT_MAINHAND);
    ItemPrototype const* proto = pItem ? pItem->GetProto() : nullptr;
    return proto && proto->Class == ITEM_CLASS_WEAPON && proto->SubClass == ITEM_SUBCLASS_WEAPON_AXE;
}

bool HdShaman::CanCast(Player* pPlayer, uint32 spellId)
{
    switch (spellId)
    {
        case HD_SPELL_QUICK_STRIKE:
        case HD_SPELL_FIERY_WEAPON:
        case HD_SPELL_WINDFURY_WEAPON:
            return HasAxe(pPlayer) || HasAxe(pPlayer, true);
        default:
            return true;
    }
}

bool HdShaman::AutoReady(HdGame* pGame, Player* pPlayer, HdBookSpell const& spell)
{
    if (!CanCast(pPlayer, spell.spell))
        return false;
    float const radius = BookRadius(pPlayer, spell.spell);
    switch (spell.spell)
    {
        case HD_SPELL_FIERY_WEAPON:
        case HD_SPELL_WINDFURY_WEAPON:
            return !pPlayer->HasAura(spell.spell);
        case HD_SPELL_HEALING_WAVE:
            return !HurtAllies(pGame, pPlayer, radius, HD_SHAMAN_HEAL_MIN_MISSING_PCT).empty();
        case HD_SPELL_TOTEM_POWER:
        case HD_SPELL_TOTEM_WINDFURY:
        {
            // Totem, ktery stoji a hrdina je v jeho dosahu, se neprenasi.
            auto itr = s_shamans.find(pPlayer->GetObjectGuid().GetRawValue());
            if (itr != s_shamans.end() && TotemCovers(spell.spell == HD_SPELL_TOTEM_POWER ? itr->second.power : itr->second.wind, pPlayer))
                return false;
            return AlliesNear(pGame, pPlayer, radius).size() > 1 || HasAxe(pPlayer);     // nekdo krome Shamana, nebo bojuje sam
        }
        // Stity i dopredu: kdyz na nikoho nikdo neutoci, dostane ho jednotka s nejvic zivoty bez stitu.
        case HD_SPELL_LIGHTNING_SHIELD:
            return PickShieldTarget(pGame, pPlayer, radius, s_lightning, {}) != nullptr;
        case HD_SPELL_EARTH_SHIELD:
            return PickShieldTarget(pGame, pPlayer, radius, s_earth, {}) != nullptr;
        case HD_SPELL_BLOODLUST:
            return true;    // Auto boj bezi jen s nepriteli v dosahu: jednotka, spoluhrac nebo Shaman sam
        default:
            return true;
    }
}

void HdShaman::OnCast(HdGame* pGame, Player* pPlayer, SpellEntry const* pSpell)
{
    if (!pGame || pPlayer->GetClass() != CLASS_SHAMAN)
        return;
    switch (pSpell->Id)
    {
        case HD_SPELL_QUICK_STRIKE:
            if (Legend(pPlayer, pSpell->Id) && roll_chance_i(int32(HD_SL_QUICK_AGAIN_PCT)))
                pPlayer->m_Events.AddEvent(new QuickStrikeAgain(*pPlayer), pPlayer->m_Events.CalculateTime(50));
            break;
        case HD_SPELL_HEALING_WAVE:
            HealingWave(pGame, pPlayer);
            break;
        case HD_SPELL_TOTEM_POWER:
        case HD_SPELL_TOTEM_WINDFURY:
            PlaceTotem(pGame, pPlayer, pSpell->Id);
            break;
        case HD_SPELL_LIGHTNING_SHIELD:
        case HD_SPELL_EARTH_SHIELD:
            CastShield(pGame, pPlayer, pSpell->Id);
            break;
        case HD_SPELL_BLOODLUST:
            CastBloodlust(pGame, pPlayer);
            break;
        default:
            break;
    }
}

void HdShaman::ModifyHit(Player* pPlayer, Unit* pVictim, SpellEntry const* pSpell, uint32& damage, bool crit)
{
    if (pSpell->Id != HD_SPELL_QUICK_STRIKE || !pVictim)
        return;
    // Prvni uder (hlavni ruka) je zasah kouzla: uz ma karty kouzla, krit i brneni cile (bonusy hrdiny prida az
    // hd_enemyAI::DamageTaken). Druhy uder (vedlejsi ruka) jde po nem do dalsiho nepritele (QuickStrikeFollow):
    // stejne karty a krit, jen se zbrani vedlejsi ruky. Pomer se bere z poli hrace (soucet min + max, proto
    // zaklad kouzla dvakrat): pole vedlejsi ruky uz ma HD_SHAMAN_OFFHAND_PCT jadra, talent Dual wield i silu utoku.
    float const resist = std::max(0.1f, HdEnemyDamageTaken(pVictim, pPlayer, 0, HD_DMG_PHYSICAL));
    uint32 const mainRaw = uint32(float(damage) / resist);
    uint32 offRaw = 0;
    if (HasAxe(pPlayer, true))
    {
        float const flat = 2.0f * float(Base(HD_SPELL_QUICK_STRIKE));
        float const mainSum = pPlayer->GetFloatValue(UNIT_FIELD_MINDAMAGE) + pPlayer->GetFloatValue(UNIT_FIELD_MAXDAMAGE) + flat;
        float const offSum = pPlayer->GetFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE) + pPlayer->GetFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE) + flat;
        if (mainSum > 0.0f && offSum > 0.0f)
            offRaw = std::max<uint32>(1, uint32(float(mainRaw) * offSum / mainSum + 0.5f));
    }
    pPlayer->m_Events.AddEvent(new QuickStrikeFollow(*pPlayer, pVictim->GetObjectGuid(), mainRaw, offRaw, crit),
        pPlayer->m_Events.CalculateTime(1));
}

uint64 HdShaman::FixedCooldownMask(uint8 cls)
{
    if (cls != CLASS_SHAMAN)
        return 0;
    HdBookSpell const* book = HdFindBookSpell(HD_SPELL_QUICK_STRIKE);
    return book && book->familyBit < 64 ? uint64(1) << book->familyBit : 0;
}

uint32 HdShaman::TakeMaelstrom(Player* pPlayer, uint32 spellId)
{
    if (spellId != HD_SPELL_ICE_SHOCK && spellId != HD_SPELL_EARTH_SHOCK)
        return 0;
    auto itr = s_shamans.find(pPlayer->GetObjectGuid().GetRawValue());
    if (itr == s_shamans.end() || !Active(itr->second.maelstromUntil))
        return 0;
    itr->second.maelstromUntil = 0;
    return HD_TALENT_MAELSTROM_TARGETS;
}

uint32 HdShaman::PowerCap(uint32 spellId)
{
    switch (spellId)
    {
        case HD_SPELL_TOTEM_POWER:
        case HD_SPELL_TOTEM_WINDFURY:   return HD_SHAMAN_TOTEM_MAX_CARD_PCT;
        case HD_SPELL_BLOODLUST:        return HD_SHAMAN_BLOODLUST_MAX_CARD_PCT;
        case HD_SPELL_WINDFURY_WEAPON:  return (HD_SHAMAN_WINDFURY_CHANCE_MAX - HD_SHAMAN_WINDFURY_CHANCE) * 100 / HD_SHAMAN_WINDFURY_CHANCE;
        default:                        return 0;
    }
}

std::string HdShaman::LegendText(uint32 legend)
{
    switch (legend)
    {
        case HD_SL_QUICK_STRIKE:     return "25 % sance uderit hned znovu (bez cooldownu)";
        case HD_SL_FIERY:            return "Ohen popali i 2 nepratele do 4 yd od cile (50 %)";
        case HD_SL_WINDFURY:         return "Vir zpomali zasazene o 40 % na 3 s";
        case HD_SL_HEALING_WAVE:     return "Leci navic 5 % zivotu cile";
        case HD_SL_TOTEM_POWER:      return "Jednotky u totemu dostavaji o 15 % mene poskozeni";
        case HD_SL_TOTEM_WINDFURY:   return "Nepratele u totemu jsou o 20 % pomalejsi";
        case HD_SL_LIGHTNING_SHIELD: return "Vyboj preskoci na 2 dalsi nepratele (50 %)";
        case HD_SL_EARTH_SHIELD:     return "Kdyz stit skonci, vyleci cil o 20 % zivotu";
        case HD_SL_BLOODLUST:        return "Cil dava navic o 20 % vic poskozeni";
        default:                     return "";
    }
}

uint32 HdShaman::OnAllyHit(Unit* pAttacker, Unit* pVictim, uint32 damage)
{
    if (!damage || !pVictim || !EnemyAI(pAttacker) || (s_earth.empty() && s_tide.empty()))
        return damage;
    uint64 const key = pVictim->GetObjectGuid().GetRawValue();
    for (std::unordered_map<uint64, Shield>* shields : { &s_earth, &s_tide })
    {
        auto itr = shields->find(key);
        if (itr == shields->end() || !damage)
            continue;
        if (!Active(itr->second.until))
            continue;   // uklidi Update
        uint32 const absorbed = std::min(itr->second.value, damage);
        itr->second.value -= absorbed;
        damage -= absorbed;
        if (!itr->second.value)
        {
            Shield const broken = itr->second;
            shields->erase(itr);
            if (shields == &s_earth)
                EndEarth(HdGameNear(pVictim), pVictim, broken);
            else if (!s_earth.count(key))
                pVictim->RemoveAurasDueToSpell(HD_VISUAL_EARTH_SHIELD);
        }
    }
    return damage;
}

void HdShaman::AfterAllyHit(Unit* pAttacker, Unit* pVictim)
{
    if (s_lightning.empty() || !pVictim || !pAttacker || !pAttacker->IsAlive())
        return;
    Creature* pEnemy = pAttacker->ToCreature();
    if (!EnemyAI(pEnemy))
        return;
    auto itr = s_lightning.find(pVictim->GetObjectGuid().GetRawValue());
    if (itr == s_lightning.end() || !Active(itr->second.until))
        return;
    Shield& shield = itr->second;
    uint32 const now = Now();
    // Nejvys jeden vyboj za HD_SHAMAN_LIGHTNING_ICD_MS (tanka bije az 8 nepratel naraz).
    if (shield.nextZap && int32(shield.nextZap - now) > 0)
        return;
    shield.nextZap = now + HD_SHAMAN_LIGHTNING_ICD_MS;
    HdGame* pGame = HdGameNear(pVictim);
    Player* pCaster = pGame ? pGame->FindPlayer(shield.caster) : nullptr;
    if (!pCaster)
        return;
    uint32 const value = shield.value;
    bool const legend = shield.legend;
    // Legendary karta: vyboj preskoci na dalsi nepratele u utocnika.
    if (legend)
    {
        uint32 jumps = 0;
        for (Creature* pOther : pGame->EnemiesNear(pEnemy->GetPositionX(), pEnemy->GetPositionY(), HD_SL_LIGHTNING_JUMP_YD))
            if (pOther != pEnemy && pOther->IsAlive() && jumps < HD_SL_LIGHTNING_JUMPS)
            {
                HdDealDamage(pCaster, pOther, std::max<uint32>(1, value * HD_SL_LIGHTNING_JUMP_PCT / 100), HD_SPELL_LIGHTNING_SHIELD);
                ++jumps;
            }
    }
    HdDealDamage(pCaster, pEnemy, value, HD_SPELL_LIGHTNING_SHIELD);
}

uint32 HdShaman::HeroDamagePct(Player* pPlayer)
{
    auto itr = s_heroBuffs.find(pPlayer->GetObjectGuid().GetRawValue());
    return itr != s_heroBuffs.end() && Active(itr->second.damageUntil) ? itr->second.damagePct : 0;
}

uint32 HdShaman::HeroLustDamagePct(Player* pPlayer)
{
    auto itr = s_heroBuffs.find(pPlayer->GetObjectGuid().GetRawValue());
    return itr != s_heroBuffs.end() && Active(itr->second.lustUntil) ? itr->second.lustDamagePct : 0;
}

void HdShaman::Update(HdGame* pGame)
{
    // Totemy.
    for (auto& entry : s_shamans)
    {
        ObjectGuid const owner = ObjectGuid(entry.first);
        UpdateTotem(pGame, owner, entry.second.power, true);
        UpdateTotem(pGame, owner, entry.second.wind, false);
        // Talent Reincarnation: jednotky, ktere padly u totemu (HdShamanUnitDown), vstanou.
        for (ObjectGuid const& guid : entry.second.raise)
            if (Creature* pUnit = pGame->FindCreature(guid))
            {
                HdUnitRaise(pUnit, HD_TALENT_REINCARNATION_PCT);
                if (Player* pOwner = pGame->FindPlayer(owner))
                    HdSendAddonTo(pOwner, "PX;S;Spell_Nature_Reincarnation;Reincarnation");
            }
        entry.second.raise.clear();
        if (!pGame->IsFighting())
            entry.second.reincarnUsed = false;
    }
    // Stity: vyprsele pryc (Earth Shield s Legendary kartou vyleci).
    for (auto itr = s_earth.begin(); itr != s_earth.end();)
    {
        if (Active(itr->second.until))
        {
            ++itr;
            continue;
        }
        Shield const ended = itr->second;
        ObjectGuid const guid = ObjectGuid(itr->first);
        itr = s_earth.erase(itr);
        Unit* pTarget = guid.IsPlayer() ? static_cast<Unit*>(pGame->FindPlayer(guid)) : static_cast<Unit*>(pGame->FindCreature(guid));
        if (pTarget)
            EndEarth(pGame, pTarget, ended);
    }
    for (std::unordered_map<uint64, Shield>* shields : { &s_lightning, &s_tide })
        for (auto itr = shields->begin(); itr != shields->end();)
            itr = Active(itr->second.until) ? std::next(itr) : shields->erase(itr);
    // Buffy hrdinu: rychlost utoku a cooldown podle toho, co prave plati.
    for (auto itr = s_heroBuffs.begin(); itr != s_heroBuffs.end();)
    {
        Player* pHero = pGame->FindPlayer(ObjectGuid(itr->first));
        if (pHero)
            RefreshHero(pHero, itr->second);
        HeroBuff const& buff = itr->second;
        bool const live = Active(buff.damageUntil) || Active(buff.totemUntil) || Active(buff.lustUntil) || Active(buff.flurryUntil);
        itr = (!live && (!pHero || (!buff.appliedHaste && !buff.appliedCd))) ? s_heroBuffs.erase(itr) : std::next(itr);
    }
}

// Jednotka hrace padla (hd_towerAI::GoDown): talent Reincarnation majitele, prvni u jeho totemu v kole.
void HdShamanUnitDown(Creature* pUnit)
{
    if (!pUnit || s_shamans.empty())
        return;
    ObjectGuid const owner = HdGame::UnitOwner(pUnit);
    auto itr = s_shamans.find(owner.GetRawValue());
    if (itr == s_shamans.end() || itr->second.reincarnUsed || !HdTalents::Pct(owner, HD_TE_REINCARNATION))
        return;
    ShamanState& st = itr->second;
    bool atTotem = false;   // (near je na Windows makro)
    for (HdTotem const* totem : { &st.power, &st.wind })
        atTotem = atTotem || (Active(totem->until) && pUnit->IsWithinDist2d(totem->x, totem->y, totem->radius));
    if (!atTotem)
        return;
    st.reincarnUsed = true;
    st.raise.push_back(pUnit->GetObjectGuid());
}
