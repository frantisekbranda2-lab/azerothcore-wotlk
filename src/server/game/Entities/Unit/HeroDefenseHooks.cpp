/*
 * Hero Defense - hacky, ktere vola primo jadro: definice ukazatelu (popis v HeroDefenseHooks.h).
 */

#include "HeroDefenseHooks.h"

bool (*HeroDefense_HeroSpellCrit)(Unit const* pCaster, SpellInfo const* pSpell, float& chance) = nullptr;
uint32 (*HeroDefense_HeroCritBonusPct)(Unit const* pCaster) = nullptr;
bool (*HeroDefense_SpellCoeff)(SpellInfo const* pSpell, uint8 effIndex, uint8 damageType, float& coeff) = nullptr;
bool (*HeroDefense_SureHit)(Unit const* pCaster, Unit const* pVictim) = nullptr;
void (*HeroDefense_SpellDamage)(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit) = nullptr;
void (*HeroDefense_SpellHitDamage)(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint32& damage, bool crit) = nullptr;
void (*HeroDefense_MeleeHit)(Player* pPlayer, Unit* pVictim, uint8 attackType, uint32 damage, bool crit) = nullptr;

bool HeroDefenseHeroCritBonus(Unit const* pCaster, SpellInfo const* pSpell, int32 damage, int32& critBonus)
{
    float chance = 0.0f;
    if (!pCaster || !pSpell || !HeroDefense_HeroSpellCrit || !HeroDefense_HeroSpellCrit(pCaster, pSpell, chance))
        return false;
    critBonus = damage / 2;
    if (HeroDefense_HeroCritBonusPct)
        critBonus = int32(uint64(critBonus) * (100 + HeroDefense_HeroCritBonusPct(pCaster)) / 100);
    return true;
}
