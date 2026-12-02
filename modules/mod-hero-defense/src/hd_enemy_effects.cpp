/*
 * Hero Defense - ucinky na nepritele (cast hd_enemyAI, hd_enemy.h): zasah kouzlem hrdiny, zpomaleni,
 * zranitelnost, kletby, DoT, odhozeni, taunt, doby aur pro klienta.
 */

#include "hd_compat.h"
#include "MoveSpline.h"
#include "hd_enemy.h"
#include "hd_items.h"
#include "hd_game.h"
#include "hd_hero_spells.h"
#include "hd_spellbook.h"
#include "hd_talent.h"
#include "hd_boss.h"
#include "hd_slots.h"

using namespace HeroDefense;

// Jak dlouho plati znacka sirene kopie (SpreadDots), kdyz kopie nedoleti (odolani, cil zmizel).
static uint32 const HD_SPREAD_MARK_MS = 5000;

// ---- kouzla hrdiny ------------------------------------------------------------------------------

void hd_enemyAI::SpellHit(Unit* pCaster, SpellInfo const* pSpell)
{
    if (!pSpell || !pCaster || !me->IsAlive())
        return;
    Unit* pUnit = pCaster->ToUnit();
    if (!pUnit || pUnit->GetTypeId() != TYPEID_PLAYER)
        return;
    // Hrdina, ktery na tohoto nepritele nesmi (cizi arena): poskozeni je nulove, ale omraceni,
    // zmrazeni nebo DoT by zustaly.
    if (HdGame* pGame = GetGame())
        if (!pGame->CanDamage(m_arenaIndex, IsInArena(), pUnit))
        {
            me->RemoveAurasDueToSpell(pSpell->Id, pUnit->GetGUID());
            return;
        }

    // Kopie, kterou sem rozsirilo sireni DoTu z jineho nepritele, uz dal nesiri: Legendary Corruption
    // a Immolate siri pri zasahu, kazda kopie by sirila znovu (i zpet na puvodni cil) a kouzel by
    // pribyvalo bez konce (changelog 108, zasekly server). Ostatni ucinky kopie ma.
    bool const spreadCopy = TakeSpreadMark(pUnit->GetGUID(), pSpell->Id);
    auto apply = [&](HdHeroSpellEffect const& e, bool legend)
    {
        if (e.kind != HD_HE_SPREAD || !spreadCopy)
            ApplyHeroEffect(pUnit, pSpell->Id, e, legend);
    };

    // Vlastni mechaniky kouzla (sloupec custom v tools/heroes/spells.csv), pak Legendary ucinek
    // z knizky (HdSpellbook), oboje se silou a trvanim podle vylepseni hrdiny.
    for (HdHeroSpellEffect const& e : HD_HERO_EFFECTS)
        if (e.spell == pSpell->Id)
            apply(e, false);
    if (Player* pHero = pUnit->ToPlayer())
    {
        if (HdHeroSpellEffect const* legend = HdSpellbook::Legend(pHero, pSpell->Id))
            apply(*legend, true);
        // Legendary item (Hromova pecet: omraceni Thunder Clapem).
        if (HdHeroSpellEffect const* item = HdItems::LegendaryHitEffect(pHero, pSpell->Id))
            apply(*item, true);
        // Talent Dazing Multishot: salva, ktere padl hod, zpomali kazdeho zasazeneho.
        if (pSpell->Id == HD_SPELL_MULTI_SHOT && HdTalents::DazeActive(pHero))
            ApplySlow(HD_TALENT_DAZE_PCT, HD_TALENT_DAZE_MS, HdSlowVisual(pSpell->Id));
        // Talent Impact (Mage): Flamestrike, kteremu padl hod, pri dopadu omraci (boss ne).
        if (pSpell->Id == HD_TALENT_SPELL_FLAMESTRIKE && !IsBoss() && HdTalents::ImpactActive(pHero))
            Hold(HD_TALENT_IMPACT_MS, nullptr, HD_VISUAL_STUN);
        // Talent Twin curse: jedna kletba da cili obe.
        if (pSpell->Id == HD_TALENT_SPELL_CURSE_WEAKNESS || pSpell->Id == HD_TALENT_SPELL_CURSE_ELEMENTS)
            TwinCurse(pHero, pSpell->Id);
        // Talent Dangerous poison siri jen z puvodniho Serpent Sting: kopie ze sireni si to pamatuje,
        // nove seslani primo na tohoto nepritele z ni dela zase puvodni.
        if (pSpell->Id == HD_SPELL_SERPENT_STING)
        {
            ObjectGuid const hero = pHero->GetGUID();
            auto copy = std::find(m_stingCopies.begin(), m_stingCopies.end(), hero);
            if (spreadCopy && copy == m_stingCopies.end())
                m_stingCopies.push_back(hero);
            else if (!spreadCopy && copy != m_stingCopies.end())
                m_stingCopies.erase(copy);
        }
    }
}

// ---- talenty Huntera (hd_talent.h) --------------------------------------------------------------

void HdEnemyPeriodicTick(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 /*damage*/)
{
    if (!pCaster || !pTarget || !pSpell)
        return;
    Player* pHero = pCaster->ToPlayer();
    Creature* pEnemy = pTarget->ToCreature();
    if (!pHero || !pEnemy || !pEnemy->IsAlive())
        return;
    hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pEnemy->AI());
    if (!pAI)
        return;
    if (pSpell->Id == HD_SPELL_SERPENT_STING)
        pAI->StingTick(pHero);
    else if (pHero->getClass() == CLASS_WARLOCK)
        pAI->WarlockTick(pHero, pSpell->Id);
    // Talent Winter's chill (Mage): tik Blizzardu s sanci zmrazi (boss ne).
    else if (pSpell->Id == HD_TALENT_SPELL_BLIZZARD && !pAI->IsBoss() && !pAI->IsHeld())
        if (uint32 const chance = HdTalents::Pct(pHero->GetGUID(), HD_TE_WINTERS_CHILL))
            if (roll_chance_i(int32(chance)))
                pAI->Hold(HD_TALENT_CHILL_MS, nullptr, HD_VISUAL_FREEZE);
}

