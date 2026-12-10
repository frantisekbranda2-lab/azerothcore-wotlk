/*
 * Hero Defense - hacky jadra (HeroDefense_*, nastavuje AddSC_hero_defense v hero_defense.cpp): duch hrdiny,
 * teleport a frakce, obchodnici a Cerny trh, prikazy addonu, vyvojarske okno, data pro menu klienta.
 */

#include "hd_compat.h"
#include "Chat.h"
#include "hd_feedback.h"
#include "hd_game.h"
#include "hd_lobby.h"
#include "hd_wiki.h"
#include "hd_enemy.h"
#include "hd_talent.h"
#include "hd_spellbook.h"
#include "hd_items.h"
#include "hd_log.h"
#include "hero_defense_internal.h"

using namespace HeroDefense;

// Uvolneni ducha u hradu: misto hrbitova sveta (vanilla Spirit Healer) hrbitov za hradem.
// Hrdina v bezici hre tam ozije po HD_HERO_RESPAWN_MS sam (HdGame::UpdateDeadHeroes), kdo ve hre
// neni (lobby), ozije hned.
bool HdRepop(Player* pPlayer)
{
    Creature* pCastle = GetClosestCreatureWithEntry(pPlayer, NPC_HD_CASTLE, HD_HUD_RANGE);
    HdGame* pGame = pCastle ? GetCastleGame(pCastle) : nullptr;
    if (!pGame)
        return false;
    if (!pGame->IsRunning() || !pGame->IsJoined(pPlayer->GetGUID()))
    {
        pPlayer->ResurrectPlayer(1.0f);
        pPlayer->SpawnCorpseBones();
        pPlayer->SetHealth(pPlayer->GetMaxHealth());
        pPlayer->SetPower(pPlayer->getPowerType(), pPlayer->GetMaxPower(pPlayer->getPowerType()));
    }
    HdPoint const p = pGame->SpiritPoint(HD_SPIRIT_RESPAWN_DIST);
    pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, HdNormalizeAngle(pCastle->GetOrientation() + HD_SPIRIT_ANGLE + M_PI_F));
    return true;
}

// Padly hrdina v bezici hre se jako duch neuvolni: ozije na konci kola ve sve arene.
bool HdBlockRepop(Player* pPlayer)
{
    HdGame* pGame = HdGameNear(pPlayer);
    if (!pGame || !pGame->IsRunning() || !pGame->IsJoined(pPlayer->GetGUID()))
        return false;
    HdNotice(pPlayer, "Ozijes na konci kola ve sve arene.", 'X');
    return true;
}

// Svet jen v oblasti hry (HD_REGION_*): jinam se hrac (ani GM) nepresune, server tam data map nema.
// Obdelnik oblasti zasahuje i do sousednich zon, proto rozhoduje zona cile podle dat mapy.
bool HdTeleportAllowed(Player const* pPlayer, uint32 mapId, float x, float y, float z)
{
    bool allowed = (mapId == HD_REGION_MAP || mapId == HD_INSTANCE_MAP) && x >= HD_REGION_MIN_X && x <= HD_REGION_MAX_X
        && y >= HD_REGION_MIN_Y && y <= HD_REGION_MAX_Y;
    uint32 zone = 0;
    if (allowed)
    {
        // AzerothCore zna zonu jen u nahraneho kusu mapy: nejdriv ho nahrat. Neznama zona (0) nevadi,
        // rozhodne obdelnik oblasti.
        // Zonu urcuje teren, ktery ma mapa instance stejny jako mapa 1: ptat se zakladni mapy
        // oblasti (instance se vytvari az pro hrace).
        if (Map* pMap = sMapMgr->CreateBaseMap(HD_REGION_MAP))
        {
            pMap->LoadGrid(x, y);
            zone = pMap->GetZoneId(PHASEMASK_NORMAL, x, y, z);
        }
        allowed = !zone || zone == HD_REGION_ZONE;
    }
    if (!allowed)
        HdLogInfo("HeroDefense: presun %s na mapu %u (%.0f, %.0f, %.0f) zamitnut, je mimo oblast hry (zona %u)",
            pPlayer ? pPlayer->GetName().c_str() : "?", mapId, x, y, z, zone);
    return allowed;
}

