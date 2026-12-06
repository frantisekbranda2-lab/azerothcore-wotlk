/*
 * Hero Defense - hrad (skript hd_castle), strazce hradu (hd_castle_keeper) a registrace skriptu.
 *
 * Hrad, strazce a Game master tvori jeden celek: do sveta se stavi jen hrad (90000),
 * ten si postavi Game mastera (90005) a dalsi pomocna NPC. Na hrad se utoci a drzi HP.
 * Hrad vlastni hru (HdGame, hd_game.h) a tika ji.
 *
 * Souvisejici soubory (cela mapa kodu je v HERO_DEFENSE_CODE.md):
 *  - hero_defense_internal.h  tridy hd_castleAI a hd_castle_keeperAI, funkce sdilene mezi temito soubory
 *  - hd_gossip.cpp            rozhovory: strazce, Game master, Tester, Knihovnik; rasa stavby, zebricek
 *  - hd_hooks.cpp             hacky jadra: prikazy addonu, vyvojarske okno, duch hrdiny, obchodnici, data menu
 *
 * Texty ve hre jsou bez diakritiky: pismo klienta 1.12 neumi vsechny ceske znaky.
 */

#include "hd_compat.h"
#include "Chat.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_talent.h"
#include "hd_spellbook.h"
#include "hd_items.h"
#include "hd_log.h"
#include "hero_defense_internal.h"
#include "hd_shaman.h"

using namespace HeroDefense;

// Jadro (ChatHandler.cpp): obchodnik pro test itemu jen pro vyvojare (HdVendorAllowed). Neni ve
// WorldSession.h, at zmena neprekompiluje cele jadro.
extern bool (*HeroDefense_VendorAllowed)(Player* pPlayer, Creature* pVendor);
// Jadro (ChatHandler.cpp): Cerny trh, okno obchodu a nakup (HdMarketList, HdMarketBuy).
extern bool (*HeroDefense_VendorList)(Player* pPlayer, Creature* pVendor);
extern bool (*HeroDefense_VendorBuy)(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot);
// Jadro (ChatHandler.cpp): tik poskozeni v case (HdEnemyPeriodicTick, talent Dangerous poison).
extern void (*HeroDefense_PeriodicTick)(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 damage);
// Jadro (ChatHandler.cpp, CombatHandler.cpp): normalni utok zbrani hrace. Hrdina dava poskozeni jen
// schopnostmi z listy, pravym kliknutim na nepritele neutoci (zadani Adam 24. 11. 2026, changelog 126).
extern bool (*HeroDefense_NoAutoAttack)(Player* pPlayer);
static bool HdNoAutoAttack(Player* /*pPlayer*/)
{
    return true;
}

HdGame* HeroDefense::GetCastleGame(Creature* pCastle)
{
    hd_castleAI* pAI = dynamic_cast<hd_castleAI*>(pCastle->AI());
    return pAI ? &pAI->m_game : nullptr;
}

HdGame* HeroDefense::HdGameNear(WorldObject* pObject)
{
    Creature* pCastle = pObject ? GetClosestCreatureWithEntry(pObject, NPC_HD_CASTLE, HD_HUD_RANGE) : nullptr;
    return pCastle ? GetCastleGame(pCastle) : nullptr;
}

void hd_castleAI::EnsureHelper(ObjectGuid& guid, uint32 entry, float angle, float dist)
{
    float const o = HdNormalizeAngle(me->GetOrientation() + angle);
    // Herni plocha je rovna ve vysce hradu (HdArena::LocalToWorld). Diva se stejnym smerem
    // jako hrad, k ceste bosse.
    HdPoint const p(me->GetPositionX() + dist * cos(o), me->GetPositionY() + dist * sin(o),
                    me->GetPositionZ());
    EnsureHelperAt(guid, entry, p, me->GetOrientation(), false);
}