// Dangerous poison: tik puvodniho Serpent Sting ho s sanci rozsiri na vsechny nepratele okolo. Kopie
// (odsud i z Legendary karty) uz dal nesiri.
void hd_enemyAI::StingTick(Player* pHero)
{
    ObjectGuid const hero = pHero->GetGUID();
    uint32 const chance = HdTalents::Pct(hero, HD_TE_STING_SPREAD);
    if (!chance || std::find(m_stingCopies.begin(), m_stingCopies.end(), hero) != m_stingCopies.end())
        return;
    if (roll_chance_i(int32(chance)))
        SpreadDots(pHero, HD_TALENT_STING_SPREAD_YD, std::numeric_limits<uint32>::max(), HD_SPELL_SERPENT_STING);
}

// Frost Trap hrdiny s talenty: Brittle ice (o kolik % vic tu nepritel dostava, DamageTaken) a Entrapment
// (pri vstupu sance zmrznout na miste; boss ne). Vic lovcu: plati nejsilnejsi.
void hd_enemyAI::UpdateTrapTalents(bool entered)
{
    uint32 vuln = 0, root = 0;
    auto range = me->GetOwnedAuras().equal_range(HD_SPELL_FROST_TRAP_EFFECT);
    for (auto itr = range.first; itr != range.second; ++itr)
    {
        ObjectGuid const hero = itr->second->GetCasterGUID();
        vuln = std::max(vuln, HdTalents::Pct(hero, HD_TE_TRAP_VULN));
        root = std::max(root, HdTalents::Pct(hero, HD_TE_TRAP_ROOT));
    }
    m_trapVulnPct = vuln;
    if (entered && root && !IsBoss() && roll_chance_i(int32(root)))
        Hold(HD_TALENT_TRAP_ROOT_MS, nullptr, HD_VISUAL_FREEZE);
}

uint32 hd_enemyAI::VulnLeft(uint32 pct) const
{
    for (Timed const& v : m_vulns)
        if (v.pct == pct)
            return v.msLeft;
    return 0;
}

void hd_enemyAI::SetVulnLeft(uint32 pct, uint32 ms)
{
    for (Timed& v : m_vulns)
        if (v.pct == pct)
            v.msLeft = ms;
}

// Inherited mark, cast pred smrti (aury jeste jsou): Hunter's Mark lovcu s talentem a jeho zbytek.
// Lovce s Legendary Lovcova trofej vynecha: ten preskoci znacku celou (HdItems::Carry).
void hd_enemyAI::CollectMarkCarry()
{
    m_markCarry.clear();
    auto range = me->GetOwnedAuras().equal_range(HD_SPELL_HUNTERS_MARK);
    for (auto itr = range.first; itr != range.second; ++itr)
    {
        ObjectGuid const hero = itr->second->GetCasterGUID();
        int32 const left = itr->second->GetDuration();
        if (left < int32(HD_TALENT_MARK_MIN_MS) || !HdTalents::Pct(hero, HD_TE_MARK_JUMP))
            continue;
        bool legendary = false;
        for (auto const& c : m_deathCarry)
            if (c.first == hero && c.second == HD_SPELL_HUNTERS_MARK)
                legendary = true;
        if (!legendary)
            m_markCarry.emplace_back(hero, uint32(left));
    }
}

// Inherited mark, cast po smrti: znacka na nejblizsiho nepritele bez znacky, se zbytkem trvani (aura
// i zranitelnost; jinou stejne silnou zranitelnost na cili nezkrati).
void hd_enemyAI::CarryMarks(std::vector<Creature*> nearby)
{
    std::sort(nearby.begin(), nearby.end(), [this](Creature* a, Creature* b) { return me->GetDistance(a) < me->GetDistance(b); });
    for (auto const& carry : m_markCarry)
    {
        Player* pHero = HdMapPlayer(me->GetMap(), carry.first);
        if (!pHero || !pHero->IsInWorld())
            continue;
        for (Creature* pOther : nearby)
        {
            if (pOther == me || !pOther->IsAlive() || pOther->HasAura(HD_SPELL_HUNTERS_MARK))
                continue;
            hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pOther->AI());
            if (!pAI)
                continue;
            // Sila znacky jako v ApplyHeroEffect (HD_HE_VULN s vylepsenim Sila).
            uint32 pct = 0;
            for (HdHeroSpellEffect const& e : HD_HERO_EFFECTS)
                if (e.spell == HD_SPELL_HUNTERS_MARK && e.kind == HD_HE_VULN)
                    pct = e.a * (100 + HdSpellbook::PowerPct(pHero, HD_SPELL_HUNTERS_MARK)) / 100;
            uint32 const before = pAI->VulnLeft(pct);
            pHero->CastSpell(pOther, HD_SPELL_HUNTERS_MARK, true);
            if (Aura* holder = pOther->GetAura(HD_SPELL_HUNTERS_MARK, carry.first))
            {
                holder->SetDuration(int32(carry.second));
                holder->SetNeedClientUpdateForTargets();
                pAI->SetVulnLeft(pct, std::max(before, carry.second));
                // Ikona zranitelnosti: zkratit jen kdyz tu zadna jina stejne silna nebyla.
                if (!before)
                    if (Aura* icon = pOther->GetAura(HD_ICON_VULN))
                        if (icon->GetDuration() > int32(carry.second))
                        {
                            icon->SetDuration(int32(carry.second));
                            icon->SetNeedClientUpdateForTargets();
                        }
            }
            break;
        }
    }
}

bool hd_enemyAI::TakeSpreadMark(ObjectGuid caster, uint32 spell)
{
    uint32 const now = getMSTime();
    bool found = false;
    for (size_t i = 0; i < m_spreadMarks.size();)
    {
        SpreadMark const& mark = m_spreadMarks[i];
        bool const old = getMSTimeDiff(mark.at, now) > HD_SPREAD_MARK_MS;
        bool const mine = !old && !found && mark.caster == caster && mark.spell == spell;
        if (old || mine)
        {
            found = found || mine;
            m_spreadMarks.erase(m_spreadMarks.begin() + i);
        }
        else
            ++i;
    }
    return found;
}

