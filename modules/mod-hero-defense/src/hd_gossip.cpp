/*
 * Hero Defense - rozhovory NPC u hradu: strazce (ladici volby), Game master (pripojeni, start hry, rasa stavby,
 * zebricek), Tester (cheaty) a Knihovnik, a Vyvolavace elit v arene. Registrace v hero_defense.cpp
 * (AddSC_hero_defense).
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

using namespace HeroDefense;

enum
{
    // Volby v rozhovoru
    HD_ACTION_START_WAVE    = GOSSIP_ACTION_INFO_DEF + 1,
    HD_ACTION_TOGGLE_WALL   = GOSSIP_ACTION_INFO_DEF + 2,
    HD_ACTION_RESET         = GOSSIP_ACTION_INFO_DEF + 3,
    HD_ACTION_TOGGLE_BOUNDS = GOSSIP_ACTION_INFO_DEF + 4,
    HD_ACTION_BOSS_RUN      = GOSSIP_ACTION_INFO_DEF + 5,
    HD_ACTION_ARENA_MENU    = GOSSIP_ACTION_INFO_DEF + 6,   // otevre podmenu poctu aren
    HD_ACTION_MAIN_MENU     = GOSSIP_ACTION_INFO_DEF + 7,   // zpet do hlavni nabidky
    HD_ACTION_ARENAS_0      = GOSSIP_ACTION_INFO_DEF + 10,  // + pocet aren (0 az 8)
    HD_ACTION_ARENAS_MAX    = HD_ACTION_ARENAS_0 + HD_ARENA_COUNT,
    HD_ACTION_RACE_MENU     = GOSSIP_ACTION_INFO_DEF + 30,  // otevre podmenu rasy stavby
    HD_ACTION_RACE_0        = GOSSIP_ACTION_INFO_DEF + 31,  // + rasa (HdBuildRace)
    HD_ACTION_DEMOLISH      = GOSSIP_ACTION_INFO_DEF + 40,

    // Game master
    HD_ACTION_JOIN          = GOSSIP_ACTION_INFO_DEF + 50,
    HD_ACTION_LEAVE         = GOSSIP_ACTION_INFO_DEF + 51,
    HD_ACTION_START_GAME    = GOSSIP_ACTION_INFO_DEF + 52,
    HD_ACTION_END_GAME      = GOSSIP_ACTION_INFO_DEF + 53,
    HD_ACTION_LEADERBOARD   = GOSSIP_ACTION_INFO_DEF + 54,
    HD_ACTION_GM_MAIN       = GOSSIP_ACTION_INFO_DEF + 55,  // zpet do hlavni nabidky Game mastera
    HD_ACTION_GM_INFO       = GOSSIP_ACTION_INFO_DEF + 56,  // jen informacni radek

    // Tester
    HD_ACTION_TELEPORT      = GOSSIP_ACTION_INFO_DEF + 60,
    HD_ACTION_TRAINER       = GOSSIP_ACTION_INFO_DEF + 61,  // Tester: obchod s knizkami kouzel jako Knihovnik
    // Tester: cheaty pro testy
    HD_ACTION_CHEAT_MENU    = GOSSIP_ACTION_INFO_DEF + 70,  // otevre podmenu cheatu
    HD_ACTION_CHEAT_LEVEL1  = GOSSIP_ACTION_INFO_DEF + 71,
    HD_ACTION_CHEAT_LEVEL5  = GOSSIP_ACTION_INFO_DEF + 72,
    HD_ACTION_CHEAT_GOLD    = GOSSIP_ACTION_INFO_DEF + 73,
    HD_ACTION_CHEAT_NEXT    = GOSSIP_ACTION_INFO_DEF + 74,
    HD_ACTION_CHEAT_KILL    = GOSSIP_ACTION_INFO_DEF + 75,
    HD_ACTION_CHEAT_CASTLE  = GOSSIP_ACTION_INFO_DEF + 76,
    HD_ACTION_CHEAT_STRESS  = GOSSIP_ACTION_INFO_DEF + 77,
    HD_ACTION_CHEAT_BOOKS   = GOSSIP_ACTION_INFO_DEF + 78,
    HD_ACTION_CHEAT_LUCK    = GOSSIP_ACTION_INFO_DEF + 79,
    HD_ACTION_CHEAT_SHAPES  = GOSSIP_ACTION_INFO_DEF + 80,  // ukazka varovani na zemi
    HD_ACTION_CHEAT_JUMP    = GOSSIP_ACTION_INFO_DEF + 81,  // otevre podmenu skoku na vlnu (+1, +2 dalsi stranky)
    HD_ACTION_CHEAT_JUMP_LAST = GOSSIP_ACTION_INFO_DEF + 83,
    // Vyvolavac elit
    HD_ACTION_CHAMPION_INFO = GOSSIP_ACTION_INFO_DEF + 90,  // jen informacni radek
    HD_ACTION_CHAMPION_CALL = GOSSIP_ACTION_INFO_DEF + 91,
    HD_ACTION_CHEAT_WAVE_0  = GOSSIP_ACTION_INFO_DEF + 100, // + cislo vlny (skok na vlnu)
    HD_ACTION_CHEAT_WAVE_MAX = HD_ACTION_CHEAT_WAVE_0 + 60
};

// Jmena zakladnich vezi rasy: "Guard Tower, Spire, ...". The Venture Co. ma vlastniho jen Skretiho
// trhace, ostatni jednotky se losuji az pri vyberu.
static std::string RaceTowerNames(uint8 race)
{
    if (race == HD_RACE_VENTURE)
        return std::string("z kazde role jedna nahodna jednotka ostatnich ras a ") + HD_LINES[HD_LINE_VENTURE].name;
    std::string names;
    for (uint8 i = 0; i < HD_LINES_PER_RACE; ++i)
        names += std::string(i ? ", " : "") + HD_LINES[race * HD_LINES_PER_RACE + i].name;
    return names;
}

// Rasa stavby hrace podle toho, ktera kouzla vezi zna; HD_RACE_COUNT = zadna. The Venture Co. se pozna
// podle Skretiho trhace (ma i kouzla linii jinych ras, proto se zkousi jako prvni).
uint8 GetBuildRace(Player* pPlayer)
{
    if (pPlayer->HasSpell(HD_LINES[HD_LINE_VENTURE].spell))
        return HD_RACE_VENTURE;
    for (uint8 race = 0; race < HD_RACE_VENTURE; ++race)
        if (pPlayer->HasSpell(HD_LINES[race * HD_LINES_PER_RACE].spell))
            return race;
    return HD_RACE_COUNT;
}

// Nauci hrace kouzla vezi vybrane rasy a ostatni mu vezme. The Venture Co.: Skreti trhac a
// HD_VENTURE_RANDOM_LINES nahodnych linii ostatnich ras, pri kazdem vyberu jine. Z kazde role (strelec,
// kouzelnik, zblizka, tank, lecitel, oblehaci stroj) jedna, at ma hrac vzdy cim branit i lecit.
void SetBuildRace(Player* pPlayer, uint8 race)
{
    if (race >= HD_RACE_COUNT)
        return;
    std::vector<uint8> lines;
    if (race == HD_RACE_VENTURE)
    {
        std::vector<uint8> pool;
        for (uint8 i = 0; i < HD_LINE_VENTURE; ++i)
            pool.push_back(i);
        auto take = [&](std::vector<uint8> const& from)
        {
            uint8 const line = from[urand(0, uint32(from.size()) - 1)];
            lines.push_back(line);
            pool.erase(std::find(pool.begin(), pool.end(), line));
        };
        // Role linii zna hra (hd_unit_role). Bez hry v dosahu nebo bez roli v tabulce se losuje naslepo.
        HdGame* pGame = HdGameNear(pPlayer);
        for (uint8 role = HD_UR_RANGED; role < HD_UR_COUNT && lines.size() < HD_VENTURE_RANDOM_LINES; ++role)
        {
            std::vector<uint8> ofRole;
            for (uint8 line : pool)
                if (pGame && pGame->LineRole(line) == role)
                    ofRole.push_back(line);
            if (!ofRole.empty())
                take(ofRole);
        }
        // Zbytek (role, ktera v datech chybi) nahodne ze vsech zbylych linii.
        while (lines.size() < HD_VENTURE_RANDOM_LINES && !pool.empty())
            take(pool);
        lines.push_back(HD_LINE_VENTURE);
    }
    else
        for (uint8 i = 0; i < HD_LINES_PER_RACE; ++i)
            lines.push_back(uint8(race * HD_LINES_PER_RACE + i));

    std::string names;
    for (uint8 i = 0; i < HD_LINE_COUNT; ++i)
    {
        uint32 const spell = HD_LINES[i].spell;
        bool const wanted = std::find(lines.begin(), lines.end(), i) != lines.end();
        if (wanted)
            names += std::string(names.empty() ? "" : ", ") + HD_LINES[i].name;
        if (wanted && !pPlayer->HasSpell(spell))
            pPlayer->learnSpell(spell);
        else if (!wanted && pPlayer->HasSpell(spell))
            HdUnlearnSpell(pPlayer, spell);
    }
    // Veze stavi kouzlem jako vyvolana NPC, vychozi limit serveru je 100.

    HdNotice(pPlayer, std::string("Stavis za rasu ") + HD_RACE_NAMES[race] + ": " + names
        + ". Veze jsou v liste vezi a ve spellbooku.");
}

// Polozky hlavni nabidky strazce (bez odeslani: Tester je sklada s Game masterem).
void AddMainItems_hd_castle_keeper(Player* pPlayer, Creature* pCreature)
{
    HdGame* pGame = GetKeeperGame(pCreature);
    std::string const arenas = "Pocet aren (aktivnich: " + std::to_string(pGame ? pGame->GetActiveArenas() : 0) + ")";

    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Spustit vlnu", GOSSIP_SENDER_MAIN, HD_ACTION_START_WAVE);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Spustit boss kolo (test)", GOSSIP_SENDER_MAIN, HD_ACTION_BOSS_RUN);
#if HD_TOWER_MAZE  // testovaci zed statickych vezi (hd_defs.h)
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Testovaci zed zapnout / vypnout", GOSSIP_SENDER_MAIN, HD_ACTION_TOGGLE_WALL);
#endif
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Zrusit vlnu a obnovit hrad", GOSSIP_SENDER_MAIN, HD_ACTION_RESET);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Rohy aren zobrazit / skryt", GOSSIP_SENDER_MAIN, HD_ACTION_TOGGLE_BOUNDS);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Odstranit vsechny jednotky", GOSSIP_SENDER_MAIN, HD_ACTION_DEMOLISH);
    // Pocet aren se behem hry ridi poctem hracu.
    if (!pGame || !pGame->IsRunning())
        AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, arenas.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_ARENA_MENU);
}

void SendMainMenu_hd_castle_keeper(Player* pPlayer, Creature* pCreature)
{
    AddMainItems_hd_castle_keeper(pPlayer, pCreature);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

void SendArenaMenu_hd_castle_keeper(Player* pPlayer, Creature* pCreature)
{
    HdGame* pGame = GetKeeperGame(pCreature);
    bool const anyActive = pGame && pGame->GetActiveArenas() > 0;

    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "1 arena", GOSSIP_SENDER_MAIN, HD_ACTION_ARENAS_0 + 1);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "4 areny", GOSSIP_SENDER_MAIN, HD_ACTION_ARENAS_0 + 4);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Vsech 8 aren", GOSSIP_SENDER_MAIN, HD_ACTION_ARENAS_MAX);
    if (anyActive)
        AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Vypnout vsechny areny", GOSSIP_SENDER_MAIN, HD_ACTION_ARENAS_0);
    else
        AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Zapnout vsechny areny", GOSSIP_SENDER_MAIN, HD_ACTION_ARENAS_MAX);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, "Zpet", GOSSIP_SENDER_MAIN, HD_ACTION_MAIN_MENU);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

bool GossipHello_hd_castle_keeper(Player* pPlayer, Creature* pCreature)
{
    SendMainMenu_hd_castle_keeper(pPlayer, pCreature);
    return true;
}

// Spirit Healer u hrbitova: standardni rozhovor Spirit Healera WoW (menu 83 "Return me to life.",
// potvrzeni a oziveni dela jadro: SMSG_SPIRIT_HEALER_CONFIRM, WorldSession::SendSpiritResurrect), bez
// nemoci z oziveni (hd_core_bridge.cpp). Mrtvy hrdina v bezici hre jim neozije, ozije na konci kola
// ve sve arene (stejne jako kdyz se chce uvolnit, HdBlockRepop).
bool GossipHello_hd_spirit_healer(Player* pPlayer, Creature* pCreature)
{
    if (!pPlayer->IsAlive())
    {
        HdGame* pGame = GetKeeperGame(pCreature);
        if (pGame && pGame->IsRunning() && pGame->IsJoined(pPlayer->GetGUID()))
        {
            HdNotice(pPlayer, "Ozijes na konci kola ve sve arene.", 'X');
            CloseGossipMenuFor(pPlayer);
            return true;
        }
    }
    return false;   // rozhovor podle menu NPC (jadro)
}

bool GossipSelect_hd_castle_keeper(Player* pPlayer, Creature* pCreature, uint32 /*uiSender*/, uint32 uiAction)
{
    // Prechody mezi nabidkami: rozhovor zustava otevreny.
    if (uiAction == HD_ACTION_ARENA_MENU)
    {
        SendArenaMenu_hd_castle_keeper(pPlayer, pCreature);
        return true;
    }
    if (uiAction == HD_ACTION_MAIN_MENU)
    {
        SendMainMenu_hd_castle_keeper(pPlayer, pCreature);
        return true;
    }

    CloseGossipMenuFor(pPlayer);

    HdGame* pGame = GetKeeperGame(pCreature);
    if (!pGame)
        return true;

    switch (uiAction)
    {
        case HD_ACTION_START_WAVE:
            pGame->StartWave();
            break;
#if HD_TOWER_MAZE
        case HD_ACTION_TOGGLE_WALL:
            pGame->ToggleWall();
            break;
#endif
        case HD_ACTION_RESET:
            pGame->StopWave();
            pGame->InitCastle(); // plne HP hradu
            break;
        case HD_ACTION_BOSS_RUN:
            pGame->StartBossRun();
            break;
        case HD_ACTION_TOGGLE_BOUNDS:
            pGame->ToggleBounds();
            break;
        case HD_ACTION_DEMOLISH:
            pGame->DemolishTowers();
            break;
        default:
            if (uiAction >= HD_ACTION_ARENAS_0 && uiAction <= HD_ACTION_ARENAS_MAX && !pGame->IsRunning())
                pGame->SetActiveArenas(uint8(uiAction - HD_ACTION_ARENAS_0));
            break;
    }
    return true;
}

