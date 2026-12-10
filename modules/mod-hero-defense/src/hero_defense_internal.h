/*
 * Hero Defense - tridy hradu a strazce (hd_castleAI, hd_castle_keeperAI) a funkce sdilene mezi
 * hero_defense.cpp, hd_gossip.cpp a hd_hooks.cpp. Jen pro tyto soubory.
 */

#ifndef HERO_DEFENSE_INTERNAL_H
#define HERO_DEFENSE_INTERNAL_H

#include "hd_game.h"
#include "hd_raceway.h"

using namespace HeroDefense;    // jen pro hero_defense.cpp, hd_gossip.cpp a hd_hooks.cpp

/*######
## hd_castle - hrad, vlastni a tika celou hru
######*/

struct hd_castle_keeperAI;

// Je bod v zone, kam cizi NPC nesmi? Kruh kolem hradu a pruh cesty bosse
// (ve smeru, kterym se hrad diva).
static bool HdInZone(WorldObject const* pCastle, float x, float y)
{
    float const dx = x - pCastle->GetPositionX();
    float const dy = y - pCastle->GetPositionY();
    if (dx * dx + dy * dy < HD_ZONE_RADIUS * HD_ZONE_RADIUS)
        return true;
    float const o = pCastle->GetOrientation();
    float const forward = dx * cos(o) + dy * sin(o);
    float const left = -dx * sin(o) + dy * cos(o);
    return forward >= 0.0f && forward <= HD_BOSS_LANE_LENGTH && std::fabs(left) < HD_BOSS_LANE_HALF;
}

// Cizi NPC v zone: vsechna krome nasich (90000 az 90999) a mazlicku a vyvolanych
// stvoreni hracu.
class HdForeignCreatureCheck
{
public:
    explicit HdForeignCreatureCheck(WorldObject const* pCastle) : m_castle(pCastle) {}
    WorldObject const& GetFocusObject() const { return *m_castle; }
    bool operator()(Creature* pCreature)
    {
        if (pCreature->GetEntry() >= NPC_HD_CASTLE && pCreature->GetEntry() <= HD_ENTRY_LAST)
            return false;
        if (pCreature->IsPet() || pCreature->GetCharmerOrOwnerPlayerOrPlayerItself())
            return false;
        // Zavod a tanky na zavodisti v lobby (hd_raceway.h); za hry jsou schovane.
        if (HdRaceway::IsOurs(pCreature))
            return false;
        return HdInZone(m_castle, pCreature->GetPositionX(), pCreature->GetPositionY());
    }
private:
    WorldObject const* m_castle;
};

struct hd_castleAI : public ScriptedAI
{
    explicit hd_castleAI(Creature* pCreature) : ScriptedAI(pCreature), m_game(pCreature), m_keeperTimer(0), m_placed(false)
    {
        me->setActive(true); // hrad musi "zit", i kdyz u nej nikdo nestoji
        m_game.InitCastle();
    }

    HdGame m_game;
    ObjectGuid m_keeper;
    ObjectGuid m_gameMaster;
    ObjectGuid m_spellMaster;
    ObjectGuid m_spirit;        // Spirit Healer u hrbitova za hradem
    ObjectGuid m_testerCastle;  // Tester u hradu
    ObjectGuid m_testerArena;   // Tester u prvni obsazovane areny
    ObjectGuid m_testVendors[HD_TEST_VENDORS];  // obchodnici pro test itemu za hradem
    uint32 m_keeperTimer;
    bool m_placed;          // poloha uz je srovnana (SnapToPlace)
    bool m_stray = false;   // stary spawn daleko od mista: zadna hra ani NPC kolem (SnapToPlace)
    bool m_announced = false;   // prvni postaveni NPC u hradu uz je v logu

