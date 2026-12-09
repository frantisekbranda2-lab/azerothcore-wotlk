/*
 * Hero Defense: zavodiste v lobby (hd_raceway.h).
 */

#include "hd_raceway.h"
#include "hd_compat.h"
#include "hd_defs.h"
#include "Creature.h"
#include "CreatureAI.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "Vehicle.h"

#include <ctime>
#include <vector>

using namespace HeroDefense;

namespace
{
    // Spawny zavodu a tanku v mape instance (hd_30_zavodiste.sql drzi stejny seznam).
    uint32 const HD_RACE_SPAWNS[] = { 21680, 21682, 21681, 21549, 21145, 21569, 21551, 21552, 21553,
                                      21554, 21555, 21556, 21557, 21558, 21559, 21561, 21562 };
    uint32 const HD_TANK_SPAWNS[] = { 9000010, 9000011 };
    uint32 const NPC_HD_TANK_FIRST = 91000;
    uint32 const NPC_HD_TANK_LAST  = 91001;

    // Schovany spawn: cas navratu daleko v budoucnu. Hra trva nejvys hodiny a instance s lobby zanika.
    uint32 const HD_HIDE_RESPAWN_S = 30 * DAY;
    // Opusteny tank se po teto dobe vrati na sve misto (kdyz stoji jinde).
    uint32 const HD_TANK_RETURN_MS = 20 * IN_MILLISECONDS;
    float const  HD_TANK_HOME_DIST = 3.0f;

    bool IsTank(Creature const* pCreature)
    {
        return pCreature->GetEntry() >= NPC_HD_TANK_FIRST && pCreature->GetEntry() <= NPC_HD_TANK_LAST;
    }

    template <size_t N>
    bool Contains(uint32 const (&list)[N], uint32 value)
    {
        for (uint32 item : list)
            if (item == value)
                return true;
        return false;
    }

    // Tvorove spawnu, kteri jsou prave v mape (nactena mrizka).
    std::vector<Creature*> SpawnCreatures(Map* pMap, uint32 spawnId)
    {
        std::vector<Creature*> found;
        auto const range = pMap->GetCreatureBySpawnIdStore().equal_range(spawnId);
        for (auto it = range.first; it != range.second; ++it)
            if (it->second)
                found.push_back(it->second);
        return found;
    }

    void HideSpawn(Map* pMap, uint32 spawnId)
    {
        for (Creature* pCreature : SpawnCreatures(pMap, spawnId))
        {
            if (Vehicle* pKit = pCreature->GetVehicleKit())
                pKit->RemoveAllPassengers();
            pCreature->DespawnOrUnsummon(0ms, Seconds(HD_HIDE_RESPAWN_S));
        }
        // Cas navratu se zapisuje i do mapy: spawn v nenactene mrizce (zavodni okruh je dlouhy)
        // nebo spawn, ktery prave ceka na svuj navrat, tak zustane schovany.
        time_t respawn = time(nullptr) + HD_HIDE_RESPAWN_S;
        pMap->SaveCreatureRespawnTime(spawnId, respawn);
    }

    void ShowSpawn(Map* pMap, uint32 spawnId)
    {
        pMap->RemoveCreatureRespawnTime(spawnId);
        std::vector<Creature*> const creatures = SpawnCreatures(pMap, spawnId);
        for (Creature* pCreature : creatures)
        {
            // I zivy tvor zacina znovu: zavod od startu, tank ze sveho mista. Schovani prepsalo
            // dobu navratu tvora, vraci se ta z databaze.
            if (Vehicle* pKit = pCreature->GetVehicleKit())
                pKit->RemoveAllPassengers();
            if (CreatureData const* pData = pCreature->GetCreatureData())
                pCreature->SetRespawnDelay(pData->spawntimesecs);
            pCreature->Respawn(true);
        }
        // Tvor v mape neni (nenactena mrizka, nebo ho mapa po schovani odstranila): navrat hned.
        if (creatures.empty())
        {
            time_t respawn = time(nullptr);
            pMap->SaveCreatureRespawnTime(spawnId, respawn);
        }
    }

    /*######
    ## hd_tank - riditelny tank na zavodisti
    ##
    ## Vozidlo jadra: nastup kliknutim (npc_spellclick_spells), ridi hrac. Skript jen vraci
    ## opusteny tank na jeho misto.
    ######*/
    struct hd_tankAI : public ScriptedAI
    {
        explicit hd_tankAI(Creature* pCreature) : ScriptedAI(pCreature), m_emptyMs(0) {}

        uint32 m_emptyMs;

        void Reset() override { m_emptyMs = 0; }
        void AttackStart(Unit*) override {}
        void MoveInLineOfSight(Unit*) override {}
        void JustEngagedWith(Unit*) override {}
        void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}

        void UpdateAI(uint32 const diff) override
        {
            Vehicle* pKit = me->GetVehicleKit();
            if (!me->IsAlive() || !pKit || pKit->IsVehicleInUse()
                || me->GetExactDist(me->GetHomePosition()) < HD_TANK_HOME_DIST)
            {
                m_emptyMs = 0;
                return;
            }
            m_emptyMs += diff;
            if (m_emptyMs >= HD_TANK_RETURN_MS)
            {
                m_emptyMs = 0;
                me->DespawnOrUnsummon(0ms, 1s);
            }
        }
    };

    CreatureAI* GetAI_hd_tank(Creature* pCreature)
    {
        return new hd_tankAI(pCreature);
    }
}

void HdRaceway::Hide(Map* pMap)
{
    if (!pMap)
        return;
    for (uint32 spawnId : HD_RACE_SPAWNS)
        HideSpawn(pMap, spawnId);
    for (uint32 spawnId : HD_TANK_SPAWNS)
        HideSpawn(pMap, spawnId);
}

void HdRaceway::Show(Map* pMap)
{
    if (!pMap)
        return;
    for (uint32 spawnId : HD_RACE_SPAWNS)
        ShowSpawn(pMap, spawnId);
    for (uint32 spawnId : HD_TANK_SPAWNS)
        ShowSpawn(pMap, spawnId);
}

bool HdRaceway::IsOurs(Creature const* pCreature)
{
    return pCreature && (IsTank(pCreature) || Contains(HD_RACE_SPAWNS, pCreature->GetSpawnId()));
}

void AddSC_hd_raceway()
{
    Script* newscript = new Script;
    newscript->Name = "hd_tank";
    newscript->GetAI = &GetAI_hd_tank;
    newscript->RegisterSelf();
}