/*######
## hd_game_master - hraci: pripojeni, hra, rasa stavby, zebricek
######*/

// Polozky hlavni nabidky Game mastera (bez odeslani: Tester je sklada se strazcem).
void AddMainItems_hd_game_master(Player* pPlayer, Creature* pCreature)
{
    HdGame* pGame = GetKeeperGame(pCreature);
    uint8 const race = GetBuildRace(pPlayer);
    std::string const build = std::string("Stavba vezi (rasa: ") + (race < HD_RACE_COUNT ? HD_RACE_NAMES[race] : "nevybrana") + ")";

    if (pGame)
    {
        size_t const players = pGame->GetPlayers().size();
        if (pGame->IsRunning())
        {
            uint8 const arena = pGame->GetPlayerArena(pPlayer->GetGUID());
            std::string const info = "Hra bezi: hracu " + std::to_string(players) + ", vln " + std::to_string(pGame->GetWaves())
                + (arena != HD_ARENA_NONE ? ", tvoje arena " + std::to_string(arena + 1) : ", nehrajes");
            AddGossipItemFor(pPlayer, GOSSIP_ICON_DOT, info.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_GM_INFO);
            AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Ukoncit hru", GOSSIP_SENDER_MAIN, HD_ACTION_END_GAME);
        }
        else
        {
            std::string names;
            for (HdPlayerSlot const& slot : pGame->GetPlayers())
                names += (names.empty() ? "" : ", ") + slot.name;
            std::string const info = "Lobby: hracu " + std::to_string(players) + (names.empty() ? "" : " (" + names + ")");
            AddGossipItemFor(pPlayer, GOSSIP_ICON_DOT, info.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_GM_INFO);
            if (pGame->IsJoined(pPlayer->GetGUID()))
                AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Odejit ze hry", GOSSIP_SENDER_MAIN, HD_ACTION_LEAVE);
            else
                AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Pripojit se do hry", GOSSIP_SENDER_MAIN, HD_ACTION_JOIN);
            if (players)
                AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Spustit hru", GOSSIP_SENDER_MAIN, HD_ACTION_START_GAME);
        }
    }
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, build.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_RACE_MENU);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Zebricek", GOSSIP_SENDER_MAIN, HD_ACTION_LEADERBOARD);
}

