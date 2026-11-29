/*
 * Hero Defense - hacky do jadra serveru.
 *
 * Ve vmangos byly tyto ukazatele definovane primo v jadre (ChatHandler.cpp) a jadro je volalo
 * z upravenych mist. V AzerothCore je vetsinu definuje modul (hd_core_hooks.cpp) a vola je most
 * hd_core_bridge.cpp ze skriptovych udalosti AzerothCore (PlayerScript, UnitScript...). Sedm hacku,
 * pro ktere AzerothCore udalost nema, definuje a vola primo jadro naseho forku
 * (src/server/game/Entities/Unit/HeroDefenseHooks.h): HeroSpellCrit, HeroCritBonusPct, SpellCoeff,
 * SureHit, SpellDamage, SpellHitDamage a MeleeHit. Ukazatele nastavuje AddSC_hero_defense
 * (hero_defense.cpp); nullptr = hacek se nepouziva.
 */

#ifndef HD_CORE_HOOKS_H
#define HD_CORE_HOOKS_H

#include "HeroDefenseHooks.h"
#include <string>

class Creature;
class Item;
class Player;
class SpellInfo;
class Unit;
class WorldSession;

// Prikaz addonu "HD<TAB>text" a kazdy radek chatu hrace.
extern void (*HeroDefense_AddonCommand)(Player* pPlayer, std::string const& text);
extern void (*HeroDefense_Chat)(Player* pPlayer, std::string const& text);
// Seznam postav po prihlaseni uctu (data pro menu klienta).
extern void (*HeroDefense_CharEnum)(WorldSession* pSession);
// Duch hrdiny: true = oziveni resi hra (ne hrbitov) / pusteni ducha zakazano.
extern bool (*HeroDefense_Repop)(Player* pPlayer);
extern bool (*HeroDefense_BlockRepop)(Player* pPlayer);
// Pouziti itemu (knizky kouzel): true = zpracovano.
extern bool (*HeroDefense_ItemUse)(Player* pPlayer, Item* pItem);
// Hrac seslal kouzlo (ne spustene jinym kouzlem).
extern void (*HeroDefense_SpellCast)(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget);
extern void (*HeroDefense_SpellCastAt)(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget, bool hasDest, float x, float y, float z);
// Nasobek poskozeni, ktere obet dostane.
extern float (*HeroDefense_DamageTaken)(Unit const* pVictim, Unit const* pCaster, uint32 schoolMask);
// Sablona frakce vsech hracu (spojenci), 0 = beze zmeny.
extern uint32 (*HeroDefense_PlayerFaction)(Player const* pPlayer);
// Smi se hrac presunout na dane misto?
extern bool (*HeroDefense_TeleportAllowed)(Player const* pPlayer, uint32 mapId, float x, float y, float z);
// Obchodnici: smi hrac k obchodnikovi, vlastni nabidka (true = poslana), vlastni nakup (true = vyrizen).
extern bool (*HeroDefense_VendorAllowed)(Player* pPlayer, Creature* pVendor);
extern bool (*HeroDefense_VendorList)(Player* pPlayer, Creature* pVendor);
extern bool (*HeroDefense_VendorBuy)(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot);
// Tik poskozeni v case, pred ranou.
extern void (*HeroDefense_PeriodicTick)(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 damage);
// Normalni utok zbrani hrace: true = server ho nezapne.
extern bool (*HeroDefense_NoAutoAttack)(Player* pPlayer);

#endif
