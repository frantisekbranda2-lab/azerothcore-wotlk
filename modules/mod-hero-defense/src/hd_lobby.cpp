/*
 * Hero Defense: lobby v menu a instance her (popis a protokol v hd_lobby.h).
 *
 * Stav lobby je jen v pameti serveru a meni se jen z vlakna sveta: prikazy z menu prichazeji
 * v CMSG_DBLOOKUP (zpracovani PROCESS_THREADUNSAFE), prikazy ze hry se odkladaji do fronty a
 * vyridi je Update. Vazby postav na instance drzi jadro (InstanceSaveMgr); lobby si pamatuje
 * jen cislo sve instance a postavy, ktere na ni svazalo.
 */

#include "hd_compat.h"
#include "hd_defs.h"
#include "hd_game.h"
#include "hd_lobby.h"

#include "AccountMgr.h"
#include "CharacterCache.h"
#include "InstanceSaveMgr.h"
#include "WorldSessionMgr.h"

#include <algorithm>
#include <mutex>
#include <set>

using namespace HeroDefense;

namespace
{
    // Jak dlouho po odpojeni zustava ucet clenem lobby (obnoveni stranky, kratky vypadek).
    time_t const LOBBY_OFFLINE_GRACE = 60;
    uint32 const LOBBY_UPDATE_MS = 1000;
    // Strop radku jednoho seznamu ve stavu pro menu.
    size_t const LOBBY_LIST_MAX = 300;
    size_t const LOBBY_NOTICES_MAX = 5;
    // Strop pratel jednoho uctu a radku jednoho seznamu posilaneho do hry (radky addonu).
    size_t const LOBBY_FRIENDS_MAX = 100;
    size_t const LOBBY_GAME_LIST_MAX = 100;

    // Misto, kde hrdina v instanci zacina (stejne jako playercreateinfo, hd_29_mapa_instance.sql).
    float const LOBBY_START_X = -6180.0f;
    float const LOBBY_START_Y = -3728.0f;
    float const LOBBY_START_Z = -58.75f;
    float const LOBBY_START_O = 1.5708f;

    struct Account
    {
        std::string name;               // jmeno uctu
        uint32 lobby = 0;
        std::string hero;               // hrdina vybrany v menu nebo ve hre
        uint8 heroClass = 0;
        time_t offlineSince = 0;        // 0 = online
        std::vector<std::string> notices;
    };

    struct Lobby
    {
        uint32 id = 0;
        uint32 leader = 0;
        std::vector<uint32> members;    // v poradi prichodu, vedeni prechazi na dalsiho
        std::set<uint32> invited;
        std::vector<uint32> requests;
        uint32 instanceId = 0;          // 0 = instance jeste neni
        std::set<ObjectGuid> bound;     // postavy svazane s instanci
    };

    std::map<uint32, Account> g_accounts;
    std::map<uint32, Lobby> g_lobbies;
    uint32 g_nextLobby = 1;
    uint32 g_timer = 0;
    // Instance zaniklych lobby: zrusi se, az v nich nikdo neni.
    std::vector<uint32> g_resetQueue;

    // Pratele uctu: ucet -> (ucet pritele -> jeho jmeno). Tabulka hd_friends databaze postav,
    // nacte se cela pri prvnim pouziti.
    std::map<uint32, std::map<uint32, std::string>> g_friends;
    bool g_friendsLoaded = false;

    // Prikazy ze hry (vlakno mapy) cekaji na Update (vlakno sveta).
    std::mutex g_queueMutex;
    std::vector<std::pair<uint32, std::string>> g_queue;

    std::string Clean(std::string text)
    {
        for (char& c : text)
            if (c == ';' || c == ':' || c == '\n' || c == '\r' || c == '\t' || c == '|')
                c = '_';
        return text;
    }