void SendMainMenu_hd_game_master(Player* pPlayer, Creature* pCreature)
{
    AddMainItems_hd_game_master(pPlayer, pCreature);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

void SendRaceMenu_hd_game_master(Player* pPlayer, Creature* pCreature)
{
    for (uint8 race = 0; race < HD_RACE_COUNT; ++race)
    {
        std::string const item = std::string(HD_RACE_NAMES[race]) + ": " + RaceTowerNames(race);
        AddGossipItemFor(pPlayer, GOSSIP_ICON_TRAINER, item.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_RACE_0 + race);
    }
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, "Zpet", GOSSIP_SENDER_MAIN, HD_ACTION_GM_MAIN);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

// Zebricek z databaze characters do chatu hrace: nejlepsi hry a nejlepsi hraci.
void ShowLeaderboard(Player* pPlayer)
{
    QueryResult games = HdCharPQuery(
        "SELECT `id`, `players`, `waves`, `result`, `ended_at` FROM `hd_game` "
        "ORDER BY `waves` DESC, `players` DESC, `id` ASC LIMIT 5");
    QueryResult players = HdCharPQuery(
        "SELECT `player_name`, SUM(`kills`), SUM(`leaks`), COUNT(*) FROM `hd_game_player` "
        "GROUP BY `player_guid`, `player_name` ORDER BY SUM(`kills`) DESC LIMIT 5");

    HdSysText(pPlayer, "--- Zebricek Hero Defense: nejlepsi hry ---");
    if (!games)
        HdSysText(pPlayer, "Zatim zadna dohrana hra.");
    else
    {
        int rank = 1;
        do
        {
            Field* f = games->Fetch();
            HdSysMsg(pPlayer, "%d. hra #%u: %u vln, %u hracu, %s (%s)", rank++, f[0].Get<uint32>(), f[2].Get<uint32>(),
                f[1].Get<uint32>(), f[3].Get<std::string>().c_str(), f[4].Get<std::string>().c_str());
        } while (games->NextRow());
    }

    HdSysText(pPlayer, "--- Nejlepsi hraci (zabiti celkem) ---");
    if (!players)
        HdSysText(pPlayer, "Zatim zadny hrac.");
    else
    {
        int rank = 1;
        do
        {
            Field* f = players->Fetch();
            HdSysMsg(pPlayer, "%d. %s: %u zabiti, %u proniku k hradu, her %u", rank++, f[0].Get<std::string>().c_str(),
                f[1].Get<uint32>(), f[2].Get<uint32>(), f[3].Get<uint32>());
        } while (players->NextRow());
    }
}

bool GossipHello_hd_game_master(Player* pPlayer, Creature* pCreature)
{
    SendMainMenu_hd_game_master(pPlayer, pCreature);
    return true;
}

bool GossipSelect_hd_game_master(Player* pPlayer, Creature* pCreature, uint32 /*uiSender*/, uint32 uiAction)
{
    // Prechody mezi nabidkami a informacni radky: rozhovor zustava otevreny.
    if (uiAction == HD_ACTION_GM_MAIN || uiAction == HD_ACTION_GM_INFO)
    {
        SendMainMenu_hd_game_master(pPlayer, pCreature);
        return true;
    }
    if (uiAction == HD_ACTION_RACE_MENU)
    {
        SendRaceMenu_hd_game_master(pPlayer, pCreature);
        return true;
    }

    CloseGossipMenuFor(pPlayer);

    // Rasa stavby a zebricek jsou vec hrace, ne hry: plati i bez hradu.
    if (uiAction >= HD_ACTION_RACE_0 && uiAction < HD_ACTION_RACE_0 + HD_RACE_COUNT)
    {
        SetBuildRace(pPlayer, uint8(uiAction - HD_ACTION_RACE_0));
        return true;
    }
    if (uiAction == HD_ACTION_LEADERBOARD)
    {
        ShowLeaderboard(pPlayer);
        return true;
    }

    HdGame* pGame = GetKeeperGame(pCreature);
    if (!pGame)
        return true;

    char const* error = nullptr;
    switch (uiAction)
    {
        case HD_ACTION_JOIN:
            error = pGame->Join(pPlayer);
            break;
        case HD_ACTION_LEAVE:
            error = pGame->Leave(pPlayer);
            break;
        case HD_ACTION_START_GAME:
            error = pGame->StartGame();
            break;
        case HD_ACTION_END_GAME:
            pGame->EndGame("ukonceno");
            break;
    }
    if (error)
        HdNotice(pPlayer, error, 'X');
    return true;
}

/*######
## hd_tester - vse ze strazce i Game mastera v jednom + teleport mezi hradem a arenou
######*/

void SendMainMenu_hd_tester(Player* pPlayer, Creature* pCreature)
{
    hd_castle_keeperAI* pAI = dynamic_cast<hd_castle_keeperAI*>(pCreature->AI());
    bool const atArena = pAI && pAI->m_atArena;
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TAXI, atArena ? "Teleport k hradu" : "Teleport k arene 4",
        GOSSIP_SENDER_MAIN, HD_ACTION_TELEPORT);
    // Obchod s knizkami pryc (16. 11. 2026): test itemu maji obchodnici za hradem.
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, "Cheaty (level, goldy, vlny)...", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_MENU);
    AddMainItems_hd_game_master(pPlayer, pCreature);
    AddMainItems_hd_castle_keeper(pPlayer, pCreature);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

