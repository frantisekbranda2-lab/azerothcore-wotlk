/*
 * Hero Defense - hacky, ktere vola primo jadro (uprava forku, AzerothCore pro ne nema skriptovou
 * udalost). Ukazatele nastavuje modul mod-hero-defense (hero_defense.cpp, AddSC_hero_defense);
 * nullptr = hacek se nepouziva a jadro se chova jako bez upravy. Ostatni hacky hry vola most
 * modulu ze skriptovych udalosti (modules/mod-hero-defense/src/hd_core_hooks.h).
 */

#ifndef HERO_DEFENSE_HOOKS_H
#define HERO_DEFENSE_HOOKS_H

#include "Define.h"

class Player;
class SpellInfo;
class Unit;

// Kriticky zasah schopnosti hrdiny (vsechny, i tiky DoT): true = kouzlo je hrdiny a sanci (v %)
// urcuje hra. Jadro pak pocita kriticky zasah 1,5x.
AC_GAME_API extern bool (*HeroDefense_HeroSpellCrit)(Unit const* pCaster, SpellInfo const* pSpell, float& chance);
// O kolik % je bonus kritickeho zasahu hrdiny vetsi (k zakladnim 50 %). Vola se jen kdyz
// HeroDefense_HeroSpellCrit vrati true.
AC_GAME_API extern uint32 (*HeroDefense_HeroCritBonusPct)(Unit const* pCaster);
// Vlastni koeficient sily kouzel: true = pouzit coeff, bez tabulky spell_bonus_data a bez postihu
// nizkeho ranku kouzla.
AC_GAME_API extern bool (*HeroDefense_SpellCoeff)(SpellInfo const* pSpell, uint8 effIndex, uint8 damageType, float& coeff);
// Utok na nepritele hry se netrefi vedle: bez miss, resistu, dodge, parry, block a glancing.
AC_GAME_API extern bool (*HeroDefense_SureHit)(Unit const* pCaster, Unit const* pVictim);
// Hrac udelil primou skodu kouzlem (po udeleni, i kdyz cil zemrel).
AC_GAME_API extern void (*HeroDefense_SpellDamage)(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit);
// Primy zasah kouzlem po kritickem zasahu a pred pohlcenim: hra muze poskozeni zmenit.
AC_GAME_API extern void (*HeroDefense_SpellHitDamage)(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint32& damage, bool crit);
// Rana zbrani hrace po vypoctu poskozeni.
AC_GAME_API extern void (*HeroDefense_MeleeHit)(Player* pPlayer, Unit* pVictim, uint8 attackType, uint32 damage, bool crit);

// Mapa instanci her (kopie okoli hradu, typ dungeon; modul hd_defs.h HD_INSTANCE_MAP). Do jedne
// instance vstupuji clenove jednoho lobby bez skupiny WoW: jadro pro ni vynechava pravidlo
// "v instanci bez skupiny smi byt jen jeden hrac" (Map.cpp, PlayerStorage.cpp). Kdo do ktere
// instance patri, urcuje modul vazbou postavy na instanci (hd_lobby.cpp).
inline constexpr uint32 HERO_DEFENSE_INSTANCE_MAP = 900;

// true = utok pCaster na pVictim je "jisty zasah" (HeroDefense_SureHit), i s pCaster == nullptr.
inline bool HeroDefenseSureHit(Unit const* pCaster, Unit const* pVictim)
{
    return HeroDefense_SureHit && pCaster && pVictim && HeroDefense_SureHit(pCaster, pVictim);
}

// Kriticky zasah schopnosti hrdiny: true = kouzlo je hrdiny, bonus (cast nad puvodni poskozeni)
// je polovina poskozeni zvetsena o HeroDefense_HeroCritBonusPct.
AC_GAME_API bool HeroDefenseHeroCritBonus(Unit const* pCaster, SpellInfo const* pSpell, int32 damage, int32& critBonus);

#endif
