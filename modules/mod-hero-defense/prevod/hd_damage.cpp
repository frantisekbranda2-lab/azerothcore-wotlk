/*
 * Hero Defense - poskozeni a vizualy mimo AI (deklarace v hd_enemy.h): HdDealDamage, HdDealMelee,
 * poskozeni podle brneni a odolnosti, nestackujici aury a lifesteal, hooky jadra, vizualni aury.
 */

#include "scriptPCH.h"
#include "MoveSpline.h"
#include "hd_enemy.h"
#include "hd_items.h"
#include "hd_game.h"
#include "hd_hero_spells.h"
#include "hd_spellbook.h"
#include "hd_talent.h"
#include "hd_boss.h"
#include "hd_slots.h"
#include "hd_shaman.h"

using namespace HeroDefense;

float HdEnemyDamageTaken(Unit const* pVictim, Unit* pSource, uint32 spellId, HdDamageType type)
{
    Creature const* pCreature = pVictim ? pVictim->ToCreature() : nullptr;
    hd_enemyAI const* pAI = pCreature ? dynamic_cast<hd_enemyAI const*>(pCreature->AI()) : nullptr;
    if (!pAI || !pSource)
        return 1.0f;
    if (type == HD_DMG_AUTO)
    {
        if (pSource->GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            SpellEntry const* spell = spellId ? sSpellMgr.GetSpellEntry(spellId) : nullptr;
            type = spell && !(spell->GetSpellSchoolMask() & SPELL_SCHOOL_MASK_NORMAL) ? HD_DMG_MAGIC : HD_DMG_PHYSICAL;
        }
        else
        {
            HdGame* pGame = pAI->GetGame();
            type = pGame ? pGame->AttackType(pSource) : HD_DMG_PHYSICAL;
        }
    }
    // Neredukovatelne poskozeni (nemrtvi): ani brneni, ani odolnost.
    if (type == HD_DMG_PURE)
        return 1.0f;
    return pAI->ResistMultiplier(type == HD_DMG_MAGIC);
}

float HdEnemyDamageTakenHook(Unit const* pVictim, SpellCaster const* pCaster, uint32 schoolMask)
{
    // Pauza: zadne poskozeni (DoTy a kouzla, ktera uz letela), jen duel hrace s hracem.
    if (HdGamePaused())
    {
        Unit const* pFrom = pCaster ? pCaster->ToUnit() : nullptr;
        bool const duel = pVictim && pVictim->IsPlayer() && pFrom && pFrom->GetCharmerOrOwnerPlayerOrPlayerItself();
        if (!duel)
            return 0.0f;
    }
    Creature const* pCreature = pVictim ? pVictim->ToCreature() : nullptr;
    hd_enemyAI const* pAI = pCreature ? dynamic_cast<hd_enemyAI const*>(pCreature->AI()) : nullptr;
    Unit const* pSource = pCaster ? pCaster->ToUnit() : nullptr;
    if (!pAI || !pSource || !pSource->GetCharmerOrOwnerPlayerOrPlayerItself())
        return 1.0f;
    return pAI->ResistMultiplier(!(schoolMask & SPELL_SCHOOL_MASK_NORMAL));
}

bool HdEnemySureHit(SpellCaster const* pCaster, Unit const* pVictim)
{
    auto isEnemy = [](WorldObject const* pObject)
    {
        Creature const* pCreature = pObject ? pObject->ToCreature() : nullptr;
        return pCreature && dynamic_cast<hd_enemyAI const*>(pCreature->AI()) != nullptr;
    };
    return pCaster && isEnemy(pVictim) && !isEnemy(pCaster);
}

uint32 HdDealDamage(Unit* pSource, Creature* pVictim, uint32 damage, uint32 spellId, bool crit, bool periodic, HdDamageType type)
{
    if (!pSource || !pVictim || !pVictim->IsAlive() || !damage)
        return 0;
    // Odolnost nepritele podle typu utoku (jednotka: linie, hrdina: skola kouzla).
    damage = uint32(float(damage) * HdEnemyDamageTaken(pVictim, pSource, spellId, type) + 0.5f);
    if (!damage)
        damage = 1;
    // Pravidla aren, zranitelnost a statistiky (hd_enemyAI::DamageTaken).
    pSource->DealDamageMods(pVictim, damage, nullptr);
    if (!damage)
        return 0;
    SpellEntry const* spell = spellId ? sSpellMgr.GetSpellEntry(spellId) : nullptr;
    SpellSchoolMask const school = spell ? spell->GetSpellSchoolMask() : SPELL_SCHOOL_MASK_NORMAL;
    pSource->SendSpellNonMeleeDamageLog(pVictim, spellId, damage, school, 0, 0, periodic, 0, crit);
    pSource->DealDamage(pVictim, damage, nullptr, periodic ? DOT : SPELL_DIRECT_DAMAGE, school, spell, false);
    return damage;
}