void SendCheatMenu_hd_tester(Player* pPlayer, Creature* pCreature)
{
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "+1 level", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_LEVEL1);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "+5 levelu", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_LEVEL5);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_MONEY_BAG, "+100 goldu", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_GOLD);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Poslat dalsi vlnu hned", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_NEXT);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Skoc na vlnu...", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_JUMP);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "Ukazka varovani na zemi (u me)", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_SHAPES);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Zabit soucasnou vlnu (boss = vyhra)", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_KILL);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Hrad na 1 HP (test prohry)", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_CASTLE);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, "Zatezovy test: 8 aren plnych vezi + 35 nepratel v kazde", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_STRESS);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_CHAT, "+25 stesti (knizky, do konce hry)", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_LUCK);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, "Zpet", GOSSIP_SENDER_MAIN, HD_ACTION_MAIN_MENU);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

// Skok na vlnu: bossove (10, 20, 30) a vlny s novou vlastnosti nepratel (hero_defense_waves.sql).
// Vlna, ktera v hd_wave neni, se jen ohlasi. Po strankach (nejvic 9 radku): s 18 radky se podmenu
// v klientu neotevrelo (test 16. 11.), 12 radku Cheatu jde.
void SendJumpMenu_hd_tester(Player* pPlayer, Creature* pCreature, uint32 page)
{
    static struct { uint32 page, wave; char const* what; } const waves[] = {
        { 0, 5, "" }, { 0, 6, "assassini" }, { 0, 10, "boss Velky kodo" }, { 0, 11, "lecitele" },
        { 0, 14, "minibossove" }, { 0, 15, "stitonosi" }, { 0, 16, "hejno" },
        { 1, 17, "regenerace, assassini" }, { 1, 18, "minibossove, rozpad" }, { 1, 19, "zurivost" },
        { 1, 20, "boss Fel Reaver" }, { 1, 21, "lecitele a stitonosi" }, { 1, 22, "zurivost, assassini" },
        { 1, 25, "kryptovi lordi" },
        { 2, 26, "kontrolni mix" }, { 2, 27, "hejno, assassini" }, { 2, 28, "minibossove" },
        { 2, 29, "vyber ze vseho, kolos" }, { 2, 30, "boss Sindragosa" } };
    for (auto const& w : waves)
    {
        if (w.page != page)
            continue;
        std::string text = "Vlna " + std::to_string(w.wave);
        if (*w.what)
            text += std::string(" (") + w.what + ")";
        AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, text.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_WAVE_0 + w.wave);
    }
    if (page < 2)
        AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, "Dalsi vlny...", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_JUMP + 1 + page);
    AddGossipItemFor(pPlayer, GOSSIP_ICON_TALK, "Zpet", GOSSIP_SENDER_MAIN, HD_ACTION_CHEAT_MENU);
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

