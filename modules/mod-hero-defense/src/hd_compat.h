/*
 * Hero Defense - most mezi puvodnim kodem (psanym pro vmangos, WoW 1.12) a AzerothCore (3.3.5a).
 *
 * Kazdy soubor hry zacina `#include "hd_compat.h"`. Je tu vsechno, co jadra delaji jinak a co se
 * vyplati srovnat na jednom miste misto v kazdem souboru: hlavicky, registrace skriptu ve stylu
 * vmangos (`Script`), zapis do logu a dotazy do databaze ve stylu printf.
 */

#ifndef HD_COMPAT_H
#define HD_COMPAT_H

#include "Bag.h"
#include "CellImpl.h"
#include "Chat.h"
#include "Config.h"
#include "Corpse.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DatabaseEnv.h"
#include "EventProcessor.h"
#include "GameObject.h"
#include "GameTime.h"
#include "GridNotifiers.h"
#include "GridNotifiersImpl.h"
#include "Group.h"
#include "GroupMgr.h"
#include "Item.h"
#include "Log.h"
#include "LootMgr.h"
#include "Map.h"
#include "MapMgr.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Opcodes.h"
#include "Pet.h"
#include "Player.h"
#include "Random.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellAuraEffects.h"
#include "SpellAuras.h"
#include "SpellHistory.h"
#include "SpellInfo.h"
#include "SpellMgr.h"
#include "TemporarySummon.h"
#include "Timer.h"
#include "World.h"
#include "WorldPacket.h"
#include "WorldSession.h"

#include <cmath>
#include <cstdarg>
#include <map>
#include <string>
#include <vector>

#include "hd_core_hooks.h"

#ifndef M_PI_F
#define M_PI_F float(M_PI)
#endif

// ---- sablona NPC: model (AzerothCore ma modely v samostatne tabulce creature_template_model) ----
inline uint32 HdDisplayId(CreatureTemplate const* pInfo)
{
    return (pInfo && !pInfo->Models.empty()) ? pInfo->Models[0].CreatureDisplayID : 0;
}
inline float HdDisplayScale(CreatureTemplate const* pInfo)
{
    return (pInfo && !pInfo->Models.empty()) ? pInfo->Models[0].DisplayScale : 0.0f;
}

// ---- pohyb -------------------------------------------------------------------------------
// Primo do bodu, bez hledani cesty: teren oblasti hry zna jen nas klient, navigacni site serveru
// jsou z puvodniho terenu a vysku (z) pocita hra sama. speed 0 = rychlost jednotky.
// POZOR: spoleha na upravu jadra v nasem forku (PointMovementGenerator.cpp): puvodni AzerothCore
// cestu hledal i s generatePath = false a vysku bral z mapy serveru, jednotky pak byly pod plosinou areny.
inline void HdMovePoint(Unit* pUnit, uint32 id, float x, float y, float z, float speed = 0.0f)
{
    pUnit->GetMotionMaster()->MovePoint(id, x, y, z, FORCED_MOVEMENT_NONE, speed, 0.0f, false, true);
}

// Mrtvola zustane tam, kde jednotka padla. AzerothCore necha mrtvou jednotku, ktera je nad vyskou mapy
// serveru, spadnout na zem (Creature::setDeathState -> MoveFall); arena je ale na plosine, kterou zna jen
// klient, a mrtvola (i s koristi) by skoncila pod terenem. Volat na zacatku JustDied: pad uz je spusteny,
// poloha se jeste nezmenila.
inline void HdKeepDeathHeight(Creature* pCreature)
{
    float const z = pCreature->GetPositionZ();
    pCreature->GetMotionMaster()->MovementExpiredOnSlot(MOTION_SLOT_CONTROLLED, false);
    pCreature->RemoveUnitMovementFlag(MOVEMENTFLAG_FALLING);
    pCreature->NearTeleportTo(pCreature->GetPositionX(), pCreature->GetPositionY(), z, pCreature->GetOrientation());
}