    // Srovna hrad presne na HD_CASTLE_X/Y/Z/O. Teren klienta je postaveny pro tohle misto a
    // areny se pocitaji od polohy a natoceni hradu, takze uz pootoceni o par stupnu posune
    // mrizku mimo plosiny. Opravi i zaznam v databazi, at plati po restartu.
    void SnapToPlace()
    {
        m_placed = true;
        if (me->GetMapId() != HD_CASTLE_MAP)
            return;
        float turn = HdNormalizeAngle(me->GetOrientation() - HD_CASTLE_O);
        if (turn > float(M_PI))
            turn = 2.0f * float(M_PI) - turn;
        float const moved = me->GetDistance2d(HD_CASTLE_X, HD_CASTLE_Y);
        if (moved > HD_CASTLE_SNAP_MAX)
        {
            m_stray = true;
            HdLogInfo(
                     "HeroDefense: hrad guid %u stoji %.0f yd od mista hradu, je to stary spawn. Nesrovnavam ho "
                     "a zustane neaktivni; smazat ho pres .npc spawn delete.",
                     me->GetSpawnId(), moved);
            return;
        }
        if (moved < 0.1f && turn < 0.001f && std::abs(me->GetPositionZ() - HD_CASTLE_Z) < 0.1f)
            return;

        HdLogInfo(
                 "HeroDefense: hrad stal o %.1f yd a %.1f stupnu jinde, srovnavam ho na %.2f %.2f %.2f, natoceni %.4f",
                 moved, turn * 180.0f / float(M_PI), HD_CASTLE_X, HD_CASTLE_Y, HD_CASTLE_Z, HD_CASTLE_O);
        me->NearTeleportTo(HD_CASTLE_X, HD_CASTLE_Y, HD_CASTLE_Z, HD_CASTLE_O);
        me->SetHomePosition(HD_CASTLE_X, HD_CASTLE_Y, HD_CASTLE_Z, HD_CASTLE_O);
        if (uint32 const guid = me->GetSpawnId())
            HdWorldPExecute("UPDATE `creature` SET `position_x` = %f, `position_y` = %f, `position_z` = %f, "
                                   "`orientation` = %f WHERE `guid` = %u",
                                   HD_CASTLE_X, HD_CASTLE_Y, HD_CASTLE_Z, HD_CASTLE_O, guid);
    }

    // Postavi NPC, ktere patri k hradu, pokud chybi (po startu serveru nebo kdyz zmizel):
    // strazce a Game mastera pred hradem pod uhlem `angle`, nebo kamkoli (EnsureHelperAt).
    void EnsureHelper(ObjectGuid& guid, uint32 entry, float angle, float dist);
    void EnsureHelperAt(ObjectGuid& guid, uint32 entry, HdPoint const& p, float orientation, bool atArena);
    void EnsureTesters();
    void EnsureTestVendors();
    // Druhy Tester (cil teleportu): u areny pro toho u hradu a naopak.
    Creature* GetOtherTester(Creature* pTester) const
    {
        ObjectGuid const other = pTester->GetGUID() == m_testerCastle ? m_testerArena : m_testerCastle;
        return other.IsEmpty() ? nullptr : me->GetMap()->GetCreature(other);
    }

    // Posle domu cizi NPC (zver, putujici NPC), ktera se dostala do zony. Spawny jsou za
    // okrajem zony (hero_defense_area.sql), takze se tam NPC vrati a dal se pohybuje jen
    // venku. NPC v boji nechame: hrac si ho do zony pritahl a po boji se vrati samo.
    void ClearZone()
    {
        std::list<Creature*> foreign;
        HdForeignCreatureCheck check(me);
        Acore::CreatureListSearcher<HdForeignCreatureCheck> searcher(me, foreign, check);
        Cell::VisitObjects(me, searcher, HD_BOSS_LANE_LENGTH);
        // Cizi NPC (svet) v zone hry nesmi byt: hned pryc, i kdyz bojuje. Spawny do 350 yd
        // jsou vypnute (hero_defense_area.sql), sem se dostane jen zatoulane NPC zvenku.
        for (Creature* pCreature : foreign)
            if (pCreature->IsInWorld())
                pCreature->DespawnOrUnsummon();
    }

    void Reset() override { m_game.InitCastle(); } // vola se po respawnu hradu
    void AttackStart(Unit*) override {}
    void MoveInLineOfSight(Unit*) override {}
    void JustEngagedWith(Unit*) override {}
    void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}

    // Nepratele a znacky vyvolava hrad, takze zpravy o nich chodi sem.
    void SummonedCreatureDies(Creature* pCreature, Unit*) override { m_game.OnEnemyGone(pCreature); }
    void SummonedCreatureDespawn(Creature* pCreature) override { m_game.OnEnemyGone(pCreature); }

    void UpdateAI(uint32 const uiDiff) override
    {
        if (m_stray)
            return; // stary spawn daleko od mista: zadna hra, strazci ani Testeri

        // Strazce a limit az z UpdateAI: v konstruktoru jeste hrad nemusi byt na mape
        // (limit se drzi v mape podle guid).
        if (m_keeperTimer <= uiDiff)
        {
            // Nejdriv poloha hradu, NPC kolem nej se stavi podle ni.
            if (!m_placed)
                SnapToPlace();
            if (m_stray)
                return;
            // (vmangos tu zvedal limit vyvolanych NPC; AzerothCore zadny limit nema)
            // Strazce (test vln), Testeri a obchodnici pro test itemu uz u hradu nestoji (17. 11. 2026):
            // vse je ve vyvojarskem okne addonu (/hdcheat, Dev.lua), jen pro GM ucet (HdDevCommand).
            // Game master (NPC_HD_GAME_MASTER) u hradu uz nestoji (changelog 70): pripojeni, start
            // a ukonceni hry jsou v oknech addonu, rasa se vybira na kartach, zebricek je v menu.
            // Knihovnik (NPC_HD_SPELL_MASTER) uz nic neprodava (kouzla za level), hrad ho nevyvolava.
            // Spirit Healer za hradem, celem k hradu (hrbitov: tady padly hrdina ozije).
            EnsureHelperAt(m_spirit, NPC_HD_SPIRIT_HEALER, m_game.SpiritPoint(HD_SPIRIT_DIST),
                HdNormalizeAngle(me->GetOrientation() + HD_SPIRIT_ANGLE + M_PI_F), false);
            ClearZone();
            if (!m_announced)
            {
                m_announced = true;
                HdLogInfo("HeroDefense: hrad stoji (mapa %u, %.1f %.1f %.1f), Spirit Healer %s",
                    me->GetMapId(), me->GetPositionX(), me->GetPositionY(), me->GetPositionZ(),
                    m_spirit.IsEmpty() ? "chybi" : "stoji");
            }
            m_keeperTimer = 2000;
        }
        else
            m_keeperTimer -= uiDiff;

        m_game.Update(uiDiff);
    }
};