void hd_enemyAI::ApplyHeroEffect(Unit* pHero, uint32 spellId, HdHeroSpellEffect const& e, bool legend)
{
    if (!me->IsAlive())
        return;
    Player* pPlayer = pHero->ToPlayer();
    uint32 const power = pPlayer ? HdSpellbook::PowerPct(pPlayer, spellId) : 0;
    uint32 const dur = pPlayer ? HdSpellbook::DurationPct(pPlayer, spellId) : 0;
    auto pct = [&](uint32 value) { return value * (100 + power) / 100; };
    auto ms = [&](uint32 value) { return value * (100 + dur) / 100; };
    bool const boss = IsBoss();
    switch (e.kind)
    {
        case HD_HE_SLOW:
            // Ikonu ma aura kouzla; Legendary ucinek ji nema, ukaze se vizual zpomaleni.
            ApplySlow(std::min<uint32>(pct(e.a), 90), ms(e.b), legend ? HdSlowVisual(spellId) : 0);
            break;
        case HD_HE_VULN:
            ApplyVuln(pct(e.a), ms(e.b), legend ? HD_VISUAL_DISEASE : 0);
            break;
        case HD_HE_WEAKEN:
            ApplyWeaken(std::min<uint32>(pct(e.a), 90), ms(e.b));
            break;
        case HD_HE_ATTACK_SLOW:
            // Earth Shock (Shaman): nepritel utoci pomaleji. Ikonu ma aura kouzla.
            ApplyAttackSlow(std::min<uint32>(pct(e.a), 90), ms(e.b));
            break;
        case HD_HE_KNOCK:
            KnockBack(float(e.a));
            break;
        case HD_HE_SPREAD:
            SpreadDots(pHero, float(e.a), e.b);
            break;
        case HD_HE_ROOT:
            if (!boss)
                Hold(ms(e.a), nullptr, HD_VISUAL_FREEZE);
            break;
        case HD_HE_STUN:
            if (!boss)
                Hold(ms(e.a), nullptr, HD_VISUAL_STUN);
            break;
        case HD_HE_TAUNT:
            // Na bosse plati taky (backlog 70): drzi ho HD_BOSS_TAUNT_MS, s vylepsenim Trvani dele.
            // Stejne dlouho na nem zustane i ikona kouzla (aura kouzla sama trva jen 6 s).
            if (boss)
            {
                uint32 const bossMs = ms(HD_BOSS_TAUNT_MS);
                Taunt(pHero, bossMs);
                if (Aura* holder = me->GetAura(spellId, pHero->GetGUID()))
                {
                    holder->SetMaxDuration(int32(bossMs));
                    holder->SetDuration(int32(bossMs));
                }
            }
            else
                Taunt(pHero);
            break;
        case HD_HE_ENVENOM:
            if (pPlayer)
                Envenom(pPlayer, spellId);
            break;
        case HD_HE_BURN:
            if (HdBookSpell const* book = HdFindBookSpell(spellId))
                if (uint32 const total = book->base * e.a / 100 * (100 + (pPlayer ? HdSpellbook::DamagePct(pPlayer, spellId) : 0)) / 100)
                    ApplyDot(pHero, spellId, total, ms(e.b));
            break;
        default:
            break;  // pasti, hrad a podpora jednotek jinde
    }
}

// Jedova strela (HD_HE_ENVENOM): spotrebuje Serpent Sting hrdiny na tomto nepriteli a hned da poskozeni
// jeho zbylych tiku (kazdy tik s bonusy jako skutecny tik, SpellDamageBonusDone) + jed navic z efektu 1
// strely. Vsechno s bonusy strely (vylepseni z knizek, sila kouzel) a kritickym zasahem hrdiny; bonus
// hrdiny, zranitelnost a odolnost pridaji DamageTaken a HdDealDamage. Bez Serpent Sting nic.
// Legendary (HD_HE_KEEP_STING): Serpent Sting zustane.
void hd_enemyAI::Envenom(Player* pHero, uint32 spellId)
{
    Aura* holder = me->GetAura(HD_SPELL_SERPENT_STING, pHero->GetGUID());
    AuraEffect* sting = holder ? holder->GetEffect(EFFECT_0) : nullptr;
    SpellInfo const* stingEntry = sSpellMgr->GetSpellInfo(HD_SPELL_SERPENT_STING);
    SpellInfo const* shot = sSpellMgr->GetSpellInfo(spellId);
    if (!sting || !stingEntry || !shot)
        return;
    uint32 const maxTicks = sting->GetTotalTicks();
    uint32 const left = maxTicks > sting->GetTickNumber() ? maxTicks - sting->GetTickNumber() : 0;
    float const tick = HdSpellDamageBonusDone(pHero, me, stingEntry, EFFECT_0,
        float(std::max<int32>(0, sting->GetAmount())), DOT);
    float extra = float(shot->Effects[0].BasePoints + 1);
    pHero->ApplySpellMod(spellId, SPELLMOD_ALL_EFFECTS, extra, nullptr, false);
    float total = HdSpellDamageBonusDone(pHero, me, shot, EFFECT_0, tick * float(left) + extra, SPELL_DIRECT_DAMAGE);

    // Kriticky zasah jako kouzla hrdiny (HdSpellbook::HeroSpellCrit, karty Kriticky zasah, x1,5).
    bool crit = false;
    float chance = 0.0f;
    if (HdSpellbook::HeroSpellCrit(pHero, shot, chance))
    {
        pHero->ApplySpellMod(spellId, SPELLMOD_CRITICAL_CHANCE, chance, nullptr, false);
        if (roll_chance_f(chance))
        {
            crit = true;
            float bonus = total * 0.5f;
            pHero->ApplySpellMod(spellId, SPELLMOD_CRIT_DAMAGE_BONUS, bonus, nullptr, false);
            total += bonus;
        }
    }

    HdHeroSpellEffect const* legend = HdSpellbook::Legend(pHero, spellId);
    if (!legend || legend->kind != HD_HE_KEEP_STING)
        me->RemoveAurasDueToSpell(HD_SPELL_SERPENT_STING, pHero->GetGUID());
    HdDealDamage(pHero, me, uint32(total + 0.5f), spellId, crit, false);
}

