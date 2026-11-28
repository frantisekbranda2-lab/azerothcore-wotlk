/*
 * Hero Defense - hacky do jadra serveru: definice ukazatelu (popis v hd_core_hooks.h).
 */

#include "hd_compat.h"

void (*HeroDefense_AddonCommand)(Player* pPlayer, std::string const& text) = nullptr;
void (*HeroDefense_Chat)(Player* pPlayer, std::string const& text) = nullptr;
void (*HeroDefense_CharEnum)(WorldSession* pSession) = nullptr;
bool (*HeroDefense_Repop)(Player* pPlayer) = nullptr;
bool (*HeroDefense_BlockRepop)(Player* pPlayer) = nullptr;
bool (*HeroDefense_ItemUse)(Player* pPlayer, Item* pItem) = nullptr;
void (*HeroDefense_SpellCast)(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget) = nullptr;
void (*HeroDefense_SpellCastAt)(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget, bool hasDest, float x, float y, float z) = nullptr;
void (*HeroDefense_SpellDamage)(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit) = nullptr;
bool (*HeroDefense_HeroSpellCrit)(Unit const* pCaster, SpellInfo const* pSpell, float& chance) = nullptr;
uint32 (*HeroDefense_HeroCritBonusPct)(Unit const* pCaster) = nullptr;
bool (*HeroDefense_SpellCoeff)(SpellInfo const* pSpell, uint8 effIndex, uint8 damageType, float& coeff) = nullptr;
float (*HeroDefense_DamageTaken)(Unit const* pVictim, Unit const* pCaster, uint32 schoolMask) = nullptr;
uint32 (*HeroDefense_PlayerFaction)(Player const* pPlayer) = nullptr;
bool (*HeroDefense_TeleportAllowed)(Player const* pPlayer, uint32 mapId, float x, float y, float z) = nullptr;
bool (*HeroDefense_VendorAllowed)(Player* pPlayer, Creature* pVendor) = nullptr;
bool (*HeroDefense_VendorList)(Player* pPlayer, Creature* pVendor) = nullptr;
bool (*HeroDefense_VendorBuy)(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot) = nullptr;
bool (*HeroDefense_SureHit)(Unit const* pCaster, Unit const* pVictim) = nullptr;
void (*HeroDefense_PeriodicTick)(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 damage) = nullptr;
void (*HeroDefense_SpellHitDamage)(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint32& damage, bool crit) = nullptr;
void (*HeroDefense_MeleeHit)(Player* pPlayer, Unit* pVictim, uint8 attackType, uint32 damage, bool crit) = nullptr;
bool (*HeroDefense_NoAutoAttack)(Player* pPlayer) = nullptr;