// Level nahoru jako prikaz .levelup: talenty pro novy level a XP od nuly.
void CheatLevelUp(Player* pPlayer, uint32 levels)
{
    uint32 const maxLevel = sWorld->getIntConfig(CONFIG_MAX_PLAYER_LEVEL);
    uint32 const level = std::min(maxLevel, pPlayer->GetLevel() + levels);
    if (level == pPlayer->GetLevel())
        return;
    pPlayer->GiveLevel(level);
    pPlayer->InitTalentForLevel();
    pPlayer->SetUInt32Value(PLAYER_XP, 0);
}

bool GossipHello_hd_tester(Player* pPlayer, Creature* pCreature)
{
    SendMainMenu_hd_tester(pPlayer, pCreature);
    return true;
}

bool GossipSelect_hd_tester(Player* pPlayer, Creature* pCreature, uint32 uiSender, uint32 uiAction)
{
    // Navrat z podnabidek obou NPC a informacni radky: zpet do nabidky Testera.
    if (uiAction == HD_ACTION_MAIN_MENU || uiAction == HD_ACTION_GM_MAIN || uiAction == HD_ACTION_GM_INFO)
    {
        SendMainMenu_hd_tester(pPlayer, pCreature);
        return true;
    }

    if (uiAction >= HD_ACTION_CHEAT_JUMP && uiAction <= HD_ACTION_CHEAT_JUMP_LAST)
    {
        SendJumpMenu_hd_tester(pPlayer, pCreature, uiAction - HD_ACTION_CHEAT_JUMP);
        return true;
    }
    if (uiAction > HD_ACTION_CHEAT_WAVE_0 && uiAction <= HD_ACTION_CHEAT_WAVE_MAX)
    {
        CloseGossipMenuFor(pPlayer);
        if (HdGame* pGame = GetKeeperGame(pCreature))
            pGame->CheatJumpToWave(uiAction - HD_ACTION_CHEAT_WAVE_0);
        return true;
    }
    if (uiAction >= HD_ACTION_CHEAT_MENU && uiAction <= HD_ACTION_CHEAT_SHAPES)
    {
        HdGame* pGame = GetKeeperGame(pCreature);
        switch (uiAction)
        {
            case HD_ACTION_CHEAT_LEVEL1: CheatLevelUp(pPlayer, 1); break;
            case HD_ACTION_CHEAT_LEVEL5: CheatLevelUp(pPlayer, 5); break;
            case HD_ACTION_CHEAT_GOLD:   pPlayer->ModifyMoney(1000000); break;
            case HD_ACTION_CHEAT_NEXT:   if (pGame) pGame->CheatNextWave(); break;
            case HD_ACTION_CHEAT_KILL:   if (pGame) pGame->CheatKillWave(); break;
            case HD_ACTION_CHEAT_CASTLE: if (pGame) pGame->CheatCastleLow(); break;
            case HD_ACTION_CHEAT_STRESS: if (pGame) pGame->CheatStressTest(); break;
            case HD_ACTION_CHEAT_BOOKS:
                for (uint32 i = 0; i < HD_BOOK_CATEGORIES; ++i)
                    pPlayer->AddItem(ITEM_HD_BOOK_FIRST + i, 1);
                break;
            case HD_ACTION_CHEAT_LUCK:   HdSpellbook::CheatLuck(pPlayer, 25); break;
            case HD_ACTION_CHEAT_SHAPES: if (pGame) pGame->CheatTelegraphDemo(pPlayer); break;
            default: break;
        }
        // Menu zustava otevrene, at jde cheat klikat opakovane.
        SendCheatMenu_hd_tester(pPlayer, pCreature);
        return true;
    }

    if (uiAction == HD_ACTION_TRAINER)
    {
        CloseGossipMenuFor(pPlayer);
        pPlayer->GetSession()->SendListInventory(pCreature->GetGUID());
        return true;
    }

    if (uiAction == HD_ACTION_TELEPORT)
    {
        CloseGossipMenuFor(pPlayer);
        hd_castle_keeperAI* pAI = dynamic_cast<hd_castle_keeperAI*>(pCreature->AI());
        Creature* pCastle = pAI ? pAI->GetCastle() : nullptr;
        hd_castleAI* pCastleAI = pCastle ? dynamic_cast<hd_castleAI*>(pCastle->AI()) : nullptr;
        Creature* pOther = pCastleAI ? pCastleAI->GetOtherTester(pCreature) : nullptr;
        if (!pOther)
            return true;
        // Kousek pred druheho Testera, celem k nemu.
        float const o = pOther->GetOrientation();
        pPlayer->NearTeleportTo(pOther->GetPositionX() + 3.0f * cos(o), pOther->GetPositionY() + 3.0f * sin(o),
                                pOther->GetPositionZ() + 0.5f, HdNormalizeAngle(o + M_PI_F));
        return true;
    }

    // Volby Game mastera (pripojeni, hra, rasa, zebricek), ostatni jsou strazce.
    bool const gameMaster = (uiAction >= HD_ACTION_JOIN && uiAction <= HD_ACTION_LEADERBOARD)
        || uiAction == HD_ACTION_RACE_MENU
        || (uiAction >= HD_ACTION_RACE_0 && uiAction < HD_ACTION_RACE_0 + HD_RACE_COUNT);
    return gameMaster ? GossipSelect_hd_game_master(pPlayer, pCreature, uiSender, uiAction)
                      : GossipSelect_hd_castle_keeper(pPlayer, pCreature, uiSender, uiAction);
}