// ---- talenty Warlocka (hd_talent.h) -------------------------------------------------------------

// Tik DoTu hrdiny na tomto nepriteli (hook jadra pred ranou tiku).
void hd_enemyAI::WarlockTick(Player* pHero, uint32 spellId)
{
    ObjectGuid const hero = pHero->GetGUID();
    // Mana feed: tik DoTu ze seznamu talentu s sanci vrati manu.
    if (uint32 const chance = HdTalents::SpellValue(hero, HD_TE_MANA_FEED, spellId))
        if (roll_chance_i(int32(chance)))
            pHero->EnergizeBySpell(pHero, spellId, HD_TALENT_MANA_FEED, POWER_MANA);
    if (spellId == HD_TALENT_SPELL_CORRUPTION)
    {
        // Nightfall: pristi Shadow Bolt da dvojnasobek.
        if (uint32 const chance = HdTalents::Pct(hero, HD_TE_NIGHTFALL))
            if (roll_chance_i(int32(chance)))
                HdTalents::ArmNightfall(pHero);
        // Terror: nepritel utece ve strachu.
        if (uint32 const chance = HdTalents::Pct(hero, HD_TE_TERROR))
            if (!m_fearMs && roll_chance_i(int32(chance)))
                Fear(HD_TALENT_TERROR_MS);
    }
    // Pyroclasm: Rain of Fire zapali zasazeneho Immolate hrdiny (i kdyz hrdina Immolate nema: pak
    // zakladni, bez vylepseni z karet). Kdo uz hori, toho neobnovuje.
    if (spellId == HD_TALENT_SPELL_RAIN_OF_FIRE)
        if (uint32 const chance = HdTalents::Pct(hero, HD_TE_PYROCLASM))
            if (!me->GetAura(HD_TALENT_SPELL_IMMOLATE, hero) && roll_chance_i(int32(chance)))
                pHero->CastSpell(me, HD_TALENT_SPELL_IMMOLATE, true);
}

// Kletby hrdiny s talenty na tomto nepriteli: Exhaustion (zpomaleni) a Weakened resolve (nizsi brneni
// a odolnost, ResistMultiplier). Vic warlocku: plati nejsilnejsi.
void hd_enemyAI::UpdateCurseTalents()
{
    uint32 slow = 0, shred = 0;
    for (uint32 curse : { HD_TALENT_SPELL_CURSE_WEAKNESS, HD_TALENT_SPELL_CURSE_ELEMENTS })
    {
        auto range = me->GetOwnedAuras().equal_range(curse);
        for (auto itr = range.first; itr != range.second; ++itr)
        {
            ObjectGuid const hero = itr->second->GetCasterGUID();
            slow = std::max(slow, HdTalents::Pct(hero, HD_TE_CURSE_SLOW));
            shred = std::max(shred, HdTalents::Pct(hero, HD_TE_CURSE_SHRED));
        }
    }
    m_curseShredPct = shred;
    if (slow)
        ApplySlow(slow, 1000, 0);
}

// Twin curse: zasah jednou kletbou da i ucinky druhe (sila a trvani podle vylepseni te druhe). Aura
// druhe kletby na cili neni (WoW drzi od jednoho warlocka jen jednu), ucinky pocita server sam;
// "u hradu ubere mene" z Curse of Weakness proto drzi casovac m_castleCurseMs.
void hd_enemyAI::TwinCurse(Player* pHero, uint32 spellId)
{
    if (!HdTalents::Pct(pHero->GetGUID(), HD_TE_TWIN_CURSE))
        return;
    uint32 const other = spellId == HD_TALENT_SPELL_CURSE_WEAKNESS ? HD_TALENT_SPELL_CURSE_ELEMENTS : HD_TALENT_SPELL_CURSE_WEAKNESS;
    for (HdHeroSpellEffect const& e : HD_HERO_EFFECTS)
    {
        if (e.spell != other)
            continue;
        if (e.kind == HD_HE_CASTLE)
        {
            HdBookSpell const* book = HdFindBookSpell(other);
            uint32 const base = book ? book->durationMs : 20000;
            m_castleCurseMs = std::max(m_castleCurseMs, base * (100 + HdSpellbook::DurationPct(pHero, other)) / 100);
        }
        else
            ApplyHeroEffect(pHero, other, e, false);
    }
}

// Pred smrti (aury jeste jsou): Death's echo (hrdina a poskozeni vybuchu = % zbylych tiku jeho Corruption,
// tik s bonusy hrdiny jako skutecny) a Soul harvest (hrdinove s kletbou na tomto nepriteli).
void hd_enemyAI::CollectDeathTalents()
{
    m_deathEcho.clear();
    m_soulHarvest.clear();
    SpellInfo const* corruption = sSpellMgr->GetSpellInfo(HD_TALENT_SPELL_CORRUPTION);
    auto range = me->GetOwnedAuras().equal_range(HD_TALENT_SPELL_CORRUPTION);
    for (auto itr = range.first; corruption && itr != range.second; ++itr)
    {
        ObjectGuid const hero = itr->second->GetCasterGUID();
        uint32 const pct = HdTalents::Pct(hero, HD_TE_DEATH_ECHO);
        AuraEffect* aura = itr->second->GetEffect(EFFECT_0);
        Player* pHero = pct && aura ? HdMapPlayer(me->GetMap(), hero) : nullptr;
        if (!pHero)
            continue;
        uint32 const maxTicks = aura->GetTotalTicks();
        uint32 const left = maxTicks > aura->GetTickNumber() ? maxTicks - aura->GetTickNumber() : 0;
        float const tick = HdSpellDamageBonusDone(pHero, me, corruption, EFFECT_0,
            float(std::max<int32>(0, aura->GetAmount())), DOT);
        if (uint32 const damage = uint32(tick * float(left) * float(pct) / 100.0f + 0.5f))
            m_deathEcho.emplace_back(hero, damage);
    }
    for (uint32 curse : { HD_TALENT_SPELL_CURSE_WEAKNESS, HD_TALENT_SPELL_CURSE_ELEMENTS })
    {
        auto curses = me->GetOwnedAuras().equal_range(curse);
        for (auto itr = curses.first; itr != curses.second; ++itr)
        {
            ObjectGuid const hero = itr->second->GetCasterGUID();
            uint32 const pct = HdTalents::Pct(hero, HD_TE_SOUL_HARVEST);
            bool known = false;
            for (auto const& h : m_soulHarvest)
                if (h.first == hero)
                    known = true;
            if (pct && !known)
                m_soulHarvest.emplace_back(hero, pct);
        }
    }
}