    bool SameName(std::string const& a, std::string const& b)
    {
        return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(),
            [](char x, char y) { return std::tolower(uint8(x)) == std::tolower(uint8(y)); });
    }

    Account& Acc(uint32 accountId)
    {
        auto it = g_accounts.find(accountId);
        if (it != g_accounts.end())
            return it->second;
        Account& account = g_accounts[accountId];
        std::string name;
        if (AccountMgr::GetName(accountId, name))
            account.name = Clean(name);
        else
            account.name = "ucet" + std::to_string(accountId);
        return account;
    }

    WorldSession* SessionOf(uint32 accountId)
    {
        return sWorldSessionMgr->FindSession(accountId);
    }

    Player* PlayerOf(uint32 accountId)
    {
        WorldSession* pSession = SessionOf(accountId);
        Player* pPlayer = pSession ? pSession->GetPlayer() : nullptr;
        return pPlayer && pPlayer->IsInWorld() ? pPlayer : nullptr;
    }

    // 0 odpojen, 1 v menu, 2 ve hre.
    uint32 StateOf(uint32 accountId)
    {
        WorldSession* pSession = SessionOf(accountId);
        if (!pSession)
            return 0;
        return pSession->GetPlayer() ? 2 : 1;
    }

    Lobby* FindLobby(uint32 lobbyId)
    {
        auto it = g_lobbies.find(lobbyId);
        return it == g_lobbies.end() ? nullptr : &it->second;
    }

    // Ucet online podle jmena, 0 = neni.
    uint32 FindOnline(std::string const& name)
    {
        for (auto const& [accountId, account] : g_accounts)
            if (SameName(account.name, name) && SessionOf(accountId))
                return accountId;
        return 0;
    }

    std::map<uint32, std::string> const& FriendsOf(uint32 accountId)
    {
        if (!g_friendsLoaded)
        {
            g_friendsLoaded = true;
            if (QueryResult result = CharacterDatabase.Query("SELECT `account`, `friend`, `friend_name` FROM `hd_friends`"))
            {
                do
                {
                    Field* pFields = result->Fetch();
                    g_friends[pFields[0].Get<uint32>()][pFields[1].Get<uint32>()] = Clean(pFields[2].Get<std::string>());
                } while (result->NextRow());
            }
        }
        return g_friends[accountId];
    }

    bool IsFriend(uint32 accountId, uint32 other)
    {
        return FriendsOf(accountId).count(other) != 0;
    }

    // Hlaska uctu: ve hre hned do banneru, v menu s pristim stavem.
    void Notice(uint32 accountId, std::string const& text)
    {
        if (Player* pPlayer = PlayerOf(accountId))
        {
            HdNotice(pPlayer, text, 'W');
            return;
        }
        Account& account = Acc(accountId);
        if (account.notices.size() < LOBBY_NOTICES_MAX)
            account.notices.push_back(text);
    }

    void NoticeLobby(Lobby const& lobby, std::string const& text, uint32 except = 0)
    {
        for (uint32 const member : lobby.members)
            if (member != except)
                Notice(member, text);
    }

    // Hrac ve hre odejde do menu (jako po odhlaseni): jeho postava uz do te instance nepatri.
    void ToMenu(uint32 accountId)
    {
        WorldSession* pSession = SessionOf(accountId);
        if (pSession && pSession->GetPlayer())
            pSession->SetLogoutStartTime(1);    // odhlaseni v pristim Update spojeni, bez 20 s cekani
    }

    // Jadro smaze zaznam instance, kdyz na ni neni svazana zadna postava a mapa nebezi: lobby si
    // pak pri pristim vstupu vyrobi novou.
    void RefreshInstance(Lobby& lobby)
    {
        if (lobby.instanceId && !sInstanceSaveMgr->GetInstanceSave(lobby.instanceId))
        {
            lobby.instanceId = 0;
            lobby.bound.clear();
        }
    }

    void Unbind(ObjectGuid guid)
    {
        sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(guid);
        if (sInstanceSaveMgr->PlayerGetBoundInstance(guid, HD_INSTANCE_MAP, DUNGEON_DIFFICULTY_NORMAL))
            sInstanceSaveMgr->PlayerUnbindInstance(guid, HD_INSTANCE_MAP, DUNGEON_DIFFICULTY_NORMAL, true,
                ObjectAccessor::FindConnectedPlayer(guid));
    }

    InstanceSave* EnsureSave(Lobby& lobby)
    {
        RefreshInstance(lobby);
        if (lobby.instanceId)
            return sInstanceSaveMgr->GetInstanceSave(lobby.instanceId);
        uint32 const instanceId = sMapMgr->GenerateInstanceId();
        InstanceSave* pSave = sInstanceSaveMgr->AddInstanceSave(HD_INSTANCE_MAP, instanceId, DUNGEON_DIFFICULTY_NORMAL);
        if (!pSave)
        {
            HdLogErr("HeroDefense lobby %u: instanci mapy %u se nepodarilo zalozit.", lobby.id, HD_INSTANCE_MAP);
            return nullptr;
        }
        lobby.instanceId = instanceId;
        lobby.bound.clear();
        HdLogInfo("HeroDefense lobby %u: nova instance %u.", lobby.id, instanceId);
        return pSave;
    }

    // Svaze postavu natrvalo s instanci lobby; jadro ji pak pri vstupu na mapu posadi tam.
    void Bind(Lobby& lobby, ObjectGuid guid)
    {
        InstanceSave* pSave = EnsureSave(lobby);
        if (!pSave)
            return;
        sInstanceSaveMgr->PlayerCreateBoundInstancesMaps(guid);
        InstancePlayerBind* pBind = sInstanceSaveMgr->PlayerGetBoundInstance(guid, HD_INSTANCE_MAP, DUNGEON_DIFFICULTY_NORMAL);
        if (pBind && pBind->save != pSave)
        {
            // Vazba z drivejsiho lobby (i z doby pred restartem serveru).
            Unbind(guid);
            for (auto& [id, other] : g_lobbies)
                if (other.bound.erase(guid))
                    RefreshInstance(other);
            pBind = nullptr;
            // Zaznam nasi instance drzi jen vazby: kdyby mezitim zanikl, zalozi se znovu.
            pSave = EnsureSave(lobby);
            if (!pSave)
                return;
        }
        if (!pBind || !pBind->perm)
            sInstanceSaveMgr->PlayerBindToInstance(guid, pSave, true, ObjectAccessor::FindConnectedPlayer(guid));
        lobby.bound.insert(guid);
    }

    void Destroy(uint32 lobbyId)
    {
        Lobby* pLobby = FindLobby(lobbyId);
        if (!pLobby)
            return;
        uint32 const instanceId = pLobby->instanceId;
        std::set<ObjectGuid> const bound = pLobby->bound;
        HdLogInfo("HeroDefense lobby %u: zaniklo (instance %u).", lobbyId, instanceId);
        g_lobbies.erase(lobbyId);
        for (ObjectGuid const& guid : bound)
            Unbind(guid);
        if (instanceId)
            g_resetQueue.push_back(instanceId);
    }

    // Vyradi ucet z lobby. toMenu: hrace ve hre posle do menu.
    void Remove(uint32 lobbyId, uint32 accountId, bool toMenu)
    {
        Lobby* pLobby = FindLobby(lobbyId);
        if (!pLobby)
            return;
        Lobby& lobby = *pLobby;
        lobby.members.erase(std::remove(lobby.members.begin(), lobby.members.end(), accountId), lobby.members.end());
        Account& account = Acc(accountId);
        if (account.lobby == lobbyId)
            account.lobby = 0;
        if (toMenu)
            ToMenu(accountId);

        // Postavy uctu uz do instance nepatri.
        std::vector<ObjectGuid> gone;
        for (ObjectGuid const& guid : lobby.bound)
        {
            CharacterCacheEntry const* pEntry = sCharacterCache->GetCharacterCacheByGuid(guid);
            if (!pEntry || pEntry->AccountId == accountId)
                gone.push_back(guid);
        }
        if (lobby.members.empty())
        {
            Destroy(lobbyId);
            return;
        }
        for (ObjectGuid const& guid : gone)
        {
            lobby.bound.erase(guid);
            Unbind(guid);
        }
        RefreshInstance(lobby);

        if (lobby.leader == accountId)
        {
            lobby.leader = lobby.members.front();
            for (uint32 const member : lobby.members)
                if (SessionOf(member))
                {
                    lobby.leader = member;
                    break;
                }
            Notice(lobby.leader, "Vedes lobby.");
        }
        NoticeLobby(lobby, account.name + " odesel z lobby.");
    }

    Lobby& Create(uint32 accountId)
    {
        Account& account = Acc(accountId);
        if (account.lobby)
            Remove(account.lobby, accountId, true);
        uint32 const id = g_nextLobby++;
        Lobby& lobby = g_lobbies[id];
        lobby.id = id;
        lobby.leader = accountId;
        lobby.members.push_back(accountId);
        account.lobby = id;
        HdLogInfo("HeroDefense lobby %u: zalozil ucet %u.", id, accountId);
        return lobby;
    }

    // Zadosti a pozvanky uctu jinde po vstupu do lobby nebo odpojeni konci.
    void DropPending(uint32 accountId)
    {
        for (auto& [id, lobby] : g_lobbies)
        {
            lobby.invited.erase(accountId);
            lobby.requests.erase(std::remove(lobby.requests.begin(), lobby.requests.end(), accountId), lobby.requests.end());
        }
    }

    void Join(uint32 lobbyId, uint32 accountId)
    {
        Account& account = Acc(accountId);
        if (account.lobby == lobbyId)
            return;
        if (account.lobby)
            Remove(account.lobby, accountId, false);
        // Kdo je ve hre, je v instanci sveho dosavadniho lobby: do nove vstoupi z menu.
        ToMenu(accountId);
        Lobby* pLobby = FindLobby(lobbyId);
        if (!pLobby)
            return;
        DropPending(accountId);
        NoticeLobby(*pLobby, account.name + " vstoupil do lobby.");
        pLobby->members.push_back(accountId);
        account.lobby = lobbyId;
    }

    void PushInvite(Lobby const& lobby, uint32 accountId)
    {
        if (Player* pPlayer = PlayerOf(accountId))
            HdSendAddonTo(pPlayer, "LBI;" + std::to_string(lobby.id) + ";" + Acc(lobby.leader).name);
    }

    void PushRequest(Lobby const& lobby, uint32 accountId)
    {
        if (Player* pPlayer = PlayerOf(lobby.leader))
        {
            Account const& account = Acc(accountId);
            HdSendAddonTo(pPlayer, "LBQ;" + account.name + ";" + account.hero);
        }
    }

    void Invite(Lobby& lobby, uint32 accountId)
    {
        if (!lobby.invited.insert(accountId).second)
            return;
        lobby.requests.erase(std::remove(lobby.requests.begin(), lobby.requests.end(), accountId), lobby.requests.end());
        PushInvite(lobby, accountId);
    }

    void Execute(uint32 accountId, std::string const& command)
    {
        if (command.empty())
            return;
        char const op = command[0];
        std::string const arg = command.size() > 2 && command[1] == ';' ? command.substr(2) : std::string();
        Account& me = Acc(accountId);
        Lobby* pMine = me.lobby ? FindLobby(me.lobby) : nullptr;

        switch (op)
        {
            case 'N':
                if (!pMine)
                    Create(accountId);
                break;
            case 'I':
            {
                uint32 const target = FindOnline(arg);
                if (!target || target == accountId)
                {
                    Notice(accountId, "Hrac neni online.");
                    break;
                }
                Lobby& lobby = pMine ? *pMine : Create(accountId);
                if (std::find(lobby.members.begin(), lobby.members.end(), target) != lobby.members.end())
                    break;
                Invite(lobby, target);
                break;
            }
            case 'A':
            {
                Lobby* pLobby = FindLobby(uint32(atoi(arg.c_str())));
                if (!pLobby || !pLobby->invited.count(accountId))
                {
                    Notice(accountId, "Pozvanka uz neplati.");
                    break;
                }
                Join(pLobby->id, accountId);
                break;
            }
            case 'D':
                if (Lobby* pLobby = FindLobby(uint32(atoi(arg.c_str()))))
                    if (pLobby->invited.erase(accountId))
                        Notice(pLobby->leader, me.name + " odmitl pozvanku.");
                break;
            case 'J':
            {
                Lobby* pLobby = FindLobby(uint32(atoi(arg.c_str())));
                if (!pLobby || pLobby == pMine)
                    break;
                if (pLobby->invited.count(accountId))
                {
                    Join(pLobby->id, accountId);
                    break;
                }
                if (std::find(pLobby->requests.begin(), pLobby->requests.end(), accountId) == pLobby->requests.end())
                {
                    pLobby->requests.push_back(accountId);
                    PushRequest(*pLobby, accountId);
                }
                break;
            }
            case 'Y':
            case 'X':
            {
                if (!pMine || pMine->leader != accountId)
                    break;
                uint32 target = 0;
                for (uint32 const request : pMine->requests)
                    if (SameName(Acc(request).name, arg))
                        target = request;
                if (!target)
                    break;
                pMine->requests.erase(std::remove(pMine->requests.begin(), pMine->requests.end(), target), pMine->requests.end());
                if (op == 'X')
                {
                    Notice(target, me.name + " zamitl zadost o vstup do lobby.");
                    break;
                }
                // Zadatel mezitim hraje jinde: misto vytrzeni ze hry dostane pozvanku.
                if (PlayerOf(target))
                    Invite(*pMine, target);
                else if (SessionOf(target))
                    Join(pMine->id, target);
                break;
            }
            case 'K':
            {
                if (!pMine || pMine->leader != accountId)
                    break;
                for (uint32 const member : pMine->members)
                    if (member != accountId && SameName(Acc(member).name, arg))
                    {
                        Notice(member, me.name + " te vyradil z lobby.");
                        Remove(pMine->id, member, true);
                        break;
                    }
                break;
            }
            case 'L':
                if (pMine)
                    Remove(pMine->id, accountId, true);
                break;
            case 'H':
            {
                CharacterCacheEntry const* pEntry = sCharacterCache->GetCharacterCacheByName(arg);
                if (pEntry && pEntry->AccountId == accountId)
                {
                    me.hero = pEntry->Name;
                    me.heroClass = pEntry->Class;
                }
                break;
            }
            case 'F':
            {
                FriendsOf(accountId);
                std::map<uint32, std::string>& friends = g_friends[accountId];
                uint32 target = FindOnline(arg);
                if (!target)
                    target = AccountMgr::GetId(arg);
                std::string name;
                if (!target || target == accountId || !AccountMgr::GetName(target, name))
                {
                    Notice(accountId, "Takovy ucet neni.");
                    break;
                }
                if (friends.count(target))
                    break;
                if (friends.size() >= LOBBY_FRIENDS_MAX)
                {
                    Notice(accountId, "Seznam pratel je plny.");
                    break;
                }
                name = Clean(name);
                friends[target] = name;
                std::string escaped = name;
                CharacterDatabase.EscapeString(escaped);
                CharacterDatabase.Execute("REPLACE INTO `hd_friends` (`account`, `friend`, `friend_name`) VALUES ({}, {}, '{}')",
                    accountId, target, escaped);
                Notice(accountId, name + " je v pratelich.");
                break;
            }
            case 'U':
            {
                FriendsOf(accountId);
                std::map<uint32, std::string>& friends = g_friends[accountId];
                for (auto it = friends.begin(); it != friends.end(); ++it)
                    if (SameName(it->second, arg))
                    {
                        CharacterDatabase.Execute("DELETE FROM `hd_friends` WHERE `account` = {} AND `friend` = {}", accountId, it->first);
                        Notice(accountId, it->second + " uz neni v pratelich.");
                        friends.erase(it);
                        break;
                    }
                break;
            }
            default:
                break;
        }
    }

    void Line(WorldSession* pSession, std::string const& text)
    {
        WorldPacket data(SMSG_DBLOOKUP, text.size() + 1);
        data << text;
        pSession->SendPacket(&data);
    }

    std::string MemberFields(uint32 accountId)
    {
        Account const& account = Acc(accountId);
        return account.name + ";" + account.hero + ";" + std::to_string(uint32(account.heroClass));
    }

    void SendState(WorldSession* pSession)
    {
        uint32 const accountId = pSession->GetAccountId();
        Account& me = Acc(accountId);
        Lobby* pMine = me.lobby ? FindLobby(me.lobby) : nullptr;

        Line(pSession, "LB");
        if (pMine)
        {
            uint32 playing = 0;
            for (uint32 const member : pMine->members)
                if (StateOf(member) == 2)
                    ++playing;
            Line(pSession, "LS;" + std::to_string(pMine->id) + ";" + Acc(pMine->leader).name + ";"
                + (pMine->leader == accountId ? "1" : "0") + ";" + std::to_string(playing));
            for (uint32 const member : pMine->members)
                Line(pSession, "LM;" + MemberFields(member) + ";" + std::to_string(StateOf(member)));
            if (pMine->leader == accountId)
                for (uint32 const request : pMine->requests)
                    Line(pSession, "LQ;" + MemberFields(request));
        }
        else
            Line(pSession, "LS;0;;0;0");

        size_t count = 0;
        for (auto const& [id, lobby] : g_lobbies)
        {
            if (lobby.invited.count(accountId))
                Line(pSession, "LI;" + std::to_string(id) + ";" + Acc(lobby.leader).name + ";" + std::to_string(lobby.members.size()));
            if (++count > LOBBY_LIST_MAX)
                continue;
            char const* mark = "0";
            if (lobby.invited.count(accountId))
                mark = "2";
            else if (std::find(lobby.requests.begin(), lobby.requests.end(), accountId) != lobby.requests.end())
                mark = "1";
            Line(pSession, "LL;" + std::to_string(id) + ";" + Acc(lobby.leader).name + ";" + std::to_string(lobby.members.size()) + ";" + mark);
        }

        count = 0;
        for (auto const& [id, pOther] : sWorldSessionMgr->GetAllSessions())
        {
            if (!pOther || id == accountId)
                continue;
            if (++count > LOBBY_LIST_MAX)
                break;
            Account const& other = Acc(id);
            Line(pSession, "LO;" + MemberFields(id) + ";" + std::to_string(other.lobby) + ";" + std::to_string(StateOf(id)) + ";"
                + (pMine && pMine->invited.count(id) ? "1" : "0") + ";" + (IsFriend(accountId, id) ? "1" : "0"));
        }

        for (std::string const& notice : me.notices)
            Line(pSession, "LN;" + Clean(notice));
        me.notices.clear();
        Line(pSession, "LE");
    }
}

