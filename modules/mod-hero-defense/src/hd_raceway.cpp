/*
 * Hero Defense: zavodiste v lobby (hd_raceway.h).
 */

#include "hd_raceway.h"
#include "hd_compat.h"
#include "hd_defs.h"
#include "Creature.h"
#include "DBCStores.h"
#include "CreatureAI.h"
#include "Map.h"
#include "Player.h"
#include "ScriptedCreature.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"
#include "SpellScript.h"
#include "SpellScriptLoader.h"
#include "Vehicle.h"

#include <algorithm>
#include <ctime>
#include <list>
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
    // Strela (34154 Cannon) ubere tanku tento dil plnych zivotu: ctvrty zasah ho znici.
    uint32 const HD_TANK_SHOT_PCT = 25;
    uint32 const SPELL_HD_TANK_CANNON = 34154;
    // Dostrel strely: SpellRadius.dbc 48 = 60 yd (kouzlo tonku ma jen 20 yd). Kuzel mireni je 90 stupnu (spell_cone, hd_31_tank_strelba.sql).
    uint32 const HD_TANK_SHOT_RADIUS = 48;
    // Zniceny tank po chvili zmizi a novy se objevi na svem miste 15 s po zniceni: 2 s vrak,
    // 10 s cekani a asi 3 s, nez jadro spawn obnovi (zmereno: s cekanim 15 s to bylo 19 az 20 s).
    uint32 const HD_TANK_WRECK_MS  = 2 * IN_MILLISECONDS;
    uint32 const HD_TANK_RESPAWN_S = 10;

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
    ## Vozidlo jadra: nastup kliknutim (npc_spellclick_spells), ridi hrac. Skript vraci
    ## opusteny tank na jeho misto a opravuje opusteny tank, ktery na svem miste stoji poskozeny.
    ######*/
    struct hd_tankAI : public ScriptedAI
    {
        explicit hd_tankAI(Creature* pCreature) : ScriptedAI(pCreature), m_emptyMs(0), m_lastHealth(0) {}

        uint32 m_emptyMs;
        uint32 m_lastHealth;

        void Reset() override { m_emptyMs = 0; }
        void AttackStart(Unit*) override {}
        void MoveInLineOfSight(Unit*) override {}
        void JustEngagedWith(Unit*) override {}
        void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}

        void UpdateAI(uint32 const diff) override
        {
            Vehicle* pKit = me->GetVehicleKit();
            bool const home = me->GetExactDist(me->GetHomePosition()) < HD_TANK_HOME_DIST;
            // Zasah odpocet nuluje: tank, na ktery se strili, se neopravi uprostred boje.
            if (me->GetHealth() < m_lastHealth)
                m_emptyMs = 0;
            m_lastHealth = me->GetHealth();
            if (!me->IsAlive() || !pKit || pKit->IsVehicleInUse() || (home && me->IsFullHealth()))
            {
                m_emptyMs = 0;
                return;
            }
            m_emptyMs += diff;
            if (m_emptyMs >= HD_TANK_RETURN_MS)
            {
                m_emptyMs = 0;
                if (home)
                    me->SetFullHealth();
                else
                    me->DespawnOrUnsummon(0ms, 1s);
            }
        }
    };

    CreatureAI* GetAI_hd_tank(Creature* pCreature)
    {
        return new hd_tankAI(pCreature);
    }

    /*######
    ## spell_hd_tank_cannon - strela tanku (34154 Cannon)
    ##
    ## Kouzlo miri kuzelem pred tank a podle podminek (hd_31_tank_strelba.sql) zasahuje jen tanky
    ## hry. Misto poskozeni kouzla ubere pevny dil plnych zivotu: bez boje, bez odmeny za zabiti.
    ## Zniceny tank vysadi ridice, zmizi a po HD_TANK_RESPAWN_S se objevi novy na svem miste.
    ######*/
    class spell_hd_tank_cannon : public SpellScript
    {
        PrepareSpellScript(spell_hd_tank_cannon);

        // Cil: nejblizsi cizi zivy tank v kuzelu. Vlastni tank jadro do kuzele pocita take a kouzlo
        // smi zasahnout jen jeden cil, bez vyberu by strela obcas "trefila" strelce.
        void FilterTargets(std::list<WorldObject*>& targets)
        {
            Unit* pCaster = GetCaster();
            WorldObject* pBest = nullptr;
            for (WorldObject* pObject : targets)
            {
                Creature* pCreature = pObject ? pObject->ToCreature() : nullptr;
                if (!pCreature || pCreature == pCaster || !IsTank(pCreature) || !pCreature->IsAlive())
                    continue;
                if (!pBest || pCaster->GetExactDist(pCreature) < pCaster->GetExactDist(pBest))
                    pBest = pCreature;
            }
            targets.clear();
            if (pBest)
                targets.push_back(pBest);
        }

        // Poskozeni kouzla se pocita uz pri vystrelu (strela leti), proto se rusi tady i pri zasahu.
        void HandleLaunch(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);
        }

        void HandleHit(SpellEffIndex effIndex)
        {
            PreventHitDefaultEffect(effIndex);
            SetHitDamage(0);
            Unit* pCaster = GetCaster();
            Creature* pTarget = GetHitCreature();
            if (!pCaster || !pTarget || pTarget == pCaster || !IsTank(pTarget) || !pTarget->IsAlive())
                return;

            // Zaokrouhleno nahoru, at 100 / HD_TANK_SHOT_PCT zasahu tank opravdu znici.
            uint32 const damage = std::max<uint32>(1, (pTarget->GetMaxHealth() * HD_TANK_SHOT_PCT + 99) / 100);
            if (pTarget->GetHealth() > damage)
            {
                pTarget->SetHealth(pTarget->GetHealth() - damage);
                return;
            }
            if (Vehicle* pKit = pTarget->GetVehicleKit())
                pKit->RemoveAllPassengers();
            pTarget->KillSelf();
            pTarget->DespawnOrUnsummon(Milliseconds(HD_TANK_WRECK_MS), Seconds(HD_TANK_RESPAWN_S));
        }

        void Register() override
        {
            OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_hd_tank_cannon::FilterTargets, EFFECT_0, TARGET_UNIT_CONE_ENTRY);
            OnEffectLaunchTarget += SpellEffectFn(spell_hd_tank_cannon::HandleLaunch, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
            OnEffectHitTarget += SpellEffectFn(spell_hd_tank_cannon::HandleHit, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
        }
    };

    // Delsi dostrel strely: uprava v pameti serveru pri nacteni kouzel, jako hd_spells.cpp.
    class HdTankSpells : public GlobalScript
    {
    public:
        HdTankSpells() : GlobalScript("hd_tank_spells") {}

        void OnLoadSpellCustomAttr(SpellInfo* pSpell) override
        {
            if (pSpell && pSpell->Id == SPELL_HD_TANK_CANNON)
                pSpell->Effects[EFFECT_0].RadiusEntry = sSpellRadiusStore.LookupEntry(HD_TANK_SHOT_RADIUS);
        }
    };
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

    RegisterSpellScript(spell_hd_tank_cannon);
    new HdTankSpells();
}
