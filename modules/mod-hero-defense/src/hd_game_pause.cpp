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
        if (m_vote.kind != 'P' && m_vote.kind != 'R')
            return "Bezi jine hlasovani.";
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
    m_vote.kind = pause ? 'P' : 'R';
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

// Start hry z lobby (prikaz addonu "start"): jediny pripojeny hrac online spousti sam, jinak hlasovani.
char const* HdGame::ProposeStart(Player* pPlayer)
{
    if (IsRunning())
        return "Hra uz bezi.";
    if (!IsJoined(pPlayer->GetGUID()))
        return "Nejdriv se pripoj do lobby.";
    if (m_vote.active)
    {
        if (m_vote.kind != 'S')
            return "Bezi jine hlasovani.";
        CastPauseVote(pPlayer, true);
        return nullptr;
    }
    if (OnlinePlayerCount() <= 1)
        return StartGame();
    return BeginVote(pPlayer, 'S', " navrhuje spustit hru");
}

// Ukonceni rozehrane hry (prikaz addonu "end"): jediny hrac online konci sam, jinak hlasovani.
char const* HdGame::ProposeEnd(Player* pPlayer)
{
    if (!IsRunning())
        return "Zadna hra nebezi.";
    if (!FindSlot(pPlayer->GetGUID()))
        return "Hru ukoncuji jen hraci ve hre.";
    if (m_vote.active)
    {
        if (m_vote.kind != 'E')
            return "Bezi jine hlasovani.";
        CastPauseVote(pPlayer, true);
        return nullptr;
    }
    if (OnlinePlayerCount() <= 1)
    {
        EndGame("ukonceno");
        return nullptr;
    }
    // Proti spamu: spolecny odstup s navrhy pauzy.
    auto cd = m_voteCooldown.find(pPlayer->GetGUID());
    if (cd != m_voteCooldown.end() && cd->second)
    {
        static char buf[96];
        snprintf(buf, sizeof(buf), "Dalsi hlasovani muzes navrhnout za %u s.", (cd->second + 999) / 1000);
        return buf;
    }
    m_voteCooldown[pPlayer->GetGUID()] = HD_PAUSE_COOLDOWN_MS;
    return BeginVote(pPlayer, 'E', " navrhuje ukoncit hru");
}

char const* HdGame::BeginVote(Player* pPlayer, char kind, char const* what)
{
    m_vote = PauseVote();
    m_vote.active = true;
    m_vote.kind = kind;
    m_vote.initiator = pPlayer->GetName().c_str();
    m_vote.yes.insert(pPlayer->GetGUID());
    m_vote.msLeft = HD_PAUSE_VOTE_MS;
    m_voteSendMs = 0;
    uint32 const online = OnlinePlayerCount();
    uint32 const need = (online * HD_PAUSE_VOTE_PCT + 99) / 100;
    TellPlayers(m_vote.initiator + what + " (potreba " + std::to_string(need) + " z " + std::to_string(online)
        + " hlasu pro). Hlasuj v okne nebo /hdpauza ano | ne.");
    CheckPauseVote();
    SendPause(true);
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
    SendPause(true);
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
    char const kind = m_vote.kind;
    if (yes >= need && (kind == 'S' || kind == 'E'))
    {
        m_vote.active = false;
        std::string const count = " (" + std::to_string(yes) + " z " + std::to_string(online) + ").";
        if (kind == 'S')
        {
            TellPlayers("start hry schvalen" + count);
            if (char const* error = StartGame())
                TellPlayers(std::string("hru nejde spustit: ") + error);
        }
        else
        {
            TellPlayers("ukonceni hry schvaleno" + count);
            EndGame("ukonceno");
        }
        SendPause(true);
        return;
    }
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
    bool const boss = kind == 'P' && IsBossFight();
    // Hlasovani o startu patri do lobby, ostatni do rozehrane hry.
    bool const stale = kind == 'S' ? IsRunning() : !IsRunning();
    if (lost || !m_vote.msLeft || boss || stale)
    {
        m_vote.active = false;
        char const* const what = kind == 'S' ? "navrh spustit hru" : (kind == 'E' ? "navrh ukoncit hru"
            : (m_vote.pause ? "navrh pauzy" : "navrh pokracovat"));
        TellPlayers(std::string(what) + " neprosel"
            + (boss ? " (zacal souboj s bossem)." : " (" + std::to_string(yes) + " pro, potreba " + std::to_string(need) + ")."));
        SendPause(true);
    }
}

void HdGame::UpdatePause(uint32 diff)
{
    for (auto& cd : m_voteCooldown)
        cd.second = cd.second > diff ? cd.second - diff : 0;
    if (!IsRunning())
    {
        // V lobby bezi jen hlasovani o startu; stav addonu posila tady (HUD ho v lobby neposila).
        if (m_vote.active && m_vote.kind == 'S')
        {
            m_vote.msLeft = m_vote.msLeft > diff ? m_vote.msLeft - diff : 0;
            CheckPauseVote();
            if (m_vote.active)
            {
                if (m_voteSendMs > diff)
                    m_voteSendMs -= diff;
                else
                {
                    m_voteSendMs = IN_MILLISECONDS;
                    SendPause(true);
                }
            }
        }
        else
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
//   PZ;pauza 0/1;zbyva pauzy s;pokracuje za s;hlasovani 0/P/R/S/E;navrhuje;pro;proti;potreba;zbyva s;muj hlas -1/0/1;hra bezi 0/1
// Hlasovani: P pauza, R pokracovani, S start hry, E ukonceni hry. `force` posle stav i v lobby
// (hlasovani o startu a jeho konec).
void HdGame::SendPause(bool force)
{
    if (!IsRunning() && !m_paused && !force)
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
    char const kind = !m_vote.active ? '0' : m_vote.kind;
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            int const mine = m_vote.yes.count(slot.guid) ? 1 : (m_vote.no.count(slot.guid) ? 0 : -1);
            char buf[256];
            snprintf(buf, sizeof(buf), "PZ;%d;%u;%u;%c;%s;%u;%u;%u;%u;%d;%d",
                m_paused ? 1 : 0, left, (m_resumeMs + 999) / 1000, kind,
                m_vote.active ? m_vote.initiator.c_str() : "", yes, no, need, (m_vote.msLeft + 999) / 1000, mine,
                IsRunning() ? 1 : 0);
            HdSendAddon(pPlayer, buf);
        }
}