namespace
{
    // Seznamy pro okno Hraci ve hre (addon Social.lua), odpoved na prikazy S, I, F a U ze hry.
    void SendGameState(Player* pPlayer)
    {
        uint32 const accountId = pPlayer->GetSession()->GetAccountId();
        Account& me = Acc(accountId);
        Lobby* pMine = me.lobby ? FindLobby(me.lobby) : nullptr;

        HdSendAddonTo(pPlayer, "LBB;" + std::to_string(me.lobby));
        size_t count = 0;
        for (auto const& [id, pOther] : sWorldSessionMgr->GetAllSessions())
        {
            if (!pOther || id == accountId)
                continue;
            if (++count > LOBBY_GAME_LIST_MAX)
                break;
            Account const& other = Acc(id);
            HdSendAddonTo(pPlayer, "LBO;" + MemberFields(id) + ";" + std::to_string(other.lobby) + ";" + std::to_string(StateOf(id)) + ";"
                + (pMine && pMine->invited.count(id) ? "1" : "0") + ";" + (IsFriend(accountId, id) ? "1" : "0"));
        }
        // Pratele i odpojeni; o odpojenem server vi jen jmeno uctu.
        for (auto const& [id, name] : FriendsOf(accountId))
        {
            auto it = g_accounts.find(id);
            if (it != g_accounts.end() && SessionOf(id))
                HdSendAddonTo(pPlayer, "LBF;" + MemberFields(id) + ";" + std::to_string(it->second.lobby) + ";" + std::to_string(StateOf(id)) + ";"
                    + (pMine && pMine->invited.count(id) ? "1" : "0"));
            else
                HdSendAddonTo(pPlayer, "LBF;" + name + ";;0;0;0;0");
        }
        HdSendAddonTo(pPlayer, "LBE");
    }
}