// ---- korist ------------------------------------------------------------------------------
// Jeden kus, vzdy padne (jako LootStoreItem(item, 100, 0, 0, 1, 1) ve vmangos).
inline LootStoreItem HdLootItem(uint32 item)
{
    return LootStoreItem(item, 0, 100.0f, false, LOOT_MODE_DEFAULT, 0, 1, 1);
}
// Vlozi kus do koristi mrtvoly nebo truhly. Pozor, AzerothCore: Loot::AddItem zapocita kus mezi
// nevybrane (unlootedCount) jen kdyz zna vlastnika koristi (lootOwnerGUID, jinak ho nastavuje jen
// FillLoot). Bez nej kus v koristi je, ale loot.isLooted() rika, ze je vybrano: mrtvola neni
// lootovatelna (zkouska 29. 11. 2026: korist padala, ale nesla vzit). Vlastnik = hrac, pro ktereho kus
// je, ve skupine kdokoli z ni (kus uvidi cela skupina).
inline void HdLootAdd(Loot& loot, Player* pOwner, WorldObject* pSource, uint32 item)
{
    if (pOwner)
        loot.lootOwnerGUID = pOwner->GetGUID();
    if (pSource)
        loot.sourceWorldObjectGUID = pSource->GetGUID();
    loot.AddItem(HdLootItem(item));
}
// Za jak dlouho zmizi mrtvola vyvolaneho NPC.
void HdSetCorpseTimer(Creature* pCorpse, uint32 ms);
// Mrtvola s koristi pujde vylootovat, i kdyz nepritele zabily jen jednotky (hd_compat.cpp).
void HdAllowLoot(Creature* pCorpse);

// ---- log serveru (printf) ----------------------------------------------------------------
void HdLogErr(char const* fmt, ...);
void HdLogInfo(char const* fmt, ...);

// ---- zprava hraci do chatu (printf) ------------------------------------------------------
void HdSysMsg(Player* pPlayer, char const* fmt, ...);
void HdSysText(Player* pPlayer, std::string const& text);

// ---- databaze (printf) -------------------------------------------------------------------
QueryResult HdWorldPQuery(char const* fmt, ...);
QueryResult HdCharPQuery(char const* fmt, ...);
void HdWorldPExecute(char const* fmt, ...);         // asynchronne
void HdCharPExecute(char const* fmt, ...);          // asynchronne
void HdCharDirectPExecute(char const* fmt, ...);    // hned

// ---- hledani na mape ---------------------------------------------------------------------
Player* HdMapPlayer(Map* pMap, ObjectGuid guid);
Unit* HdMapUnit(Map* pMap, ObjectGuid guid);        // hrac, NPC nebo pet

// ---- kouzla ------------------------------------------------------------------------------
// Jen vizual kouzla (SMSG_SPELL_GO), nic nesesle: tak, jak to delalo Unit::SendSpellGo ve vmangos.
void HdSendSpellGo(Unit* pCaster, Unit* pTarget, uint32 spellId);

// Totez s cilem na zemi (plocha, sud) a se seznamem zasazenych (plosne kouzlo kolem sesilatele).
void HdSendSpellGoAt(Unit* pCaster, float x, float y, float z, uint32 spellId);
void HdSendSpellGoArea(Unit* pCaster, uint32 spellId, std::vector<Creature*> const& hits);
// Retezovy vizual (Chain Heal, Chain Lightning): paprsek od sesilatele na prvni cil a dal z cile na cil
// v poradi hops. Klient ho kresli jen u kouzla, ktere ma v SpellVisual retezovy efekt.
void HdSendSpellGoChain(Unit* pCaster, uint32 spellId, std::vector<Unit*> const& hops);
// Zacatek sesilani (SMSG_SPELL_START), jen vizual.
void HdSendSpellStart(Unit* pCaster, Unit* pTarget, uint32 spellId);

// Kouzlo hrdiny: ma vlastni bit rodiny 32 az 63, tedy neco ve druhem slove masky (ve vmangos
// `SpellFamilyFlags >> 32`). POZOR: maska je tady flag96 s prevodem na bool, takze vyraz z vmangos
// se prelozi taky, jen posouva hodnotu true/false a kouzlo hrdiny nepozna. Vzdy pouzit tuhle funkci.
inline bool HdHasHeroSpellBit(SpellInfo const* pSpell)
{
    return pSpell && pSpell->SpellFamilyFlags[1] != 0;
}

// Modifikator kouzel hrace jako `new SpellModifier(op, type, value, spellId, mask)` ve vmangos
// (mask = bity SpellFamilyFlags, dolnich 64). Prida se pres Player::AddSpellMod(mod, true),
// odebrani AddSpellMod(mod, false) ho i uvolni.
SpellModifier* HdNewSpellMod(SpellModOp op, SpellModType type, int32 value, uint32 spellId, uint64 mask);
// Je presne tento modifikator v seznamu hrace? (mod se necte, muze uz byt uvolneny)
bool HdHasSpellMod(Player* pPlayer, SpellModifier* mod);