void hd_castleAI::EnsureHelperAt(ObjectGuid& guid, uint32 entry, HdPoint const& p, float orientation, bool atArena)
{
    if (!guid.IsEmpty() && me->GetMap()->GetCreature(guid))
        return;

    Creature* pHelper = me->SummonCreature(entry, p.x, p.y, p.z, orientation, TEMPSUMMON_MANUAL_DESPAWN, 0);
    if (!pHelper)
    {
        HdLogErr("HeroDefense: nepodarilo se postavit NPC %u u hradu (chybi SQL?)", entry);
        return;
    }

    if (hd_castle_keeperAI* pAI = dynamic_cast<hd_castle_keeperAI*>(pHelper->AI()))
    {
        pAI->m_castleGuid = me->GetGUID();
        pAI->m_atArena = atArena;
    }
    guid = pHelper->GetGUID();
}

void hd_castleAI::EnsureTesters()
{
    // U hradu: za hradem, naproti ceste bosse, celem k hradu.
    float const back = HdNormalizeAngle(me->GetOrientation() + M_PI_F);
    HdPoint const atCastle(me->GetPositionX() + HD_TESTER_CASTLE_DIST * cos(back),
                           me->GetPositionY() + HD_TESTER_CASTLE_DIST * sin(back), me->GetPositionZ());
    EnsureHelperAt(m_testerCastle, NPC_HD_TESTER, atCastle, me->GetOrientation(), false);

    // U areny: na perimetru vedle vychodu z prvni obsazovane areny, celem k hradu.
    HdArena& arena = m_game.GetFirstArena();
    HdPoint const atArena = arena.LocalToWorld(HD_TESTER_ARENA_FORWARD, HD_TESTER_ARENA_LEFT);
    EnsureHelperAt(m_testerArena, NPC_HD_TESTER, atArena, HdNormalizeAngle(arena.GetDirection() + M_PI_F), true);
}

// Obchodnici pro test itemu (hero_defense_test_vendors.sql): rada napric za hradem, za Testerem,
// celem k hradu. Kazdy prodava jeden druh itemu z poolu (helmy ... legendary).
void hd_castleAI::EnsureTestVendors()
{
    float const back = HdNormalizeAngle(me->GetOrientation() + M_PI_F);
    float const side = HdNormalizeAngle(me->GetOrientation() + M_PI_F / 2.0f);
    float const cx = me->GetPositionX() + HD_TEST_VENDOR_DIST * cos(back);
    float const cy = me->GetPositionY() + HD_TEST_VENDOR_DIST * sin(back);
    for (uint32 i = 0; i < HD_TEST_VENDORS; ++i)
    {
        float const off = (float(i) - float(HD_TEST_VENDORS - 1) / 2.0f) * HD_TEST_VENDOR_GAP;
        HdPoint const p(cx + off * cos(side), cy + off * sin(side), me->GetPositionZ());
        EnsureHelperAt(m_testVendors[i], NPC_HD_TEST_VENDOR_FIRST + i, p, me->GetOrientation(), false);
    }
}

// Hra, kterou ovlada dany strazce nebo Game master, nebo nullptr.
HdGame* GetKeeperGame(Creature* pKeeper)
{
    hd_castle_keeperAI* pAI = dynamic_cast<hd_castle_keeperAI*>(pKeeper->AI());
    Creature* pCastle = pAI ? pAI->GetCastle() : nullptr;
    return pCastle ? GetCastleGame(pCastle) : nullptr;
}

/*######
## registrace a rozhovor
######*/

CreatureAI* GetAI_hd_castle(Creature* pCreature)
{
    return new hd_castleAI(pCreature);
}

CreatureAI* GetAI_hd_castle_keeper(Creature* pCreature)
{
    return new hd_castle_keeperAI(pCreature);
}

CreatureAI* GetAI_hd_enemy(Creature* pCreature); // hd_enemy.cpp
CreatureAI* GetAI_hd_tower(Creature* pCreature); // hd_tower.cpp
CreatureAI* GetAI_hd_minion(Creature* pCreature); // hd_minion.cpp

/*######
## hd_xp_scroll - svitek zkusenosti z truhly (hero_defense_loot.sql)
##
## Item 90200 sesle kouzlo 5202, ktere vyvola toto neviditelne NPC u hrace. Pri prvnim tiku
## da hraci HD_XP_SCROLL_PCT % XP do dalsiho levelu a zmizi (server nema skripty na pouziti
## itemu, proto pres vyvolane NPC jako veze).
######*/