/*######
## hd_castle_keeper - strazce hradu a Game master: NPC s rozhovorem, ktera patri k hradu
######*/

struct hd_castle_keeperAI : public ScriptedAI
{
    explicit hd_castle_keeperAI(Creature* pCreature) : ScriptedAI(pCreature), m_checkTimer(1000) {}

    ObjectGuid m_castleGuid; // nastavi hrad hned po postaveni strazce
    bool m_atArena = false;  // Tester u areny (teleportuje k hradu), jinak u hradu
    uint32 m_checkTimer;
    // Obchodnik pro test itemu vyvolany z vyvojarskeho okna: komu otevrit obchod, az ho klient zna.
    ObjectGuid m_openFor;
    uint32 m_openTimer = 0;

    void Reset() override {}
    void AttackStart(Unit*) override {}
    void MoveInLineOfSight(Unit*) override {}
    void JustEngagedWith(Unit*) override {}
    void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}

    Creature* GetCastle() const
    {
        return m_castleGuid.IsEmpty() ? nullptr : me->GetMap()->GetCreature(m_castleGuid);
    }

    // Kdyz hrad zmizi (napr. .npc delete), zmizi i strazce.
    void UpdateAI(uint32 const uiDiff) override
    {
        if (!m_openFor.IsEmpty())
        {
            if (m_openTimer > uiDiff)
                m_openTimer -= uiDiff;
            else
            {
                if (Player* pPlayer = HdMapPlayer(me->GetMap(), m_openFor))
                    pPlayer->GetSession()->SendListInventory(me->GetGUID());
                m_openFor.Clear();
            }
        }
        if (m_checkTimer > uiDiff)
        {
            m_checkTimer -= uiDiff;
            return;
        }
        m_checkTimer = 1000;

        if (!GetCastle())
            me->DespawnOrUnsummon();
    }
};

// hero_defense.cpp: hra, kterou ovlada dany strazce nebo Game master, nebo nullptr.
HdGame* GetKeeperGame(Creature* pKeeper);

// hd_gossip.cpp: rasa stavby hrace a cheat levelu (pouziva je i hd_hooks.cpp), rozhovory pro registraci.
uint8 GetBuildRace(Player* pPlayer);
void SetBuildRace(Player* pPlayer, uint8 race);
void CheatLevelUp(Player* pPlayer, uint32 levels);
bool GossipHello_hd_castle_keeper(Player* pPlayer, Creature* pCreature);
bool GossipHello_hd_spirit_healer(Player* pPlayer, Creature* pCreature);
bool GossipSelect_hd_castle_keeper(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction);
bool GossipHello_hd_game_master(Player* pPlayer, Creature* pCreature);
bool GossipSelect_hd_game_master(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction);
bool GossipHello_hd_tester(Player* pPlayer, Creature* pCreature);
bool GossipSelect_hd_tester(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction);
bool GossipHello_hd_spell_master(Player* pPlayer, Creature* pCreature);
bool GossipHello_hd_champion_caller(Player* pPlayer, Creature* pCreature);
bool GossipSelect_hd_champion_caller(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction);

// hd_hooks.cpp: hacky jadra (popis u definic).
bool HdRepop(Player* pPlayer);
bool HdBlockRepop(Player* pPlayer);
bool HdTeleportAllowed(Player const* pPlayer, uint32 mapId, float x, float y, float z);
uint32 HdPlayerFaction(Player const* pPlayer);
bool HdVendorAllowed(Player* pPlayer, Creature* pVendor);
bool HdMarketList(Player* pPlayer, Creature* pVendor);
bool HdMarketBuy(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot);
void HdAddonCommand(Player* pPlayer, std::string const& text);
void HdCharEnum(WorldSession* pSession);

#endif