// Bonus ze sily kouzel: sila x koeficient kouzla (hacek HeroDefense_SpellCoeff, jinak spell_bonus_data,
// jinak vychozi vypocet jadra). Odpovida Unit::SpellBonusWithCoeffs ve vmangos s total = 0.
float HdSpellPowerBonus(Unit* pCaster, SpellInfo const* pSpell, uint8 effIndex, float power, DamageEffectType type);
// Poskozeni kouzla po bonusech sesilatele (Unit::SpellDamageBonusDone), s desetinnou casti jako ve vmangos.
float HdSpellDamageBonusDone(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint8 effIndex, float damage,
                             DamageEffectType type);
// Hod na kriticky zasah kouzla (hrdina: sance z hacku HeroDefense_HeroSpellCrit).
bool HdRollSpellCrit(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell);

// Tlacitka akcni listy hrace (kopie; smazana tlacitka v ni nejsou).
ActionButtonList HdActionButtons(Player* pPlayer);

bool HdSpellReady(Player* pPlayer, SpellInfo const* pSpell);
bool HdSpellReady(Player* pPlayer, uint32 spellId);
void HdResetCooldown(Player* pPlayer, SpellInfo const* pSpell, bool update = true);
void HdResetCooldown(Player* pPlayer, uint32 spellId, bool update = true);
void HdShortenCooldown(Player* pPlayer, uint32 spellId, uint32 ms);
void HdResetAllCooldowns(Player* pPlayer);
void HdUnlearnSpell(Player* pPlayer, uint32 spellId);

// ---- boj: zpravy do bojoveho logu a vypocty (parametry jako ve vmangos) --------------------
void HdSendSpellDamageLog(Unit* pSource, Unit* pVictim, uint32 spellId, uint32 damage, SpellSchoolMask school,
                          uint32 absorb, uint32 resist, bool periodic, uint32 blocked, bool crit = false);
void HdSendAttackState(Unit* pSource, uint32 hitInfo, Unit* pVictim, SpellSchoolMask school, uint32 damage,
                       uint32 absorb, uint32 resist, VictimState state, uint32 blocked);
void HdSendHealLog(Unit* pHealer, Unit* pTarget, uint32 spellId, uint32 amount, bool crit = false);
// Vyleci a zapise do bojoveho logu.
void HdDealHeal(Unit* pHealer, Unit* pTarget, uint32 amount, SpellInfo const* pSpell, bool crit = false);
// Kolik z poskozeni pohlti stity a odolnosti obeti.
void HdCalcAbsorbResist(Unit* pVictim, Unit* pAttacker, SpellSchoolMask school, DamageEffectType type,
                        uint32 damage, uint32* absorb, int32* resist);

// ---- postava -----------------------------------------------------------------------------
void HdSetCheatGod(Player* pPlayer, bool on);

// Modifikator statu jako Unit::HandleStatModifier ve vmangos: pevna hodnota, nebo procenta
// (nasobi; odebrani vydeli stejnym cislem).
inline void HdStatModifier(Unit* pUnit, UnitMods mod, UnitModifierFlatType type, float amount, bool apply)
{
    pUnit->HandleStatFlatModifier(mod, type, amount, apply);
}
inline void HdStatModifier(Unit* pUnit, UnitMods mod, UnitModifierPctType type, float pct, bool apply)
{
    pUnit->ApplyStatPctModifier(mod, type, apply ? pct : -100.0f * pct / (100.0f + pct));
}

// ---- registrace skriptu ve stylu vmangos ---------------------------------------------------
// `Script* s = new Script; s->Name = "hd_castle"; s->GetAI = &GetAI_hd_castle; s->RegisterSelf();`
// RegisterSelf zalozi CreatureScript AzerothCore, ktery vola tyto funkce.
struct Script
{
    std::string Name;
    CreatureAI* (*GetAI)(Creature*) = nullptr;
    bool (*pGossipHello)(Player*, Creature*) = nullptr;
    bool (*pGossipSelect)(Player*, Creature*, uint32 sender, uint32 action) = nullptr;
    void RegisterSelf();
};

#endif