// Po smrti: vybuch Corruption do nepratel okolo (Death's echo) a leceni jednotek hrdiny (Soul harvest).
void hd_enemyAI::DeathTalents()
{
    HdGame* pGame = GetGame();
    if (!pGame)
        return;
    // Vybuch muze zabit dalsiho s Corruption a ten vybuchne taky: retez ma strop.
    static uint32 s_echoDepth = 0;
    std::vector<std::pair<ObjectGuid, uint32>> const echo = m_deathEcho;
    m_deathEcho.clear();
    if (!echo.empty() && s_echoDepth < HD_TALENT_ECHO_MAX_CHAIN)
    {
        ++s_echoDepth;
        std::vector<Creature*> const nearby = pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(),
            me->GetPositionX(), me->GetPositionY(), HD_TALENT_ECHO_YD);
        for (auto const& e : echo)
        {
            Player* pHero = HdMapPlayer(me->GetMap(), e.first);
            if (!pHero || !pHero->IsInWorld())
                continue;
            for (Creature* pOther : nearby)
            {
                if (pOther == me || !pOther->IsAlive())
                    continue;
                HdSendSpellGo(me, pOther, HD_VISUAL_SHADOW);      // stin z mrtvoly na zasazeneho
                HdDealDamage(pHero, pOther, e.second, HD_TALENT_SPELL_CORRUPTION);
            }
        }
        --s_echoDepth;
    }
    for (auto const& h : m_soulHarvest)
    {
        Player* pHero = HdMapPlayer(me->GetMap(), h.first);
        for (Creature* pUnit : pGame->PlayerUnitsNear(h.first, me->GetPositionX(), me->GetPositionY(), HD_TALENT_HARVEST_YD))
        {
            if (!pUnit->IsAlive() || HdUnitIsDown(pUnit) || pUnit->GetHealth() >= pUnit->GetMaxHealth())
                continue;
            uint32 const amount = std::min(std::max<uint32>(1, pUnit->GetMaxHealth() * h.second / 100),
                pUnit->GetMaxHealth() - pUnit->GetHealth());
            pUnit->SetHealth(pUnit->GetHealth() + amount);
            if (pHero && pHero->IsInWorld())
                HdSendHealLog(pHero, pUnit, HD_TALENT_SPELL_CURSE_WEAKNESS, amount);
        }
    }
    m_soulHarvest.clear();
}

// Strach (talent Terror): nepritel na ms utece zpet po sve ceste a nebojuje; poskozeni ho neprobere.
// Po strachu se vrati k bodu, ke kteremu sel (UpdateEffects). Boss ne.
void hd_enemyAI::Fear(uint32 ms)
{
    if (!me->IsAlive() || m_atCastle || !ms || IsBoss() || m_path.empty() || m_next >= m_path.size())
        return;
    ms = ControlMs(ms);
    bool const fresh = !m_fearMs;
    m_fearMs = std::max(m_fearMs, ms);
    HdShowAura(me, HD_VISUAL_FEAR, ms);
    if (!fresh)
        return;
    m_fearResume = m_next;
    m_fightTarget.Clear();
    m_chasing = false;
    m_inSlot = false;
    m_taunted = false;
    m_arrived = false;
    if (m_next > 0)
        --m_next;
    if (!m_holdMs && !m_netMs)
        MoveToNext();
}

void hd_enemyAI::UpdateFear(uint32 diff)
{
    // Dobehl k bodu cesty za sebou: dal k predchozimu (na zacatku cesty zustane stat).
    if (m_arrived)
    {
        m_arrived = false;
        if (m_next > 0)
        {
            --m_next;
            MoveToNext();
        }
        return;
    }
    // Pojistka: stoji (po zmrazeni, pauze): znovu k bodu.
    if (m_watchdogTimer <= diff)
    {
        m_watchdogTimer = 500;
        if (me->movespline->Finalized() && !me->HasUnitState(UNIT_STATE_NOT_MOVE))
        {
            HdPoint const p = PathPoint(m_next);
            if (me->GetExactDist2d(p.x, p.y) > HD_ARRIVE_TOLERANCE)
                MoveToNext();
            else if (m_next > 0)
                m_arrived = true;
        }
    }
    else
        m_watchdogTimer -= diff;
}

void hd_enemyAI::SpreadDots(Unit* pCaster, float radius, uint32 count, uint32 only)
{
    ObjectGuid const caster = pCaster->GetGUID();
    std::vector<uint32> dots;
    for (uint32 spell : HD_HERO_SPREAD_SPELLS)
        if ((!only || spell == only) && me->GetAura(spell, caster))
            dots.push_back(spell);
    HdGame* pGame = GetGame();
    if (dots.empty() || !pGame)
        return;
    uint32 done = 0;
    // Na finalni ceste k hradu i na nepratele jinych aren (HdGame::EnemiesAroundEnemy).
    for (Creature* pOther : pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(), me->GetPositionX(), me->GetPositionY(), radius))
    {
        if (pOther == me || !pOther->IsAlive())
            continue;
        hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pOther->AI());
        // Jen kouzla, ktera nepritel od hrdiny jeste nema. Kdo ma vsechna, nepocita se do count a nic se
        // na nej nesesila (driv se mu kouzla obnovovala a on je siril zpet).
        bool any = false;
        for (uint32 spell : dots)
        {
            if (pOther->GetAura(spell, caster))
                continue;
            // Znacka pred seslanim: zasah muze prijit hned v CastSpell i az za chvili.
            if (pAI)
                pAI->m_spreadMarks.push_back({ caster, spell, getMSTime() });
            pCaster->CastSpell(pOther, spell, true);
            any = true;
        }
        if (any && ++done >= count)
            break;
    }
}