struct hd_xp_scrollAI : public ScriptedAI
{
    explicit hd_xp_scrollAI(Creature* pCreature) : ScriptedAI(pCreature) {}

    bool m_done = false;

    void Reset() override {}
    void AttackStart(Unit*) override {}
    void MoveInLineOfSight(Unit*) override {}

    void UpdateAI(uint32 const) override
    {
        if (m_done)
            return;
        m_done = true;
        Player* pPlayer = me->IsSummon()
            ? HdMapPlayer(me->GetMap(), me->ToTempSummon()->GetSummonerGUID()) : nullptr;
        if (pPlayer)
        {
            uint32 const xp = pPlayer->GetUInt32Value(PLAYER_NEXT_LEVEL_XP) * HD_XP_SCROLL_PCT / 100;
            if (xp && pPlayer->GetLevel() < sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL))
                pPlayer->GiveXP(xp, nullptr);
        }
        me->DespawnOrUnsummon();
    }
};

CreatureAI* GetAI_hd_xp_scroll(Creature* pCreature)
{
    return new hd_xp_scrollAI(pCreature);
}

// Primy zasah kouzlem hrdiny: legendary itemy a talenty (Arcane potential).
void HdSpellDamage(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit)
{
    HdItems::OnSpellDamage(pPlayer, pVictim, pSpell, damage, crit);
    HdTalents::OnSpellDamage(pPlayer, pVictim, pSpell, damage, crit);
}

// Primy zasah kouzlem hrdiny do nepritele, pred pohlcenim a upravami: talenty, ktere ho meni podle cile.
void HdSpellHitDamage(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint32& damage, bool crit)
{
    if (Player* pPlayer = pCaster ? pCaster->ToPlayer() : nullptr)
        HdTalents::ModifyHit(pPlayer, pVictim, pSpell, damage, crit);
}

// Seslani kouzla hrdinou s cilem na zemi: trinkety (HdItems) a talenty (Ice age).
void HdSpellCastAt(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget, bool hasDest, float x, float y, float z)
{
    HdItems::OnCast(pPlayer, pSpell, pTarget, hasDest, x, y, z);
    HdTalents::OnCastAt(pPlayer, pSpell, hasDest, x, y, z);
}

// Zprava hrace v chatu (prikazy .neco ne). Odkaz na predmet v ni: ostatnim cely seznam jeho
// modifikatoru (HdItems::ShareLinks). Slovo "chicken" (kdekoli v textu, bez ohledu na velikost
// pismen) zahraje vsem hracum na mape zvuk Chicken (addon Sounds.lua), nejvys jednou za
// HD_CHICKEN_GAP_S.
void HdChat(Player* pPlayer, std::string const& text)
{
    static time_t last = 0;
    static const time_t HD_CHICKEN_GAP_S = 3;
    if (text.empty() || text[0] == '.' || !pPlayer->IsInWorld())
        return;

    HdItems::ShareLinks(pPlayer, text);
    std::string lower = text;
    for (char& c : lower)
        c = char(tolower(static_cast<unsigned char>(c)));
    if (lower.find("chicken") == std::string::npos)
        return;
    time_t const now = time(nullptr);
    if (now - last < HD_CHICKEN_GAP_S)
        return;
    last = now;
    for (auto const& ref : pPlayer->GetMap()->GetPlayers())
        HdSendAddonTo(ref.GetSource(), "SND;Chicken");
}