void HdLobby::HandleMenu(WorldSession* pSession, std::string const& text)
{
    if (!pSession)
        return;
    if (text.size() > 3 && text.size() <= 200 && text.compare(0, 3, "LB;") == 0)
        Execute(pSession->GetAccountId(), text.substr(3));
    // Klient v menu ceka na radek LE za kazdym prikazem.
    SendState(pSession);
}

void HdLobby::HandleGame(Player* pPlayer, std::string const& command)
{
    if (!pPlayer || command.empty() || command.size() > 200)
        return;
    std::lock_guard<std::mutex> guard(g_queueMutex);
    if (g_queue.size() < 1000)
        g_queue.emplace_back(pPlayer->GetSession()->GetAccountId(), command);
}

void HdLobby::BeforeEnterWorld(WorldSession* pSession, uint64 rawGuid)
{
    if (!pSession)
        return;
    ObjectGuid const guid(rawGuid);
    CharacterCacheEntry const* pEntry = sCharacterCache->GetCharacterCacheByGuid(guid);
    uint32 const accountId = pSession->GetAccountId();
    if (!pEntry || pEntry->AccountId != accountId)
        return;
    Account& account = Acc(accountId);
    account.hero = pEntry->Name;
    account.heroClass = pEntry->Class;
    // Postava ulozena jinde nez na mape instance (nova: tvorba postavy je na mape 1) se prepise
    // hned, synchronne: dotaz, kterym jadro postavu vzapeti nacte, uz vidi mapu instance. Bez
    // cisla instance ji jadro postavi ke vchodu mapy (hd_29_mapa_instance.sql).
    CharacterDatabase.DirectExecute("UPDATE `characters` SET `map` = {}, `instance_id` = 0 WHERE `guid` = {} AND `map` <> {}",
        HD_INSTANCE_MAP, guid.GetCounter(), HD_INSTANCE_MAP);
    Lobby* pLobby = account.lobby ? FindLobby(account.lobby) : nullptr;
    // Hrat bez lobby: lobby o jednom hraci.
    Lobby& lobby = pLobby ? *pLobby : Create(accountId);
    Bind(lobby, guid);
}