/*######
## hd_spell_master - uci kouzla povolani hrace do jeho levelu (zdarma)
######*/

// Seznam kouzel je trainer sablona z hero_defense_spell_master.sql (vsechna kouzla trenu
// vsech povolani). Hrac vidi jen kouzla sveho povolani a rasy, vyssi rank az s levelem.
bool GossipHello_hd_spell_master(Player* pPlayer, Creature* pCreature)
{
    pPlayer->GetSession()->SendTrainerList(pCreature);
    return true;
}

/*######
## hd_champion_caller - Vyvolavac elit v arene: elita do pristi vlny (HdGame::CallChampion)
######*/

// Nasobek z procent do textu: 200 -> "2x", 150 -> "1,5x".
static std::string TimesText(uint32 pct)
{
    std::string text = std::to_string(pct / 100);
    if (pct % 100)
        text += "," + std::to_string(pct % 100 / 10);

    return text + "x";
}

static void SendMenu_hd_champion_caller(Player* pPlayer, Creature* pCreature)
{
    if (HdGame* pGame = HdGameNear(pCreature))
    {
        HdConfig const& config = pGame->Config();
        std::string const info = "Elita (od vlny " + std::to_string(config.championFromWave)
            + "): jeden nahodny nepritel pristi vlny ma " + TimesText(config.championHealthPct) + " zivoty a "
            + TimesText(config.championDamagePct) + " poskozeni. Da " + TimesText(config.championRewardPct)
            + " goldy a XP a v arene z nej vzdy padne kus vybavy.";
        AddGossipItemFor(pPlayer, GOSSIP_ICON_DOT, info.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_CHAMPION_INFO);
        // Proc to ted nejde, nebo volba se jmenem vlny, do ktere elita prijde.
        std::string const error = pGame->CanCallChampion(pPlayer, pCreature);
        if (!error.empty())
            AddGossipItemFor(pPlayer, GOSSIP_ICON_DOT, error.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_CHAMPION_INFO);
        else
        {
            HdWaveInfo const* wave = pGame->ChampionWave();
            std::string const call = "Zavolat elitu do vlny " + std::to_string(wave->wave) + " (" + wave->name + ")";
            AddGossipItemFor(pPlayer, GOSSIP_ICON_BATTLE, call.c_str(), GOSSIP_SENDER_MAIN, HD_ACTION_CHAMPION_CALL);
        }
    }
    SendGossipMenuFor(pPlayer, DEFAULT_GOSSIP_MESSAGE, pCreature->GetGUID());
}

bool GossipHello_hd_champion_caller(Player* pPlayer, Creature* pCreature)
{
    SendMenu_hd_champion_caller(pPlayer, pCreature);
    return true;
}

bool GossipSelect_hd_champion_caller(Player* pPlayer, Creature* pCreature, uint32 /*uiSender*/, uint32 uiAction)
{
    // Informacni radek: rozhovor zustava otevreny.
    if (uiAction != HD_ACTION_CHAMPION_CALL)
    {
        SendMenu_hd_champion_caller(pPlayer, pCreature);
        return true;
    }

    CloseGossipMenuFor(pPlayer);
    HdGame* pGame = HdGameNear(pCreature);
    std::string const error = pGame ? pGame->CallChampion(pPlayer, pCreature) : std::string();
    if (!error.empty())
        HdNotice(pPlayer, error, 'X');

    return true;
}
