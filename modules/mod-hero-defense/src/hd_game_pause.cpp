/*
 * Hero Defense - pauza s hlasovanim (hd_game.h, PauseVote).
 * Cast tridy HdGame (hd_game.h).
 */

#include "hd_compat.h"
#include "Chat.h"
#include "Bag.h"
#include "Corpse.h"
#include "Group.h"
#include "hd_game.h"
#include "hd_game_internal.h"
#include "hd_talent.h"
#include "hd_spellbook.h"
#include "hd_items.h"
#include "hd_enemy.h"
#include "hd_boss.h"
#include "hd_log.h"
#include "hd_status.h"

using namespace HeroDefense;

namespace
{
    // Instance, ve kterych hra stoji. Mapy se aktualizuji v jednom vlakne (MapUpdate.Threads = 1).
    std::set<uint32> s_hdPaused;
}

bool HeroDefense::HdGamePaused(WorldObject const* pObject)
{
    return !s_hdPaused.empty() && pObject && s_hdPaused.count(pObject->GetInstanceId());
}

HdGame::~HdGame()
{
    HdStatus::Unregister(this);
    // Instance zanikla za pauzy: jeji cislo muze dostat jina.
    if (m_paused && m_castle)
        s_hdPaused.erase(m_castle->GetInstanceId());
}

char const* HdGame::ProposePause(Player* pPlayer)
{
    if (!IsRunning())
        return "Pauza jde jen ve hre.";
    if (!FindSlot(pPlayer->GetGUID()))
        return "Pauzu navrhuji jen hraci ve hre.";
    if (m_vote.active)
    {
        // Navrh uz bezi: navrhovani znovu = hlas pro.
        CastPauseVote(pPlayer, true);
        return nullptr;
    }
    if (m_resumeMs)
        return "Hra uz za chvili pokracuje.";
    bool const pause = !m_paused;
    if (pause && IsBossFight())
        return "Behem souboje s bossem pauza nejde.";
    // Proti spamu jen navrhy pauzy; pokracovat jde navrhnout kdykoli (i hned po vlastni pauze).
    if (pause)
    {
        auto cd = m_voteCooldown.find(pPlayer->GetGUID());
        if (cd != m_voteCooldown.end() && cd->second)
        {
            static char buf[96];
            snprintf(buf, sizeof(buf), "Dalsi pauzu muzes navrhnout za %u s.", (cd->second + 999) / 1000);
            return buf;
        }
        m_voteCooldown[pPlayer->GetGUID()] = HD_PAUSE_COOLDOWN_MS;
    }
    m_vote = PauseVote();
    m_vote.active = true;
    m_vote.pause = pause;
    m_vote.initiator = pPlayer->GetName().c_str();
    m_vote.yes.insert(pPlayer->GetGUID());
    m_vote.msLeft = HD_PAUSE_VOTE_MS;
    uint32 const online = OnlinePlayerCount();
    uint32 const need = (online * HD_PAUSE_VOTE_PCT + 99) / 100;
    TellPlayers(m_vote.initiator + (pause ? " navrhuje pauzu" : " navrhuje pokracovat") + " (potreba "
        + std::to_string(need) + " z " + std::to_string(online) + " hlasu pro). Hlasuj v okne nebo /hdpauza ano | ne.");
    CheckPauseVote();
    SendPause();
    return nullptr;
}

void HdGame::CastPauseVote(Player* pPlayer, bool yes)
{
    if (!m_vote.active || !FindSlot(pPlayer->GetGUID()))
        return;
    ObjectGuid const guid = pPlayer->GetGUID();
    bool const changed = yes ? !m_vote.yes.count(guid) : !m_vote.no.count(guid);
    m_vote.yes.erase(guid);
    m_vote.no.erase(guid);
    (yes ? m_vote.yes : m_vote.no).insert(guid);
    if (changed)
        TellPlayers(std::string(pPlayer->GetName().c_str()) + (yes ? " hlasuje pro." : " hlasuje proti."));
    CheckPauseVote();
    SendPause();
}

void HdGame::CheckPauseVote()
{
    if (!m_vote.active)
        return;
    // Pocitaji se jen hlasy hracu online ve hre.
    uint32 online = 0, yes = 0, no = 0;
    for (HdPlayerSlot const& slot : m_players)
        if (FindPlayer(slot.guid))
        {
            ++online;
            yes += m_vote.yes.count(slot.guid);
            no += m_vote.no.count(slot.guid);
        }
    uint32 const need = std::max<uint32>(1, (online * HD_PAUSE_VOTE_PCT + 99) / 100);
    if (yes >= need)
    {
        m_vote.active = false;
        if (m_vote.pause)
        {
            TellPlayers("schvaleno (" + std::to_string(yes) + " z " + std::to_string(online) + ").");
            SetPaused(true);
        }
        else
        {
            TellPlayers("pokracovani schvaleno (" + std::to_string(yes) + " z " + std::to_string(online)
                + "). Hra pokracuje za " + std::to_string(HD_PAUSE_RESUME_MS / IN_MILLISECONDS) + " s.");
            m_resumeMs = HD_PAUSE_RESUME_MS;
        }
        SendPause();
        return;
    }
    // Uz nejde dosahnout (prilis hlasu proti), cas vyprsel, nebo zacal boss.
    bool const lost = yes + (online - std::min(online, yes + no)) < need;
    bool const boss = m_vote.pause && IsBossFight();
    if (lost || !m_vote.msLeft || boss || !IsRunning())
    {
        m_vote.active = false;
        TellPlayers(std::string(m_vote.pause ? "navrh pauzy" : "navrh pokracovat") + " neprosel"
            + (boss ? " (zacal souboj s bossem)." : " (" + std::to_string(yes) + " pro, potreba " + std::to_string(need) + ")."));
        SendPause();
    }
}