void HdFaceTarget(Unit* pUnit, WorldObject const* pTarget)
{
    if (!pUnit || !pTarget || pUnit == pTarget || !pUnit->IsStopped())
        return;
    float const want = pUnit->GetAngle(pTarget);
    float diff = HdNormalizeAngle(want - pUnit->GetOrientation());
    if (diff > float(M_PI))
        diff = 2.0f * float(M_PI) - diff;
    if (diff > 0.35f)
        pUnit->SetFacingTo(want);
}

void HdHeroRage(Player* pHero, uint32 rage)
{
    // Rage je v jadru v desetinach (1000 = plna).
    if (pHero && rage && pHero->IsAlive() && pHero->GetPowerType() == POWER_RAGE)
        pHero->ModifyPower(POWER_RAGE, int32(rage * 10));
}

uint32 HdDealMelee(Unit* pSource, Unit* pVictim, uint32 damage)
{
    if (!pSource || !pVictim || !pVictim->IsAlive() || !damage)
        return 0;
    // Odolnost nepritele (obet muze byt i jednotka hrace, pak 1).
    damage = std::max<uint32>(1, uint32(float(damage) * HdEnemyDamageTaken(pVictim, pSource, 0) + 0.5f));
    // Hrdina (rana nepritele): brneni, snizeni poskozeni (Shield Wall, talenty) a stity (Ice Barrier,
    // Mana Shield, Shadow Ward) jako u rany WoW. Brneni podle levelu hrdiny (nepratele maji level 1,
    // vzorec WoW s jejich levelem by delal z brneni temer nesmrtelnost): armor / (armor + 400 + 85 x
    // level hrdiny), nejvys 75 %.
    uint32 absorb = 0;
    uint32 blocked = 0;
    if (Player* pHero = pVictim->ToPlayer())
    {
        // Rage Warriora (changelog 111): za kazdy utok nepritele na nej, i kdyz uhne, vykryje nebo ranu
        // pohlti stit. Boss dava vic (utoci sam a pomalu).
        if (pHero->GetPowerType() == POWER_RAGE)
            if (hd_enemyAI* pAI = pSource->ToCreature() ? dynamic_cast<hd_enemyAI*>(pSource->ToCreature()->AI()) : nullptr)
                if (HdGame* pGame = pAI->GetGame())
                    HdHeroRage(pHero, pAI->IsBoss() ? pGame->Config().ragePerBossHit : pGame->Config().ragePerHit);
        // Uhyb z itemu (HdItems): rana mine.
        if (HdItems::Dodge(pHero))
        {
            pSource->SendAttackStateUpdate(HITINFO_MISS, pVictim, SPELL_SCHOOL_MASK_NORMAL, 0, 0, 0, VICTIMSTATE_DODGE, 0);
            return 0;
        }
        float const armor = float(std::max<int32>(0, pVictim->GetArmor()));
        float reduction = armor / (armor + 400.0f + 85.0f * float(pVictim->GetLevel()));
        // Melee (warrior) tank: pevne snizeni HD_WARRIOR_DAMAGE_REDUCTION_PCT % jako tankove jednotky,
        // nasobi se s brnenim (1 - (1 - brneni) x (1 - pevne)), ne scita.
        if (pHero->GetClass() == CLASS_WARRIOR)
            reduction = 1.0f - (1.0f - reduction) * (1.0f - float(HD_WARRIOR_DAMAGE_REDUCTION_PCT) / 100.0f);
        reduction = std::min(0.75f, reduction);
        float d = float(damage) * (1.0f - reduction);
        d = pVictim->MeleeDamageBonusTaken(pSource, d, BASE_ATTACK);
        damage = std::max<uint32>(1, uint32(d + 0.5f));
        int32 resist = 0;
        pVictim->CalculateDamageAbsorbAndResist(pSource, SPELL_SCHOOL_MASK_NORMAL, DIRECT_DAMAGE, damage, &absorb, &resist);
        absorb = std::min(absorb, damage);
        damage -= absorb;
        // Blok stitem z itemu: o silu bloku mene.
        blocked = HdItems::Block(pHero, damage);
        damage -= blocked;
        // Utheruv stit (trinket): pri poklesu na 10 % zivotu imunita.
        uint32 const before = damage;
        damage = HdItems::BeforeHeroDamage(pHero, damage);
        if (before && !damage)
            absorb += before;
    }
    else if (Creature* pUnit = pVictim->ToCreature())
    {
        // Kamen strazce (trinket): jednotka hrace do HD_BANNER_RANGE od sveho hrdiny dostava mene.
        if (HdIsTower(pUnit->GetEntry()))
            if (hd_enemyAI* pAI = pSource->ToCreature() ? dynamic_cast<hd_enemyAI*>(pSource->ToCreature()->AI()) : nullptr)
                if (pAI->GetGame())
                {
                    if (Player* pOwner = pVictim->GetMap()->GetPlayer(HdGame::UnitOwner(pUnit)))
                        if (uint32 const pct = HdItems::Trinket(pOwner, HD_TR_GUARDIAN))
                            if (pOwner->IsAlive() && pOwner->IsWithinDist2d(pUnit->GetPositionX(), pUnit->GetPositionY(), HD_BANNER_RANGE))
                                damage = std::max<uint32>(1, damage * (100 - std::min<uint32>(pct, 90)) / 100);
                }
    }
    // Shaman: Earth Shield (a preleceni Hole prilivu) na jednotce nebo hrdinovi pohlti ranu nepritele.
    if (damage)
    {
        uint32 const left = HdShaman::OnAllyHit(pSource, pVictim, damage);
        absorb += damage - left;
        damage = left;
    }
    if (damage)
        pSource->DealDamageMods(pVictim, damage, &absorb);
    // Talent Last bastion (Warrior): rana, ktera by hrdinu zabila, ho jednou za vlnu misto toho vyleci.
    if (damage)
        if (Player* pHero = pVictim->ToPlayer())
            if (HdTalents::CheatDeath(pHero, damage))
                return 0;
    uint32 hitInfo = HITINFO_AFFECTS_VICTIM;
    if (absorb)
        hitInfo |= HITINFO_ABSORB;
    if (!damage && !absorb && !blocked)
        return 0;
    pSource->SendAttackStateUpdate(hitInfo, pVictim, SPELL_SCHOOL_MASK_NORMAL, damage, absorb, 0,
        blocked ? VICTIMSTATE_BLOCKS : VICTIMSTATE_NORMAL, blocked);
    if (damage)
        pSource->DealDamage(pVictim, damage, nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
    // Trnity idol (trinket): cast rany zpet na utocnika.
    if (damage)
        if (Player* pHero = pVictim->ToPlayer())
            HdItems::OnHeroDamaged(pHero, pSource, damage);
    // Shaman: Lightning Shield na obeti vrati utocnikovi vyboj (i kdyz ranu pohltil stit).
    HdShaman::AfterAllyHit(pSource, pVictim);
    return damage;
}

// ---- nestackujici aury a lifesteal --------------------------------------------------------------

namespace
{
    std::map<std::pair<uint64, uint8>, uint32> s_auraTicks;    // (cil, druh) -> cas posledniho tiku
    struct HdLifesteal { uint32 pct; uint32 until; };
    std::unordered_map<uint64, HdLifesteal> s_lifesteal;        // spojenec -> lifesteal do

    // Uklid starych zaznamu (cile zmizi a guidy se neopakuji).
    template <class Map, class Expired>
    void HdPrune(Map& map, Expired expired)
    {
        if (map.size() < 4096)
            return;
        for (auto itr = map.begin(); itr != map.end();)
            itr = expired(itr->second) ? map.erase(itr) : std::next(itr);
    }
}

bool HdAuraTick(ObjectGuid target, uint8 kind, uint32 gapMs)
{
    uint32 const now = WorldTimer::getMSTime();
    HdPrune(s_auraTicks, [now](uint32 at) { return WorldTimer::getMSTimeDiff(at, now) > 60000; });
    auto const key = std::make_pair(target.GetRawValue(), kind);
    auto itr = s_auraTicks.find(key);
    if (itr != s_auraTicks.end() && WorldTimer::getMSTimeDiff(itr->second, now) < gapMs)
        return false;
    s_auraTicks[key] = now;
    return true;
}

void HdGiveLifesteal(Unit* pAlly, uint32 pct, uint32 ms)
{
    if (!pAlly || !pct)
        return;
    uint32 const now = WorldTimer::getMSTime();
    HdPrune(s_lifesteal, [now](HdLifesteal const& l) { return int32(l.until - now) < 0; });
    HdLifesteal& l = s_lifesteal[pAlly->GetObjectGuid().GetRawValue()];
    if (int32(l.until - now) < 0 || pct >= l.pct)
        l.pct = pct;
    l.until = std::max<uint32>(l.until, now + ms);
}

// Lifesteal utocnika z aury (0 = zadny).
uint32 HdLifestealPct(Unit const* pAttacker)
{
    auto itr = pAttacker ? s_lifesteal.find(pAttacker->GetObjectGuid().GetRawValue()) : s_lifesteal.end();
    if (itr == s_lifesteal.end() || int32(itr->second.until - WorldTimer::getMSTime()) < 0)
        return 0;
    return itr->second.pct;
}

// ---- vizualy ------------------------------------------------------------------------------------

void HdVisualTest(Unit* pCaster, Unit* pTarget, uint32 spellId, bool start)
{
    if (!pCaster || !pTarget || !sSpellMgr.GetSpellEntry(spellId))
        return;
    if (start)
    {
        SpellCastTargets targets;
        targets.setUnitTarget(pTarget);
        auto packet = std::make_unique<WorldPackets::Spell::SpellStart>();
        packet->casterGuid = pCaster->GetObjectGuid();
        packet->unitCasterGuid = pCaster->GetObjectGuid();
        packet->spellId = spellId;
        packet->castFlags = CAST_FLAG_UNKNOWN2;
        packet->castTimer = 0;
        packet->targets = targets;
        pCaster->SendObjectMessageToSet(std::move(packet), true);
    }
    pCaster->SendSpellGo(pTarget, spellId);
}

void HdShowAura(Unit* pUnit, uint32 visual, uint32 ms)
{
    if (!pUnit || !visual || !ms || !pUnit->IsAlive())
        return;
    SpellAuraHolder* holder = pUnit->GetSpellAuraHolder(visual);
    bool const fresh = !holder;
    if (!holder)
        holder = pUnit->AddAura(visual);
    if (!holder)
        return;
    // Aura trva presne jako ucinek (kouzlo klienta muze mit vlastni, i nekonecnou delku).
    // Nova aura vzdy (ma delku kouzla z DBC, napr. Fury of the Frostwolf 2 min: Enrage Skeletal
    // Berserkera nemizel po 5 s, changelog 77). Bezici jen prodlouzit: kratsi ucinek nesmi zkratit delsi.
    if (fresh || holder->GetAuraDuration() < 0 || holder->GetAuraMaxDuration() < 0 || holder->GetAuraDuration() < int32(ms))
    {
        holder->SetAuraMaxDuration(int32(ms));
        holder->SetAuraDuration(int32(ms));
        holder->UpdateAuraDuration();
    }
}

static SpellSchools HdSchool(uint32 spellId)
{
    SpellEntry const* spell = spellId ? sSpellMgr.GetSpellEntry(spellId) : nullptr;
    return spell ? SpellSchools(spell->School) : SPELL_SCHOOL_NORMAL;
}

uint32 HdDotVisual(uint32 spellId)
{
    // Krvaceni Skretiho trhace: DoT s kouzlem Rend Flesh ukaze jeho debuff (jine krvaceni vizual nema).
    if (spellId == HD_VISUAL_BLEED)
        return HD_VISUAL_BLEED;
    switch (HdSchool(spellId))
    {
        case SPELL_SCHOOL_NATURE: return HD_VISUAL_POISON;
        case SPELL_SCHOOL_FIRE:   return HD_VISUAL_FIRE;
        case SPELL_SCHOOL_SHADOW: return HD_VISUAL_SHADOW;
        default:                  return 0;
    }
}

uint32 HdSlowVisual(uint32 spellId)
{
    return HdSchool(spellId) == SPELL_SCHOOL_FROST ? HD_VISUAL_FROST : HD_VISUAL_SLOW;
}