// Venomancer: otraveny nepritel pri smrti vybuchne, zrani nepratele okolo a preda jim jed.
void hd_enemyAI::VenomBurst()
{
    Dot const* venom = nullptr;
    for (Dot const& dot : m_dots)
        if (dot.venomRadius > 0.0f && dot.ticksLeft)
        {
            venom = &dot;
            break;
        }
    if (!venom || m_arenaIndex == HD_ARENA_BOSS)
        return;
    HdGame* pGame = GetGame();
    if (!pGame)
        return;
    Dot const burst = *venom;
    m_dots.clear(); // jeden vybuch, dalsi smrti uz nic nesiri
    Unit* pSource = me->GetMap()->GetCreature(burst.source);
    // Zeleny vybuch na mrtvole, jed (bez dalsiho poskozeni) preskoci na nepratele okolo.
    HdSendSpellGo(me, me, burst.venomSpell);
    for (Creature* pOther : pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(), me->GetPositionX(), me->GetPositionY(), burst.venomRadius))
    {
        if (pOther == me || !pOther->IsAlive())
            continue;
        if (burst.venomDamageMax)
            HdDealDamage(pSource ? pSource : me, pOther, urand(burst.venomDamageMin, burst.venomDamageMax), burst.spell);
        if (pSource && pOther->IsAlive())
            if (hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pOther->AI()))
                pAI->ApplyDot(pSource, burst.spell, burst.perTick * burst.totalTicks, burst.totalTicks * IN_MILLISECONDS, &burst);
    }
}

void hd_enemyAI::KnockBack(float dist)
{
    if (m_arenaIndex == HD_ARENA_BOSS || m_atCastle || m_path.empty() || m_next >= m_path.size() || m_next == 0)
        return;
    if (m_traits & HD_TRAIT_ELITE)      // miniboss: odhozeni jen o cast vzdalenosti
        dist = dist * float(HD_ELITE_CC_PCT) / 100.0f;
    // Zpet po bodech trasy od aktualni polohy: pristane na useku pred bodem k (a jde zase k nemu).
    float x = me->GetPositionX(), y = me->GetPositionY(), z = me->GetPositionZ();
    float left = dist;
    size_t k = m_next;
    while (k > 0 && left > 0.0f)
    {
        HdPoint const prev = PathPoint(k - 1);
        float const d = std::sqrt((prev.x - x) * (prev.x - x) + (prev.y - y) * (prev.y - y));
        if (d >= left)
        {
            float const f = left / d;
            x += (prev.x - x) * f;
            y += (prev.y - y) * f;
            z += (prev.z - z) * f;
            left = 0.0f;
            break;
        }
        x = prev.x;
        y = prev.y;
        z = prev.z;
        left -= d;
        --k;
    }
    m_next = k;
    m_arrived = false;
    ++m_moveId;     // probihajici pohyb uz neplati; po skoku ho posle pojistka v UpdateAI
    me->GetMotionMaster()->MoveJump(x, y, z, 20.0f, 3.0f);
}

void hd_enemyAI::Taunt(Unit* pTank, uint32 bossMs)
{
    if (!pTank || !me->IsAlive() || m_atCastle || !m_damage)
        return;
    if (IsBoss())
    {
        // Boss (backlog 70): provokuje ho jen hrdina a jen na bossMs, cil pak prepne UpdateFight
        // (BossTarget). Jednotky a vojaci ho neprovokuji: do boje s bossem chodi jen hrdinove.
        if (pTank->IsPlayer() && bossMs)
        {
            m_bossTaunter = pTank->GetGUID();
            m_bossTauntMs = bossMs;
        }
        return;
    }
    m_fightTarget = pTank->GetGUID();
    m_leashX = me->GetPositionX();
    m_leashY = me->GetPositionY();
    m_chasing = false;
    m_chaseTimer = 0;
    m_taunted = true;
    m_tauntLeft = HD_ASSASSIN_TAUNT_MS;
}

void HdEnemyTaunt(Creature* pEnemy, Unit* pTank)
{
    if (hd_enemyAI* pAI = pEnemy && pEnemy->IsAlive() ? dynamic_cast<hd_enemyAI*>(pEnemy->AI()) : nullptr)
        pAI->Taunt(pTank);
}

// ---- casove ucinky (zpomaleni, zranitelnost, kletby, DoT) ---------------------------------------

float hd_enemyAI::ResistMultiplier(bool magic) const
{
    uint32 pct = std::min(magic ? m_resistPct : m_armorPct, HD_MAX_RESIST_PCT);
    // Talent Weakened resolve: prokleti maji brneni i odolnost nizsi o procentni body.
    pct = pct > m_curseShredPct ? pct - m_curseShredPct : 0;
    return float(100 - pct) / 100.0f;
}

static void HdRefreshTimed(std::vector<hd_enemyAI::Timed>& list, uint32 pct, uint32 ms)
{
    if (!pct || !ms)
        return;
    for (hd_enemyAI::Timed& t : list)
        if (t.pct == pct)
        {
            t.msLeft = std::max(t.msLeft, ms);
            return;
        }
    list.push_back({ pct, ms });
}

uint32 hd_enemyAI::MaxTimed(std::vector<Timed> const& list)
{
    uint32 pct = 0;
    for (Timed const& t : list)
        pct = std::max(pct, t.pct);
    return pct;
}

void hd_enemyAI::ApplyWeaken(uint32 pct, uint32 ms)
{
    if (!me->IsAlive())
        return;
    HdRefreshTimed(m_weakens, pct, ms);
}

uint32 hd_enemyAI::GetWeakenPct() const
{
    uint32 pct = 0;
    for (Timed const& w : m_weakens)
        pct = std::max(pct, w.pct);
    return pct;
}

