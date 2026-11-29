// Jadro, davka 1: hacky Hero Defense volane primo z jadra a drobne upravy chovani z verze 1.12.
// Ukazatele hacku definuje jadro (src/server/game/Entities/Unit/HeroDefenseHooks.*), nastavuje je
// modul. Popis jednotlivych uprav: docs/PREVOD.md, cast "Upravy jadra ve forku".
const pj = require('./pj.js');
const U = 'src/server/game/Entities/Unit/Unit.cpp';

pj(U, [
// --- hlavicka
[`#include "Unit.h"
#include "AbstractFollower.h"`,
`#include "Unit.h"
#include "HeroDefenseHooks.h"
#include "AbstractFollower.h"`],

// --- kriticky zasah schopnosti hrdiny zbrani (strely, udery): 1,5x misto 2x
[`                    // Calculate crit bonus (100% for melee/ranged spells)
                    int32 crit_bonus = damage;
                    crit_bonus += damage;
`,
`                    // Calculate crit bonus (100% for melee/ranged spells)
                    // Hero Defense: schopnosti hrdiny (i strely a udery zbrani) kriticky 1,5x.
                    int32 crit_bonus = damage;
                    int32 heroCritBonus = 0;
                    if (HeroDefenseHeroCritBonus(this, spellInfo, damage, heroCritBonus))
                        crit_bonus += heroCritBonus;
                    else
                        crit_bonus += damage;
`],

// --- primy zasah kouzlem po kritickem zasahu, pred pohlcenim (talenty hrdinu)
[`    damageInfo->cleanDamage = std::max(0, cleanDamage);
    damageInfo->damage = std::max(0, damage);

    // Calculate absorb resist
    if (damageInfo->damage > 0)
    {
        DamageInfo dmgInfo(*damageInfo, SPELL_DIRECT_DAMAGE, BASE_ATTACK, 0);`,
`    // Hero Defense: talenty, ktere primy zasah kouzla hrdiny meni podle cile nebo na nej reaguji.
    if (HeroDefense_SpellHitDamage && damage > 0)
    {
        uint32 heroDamage = uint32(damage);
        HeroDefense_SpellHitDamage(this, victim, spellInfo, heroDamage, crit);
        damage = int32(heroDamage);
    }

    damageInfo->cleanDamage = std::max(0, cleanDamage);
    damageInfo->damage = std::max(0, damage);

    // Calculate absorb resist
    if (damageInfo->damage > 0)
    {
        DamageInfo dmgInfo(*damageInfo, SPELL_DIRECT_DAMAGE, BASE_ATTACK, 0);`],

// --- hrac udelil primou skodu kouzlem (legendarni itemy, talenty)
[`    CleanDamage cleanDamage(damageInfo->cleanDamage, damageInfo->absorb, BASE_ATTACK, MELEE_HIT_NORMAL);
    Unit::DealDamage(this, victim, damageInfo->damage, &cleanDamage, SPELL_DIRECT_DAMAGE, SpellSchoolMask(damageInfo->schoolMask), spellProto, durabilityLoss, false, spell);
}`,
`    CleanDamage cleanDamage(damageInfo->cleanDamage, damageInfo->absorb, BASE_ATTACK, MELEE_HIT_NORMAL);
    Unit::DealDamage(this, victim, damageInfo->damage, &cleanDamage, SPELL_DIRECT_DAMAGE, SpellSchoolMask(damageInfo->schoolMask), spellProto, durabilityLoss, false, spell);

    // Hero Defense: legendarni itemy (odraz Shadow Boltu, vybuch kritickeho Pyroblastu, cooldowny) a talenty.
    if (HeroDefense_SpellDamage && damageInfo->damage)
        if (Player* player = ToPlayer())
            HeroDefense_SpellDamage(player, victim, spellProto, damageInfo->damage, (damageInfo->HitInfo & SPELL_HIT_TYPE_CRIT) != 0);
}`],

// --- na nepritele hry ani castecny resist
[`    if (!(schoolMask & SPELL_SCHOOL_MASK_NORMAL) && (!(schoolMask & SPELL_SCHOOL_MASK_HOLY) || victim->IsCreature()) && (!spellInfo || (!spellInfo->HasAttribute(SPELL_ATTR0_CU_BINARY_SPELL) && !spellInfo->HasAttribute(SPELL_ATTR4_NO_CAST_LOG))))`,
`    // Hero Defense: na nepritele hry ani castecny resist (HeroDefenseSureHit).
    if (!HeroDefenseSureHit(attacker, victim) && !(schoolMask & SPELL_SCHOOL_MASK_NORMAL) && (!(schoolMask & SPELL_SCHOOL_MASK_HOLY) || victim->IsCreature()) && (!spellInfo || (!spellInfo->HasAttribute(SPELL_ATTR0_CU_BINARY_SPELL) && !spellInfo->HasAttribute(SPELL_ATTR4_NO_CAST_LOG))))`],

// --- rana zbrani hrace (ocarovani zbrani Shamana)
[`        CalcDamageInfo damageInfo;
        CalculateMeleeDamage(victim, &damageInfo, attType, sittingVictim);

        // Send log damage message to client`,
`        CalcDamageInfo damageInfo;
        CalculateMeleeDamage(victim, &damageInfo, attType, sittingVictim);

        // Hero Defense: zasah zbrani hrdiny (ocarovani zbrani Shamana).
        if (HeroDefense_MeleeHit && IsPlayer())
        {
            uint32 heroDamage = 0;
            for (uint8 i = 0; i < MAX_ITEM_PROTO_DAMAGES; ++i)
                heroDamage += damageInfo.damages[i].damage;
            if (heroDamage)
                HeroDefense_MeleeHit(ToPlayer(), victim, uint8(attType), heroDamage, damageInfo.hitOutCome == MELEE_HIT_CRIT);
        }

        // Send log damage message to client`],

// --- rana zbrani do nepritele hry neni glancing
[`    if (attType != RANGED_ATTACK &&
            (IsPlayer() || IsPet()) &&
            !victim->IsPlayer() && !victim->IsPet() &&
            GetLevel() <= victim->getLevelForTarget(this))`,
`    // Hero Defense: do nepritele hry ne (HeroDefenseSureHit).
    if (attType != RANGED_ATTACK &&
            (IsPlayer() || IsPet()) &&
            !victim->IsPlayer() && !victim->IsPet() &&
            GetLevel() <= victim->getLevelForTarget(this) &&
            !HeroDefenseSureHit(this, victim))`],

// --- schopnost zbrani do nepritele hry nepritel nevykryje
[`    // These spells can't be blocked
    if (spellProto && (spellProto->HasAttribute(SPELL_ATTR0_NO_ACTIVE_DEFENSE) || spellProto->HasAttribute(SPELL_ATTR3_ALWAYS_HIT)))
        return false;
`,
`    // These spells can't be blocked
    if (spellProto && (spellProto->HasAttribute(SPELL_ATTR0_NO_ACTIVE_DEFENSE) || spellProto->HasAttribute(SPELL_ATTR3_ALWAYS_HIT)))
        return false;

    // Hero Defense: utok na nepritele hry nepritel nevykryje.
    if (HeroDefenseSureHit(this, victim))
        return false;
`],

// --- schopnost zbrani do nepritele hry nemine, bez dodge a parry
[`    if (spellInfo->HasAttribute(SPELL_ATTR3_ALWAYS_HIT))
        return SPELL_MISS_NONE;

    WeaponAttackType attType = BASE_ATTACK;`,
`    if (spellInfo->HasAttribute(SPELL_ATTR3_ALWAYS_HIT))
        return SPELL_MISS_NONE;

    // Hero Defense: utok na nepritele hry se netrefi vedle (bez miss, dodge, parry, block).
    if (HeroDefenseSureHit(this, victim))
        return SPELL_MISS_NONE;

    WeaponAttackType attType = BASE_ATTACK;`],

// --- vlastni koeficient sily kouzel hrdiny
[`    // Check for table values
    float coeff = spellProto->Effects[effIndex].BonusMultiplier;
    SpellBonusEntry const* bonus = sSpellMgr->GetSpellBonusData(spellProto->Id);
    if (bonus)
    {
        if (damagetype == DOT)
        {
            coeff = bonus->dot_damage;
            if (bonus->ap_dot_bonus > 0)
            {
                WeaponAttackType attType = (spellProto->IsRangedWeaponSpell() && spellProto->DmgClass != SPELL_DAMAGE_CLASS_MELEE) ? RANGED_ATTACK : BASE_ATTACK;
                float APbonus = float(victim->GetTotalAuraModifier(attType == BASE_ATTACK ? SPELL_AURA_MELEE_ATTACK_POWER_ATTACKER_BONUS : SPELL_AURA_RANGED_ATTACK_POWER_ATTACKER_BONUS));
                APbonus += GetTotalAttackPowerValue(attType);
                DoneTotal += int32(bonus->ap_dot_bonus * stack * ApCoeffMod * APbonus);`,
`    // Check for table values
    float coeff = spellProto->Effects[effIndex].BonusMultiplier;
    // Hero Defense: vlastni koeficient sily kouzel hrdiny, bez tabulky spell_bonus_data a bez postihu
    // nizkeho ranku (kouzla hrdiny jsou rank 1, postih by silu kouzel skoro smazal).
    bool const heroCoeff = HeroDefense_SpellCoeff && HeroDefense_SpellCoeff(spellProto, effIndex, uint8(damagetype), coeff);
    SpellBonusEntry const* bonus = heroCoeff ? nullptr : sSpellMgr->GetSpellBonusData(spellProto->Id);
    if (bonus)
    {
        if (damagetype == DOT)
        {
            coeff = bonus->dot_damage;
            if (bonus->ap_dot_bonus > 0)
            {
                WeaponAttackType attType = (spellProto->IsRangedWeaponSpell() && spellProto->DmgClass != SPELL_DAMAGE_CLASS_MELEE) ? RANGED_ATTACK : BASE_ATTACK;
                float APbonus = float(victim->GetTotalAuraModifier(attType == BASE_ATTACK ? SPELL_AURA_MELEE_ATTACK_POWER_ATTACKER_BONUS : SPELL_AURA_RANGED_ATTACK_POWER_ATTACKER_BONUS));
                APbonus += GetTotalAttackPowerValue(attType);
                DoneTotal += int32(bonus->ap_dot_bonus * stack * ApCoeffMod * APbonus);`],
[`    else
    {
        // No bonus damage for SPELL_DAMAGE_CLASS_NONE class spells by default
        if (spellProto->DmgClass == SPELL_DAMAGE_CLASS_NONE)
            return uint32(std::max((float(pdamage) + DoneTotal) * DoneTotalMod, 0.0f));
    }

    // Default calculation
    if (coeff && DoneAdvertisedBenefit)
    {
        float factorMod = CalculateLevelPenalty(spellProto) * stack;`,
`    else if (!heroCoeff)
    {
        // No bonus damage for SPELL_DAMAGE_CLASS_NONE class spells by default
        if (spellProto->DmgClass == SPELL_DAMAGE_CLASS_NONE)
            return uint32(std::max((float(pdamage) + DoneTotal) * DoneTotalMod, 0.0f));
    }

    // Default calculation
    if (coeff && DoneAdvertisedBenefit)
    {
        float factorMod = (heroCoeff ? 1.0f : CalculateLevelPenalty(spellProto)) * stack;`],

// --- sance na kriticky zasah schopnosti hrdiny
[`float Unit::SpellDoneCritChance(Unit const* /*victim*/, SpellInfo const* spellProto, SpellSchoolMask schoolMask, WeaponAttackType attackType, bool skipEffectCheck) const
{
    // Mobs can't crit with spells.`,
`float Unit::SpellDoneCritChance(Unit const* /*victim*/, SpellInfo const* spellProto, SpellSchoolMask schoolMask, WeaponAttackType attackType, bool skipEffectCheck) const
{
    // Hero Defense: schopnosti hrdiny maji jednu zakladni sanci (i DoT a kouzla, ktera ve WoW
    // necrituji) + modifikatory z karet a itemu.
    float heroChance = 0.0f;
    if (HeroDefense_HeroSpellCrit && HeroDefense_HeroSpellCrit(this, spellProto, heroChance))
    {
        if (Player* modOwner = GetSpellModOwner())
            modOwner->ApplySpellMod(spellProto->Id, SPELLMOD_CRITICAL_CHANCE, heroChance);
        return std::max(heroChance, 0.0f);
    }

    // Mobs can't crit with spells.`],
[`float Unit::SpellTakenCritChance(Unit const* caster, SpellInfo const* spellProto, SpellSchoolMask schoolMask, float doneChance, WeaponAttackType attackType, bool skipEffectCheck) const
{
    // not critting spell`,
`float Unit::SpellTakenCritChance(Unit const* caster, SpellInfo const* spellProto, SpellSchoolMask schoolMask, float doneChance, WeaponAttackType attackType, bool skipEffectCheck) const
{
    // Hero Defense: sanci schopnosti hrdiny obet nemeni (SpellDoneCritChance).
    float heroChance = 0.0f;
    if (caster && HeroDefense_HeroSpellCrit && HeroDefense_HeroSpellCrit(caster, spellProto, heroChance))
        return doneChance;

    // not critting spell`],

// --- sila kritickeho zasahu kouzla hrdiny
[`uint32 Unit::SpellCriticalDamageBonus(Unit const* caster, SpellInfo const* spellProto, uint32 damage, Unit const* victim)
{
    // Calculate critical bonus
    int32 crit_bonus = damage;
    float crit_mod = 0.0f;

    switch (spellProto->DmgClass)`,
`uint32 Unit::SpellCriticalDamageBonus(Unit const* caster, SpellInfo const* spellProto, uint32 damage, Unit const* victim)
{
    // Calculate critical bonus
    int32 crit_bonus = damage;
    float crit_mod = 0.0f;

    // Hero Defense: schopnosti hrdiny kriticky 1,5x, s Aspect of the Eagle a kartou Kriticke
    // poskozeni vic (HeroDefense_HeroCritBonusPct).
    int32 heroCritBonus = 0;
    if (HeroDefenseHeroCritBonus(caster, spellProto, int32(damage), heroCritBonus))
        crit_bonus += heroCritBonus;
    else
    switch (spellProto->DmgClass)`],
]);