// Vsichni hraci jedne sablony frakce: spojenci bez ohledu na Alianci a Hordu (HD_PLAYER_FACTION).
uint32 HdPlayerFaction(Player const* /*pPlayer*/)
{
    return HD_PLAYER_FACTION;
}

// ---- vyvojarske okno (addon Dev.lua, /hdcheat) --------------------------------------------------
// Vse, co meli strazce, Testeri a obchodnici pro test itemu, jen pro vyvojare: ucet s GM pravy
// (account set gmlevel JMENO 3 a vic). Hraci bez nich okno neotevrou a server prikazy odmitne.

static bool HdIsDeveloper(Player* pPlayer)
{
    return pPlayer && pPlayer->GetSession() && pPlayer->GetSession()->GetSecurity() >= SEC_GAMEMASTER;
}

// Obchodnik pro test itemu jen pro vyvojare (jadro: ItemHandler.cpp SendListInventory,
// Player::BuyItemFromVendor), ostatni obchodnici beze zmeny.
bool HdVendorAllowed(Player* pPlayer, Creature* pVendor)
{
    if (!pVendor || pVendor->GetEntry() < NPC_HD_TEST_VENDOR_FIRST || pVendor->GetEntry() >= NPC_HD_TEST_VENDOR_FIRST + HD_TEST_VENDORS)
        return true;
    return HdIsDeveloper(pPlayer);
}

// Cerny trh (obchodnik v arene, changelog 77): nabidku a nakup vyridi hra hradu, u ktereho stoji.
static HdGame* HdMarketGame(Creature* pVendor)
{
    if (!pVendor || pVendor->GetEntry() != NPC_HD_BLACK_MARKET)
        return nullptr;
    return HdGameNear(pVendor);
}

bool HdMarketList(Player* pPlayer, Creature* pVendor)
{
    if (!pVendor || pVendor->GetEntry() != NPC_HD_BLACK_MARKET)
        return false;
    if (HdGame* pGame = HdMarketGame(pVendor))
        pGame->MarketList(pPlayer, pVendor);
    return true;
}

bool HdMarketBuy(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot)
{
    if (!pVendor || pVendor->GetEntry() != NPC_HD_BLACK_MARKET)
        return false;
    if (HdGame* pGame = HdMarketGame(pVendor))
        pGame->MarketBuy(pPlayer, pVendor, item, bag, slot);
    else
        pPlayer->SendBuyError(BUY_ERR_CANT_FIND_ITEM, pVendor, item, 0);
    return true;
}

// Posledni obchodnik vyvolany kazdym vyvojarem (novy nahradi stary).
static std::map<ObjectGuid, ObjectGuid> s_devVendors;