void HdLobby::OnPlayerLogin(Player* pPlayer)
{
    if (!pPlayer)
        return;
    uint32 const accountId = pPlayer->GetSession()->GetAccountId();
    Account& account = Acc(accountId);
    account.hero = pPlayer->GetName();
    account.heroClass = pPlayer->getClass();

    // Postava ulozena jeste ve spolecnem svete (pred changelogem 45) patri do instance.
    if (pPlayer->GetMapId() != HD_INSTANCE_MAP)
        pPlayer->TeleportTo(HD_INSTANCE_MAP, LOBBY_START_X, LOBBY_START_Y, LOBBY_START_Z, LOBBY_START_O);

    // Co prislo, kdyz hrac jeste nebyl ve hre.
    for (auto const& [id, lobby] : g_lobbies)
    {
        if (lobby.invited.count(accountId))
            HdSendAddonTo(pPlayer, "LBI;" + std::to_string(id) + ";" + Acc(lobby.leader).name);
        if (lobby.leader == accountId)
            for (uint32 const request : lobby.requests)
                HdSendAddonTo(pPlayer, "LBQ;" + Acc(request).name + ";" + Acc(request).hero);
    }
}

uint32 HdLobby::Count()
{
    return uint32(g_lobbies.size());
}

void HdLobby::Update(uint32 diff)
{
    std::vector<std::pair<uint32, std::string>> queue;
    {
        std::lock_guard<std::mutex> guard(g_queueMutex);
        queue.swap(g_queue);
    }
    for (auto const& [accountId, command] : queue)
    {
        if (!SessionOf(accountId))
            continue;
        Execute(accountId, command);
        char const op = command[0];
        if (op == 'S' || op == 'I' || op == 'F' || op == 'U')
            if (Player* pPlayer = PlayerOf(accountId))
                SendGameState(pPlayer);
    }

    g_timer += diff;
    if (g_timer < LOBBY_UPDATE_MS)
        return;
    g_timer = 0;

    // Odpojene ucty: po chvili opousteji lobby; lobby bez clenu zanika.
    time_t const now = GameTime::GetGameTime().count();
    std::vector<uint32> gone;
    for (auto& [accountId, account] : g_accounts)
    {
        if (SessionOf(accountId))
        {
            account.offlineSince = 0;
            continue;
        }
        if (!account.offlineSince)
            account.offlineSince = now;
        else if (now - account.offlineSince > LOBBY_OFFLINE_GRACE)
            gone.push_back(accountId);
    }
    for (uint32 const accountId : gone)
    {
        if (uint32 const lobbyId = Acc(accountId).lobby)
            Remove(lobbyId, accountId, false);
        DropPending(accountId);
        g_accounts.erase(accountId);
    }

    // Instance zaniklych lobby: bez hracu se zrusi hned, ne az po Instance.UnloadDelay.
    for (size_t i = 0; i < g_resetQueue.size();)
    {
        Map* pMap = sMapMgr->FindMap(HD_INSTANCE_MAP, g_resetQueue[i]);
        InstanceMap* pInstance = pMap ? pMap->ToInstanceMap() : nullptr;
        if (pInstance && pInstance->HavePlayers())
        {
            ++i;
            continue;
        }
        if (pInstance)
            pInstance->Reset(INSTANCE_RESET_ALL);
        g_resetQueue.erase(g_resetQueue.begin() + i);
    }
}