uint32 hd_enemyAI::GetVulnPct() const
{
    uint32 pct = 0;
    for (Timed const& v : m_vulns)
        pct = std::max(pct, v.pct);
    return pct;
}

bool hd_enemyAI::HasDotFrom(ObjectGuid source) const
{
    for (Dot const& dot : m_dots)
        if (dot.source == source)
            return true;
    return false;
}

void hd_enemyAI::ApplySlow(uint32 pct, uint32 ms, uint32 visual)
{
    if (!me->IsAlive())
        return;
    HdRefreshTimed(m_slows, std::min<uint32>(pct, 90), ms);
    UpdateSpeed();
    HdShowAura(me, visual, ms);
}

void hd_enemyAI::ApplyCurse(uint32 pct, uint32 ms)
{
    if (!me->IsAlive())
        return;
    HdRefreshTimed(m_curses, std::min<uint32>(pct, 100), ms);
    HdShowAura(me, HD_VISUAL_SHADOW, ms);
}

void hd_enemyAI::ApplyAttackSlow(uint32 pct, uint32 ms)
{
    if (!me->IsAlive())
        return;
    HdRefreshTimed(m_attackSlows, std::min<uint32>(pct, 90), ms);
}

void hd_enemyAI::ApplyVuln(uint32 pct, uint32 ms, uint32 visual)
{
    if (!me->IsAlive())
        return;
    HdRefreshTimed(m_vulns, pct, ms);
    HdShowAura(me, visual, ms);
    // Ikona debuffu (ukazatele zivotu v klientu, ramecek cile): vizualni aury ikonu nemaji.
    HdShowAura(me, HD_ICON_VULN, ms);
}

void hd_enemyAI::UpdateSpeed()
{
    uint32 slow = 0;
    for (Timed const& t : m_slows)
        slow = std::max(slow, t.pct);
    if (slow == m_appliedSlow && m_chaseHero == m_appliedChase && m_enraged == m_appliedEnrage)
        return;
    if (m_baseSpeed <= 0.0f)
        m_baseSpeed = me->GetSpeedRate(MOVE_RUN); // rychlost z vlny, pred prvnim zpomalenim
    m_appliedSlow = slow;
    m_appliedChase = m_chaseHero;
    m_appliedEnrage = m_enraged;
    // Za hrdinou aspon o kousek rychleji nez on (pomale vlny jako ogrove taky), rychle vlny bezi svou.
    // Zurivost: + HD_ENRAGE_SPEED_PCT %.
    float base = m_chaseHero ? std::max(m_baseSpeed, HD_ENEMY_CHASE_RATE) : m_baseSpeed;
    if (m_enraged)
        base *= float(100 + HD_ENRAGE_SPEED_PCT) / 100.0f;
    me->SetSpeed(MOVE_RUN, base * float(100 - slow) / 100.0f);
    // Rozbehnuty pohyb ma rychlost z doby, kdy zacal: poslat ho znovu (honicku hned znovu za cilem).
    // V siti stoji: pohyb se posle, az sit skonci.
    if (!me->IsAlive() || m_atCastle || m_holdMs || m_netMs)
        return;
    if (!m_fightTarget.IsEmpty())
        m_chaseTimer = 0;
    else if (m_next < m_path.size())
        MoveToNext();
}

uint32 hd_enemyAI::ControlMs(uint32 ms) const
{
    if (!(m_traits & HD_TRAIT_ELITE) || !ms)
        return ms;
    return std::max<uint32>(1, uint32(uint64(ms) * HD_ELITE_CC_PCT / 100));
}

void hd_enemyAI::Hold(uint32 ms, Unit* pFace, uint32 visual)
{
    if (!me->IsAlive() || m_atCastle || !ms)
        return;
    ms = ControlMs(ms);
    if (!m_holdMs)
    {
        me->GetMotionMaster()->MoveIdle();
        me->StopMoving();
    }
    m_holdMs = std::max(m_holdMs, ms);
    if (pFace)
        HdFaceTarget(me, pFace);
    HdShowAura(me, visual, ms);
}

void hd_enemyAI::Net(uint32 ms, uint32 visual)
{
    if (!me->IsAlive() || m_atCastle || !ms || IsBoss())
        return;
    ms = ControlMs(ms);
    if (!m_netMs)
    {
        me->GetMotionMaster()->MoveIdle();
        me->StopMoving();
        m_chasing = false;
    }
    m_netMs = std::max(m_netMs, ms);
    HdShowAura(me, visual, ms);
}

void hd_enemyAI::ApplyDot(Unit* pSource, uint32 spell, uint32 total, uint32 ms, Dot const* venom, bool rolling)
{
    if (!me->IsAlive() || !total || !pSource)
        return;
    uint32 const ticks = std::max<uint32>(1, ms / IN_MILLISECONDS);
    Dot dot;
    dot.source = pSource->GetGUID();
    dot.spell = spell;
    dot.perTick = std::max<uint32>(1, total / ticks);
    dot.ticksLeft = ticks;
    dot.totalTicks = ticks;
    dot.timer = IN_MILLISECONDS;
    dot.venomDamageMin = venom ? venom->venomDamageMin : 0;
    dot.venomDamageMax = venom ? venom->venomDamageMax : 0;
    dot.venomRadius = venom ? venom->venomRadius : 0.0f;
    dot.venomSpell = venom ? venom->venomSpell : 0;
    HdShowAura(me, HdDotVisual(spell), ticks * IN_MILLISECONDS);
    for (Dot& old : m_dots)
        if (old.source == dot.source && old.spell == dot.spell)
        {
            // Stejna vez a kouzlo: obnovit. Rolling (DoT ze zasahu jednotky, hd_config.unit_dot_rolling):
            // zbytek stareho se pricte, takze pri stale palbe DoT opravdu pridava sve % zasahu.
            if (rolling)
                dot.perTick = std::max<uint32>(1, (total + old.perTick * old.ticksLeft) / ticks);
            old = dot;
            return;
        }
    m_dots.push_back(dot);
}