static void HdDevCommand(Player* pPlayer, Creature* pCastle, HdGame* pGame, std::string const& cmd)
{
    if (!HdIsDeveloper(pPlayer))
    {
        HdNotice(pPlayer, "Vyvojarske okno je jen pro GM ucet.", 'X');
        return;
    }
    auto arg = [&cmd](size_t at) { return uint32(std::strtoul(cmd.c_str() + at, nullptr, 10)); };
    if (cmd == "open")
        HdSendAddonTo(pPlayer, "DV;open");
    else if (cmd == "wave")
        pGame->StartWave();
    else if (cmd == "boss")
        pGame->StartBossRun();
    else if (cmd == "reset")
    {
        pGame->StopWave();
        pGame->InitCastle();    // plne HP hradu
    }
    else if (cmd == "end")
        // Zkousky: ukonci rozehranou hru, at se muze pripojit jina postava. Vysledek se nezapisuje
        // do zebricku ani do exportu balancu.
        pGame->EndGame("ukonceno vyvojarem", false);
    else if (cmd == "bounds")
        pGame->ToggleBounds();
    else if (cmd == "demolish")
        pGame->DemolishTowers();
    else if (cmd.compare(0, 7, "arenas;") == 0)
    {
        if (pGame->IsRunning())
            HdNotice(pPlayer, "Pocet aren jde menit jen mimo hru.", 'X');
        else
            pGame->SetActiveArenas(uint8(std::min<uint32>(arg(7), HD_ARENA_COUNT)));
    }
    else if (cmd == "next")
        pGame->CheatNextWave();
    else if (cmd == "kill")
        pGame->CheatKillWave();
    else if (cmd == "castle")
        pGame->CheatCastleLow();
    else if (cmd == "stress")
        pGame->CheatStressTest();
    else if (cmd == "shapes")
        pGame->CheatTelegraphDemo(pPlayer);
    else if (cmd.compare(0, 5, "jump;") == 0)
        pGame->CheatJumpToWave(arg(5));
    else if (cmd == "lvl;1" || cmd == "lvl;5")
        CheatLevelUp(pPlayer, arg(4));
    else if (cmd == "gold")
        pPlayer->ModifyMoney(1000000);
    else if (cmd.compare(0, 6, "build;") == 0)
    {
        // Zkouska stavby bez klikani (tools/vyvoj/zkouska.sh): kouzlo stavby linie na misto 5 yd
        // pred vyvojarem, stejnou cestou jako z klienta (Spell.dbc nosic -> hd_spells.cpp -> hd_tower).
        uint32 const line = arg(6);
        if (line < HD_LINE_COUNT)
        {
            float const o = pPlayer->GetOrientation();
            SpellCastResult const result = pPlayer->CastSpell(pPlayer->GetPositionX() + 5.0f * cos(o),
                pPlayer->GetPositionY() + 5.0f * sin(o), pPlayer->GetPositionZ(), HD_LINES[line].spell, false);
            HdLogInfo("HeroDefense: DEV build linie %u (kouzlo %u, %s): vysledek seslani %u.", line,
                HD_LINES[line].spell, HD_LINES[line].name, uint32(result));
        }
    }
    else if (cmd == "luck")
        HdSpellbook::CheatLuck(pPlayer, 25);
    else if (cmd == "tp;castle")
    {
        // Pred hrad (strana Game mastera), celem k hradu.
        float const o = pCastle->GetOrientation();
        float const d = HD_KEEPER_DIST + 4.0f;
        pPlayer->NearTeleportTo(pCastle->GetPositionX() + d * cos(o), pCastle->GetPositionY() + d * sin(o),
            pCastle->GetPositionZ() + 0.5f, HdNormalizeAngle(o + M_PI_F));
    }
    else if (cmd == "tp;arena")
    {
        // K vychodu vlastni areny (mimo hru k prvni obsazovane), celem do ni.
        uint8 const own = pGame->GetPlayerArena(pPlayer->GetGUID());
        HdArena* pArena = own != HD_ARENA_NONE ? pGame->GetArena(own) : &pGame->GetFirstArena();
        if (pArena)
        {
            HdPoint const p = pArena->CellToWorld(HdGrid::ExitCell());
            pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, pArena->GetDirection());
        }
    }
    else if (cmd.compare(0, 7, "vendor;") == 0)
    {
        // Obchodnik druhu itemu (helmy ... legendary) kousek pred vyvojarem na 3 minuty, obchod se
        // otevre sam, az ho klient zna. Obchodovat s nim smi jen vyvojar (HdVendorAllowed).
        uint32 const kind = arg(7);
        if (kind >= HD_TEST_VENDORS)
            return;
        auto itr = s_devVendors.find(pPlayer->GetGUID());
        if (itr != s_devVendors.end())
            if (Creature* pOld = pPlayer->GetMap()->GetCreature(itr->second))
                pOld->DespawnOrUnsummon();
        float const o = pPlayer->GetOrientation();
        Creature* pVendor = pCastle->SummonCreature(NPC_HD_TEST_VENDOR_FIRST + kind,
            pPlayer->GetPositionX() + 2.5f * cos(o), pPlayer->GetPositionY() + 2.5f * sin(o), pPlayer->GetPositionZ(),
            HdNormalizeAngle(o + M_PI_F), TEMPSUMMON_TIMED_DESPAWN, 3 * MINUTE * IN_MILLISECONDS);
        if (!pVendor)
            return;
        s_devVendors[pPlayer->GetGUID()] = pVendor->GetGUID();
        if (hd_castle_keeperAI* pAI = dynamic_cast<hd_castle_keeperAI*>(pVendor->AI()))
        {
            pAI->m_castleGuid = pCastle->GetGUID();
            pAI->m_openFor = pPlayer->GetGUID();
            pAI->m_openTimer = 700;
        }
    }
}