void HdGame::UpdatePause(uint32 diff)
{
    for (auto& cd : m_voteCooldown)
        cd.second = cd.second > diff ? cd.second - diff : 0;
    if (!IsRunning())
    {
        m_vote.active = false;
        if (m_paused)
            SetPaused(false);
        return;
    }
    if (m_vote.active)
    {
        m_vote.msLeft = m_vote.msLeft > diff ? m_vote.msLeft - diff : 0;
        CheckPauseVote();
    }
    if (!m_paused)
        return;
    m_pauseMs += diff;
    if (!m_resumeMs && m_pauseMs >= HD_PAUSE_MAX_MS)
    {
        m_vote.active = false;
        m_resumeMs = HD_PAUSE_RESUME_MS;
        TellPlayers("pauza trva " + std::to_string(HD_PAUSE_MAX_MS / 60000) + " minut, hra pokracuje za "
            + std::to_string(HD_PAUSE_RESUME_MS / IN_MILLISECONDS) + " s.");
        SendPause();
    }
    if (m_resumeMs)
    {
        if (m_resumeMs > diff)
            m_resumeMs -= diff;
        else
        {
            m_resumeMs = 0;
            SetPaused(false);
        }
    }
}

void HdGame::SetPaused(bool on)
{
    Map* map = m_castle->GetMap();
    if (on)
    {
        m_paused = true;
        s_hdPaused.insert(map->GetInstanceId());
        m_pauseMs = 0;
        m_resumeMs = 0;
        // Nepratele stoji a hraci je nenapadnou (ani kouzly na plochu); jejich AI a AI vezi
        // a jednotek pri pauze nebezi (HdGamePaused). Vojaci a jednotky zastavi.
        for (HdArena& arena : m_arenas)
        {
            for (ObjectGuid const& guid : arena.GetEnemies())
                if (Creature* pEnemy = map->GetCreature(guid))
                {
                    pEnemy->GetMotionMaster()->MoveIdle();
                    pEnemy->StopMoving();
                    pEnemy->AttackStop();
                    if (!pEnemy->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC))
                    {
                        pEnemy->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
                        m_pauseImmune.push_back(guid);
                    }
                }
            for (auto const& tower : arena.GetTowers())
                if (Creature* pUnit = map->GetCreature(tower.first))
                    pUnit->StopMoving();
            for (ObjectGuid const& guid : arena.GetMinions())
                if (Creature* pUnit = map->GetCreature(guid))
                    pUnit->StopMoving();
        }
        // Hrdinove prestanou bojovat (auto utok, mazlicek).
        for (HdPlayerSlot const& slot : m_players)
            if (Player* pPlayer = HdMapPlayer(map, slot.guid))
            {
                pPlayer->AttackStop();
                pPlayer->InterruptNonMeleeSpells(false);
                if (Pet* pPet = pPlayer->GetPet())
                    pPet->AttackStop();
            }
        Announce("PAUZA - hra stoji. Pokracovat: tlacitko Pokracovat nebo /hdpauza (hlasovani).");
    }
    else
    {
        m_paused = false;
        s_hdPaused.erase(map->GetInstanceId());
        m_resumeMs = 0;
        for (ObjectGuid const& guid : m_pauseImmune)
            if (Creature* pEnemy = map->GetCreature(guid))
                pEnemy->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_IMMUNE_TO_PC);
        m_pauseImmune.clear();
        if (IsRunning())
            Announce("Hra pokracuje!");
    }
    SendPause();
}

// Addonu (Pause.lua) kazdemu hraci ve hre:
//   PZ;pauza 0/1;zbyva pauzy s;pokracuje za s;hlasovani 0/P/R;navrhuje;pro;proti;potreba;zbyva s;muj hlas -1/0/1
void HdGame::SendPause()
{
    if (!IsRunning() && !m_paused)
        return;
    uint32 online = 0, yes = 0, no = 0;
    for (HdPlayerSlot const& slot : m_players)
        if (FindPlayer(slot.guid))
        {
            ++online;
            yes += m_vote.yes.count(slot.guid);
            no += m_vote.no.count(slot.guid);
        }
    uint32 const need = std::max<uint32>(1, (online * HD_PAUSE_VOTE_PCT + 99) / 100);
    uint32 const left = m_paused && HD_PAUSE_MAX_MS > m_pauseMs ? (HD_PAUSE_MAX_MS - m_pauseMs + 999) / 1000 : 0;
    char const kind = !m_vote.active ? '0' : (m_vote.pause ? 'P' : 'R');
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            int const mine = m_vote.yes.count(slot.guid) ? 1 : (m_vote.no.count(slot.guid) ? 0 : -1);
            char buf[256];
            snprintf(buf, sizeof(buf), "PZ;%d;%u;%u;%c;%s;%u;%u;%u;%u;%d",
                m_paused ? 1 : 0, left, (m_resumeMs + 999) / 1000, kind,
                m_vote.active ? m_vote.initiator.c_str() : "", yes, no, need, (m_vote.msLeft + 999) / 1000, mine);
            HdSendAddon(pPlayer, buf);
        }
}
