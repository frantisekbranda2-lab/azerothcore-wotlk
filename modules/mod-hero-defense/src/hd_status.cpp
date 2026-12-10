/*
 * Hero Defense - hlaseni stavu herniho serveru (viz hd_status.h).
 */

#include "hd_compat.h"
#include "hd_game.h"
#include "hd_lobby.h"
#include "hd_status.h"

#include "GameTime.h"
#include "WorldSessionMgr.h"

#include <mutex>
#include <set>

using namespace HeroDefense;

namespace
{
    uint32 const STATUS_EVERY_MS = 10000;

    // Hry vznikaji a zanikaji s hradem instance, mapy se mohou aktualizovat ve vice vlaknech.
    std::mutex g_gamesMutex;
    std::set<HdGame const*> g_games;
    // Prvni zapis hned po startu, at stranka nevidi server po restartu 10 s jako vypnuty.
    uint32 g_timer = STATUS_EVERY_MS;
}

void HdStatus::Register(HdGame const* pGame)
{
    std::lock_guard<std::mutex> guard(g_gamesMutex);
    g_games.insert(pGame);
}

void HdStatus::Unregister(HdGame const* pGame)
{
    std::lock_guard<std::mutex> guard(g_gamesMutex);
    g_games.erase(pGame);
}

void HdStatus::Update(uint32 diff)
{
    g_timer += diff;
    if (g_timer < STATUS_EVERY_MS)
        return;
    g_timer = 0;

    uint32 running = 0;
    {
        std::lock_guard<std::mutex> guard(g_gamesMutex);
        for (HdGame const* pGame : g_games)
            if (pGame->IsRunning())
                ++running;
    }
    CharacterDatabase.Execute("REPLACE INTO `hd_server_status` (`id`, `updated`, `uptime`, `sessions`, `players`, "
        "`lobbies`, `games`) VALUES (1, NOW(), {}, {}, {}, {}, {})",
        uint32(GameTime::GetUptime().count()), sWorldSessionMgr->GetActiveSessionCount(),
        sWorldSessionMgr->GetPlayerCount(), HdLobby::Count(), running);
}