void hd_enemyAI::UpdateEffects(uint32 diff)
{
    // Zpomaleni a zranitelnost.
    bool slowsChanged = false;
    for (size_t i = 0; i < m_slows.size();)
    {
        if (m_slows[i].msLeft <= diff)
        {
            m_slows.erase(m_slows.begin() + i);
            slowsChanged = true;
            continue;
        }
        m_slows[i++].msLeft -= diff;
    }
    if (slowsChanged)
        UpdateSpeed();
    for (size_t i = 0; i < m_vulns.size();)
    {
        if (m_vulns[i].msLeft <= diff)
        {
            m_vulns.erase(m_vulns.begin() + i);
            continue;
        }
        m_vulns[i++].msLeft -= diff;
    }
    for (std::vector<Timed>* list : { &m_curses, &m_attackSlows })
        for (size_t i = 0; i < list->size();)
        {
            if ((*list)[i].msLeft <= diff)
            {
                list->erase(list->begin() + i);
                continue;
            }
            (*list)[i++].msLeft -= diff;
        }
    for (size_t i = 0; i < m_weakens.size();)
    {
        if (m_weakens[i].msLeft <= diff)
        {
            m_weakens.erase(m_weakens.begin() + i);
            continue;
        }
        m_weakens[i++].msLeft -= diff;
    }

    m_castleCurseMs = m_castleCurseMs > diff ? m_castleCurseMs - diff : 0;
    // Strach (talent Terror): po case zpet k bodu cesty, ke kteremu sel, a dal (boj znovu najde UpdateFight).
    if (m_fearMs)
    {
        if (m_fearMs <= diff)
        {
            m_fearMs = 0;
            m_arrived = false;
            m_chaseTimer = 0;
            if (m_fearResume < m_path.size())
                m_next = std::max(m_next, m_fearResume);
            if (!m_atCastle && !m_holdMs && !m_netMs && m_next < m_path.size())
                ResumePath();
        }
        else
            m_fearMs -= diff;
    }

    // Stoji (korinky, omraceni, provokace): po case dal po trase.
    if (m_holdMs)
    {
        if (m_holdMs <= diff)
        {
            m_holdMs = 0;
            if (!m_atCastle && !m_netMs && m_next < m_path.size())
                MoveToNext();
        }
        else
            m_holdMs -= diff;
    }

    // V siti (Murlok): po case dal za cilem (UpdateFight ho posle znovu), nebo po trase k hradu.
    if (m_netMs)
    {
        if (m_netMs <= diff)
        {
            m_netMs = 0;
            m_chasing = false;
            m_chaseTimer = 0;
            if (!m_atCastle && !m_holdMs && m_fightTarget.IsEmpty() && m_next < m_path.size())
                ResumePath();
        }
        else
            m_netMs -= diff;
    }

    // Poskozeni v case. Kopie: tik muze nepritele zabit (smrt seznam vycisti).
    std::vector<std::pair<ObjectGuid, std::pair<uint32, uint32>>> ticks;
    for (size_t i = 0; i < m_dots.size();)
    {
        Dot& dot = m_dots[i];
        if (dot.timer > diff)
        {
            dot.timer -= diff;
            ++i;
            continue;
        }
        dot.timer = uint32(std::max<int32>(1, int32(dot.timer) + int32(IN_MILLISECONDS) - int32(diff)));
        ticks.push_back({ dot.source, { dot.perTick, dot.spell } });
        if (--dot.ticksLeft == 0)
        {
            m_dots.erase(m_dots.begin() + i); // dobehly jed (i Venomancer) uz nevybuchne
            continue;
        }
        ++i;
    }
    for (auto const& tick : ticks)
    {
        if (!me->IsAlive())
            break;
        // Zdroj: vez, jednotka nebo hrdina (horeni z kouzla hrdiny). Tik hrdiny muze byt kriticky
        // (sance hrdiny, HdSpellbook::HeroSpellCrit, 1,5x).
        Unit* pSource = HdMapUnit(me->GetMap(), tick.first);
        uint32 damage = tick.second.first;
        bool crit = false;
        if (Player* pHero = pSource ? pSource->ToPlayer() : nullptr)
            if (SpellInfo const* pSpell = sSpellMgr->GetSpellInfo(tick.second.second))
                if (HdRollSpellCrit(pHero, me, pSpell))
                {
                    damage = Unit::SpellCriticalDamageBonus(pHero, pSpell, damage, me);
                    crit = true;
                }
        HdDealDamage(pSource ? pSource : me, me, damage, tick.second.second, crit, true);
    }
}

// Nove a obnovene debuffy (sloty 32 az 47) hlasi hre, ta je posle klientum. Obnoveni = konec aury
// se posunul jinak nez ubihajicim casem (tolerance 300 ms).
void hd_enemyAI::ReportAuraTimes(uint32 diff)
{
    if (m_auraTimer > diff)
    {
        m_auraTimer -= diff;
        return;
    }
    m_auraTimer = 200;
    HdGame* pGame = GetGame();
    if (!pGame)
        return;
    uint32 const now = getMSTime();
    std::map<uint8, std::pair<uint32, uint32>> seen;
    for (auto const& itr : me->GetOwnedAuras())
    {
        Aura const* pHolder = itr.second;
        // 3.3.5a nema zvlastni mista pro debuffy jako 1.12: jen skodlive aury, ktere maji misto.
        AuraApplication const* pApp = pHolder->GetApplicationOfTarget(me->GetGUID());
        if (!pApp || pApp->IsPositive())
            continue;
        uint8 const slot = pApp->GetSlot();
        int32 const remain = pHolder->GetDuration();
        int32 const max = pHolder->GetMaxDuration();
        if (slot >= MAX_AURAS || remain <= 0 || max <= 0)
            continue;
        uint32 const spellId = pHolder->GetId();
        uint32 const end = now + uint32(remain);
        auto const old = m_auraEnds.find(slot);
        bool const changed = old == m_auraEnds.end() || old->second.first != spellId
            || std::abs(int32(end - old->second.second)) > 300;
        seen[slot] = changed ? std::make_pair(spellId, end) : old->second;
        if (changed)
            pGame->QueueAuraTime(me->GetGUID(), slot, spellId, remain, max);
    }
    m_auraEnds.swap(seen);
}