void AddSC_hero_defense()
{
    Script* newscript;

    HeroDefense_AddonCommand = &HdAddonCommand;
    HeroDefense_Chat = &HdChat;
    HeroDefense_CharEnum = &HdCharEnum;
    HeroDefense_Repop = &HdRepop;
    HeroDefense_BlockRepop = &HdBlockRepop;
    HeroDefense_ItemUse = &HdSpellbook::UseBook;
    HeroDefense_SpellCast = &HdSpellbook::OnCast;
    HeroDefense_SpellCastAt = &HdSpellCastAt;       // trinkety (Gem of Echoes, Roh zurivosti) a talent Ice age
    HeroDefense_SpellDamage = &HdSpellDamage;       // legendary itemy (odraz, vybuch, cooldowny) a talenty
    HeroDefense_PeriodicTick = &HdEnemyPeriodicTick;    // talenty na tik DoTu (Dangerous poison, Warlock)
    HeroDefense_SpellHitDamage = &HdSpellHitDamage;     // talenty, ktere meni primy zasah (HdTalents::ModifyHit)
    HeroDefense_NoAutoAttack = &HdNoAutoAttack;         // hrdina neutoci normalnim utokem zbrani
    HeroDefense_DamageTaken = &HdEnemyDamageTakenHook;
    HeroDefense_SureHit = &HdEnemySureHit;          // na nepratele zadny resist ani miss (backlog 25)
    HeroDefense_HeroSpellCrit = &HdSpellbook::HeroSpellCrit;   // jedna sance na crit, i DoT (HD_HERO_BASE_CRIT_PCT)
    HeroDefense_HeroCritBonusPct = &HdSpellbook::HeroCritBonusPct;   // Aspect of the Eagle: silnejsi krity
    HeroDefense_SpellCoeff = &HdSpellbook::SpellCoeff;               // sila kouzel Mage a Warlocka (% zakladu)
    HeroDefense_PlayerFaction = &HdPlayerFaction;
    HeroDefense_TeleportAllowed = &HdTeleportAllowed;
    HeroDefense_VendorAllowed = &HdVendorAllowed;
    HeroDefense_VendorList = &HdMarketList;         // Cerny trh: nabidka s modifikatory
    HeroDefense_VendorBuy = &HdMarketBuy;           // Cerny trh: nahodna cena, kus s modifikatory

    newscript = new Script;
    newscript->Name = "hd_castle";
    newscript->GetAI = &GetAI_hd_castle;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_spell_master";
    newscript->GetAI = &GetAI_hd_castle_keeper;     // stoji na miste jako strazce
    newscript->pGossipHello = &GossipHello_hd_spell_master;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_castle_keeper";
    newscript->GetAI = &GetAI_hd_castle_keeper;
    newscript->pGossipHello = &GossipHello_hd_castle_keeper;
    newscript->pGossipSelect = &GossipSelect_hd_castle_keeper;
    newscript->RegisterSelf();

    // Spirit Healer: stejne AI jako strazce (patri k hradu), rozhovor standardni z menu NPC, bez
    // vlastniho vyberu (volbu "Return me to life." vyridi jadro).
    newscript = new Script;
    newscript->Name = "hd_spirit_healer";
    newscript->GetAI = &GetAI_hd_castle_keeper;
    newscript->pGossipHello = &GossipHello_hd_spirit_healer;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_game_master";
    newscript->GetAI = &GetAI_hd_castle_keeper; // stejne chovani jako strazce, jiny rozhovor
    newscript->pGossipHello = &GossipHello_hd_game_master;
    newscript->pGossipSelect = &GossipSelect_hd_game_master;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_tester";
    newscript->GetAI = &GetAI_hd_castle_keeper; // stejne chovani jako strazce, spojeny rozhovor
    newscript->pGossipHello = &GossipHello_hd_tester;
    newscript->pGossipSelect = &GossipSelect_hd_tester;
    newscript->RegisterSelf();

    // Vyvolavac elit v arene: jen rozhovor, vznika a mizi s Cernym trhem (HdGame::SpawnMerchants).
    newscript = new Script;
    newscript->Name = "hd_champion_caller";
    newscript->pGossipHello = &GossipHello_hd_champion_caller;
    newscript->pGossipSelect = &GossipSelect_hd_champion_caller;
    newscript->RegisterSelf();

    // Obchodnici pro test itemu: jen obchod (bez rozhovoru), zmizi s hradem jako strazce.
    newscript = new Script;
    newscript->Name = "hd_test_vendor";
    newscript->GetAI = &GetAI_hd_castle_keeper;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_enemy";
    newscript->GetAI = &GetAI_hd_enemy;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_tower";
    newscript->GetAI = &GetAI_hd_tower;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_minion";
    newscript->GetAI = &GetAI_hd_minion;
    newscript->RegisterSelf();

    newscript = new Script;
    newscript->Name = "hd_xp_scroll";
    newscript->GetAI = &GetAI_hd_xp_scroll;
    newscript->RegisterSelf();
}