/*######
## Prikazy addonu: lobby u hradu SendAddonMessage("HD", "join"|"leave"|"start") a panel
## veze "I", "U;entry", "X" (HdGame::HandleAddon).
## Jadro je preda sem (ChatHandler.cpp, HeroDefense_AddonCommand) misto do party.
######*/
void HdAddonCommand(Player* pPlayer, std::string const& text)
{
    // Okno talentu (Talents.lua) se pta i mimo hrad (po prihlaseni, s levelem).
    if (text == "talents")
    {
        // Kazdy hrac ma od prihlaseni stejne nastroje: bez rasy stavby by nemel kouzla vezi
        // (lista jednotek prazdna). Vychozi Human, zmenit jde u hradu (rozhovor, Rasa stavby).
        if (GetBuildRace(pPlayer) == HD_RACE_COUNT)
            SetBuildRace(pPlayer, 0);
        HdTalents::SendDefinitions(pPlayer);
        HdTalents::SendState(pPlayer);
        return;
    }
    // Uceni talentu kdykoli a kdekoli; na zacatku a konci hry se talenty smazou (ResetHero, EndGame).
    if (text.compare(0, 7, "talent;") == 0)
    {
        if (char const* error = HdTalents::Learn(pPlayer, uint32(atoi(text.c_str() + 7))))
            HdNotice(pPlayer, error, 'X');
        HdTalents::SendState(pPlayer);
        return;
    }

    // Knizky kouzel (hd_spellbook.h): vyber karty a znovu poslat otevrenou nabidku.
    if (text.compare(0, 2, "P;") == 0)
    {
        HdSpellbook::Pick(pPlayer, uint32(atoi(text.c_str() + 2)));
        return;
    }
    if (text == "K")
    {
        HdSpellbook::Resend(pPlayer);
        return;
    }
    // Prehodit otevrenou nabidku karet kouzel (stoji nabiti, changelog 120).
    if (text == "R")
    {
        HdSpellbook::Reroll(pPlayer);
        return;
    }
    // Lobby (hd_lobby.h): pozvanky a zadosti o vstup vyrizene ze hry, odchod z lobby.
    if (text.compare(0, 3, "LB;") == 0)
    {
        HdLobby::HandleGame(pPlayer, text.substr(3));
        return;
    }
    // Encyklopedie (hd_wiki.h): seznam zalozky a detail polozky.
    if (text.compare(0, 2, "W;") == 0)
    {
        HdWiki::HandleGame(pPlayer, text.substr(2));
        return;
    }
    // Feedback z beta testovani (hd_feedback.h): text po kusech, na konci se ulozi do databaze.
    if (text.compare(0, 3, "FB;") == 0)
    {
        HdFeedback::HandleGame(pPlayer, text.substr(3));
        return;
    }
    // Centralni log (hd_log.h): chyby a pady klienta do HeroDefense.log na serveru.
    if (text.compare(0, 4, "LOG;") == 0)
    {
        HdLogFromClient(pPlayer, text.substr(4));
        return;
    }

    Creature* pCastle = GetClosestCreatureWithEntry(pPlayer, NPC_HD_CASTLE, HD_HUD_RANGE);
    HdGame* pGame = pCastle ? GetCastleGame(pCastle) : nullptr;
    if (!pGame)
    {
        HdNotice(pPlayer, "Lobby je u hradu.", 'X');
        return;
    }

    // Vyvojarske okno (Dev.lua): jen GM ucet, HdDevCommand.
    if (text.compare(0, 4, "DEV;") == 0)
    {
        HdDevCommand(pPlayer, pCastle, pGame, text.substr(4));
        return;
    }

    char const* error = nullptr;
    if (text == "join")
        error = pGame->Join(pPlayer);
    else if (text == "leave")
        error = pGame->Leave(pPlayer);
    else if (text == "start")
    {
        // Jediny pripojeny hrac spousti sam, vice hracu o startu hlasuje (changelog 70).
        error = pGame->ProposeStart(pPlayer);
    }
    else if (text == "end")
        error = pGame->ProposeEnd(pPlayer);     // ukonceni hry: tlacitko na liste hradu, hlasovani
    else if (text == "invest")
        error = pGame->Invest(pPlayer);     // Pokladnice: dalsi uroven prijmu (tlacitko pod goldy)
    else if (text == "MF")
        error = pGame->MarketRefresh(pPlayer);  // Cerny trh: nova nabidka za goldy (tlacitko v okne obchodu)
    else if (text == "BK" || text.compare(0, 3, "BD;") == 0 || text.compare(0, 3, "BW;") == 0)
        error = pGame->BankCommand(pPlayer, text);  // spolecna banka (Bank.lua)
    else
        pGame->HandleAddon(pPlayer, text); // panel veze: I, U;entry, X (HERO_DEFENSE_TOWERS.md)
    if (error)
        HdNotice(pPlayer, error, 'X');
}