// --- kouzlo do nepritele hry nemine (plny resist)
pj('src/server/game/Entities/Object/Object.cpp', [
[`#include "Object.h"
#include "Battlefield.h"`,
`#include "Object.h"
#include "HeroDefenseHooks.h"
#include "Battlefield.h"`],
[`    if (spellInfo->HasAttribute(SPELL_ATTR3_ALWAYS_HIT))
        return SPELL_MISS_NONE;

    if (spellInfo->HasAttribute(SPELL_ATTR7_NO_ATTACK_MISS))`,
`    if (spellInfo->HasAttribute(SPELL_ATTR3_ALWAYS_HIT))
        return SPELL_MISS_NONE;

    // Hero Defense: kouzlo do nepritele hry se netrefi vedle.
    if (HeroDefenseSureHit(unitCaster, victim))
        return SPELL_MISS_NONE;

    if (spellInfo->HasAttribute(SPELL_ATTR7_NO_ATTACK_MISS))`],
]);

// --- tik DoT hrdiny muze byt kriticky
pj('src/server/game/Spells/Auras/SpellAuraEffects.cpp', [
[`#include "SpellAuraEffects.h"
#include "AreaDefines.h"`,
`#include "SpellAuraEffects.h"
#include "HeroDefenseHooks.h"
#include "AreaDefines.h"`],
[`float AuraEffect::CalcPeriodicCritChance(Unit const* caster, Unit const* target) const
{
    float critChance = 0.0f;
    if (caster)
    {`,
`float AuraEffect::CalcPeriodicCritChance(Unit const* caster, Unit const* target) const
{
    // Hero Defense: tik DoT hrdiny muze byt kriticky (sance hrdiny, 1,5x); ve WoW DoTy bez zvlastni
    // aury necrituji.
    float heroChance = 0.0f;
    if (caster && HeroDefense_HeroSpellCrit && HeroDefense_HeroSpellCrit(caster, GetSpellInfo(), heroChance))
        return caster->SpellDoneCritChance(target, GetSpellInfo(), GetSpellInfo()->GetSchoolMask(), BASE_ATTACK, true);

    float critChance = 0.0f;
    if (caster)
    {`],
]);

