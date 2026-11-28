/*
 * Hero Defense - hacky do jadra serveru.
 *
 * Ve vmangos byly tyto ukazatele definovane primo v jadre (ChatHandler.cpp) a jadro je volalo
 * z upravenych mist. V AzerothCore je definuje modul (hd_core_hooks.cpp) a vola je most
 * hd_core_bridge.cpp ze skriptovych udalosti AzerothCore (PlayerScript, UnitScript...), pripadne
 * z nekolika malych uprav jadra v nasem forku. Ukazatele nastavuje AddSC_hero_defense
 * (hero_defense.cpp); nullptr = hacek se nepouziva.
 */

#ifndef HD_CORE_HOOKS_H
#define HD_CORE_HOOKS_H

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
// Kouzlo hrace dalo poskozeni (po vypoctu).
extern void (*HeroDefense_SpellDamage)(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit);
// Kriticky zasah hrdiny: true = sanci urcuje hra (chance v %); bonus = o kolik % je krit silnejsi.
extern bool (*HeroDefense_HeroSpellCrit)(Unit const* pCaster, SpellInfo const* pSpell, float& chance);
extern uint32 (*HeroDefense_HeroCritBonusPct)(Unit const* pCaster);
// Koeficient sily kouzel: true = pouzit coeff.
extern bool (*HeroDefense_SpellCoeff)(SpellInfo const* pSpell, uint8 effIndex, uint8 damageType, float& coeff);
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
// Utok na nepritele hry se netrefi vedle.
extern bool (*HeroDefense_SureHit)(Unit const* pCaster, Unit const* pVictim);
// Tik poskozeni v case, pred ranou.
extern void (*HeroDefense_PeriodicTick)(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 damage);
// Primy zasah kouzlem pred pohlcenim: hra muze poskozeni zmenit.
extern void (*HeroDefense_SpellHitDamage)(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint32& damage, bool crit);
// Rana zbrani hrace po vypoctu poskozeni.
extern void (*HeroDefense_MeleeHit)(Player* pPlayer, Unit* pVictim, uint8 attackType, uint32 damage, bool crit);
// Normalni utok zbrani hrace: true = server ho nezapne.
extern bool (*HeroDefense_NoAutoAttack)(Player* pPlayer);

#endif