/*######
## Data pro menu (vyber hrdiny, zebricek): hned za seznamem postav (CharacterHandler.cpp,
## HeroDefense_CharEnum) radky textu v SMSG_DBLOOKUP. Klient Benilla z nich udela Lua
## udalost HD_GLUE_DATA, cte je core/glue/HeroDefenseGlue/HdSelect.lua.
##   B                                            zacatek (menu smaze stara data)
##   H;jmeno;her;vyher;bossu;nejvyssi vlna;zabiti;dmg hrdina;dmg veze;pruniky   hrdina uctu
##   R;poradi;jmeno;class;her;vyher;nejvyssi vlna                              zebricek (top 10)
##   LV;1                                         server umi lobby (hd_lobby.h, HdLobby.lua)
##   E                                            konec
## Zdroj: zebricek v databazi characters (hd_game, hd_game_player; HdGame::SaveResult).
######*/

static void HdSendGlueLine(WorldSession* pSession, std::string const& text)
{
    WorldPacket data(SMSG_DBLOOKUP, text.size() + 1);
    data << text;
    pSession->SendPacket(&data);
}

void HdCharEnum(WorldSession* pSession)
{
    HdSendGlueLine(pSession, "B");
    char buf[256];

    // Statistiky hrdinu tohoto uctu. Vyhra = zabity boss.
    if (QueryResult result = HdCharPQuery(
        "SELECT c.`name`, COUNT(*), SUM(g.`result` = 'vyhra'), MAX(g.`waves`), SUM(p.`kills`), "
        "SUM(p.`hero_damage`), SUM(p.`tower_damage`), SUM(p.`leaks`) "
        "FROM `characters` c JOIN `hd_game_player` p ON p.`player_guid` = c.`guid` "
        "JOIN `hd_game` g ON g.`id` = p.`game_id` WHERE c.`account` = %u GROUP BY c.`guid`, c.`name`",
        pSession->GetAccountId()))
    {
        do
        {
            Field* f = result->Fetch();
            uint32 const wins = f[2].Get<uint32>();
            snprintf(buf, sizeof(buf), "H;%s;%u;%u;%u;%u;%u;%u;%u;%u", f[0].Get<std::string>().c_str(), f[1].Get<uint32>(), wins,
                wins, f[3].Get<uint32>(), f[4].Get<uint32>(), f[5].Get<uint32>(), f[6].Get<uint32>(), f[7].Get<uint32>());
            HdSendGlueLine(pSession, buf);
        } while (result->NextRow());
    }

    // Zebricek: nejvic vyher, pak nejvyssi vlna, pak min her.
    if (QueryResult result = CharacterDatabase.Query(
        "SELECT c.`name`, c.`class`, COUNT(*) AS her, SUM(g.`result` = 'vyhra') AS vyher, MAX(g.`waves`) AS vlna "
        "FROM `hd_game_player` p JOIN `hd_game` g ON g.`id` = p.`game_id` "
        "JOIN `characters` c ON c.`guid` = p.`player_guid` "
        "GROUP BY p.`player_guid`, c.`name`, c.`class` ORDER BY vyher DESC, vlna DESC, her ASC LIMIT 10"))
    {
        uint32 rank = 0;
        do
        {
            Field* f = result->Fetch();
            snprintf(buf, sizeof(buf), "R;%u;%s;%u;%u;%u;%u", ++rank, f[0].Get<std::string>().c_str(), f[1].Get<uint32>(),
                f[2].Get<uint32>(), f[3].Get<uint32>(), f[4].Get<uint32>());
            HdSendGlueLine(pSession, buf);
        } while (result->NextRow());
    }

    // Server umi lobby (hd_lobby.h): menu se smi ptat prikazem LB;S.
    HdSendGlueLine(pSession, "LV;1");
    HdSendGlueLine(pSession, "E");
}