// --- hrac (hrdina) utoci zbrani i zady k cili
pj('src/server/game/Entities/Player/PlayerUpdates.cpp', [
[`                // 120 degrees of radiant range, if player is not in boundary radius
                else if (victimRidesMe || (!victimIsVehicleBase && !IsWithinBoundaryRadius(victim) && !HasInArc(2 * float(M_PI) / 3, victim)))
                {
                    setAttackTimer(BASE_ATTACK, 100);`,
`                // 120 degrees of radiant range, if player is not in boundary radius
                // Hero Defense: hrdina muze utocit i zady k cili, bez zastaveni a otaceni.
                else if (victimRidesMe)
                {
                    setAttackTimer(BASE_ATTACK, 100);`],
[`                else if (victimRidesMe || (!victimIsVehicleBase && !IsWithinBoundaryRadius(victim) && !HasInArc(2 * float(M_PI) / 3, victim)))
                    setAttackTimer(BASE_ATTACK, 100);`,
`                else if (victimRidesMe) // Hero Defense: i zady k cili, viz hlavni ruka
                    setAttackTimer(BASE_ATTACK, 100);`],
]);

// --- korist: mrtvola pro jednoho hrace patri jen jemu, i kdyz je ve skupine hry
pj('src/server/game/Entities/Player/PlayerStorage.cpp', [
[`    Group* thisGroup = GetGroup();
    if (!thisGroup)
        return this == creature->GetLootRecipient();
    else if (thisGroup != creature->GetLootRecipientGroup())
        return false;`,
`    Group* thisGroup = GetGroup();
    if (!thisGroup)
        return this == creature->GetLootRecipient();
    // Hero Defense: mrtvola s koristi jen pro jednoho hrace (SetLootRecipient bez skupiny) patri jen
    // jemu, i kdyz je ve skupine hry. Bez toho ji jadro hraci ve skupine neukaze jako lootovatelnou.
    else if (!creature->GetLootRecipientGroup())
        return this == creature->GetLootRecipient();
    else if (thisGroup != creature->GetLootRecipientGroup())
        return false;`],
]);

pj('src/server/game/Entities/Player/Player.cpp', [
// --- truhla s hracem jako vlastnikem je jen jeho
[`        loot = &go->loot;

        // Xinef: loot was generated and respawntime has passed since then, allow to recreate loot`,
`        // Hero Defense: truhla s hracem jako vlastnikem (truhla po vlne) je jen jeho, ostatni ji neotevrou.
        if (go->GetGoType() == GAMEOBJECT_TYPE_CHEST && go->GetOwnerGUID().IsPlayer() && go->GetOwnerGUID() != GetGUID())
        {
            ChatHandler(GetSession()).SendNotification("Tato truhla patri jinemu hraci.");
            SendLootRelease(guid);
            return;
        }

        loot = &go->loot;

        // Xinef: loot was generated and respawntime has passed since then, allow to recreate loot`],
// --- strop zkraceni cooldownu schopnosti hrdiny
[`    if (op == SPELLMOD_CASTING_TIME || op == SPELLMOD_DURATION || op == SPELLMOD_COST)
        basevalue = (basevalue + totalflat) > 0 ? (basevalue + totalflat) * totalmul : 0;`,
`    // Hero Defense: cooldown schopnosti hrdiny (vlastni bit rodiny 32 az 63) se ze vsech zdroju
    // dohromady (karty, itemy, aury) zkrati nejvys o 80 %, klient benilla-wotlk stejne. Bez stropu by
    // soucet pod -100 % dal zaporny cooldown.
    if (op == SPELLMOD_COOLDOWN && spellInfo->SpellFamilyFlags[1] && totalmul < 0.2f)
        totalmul = 0.2f;

    if (op == SPELLMOD_CASTING_TIME || op == SPELLMOD_DURATION || op == SPELLMOD_COST)
        basevalue = (basevalue + totalflat) > 0 ? (basevalue + totalflat) * totalmul : 0;`],
]);

// --- navody WoW (vykricniky nad listou) do hry nepatri: klient dostane vsechny jako prectene
pj('src/server/game/Server/WorldSession.cpp', [
[`    WorldPacket data(SMSG_TUTORIAL_FLAGS, 4 * MAX_ACCOUNT_TUTORIAL_VALUES);
    for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
        data << m_Tutorials[i];
    SendPacket(&data);`,
`    // Hero Defense: navody WoW (vykricniky nad listou: questgiveri, jidlo, batoh...) do hry nepatri.
    // Klient dostane vsechny jako prectene, at je ucet ma ulozene jakkoli.
    WorldPacket data(SMSG_TUTORIAL_FLAGS, 4 * MAX_ACCOUNT_TUTORIAL_VALUES);
    for (uint8 i = 0; i < MAX_ACCOUNT_TUTORIAL_VALUES; ++i)
        data << uint32(0xFFFFFFFF);
    SendPacket(&data);`],
]);
