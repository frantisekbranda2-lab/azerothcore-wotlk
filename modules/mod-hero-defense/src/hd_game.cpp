/*
 * Hero Defense - stav cele hry (viz hd_game.h): konstrukce, hlavni smycka (Update), hrad, hraci,
 * start a konec hry, areny. Ostatni casti tridy HdGame jsou v hd_game_*.cpp (mapa v hd_game.h).
 */

#include "hd_compat.h"
#include "CharacterCache.h"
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
#include "hd_shaman.h"
#include "hd_raceway.h"
#include "hd_status.h"

using namespace HeroDefense;

HdGame::HdGame(Creature* pCastle) :
    m_castle(pCastle), m_phase(HD_PHASE_LOBBY), m_startedAt(0), m_waves(0),
    m_nextWave(0), m_nextWaveTimer(-1), m_towerStatsLoaded(false),
    m_bossLane(pCastle, HD_ARENA_BOSS, 0.0f), m_activeCount(1), m_toSpawn(0), m_spawnTimer(0),
    m_waveRunning(false), m_wallOn(false), m_boundsOn(false)
{
    // Arena k (1 az 8) lezi na pozici k kruhu, pozice 0 je cesta bosse.
    float const step = 2.0f * M_PI_F / float(HD_RING_SLOTS);
    for (uint8 i = 0; i < HD_ARENA_COUNT; ++i)
        m_arenas.push_back(HdArena(pCastle, i, float(i + 1) * step));

    // Naproti ceste bosse nejdriv: areny 4, 5, 3, 6, 2, 7, 1, 8.
    uint8 const order[HD_ARENA_COUNT] = { 3, 4, 2, 5, 1, 6, 0, 7 };
    m_order.assign(order, order + HD_ARENA_COUNT);
    HdStatus::Register(this);
}

void HdGame::Update(uint32 const diff)
{
    FlushAuraTimes();
    ResendRoles(diff);
    FlushRoles();
    UpdatePause(diff);
    if (m_hudTimer <= diff)
    {
        m_hudTimer = HD_HUD_INTERVAL_MS;
        // Pauza: stav a hlasovani addonu kazdou sekundu (odpocty).
        if (IsRunning())
            SendPause();
        // Mana hrdinu ve hre: navic HD_HERO_MANA_REGEN_PCT % maxima za sekundu (kouzla jsou hlavni
        // zbran hrdiny, regenerace WoW by stacila na par kouzel za vlnu). Pri pauze stoji i oziveni.
        if (!m_paused)
            UpdateDeadHeroes(HD_HUD_INTERVAL_MS);
        if (IsRunning() && !m_paused)
            for (HdPlayerSlot const& slot : m_players)
                if (Player* pPlayer = FindPlayer(slot.guid))
                    if (pPlayer->IsAlive() && pPlayer->getPowerType() == POWER_MANA)
                        pPlayer->ModifyPower(POWER_MANA, int32(std::max<uint32>(1,
                            pPlayer->GetMaxPower(POWER_MANA) * HD_HERO_MANA_REGEN_PCT / 100)));
        // Shaman: totemy, stity a buffy hrdinu (hd_shaman.h).
        if (IsRunning() && !m_paused)
            HdShaman::Update(this);
        SendHud();
        FlushLeakShare();
        UpdateLootCorpses();
        UpdateWaveEndSpeed();
    }
    else
        m_hudTimer -= diff;

    // Pauza: dal nic nebezi (auto boj, odpocet stavby, vlna).
    if (m_paused)
        return;

    // Auto boj hrdinu (i mimo vlnu: vypne auto utok, kdyz neni cil).
    if (m_autoTimer <= diff)
    {
        m_autoTimer = HD_AUTO_INTERVAL_MS;
        UpdateAutoFight();
    }
    else
        m_autoTimer -= diff;

    if (m_stress.on)
        UpdateStress(diff);
    // Mereni vykonu za vlnu (LogWave): delka ticku mapy a pocet nepratel behem boje.
    if (IsFighting())
    {
        ++m_waveTicks.ticks;
        m_waveTicks.sum += diff;
        m_waveTicks.max = std::max(m_waveTicks.max, diff);
        m_waveTicks.peakEnemies = std::max(m_waveTicks.peakEnemies, CountEnemies());
    }

    // Odpocet do dalsi vlny (jen ve hre a jen kdyz nekdo hraje: bez hracu by vlny probehly
    // naprazdno).
    if (IsRunning() && !m_waveRunning && m_boss.IsEmpty() && m_nextWaveTimer >= 0 && AnyPlayerOnline())
    {
        // Vsichni hraci online ve hre zmackli READY (backlog 69): dalsi vlna hned, bez oznameni 10 a 5 s.
        if (AllReady())
        {
            StartWaveAt(m_nextWave);
            return;
        }
        int32 const before = m_nextWaveTimer;
        m_nextWaveTimer -= int32(diff);
        // Rychlost po konci vlny konci, kdyz odpocet ukaze 5 s.
        if (m_nextWaveTimer <= HD_WAVE_END_SPEED_OFF_MS)
            StopWaveEndSpeed();
        // Oznameni 10 a 5 s pred koncem stavebni faze.
        for (int32 mark : { 10000, 5000 })
            if (before > mark && m_nextWaveTimer <= mark && m_nextWave < m_waveTable.size())
            {
                HdWaveInfo const& next = m_waveTable[m_nextWave];
                uint32 display = 0;
                std::string roles;
                HdWaveVisual(next, display, roles);
                Announce("Vlna " + std::to_string(next.wave) + " za " + std::to_string(mark / 1000) + " s: " + next.name,
                    next.boss ? 'B' : 'W', display, roles);
                if (mark == 10000)
                    Sound("Ready");     // poslednich 10 s: zvuk kontroly pripravenosti (ready check)
            }
        if (m_nextWaveTimer <= 0)
            StartWaveAt(m_nextWave);
        return;
    }

    if (!m_waveRunning)
        return;

    if (m_toSpawn)
    {
        // Cela vlna najednou, v rade napric posledni radou areny (spawn_interval_ms se nepouziva).
        // Vsechny aktivni areny dostavaji stejnou vlnu ve stejny cas; arena hrace, ktery
        // vypadl, ne (drzi se mu, dokud se nevrati).
        uint32 const count = uint32(m_spawnList.size());
        for (uint8 i = 0; i < m_activeCount; ++i)
            if (!IsRunning() || ArenaHasOnlinePlayer(m_order[i]))
                for (uint32 k = 0; k < count; ++k)
                    ActiveArena(i).SpawnEnemy(m_current, SpawnSpecFor(m_order[i], k), k, count);
        m_toSpawn = 0;
        m_championPick.clear();     // elity plati jen pro tuto vlnu (zatezovy test PickChampions nevola)
        return;
    }

    CheckClearedArenas();
    for (size_t i = 0; i < m_arenas.size(); ++i)
        if (m_arenas[i].HasEnemies())
            return;

    m_waveRunning = false;
    SendWaveSummary();  // pred navratem jednotek (pocita padle)
    if (IsRunning() && !m_stress.on)
        LogWave();
    ResetUnits();   // konec kola: jednotky (i padle) zpet na sve pole
    if (IsRunning() && m_nextWave < m_waveTable.size())
    {
        // Stavebni faze do dalsi vlny a truhla (ne po zatezovem testu).
        m_nextWaveTimer = m_config.buildMs;
        // Hrdinove, kteri dobijeli uprchliky u hradu, zpet do sve areny, at nemusi dobihat (backlog 68).
        if (!m_stress.on)
            ReturnHeroes(true);
        RefreshMarket(MarketWave());    // Cerny trh: nova nabidka na stavbu a dalsi vlnu
        WaveEndSpeed();                 // 3x rychlost vsem hrdinum do 5 s pred dalsi vlnou
        std::string const tail = " Stavba: dalsi vlna za " + std::to_string(m_config.buildMs / IN_MILLISECONDS) + " s";
        if (m_stress.on)
            Announce("Vlna " + std::to_string(m_current.wave) + " porazena!" + tail);
        else
            SpawnChests(m_current, tail); // oznameni kazdemu zvlast (s truhlou nebo bez)
    }
    else
        m_castle->Yell("Vlna dokoncena!", LANG_UNIVERSAL);
}

// ---- hrad ---------------------------------------------------------------------------------------

void HdGame::InitCastle()
{
    // Ve hre se HP hradu nasobi poctem hracu (v lobby jako pro jednoho).
    uint32 const health = HD_CASTLE_HEALTH * std::max<uint32>(1, IsRunning() ? uint32(m_players.size()) : 1);
    m_castle->SetRegeneratingHealth(false); // HP hradu se samo neobnovuje
    m_castle->SetMaxHealth(health);
    m_castle->SetHealth(health);
}

void HdGame::CastleHit(uint32 damage)
{
    if (m_waveRunning)
        ++m_waveLeaks;
    if (m_castle->GetHealth() > damage)
    {
        m_castle->SetHealth(m_castle->GetHealth() - damage);
        return;
    }

    if (IsRunning())
    {
        Announce("Hrad padl! Prohra.", 'E');
        EndGame("prohra");
        return;
    }
    m_castle->Yell("Hrad padl! Prohra.", LANG_UNIVERSAL);
    StopWave();
    m_castle->SetHealth(m_castle->GetMaxHealth());
}

// ---- hraci a hra --------------------------------------------------------------------------------

HdPlayerSlot* HdGame::FindSlot(ObjectGuid guid)
{
    for (HdPlayerSlot& slot : m_players)
        if (slot.guid == guid)
            return &slot;
    return nullptr;
}

HdPlayerSlot const* HdGame::FindSlot(ObjectGuid guid) const
{
    for (HdPlayerSlot const& slot : m_players)
        if (slot.guid == guid)
            return &slot;
    return nullptr;
}

uint8 HdGame::GetPlayerArena(ObjectGuid guid) const
{
    HdPlayerSlot const* slot = FindSlot(guid);
    return slot ? slot->arena : uint8(HD_ARENA_NONE);
}

bool HdGame::ArenaHasOnlinePlayer(uint8 arena) const
{
    for (HdPlayerSlot const& slot : m_players)
        if (slot.arena == arena)
            return FindPlayer(slot.guid) != nullptr;
    return false;
}

uint32 HdGame::OnlinePlayerCount() const
{
    uint32 n = 0;
    for (HdPlayerSlot const& slot : m_players)
        if (FindPlayer(slot.guid))
            ++n;
    return n;
}

bool HdGame::AnyPlayerOnline() const
{
    for (HdPlayerSlot const& slot : m_players)
        if (FindPlayer(slot.guid))
            return true;
    return false;
}

char const* HdGame::Join(Player* pPlayer)
{
    if (FindSlot(pPlayer->GetGUID()))
        return IsRunning() ? "Uz jsi ve hre, tvoje arena na tebe ceka." : "Uz jsi prihlaseny.";
    if (IsRunning())
        return "Hra uz bezi. Pripojit se muzes po jejim konci.";
    if (m_players.size() >= HD_ARENA_COUNT)
        return "Hra je plna (8 hracu).";

    m_players.push_back({ pPlayer->GetGUID(), pPlayer->GetName().c_str(), uint8(HD_ARENA_NONE), 0, 0 });
    HdLogEvent("%s se pripojil do lobby (hracu %u)", pPlayer->GetName().c_str(), uint32(m_players.size()));
    m_castle->Say((std::string(pPlayer->GetName().c_str()) + " se pripojil. Hracu: " + std::to_string(m_players.size())).c_str(), LANG_UNIVERSAL);
    SendHud();  // novy stav lobby hned, ne az s dalsi sekundou (tlacitka lobby v addonu, changelog 108)
    return nullptr;
}

char const* HdGame::Leave(Player* pPlayer)
{
    if (IsRunning())
        return "Hra bezi, tvoje arena se ti drzi. Odejit muzes po konci hry.";
    for (auto itr = m_players.begin(); itr != m_players.end(); ++itr)
    {
        if (itr->guid != pPlayer->GetGUID())
            continue;
        m_players.erase(itr);
        m_castle->Say((std::string(pPlayer->GetName().c_str()) + " odesel. Hracu: " + std::to_string(m_players.size())).c_str(), LANG_UNIVERSAL);
        SendHud();  // novy stav lobby hned (changelog 108)
        return nullptr;
    }
    return "Nejsi prihlaseny.";
}

Group* HdGame::GetGameGroup() const
{
    return m_groupId ? sGroupMgr->GetGroupByGUID(m_groupId) : nullptr;
}

void HdGame::FormGroup()
{
    // Stara skupina hry (minula hra) pryc, hraci z jinych skupin ven.
    // AzerothCore skupinu pri rozpusteni sam odebere ze spravce skupin a uvolni.
    if (Group* pOld = GetGameGroup())
        pOld->Disband(true);
    m_groupId = 0;
    std::vector<Player*> online;
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            if (pPlayer->IsInWorld())
                online.push_back(pPlayer);
    // Sam hrac skupinu nepotrebuje (loot bosse dostane rovnou, BossLoot).
    if (online.size() < 2)
        return;
    for (Player* pPlayer : online)
        if (Group* pGroup = pPlayer->GetGroup())
            Player::RemoveFromGroup(pGroup, pPlayer->GetGUID());     // posledni clen = skupina pryc

    Group* pGroup = new Group;
    if (!pGroup->Create(online[0]))
    {
        delete pGroup;
        return;
    }
    sGroupMgr->AddGroup(pGroup);
    // Loot: vsichni hazi o kus bosse (BossLoot, NeedBeforeGreed); drop z nepratel je pro jednoho
    // hrace (RollLoot, SetLootRecipient bez skupiny), truhly maji vlastnika.
    pGroup->SetLootMethod(GROUP_LOOT);
    pGroup->SetLootThreshold(ITEM_QUALITY_UNCOMMON);
    if (online.size() > MAXGROUPSIZE)
        pGroup->ConvertToRaid();
    for (size_t i = 1; i < online.size(); ++i)
        pGroup->AddMember(online[i]);
    m_groupId = pGroup->GetGUID().GetCounter();
    HdLogInfo("HeroDefense: skupina hry %u, hracu %u", m_groupId, uint32(online.size()));
}

char const* HdGame::StartGame()
{
    if (IsRunning())
        return "Hra uz bezi.";
    if (m_players.empty())
        return "Nikdo neni prihlaseny.";
    // Vlny a utoky vezi se nacitaji pri kazdem startu, at jdou tabulky ladit bez restartu
    // serveru.
    if (!LoadWaves())
        return "Chybi vlny (tabulka hd_wave, hero_defense_waves.sql).";
    LoadLoot();         // drop z nepratel (hd_loot_item)
    LoadConfig();       // pred jednotkami: zivoty jednotek (unit_health_pct)
    LoadTowerStats();

    // Kazda hra zacina s prazdnymi arenami. Mimo hru se stavi zdarma (lobby, ladeni; PlaceTower)
    // a takove jednotky by jinak ve hre zustaly. Jednotky odehrane hry bori uz EndGame.
    DemolishTowers();

    // Zavod a tanky na zavodisti patri k lobby: se startem hry mizi (jezdci z tanku vystoupi
    // driv, nez je hra postavi do aren).
    HdRaceway::Hide(m_castle->GetMap());

    // Totemy, stity a buffy Shamana z minule hry pryc.
    HdShaman::Reset(this);

    // Areny v poradi obsazovani: prvni pripojeny dostane arenu 4, dalsi 5, 3, 6...
    SetActiveArenas(uint8(m_players.size()));
    for (size_t i = 0; i < m_players.size(); ++i)
    {
        HdPlayerSlot& slot = m_players[i];
        slot.arena = m_order[i];
        slot.kills = 0;
        slot.leaks = 0;
        slot.heroDamage = 0;
        slot.towerDamage = 0;
        slot.goldEarned = 0;
        slot.goldSpent = 0;
        slot.incomeLevel = 0;
        slot.incomeInvested = 0;
        slot.incomeEarned = 0;
        slot.marketSlots = 0;
        slot.meter.clear();
        slot.meterSent.clear();
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            // Hrdina od zacatku: level 1, kouzla od trenera znovu (HERO_DEFENSE_HEROES.md, faze 2).
            ResetHero(pPlayer);
            // Hrdina ve hre muze padnout i na GM uctu (GM.CheatGod by ho drzel na 1 HP).
            HdSetCheatGod(pPlayer, false);
            // Kazda hra zacina se stejnymi goldy, veze se stavi jen z nich.
            pPlayer->SetMoney(m_config.startMoney);
            // K vychodu z vlastni areny, celem do ni.
            HdArena& arena = m_arenas[slot.arena];
            HdPoint const p = arena.CellToWorld(HdGrid::ExitCell());
            pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, arena.GetDirection());
            Notify(pPlayer, "Hra zacina! Tvoje arena: " + std::to_string(slot.arena + 1));
            // Vyber rasy stavby na kartach (HdSpellbook::OfferRace). Bez vyberu plati dosavadni rasa.
            HdSpellbook::OfferRace(pPlayer);
            // Po nem vyber startovniho kouzla: karta na kazdy strom talentu (HdSpellbook::OfferStart).
            HdSpellbook::OfferStart(pPlayer);
        }
    }

    FormGroup();    // party / raid kvuli hodu o loot bosse
    m_phase = HD_PHASE_RUNNING;
    SpawnMerchants();   // Cerny trh v kazde arene, nabidka na prvni vlnu
    RefreshMarket(MarketWave());
    ClearBank();        // spolecna banka zacina prazdna
    m_startedAt = time(nullptr);
    m_waves = 0;
    m_nextWave = 0;
    m_nextWaveTimer = m_config.firstBuildMs;   // prvni stavebni faze
    m_ready.clear();
    WaveEndSpeed(true);     // 3x rychlost i pred prvni vlnou (k obchodnikovi a po arene), jako mezi vlnami
    InitCastle();
    Announce("Hra zacina! Hracu: " + std::to_string(m_players.size()) + ". Stavba: prvni vlna za "
        + std::to_string(m_config.firstBuildMs / IN_MILLISECONDS) + " s");
    Sound("Illidan");   // zvuk zacatku hry vsem (addon Sounds.lua)
    {
        std::string names;
        for (HdPlayerSlot const& slot : m_players)
            names += (names.empty() ? "" : ", ") + slot.name + " (arena " + std::to_string(slot.arena + 1) + ")";
        HdLogEvent("Start hry, hracu %u: %s", uint32(m_players.size()), names.c_str());
    }
    return nullptr;
}

void HdGame::EndGame(char const* result, bool save)
{
    if (!IsRunning())
        return;
    StopWaveEndSpeed();
    HdLogEvent("Konec hry: %s, vln %u, trvala %u min", result, uint32(m_waves),
        uint32((time(nullptr) - m_startedAt) / 60));
    if (save)
        SaveResult(result);
    // Export balancu: vlna, na ktere hra skoncila (prohra uprostred vlny), jinak uz je zapsana.
    if (save && !m_stress.on)
        LogWave();
    // Konecny stav a statistiky jeste se seznamem hracu (addon je necha zobrazene).
    SendHud(result);
    StopWave();
    // Veze patri k odehrane hre, dalsi hra zacina s prazdnymi arenami (a goldy od zacatku).
    DemolishTowers();
    DespawnChests();
    DespawnLootCorpses();
    DespawnMerchants();
    ClearBank();
    // Hracum doprostred obrazovky jeste pred vymazanim seznamu (yell hradu do vzdalenych
    // aren nedoleti).
    Announce(std::string("Konec hry (") + result + "), vln: " + std::to_string(m_waves) + ". Vysledek je v zebricku u Game mastera.", 'E');
    // Totemy, stity a buffy Shamana konci s hrou.
    HdShaman::Reset(this);
    // Talenty ve hre konci s hrou.
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            HdTalents::Reset(pPlayer);
            HdSpellbook::Reset(pPlayer);
            HdItems::Reset(pPlayer);
            // Padly hrdina ozije s koncem hry (i duch), s plnym zdravim a manou u hrbitova za hradem.
            if (!pPlayer->IsAlive())
            {
                pPlayer->ResurrectPlayer(1.0f);
                pPlayer->SpawnCorpseBones();
                pPlayer->SetHealth(pPlayer->GetMaxHealth());
                pPlayer->SetPower(pPlayer->getPowerType(), pPlayer->GetMaxPower(pPlayer->getPowerType()));
                HdPoint const p = SpiritPoint(HD_SPIRIT_RESPAWN_DIST);
                pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f,
                    HdNormalizeAngle(m_castle->GetOrientation() + HD_SPIRIT_ANGLE + M_PI_F));
            }
            // Itemy patri jen k teto hre: pryc, hrdina ma zase jen startovni vybavu.
            HdResetGear(pPlayer, false);
        }
    m_heroDeadMs.clear();
    m_heroDeathWave.clear();
    m_phase = HD_PHASE_LOBBY;
    m_nextWave = 0;
    m_nextWaveTimer = -1;
    m_players.clear();
    InitCastle();
    // Zpatky v lobby: zavod bezi znovu a tanky stoji na draze.
    HdRaceway::Show(m_castle->GetMap());
}

void HdGame::SaveResult(char const* result)
{
    // Zebricek v databazi characters (sql/hero_defense/characters/hero_defense_leaderboard.sql).
    // Cislo hry se pocita z tabulky, at nezavisi na restartu serveru.
    QueryResult next = HdCharPQuery("SELECT COALESCE(MAX(`id`), 0) + 1 FROM `hd_game`");
    if (!next)
    {
        HdLogErr("HeroDefense: zebricek nejde zapsat (chybi tabulka hd_game v databazi characters?)");
        return;
    }
    uint32 const id = next->Fetch()[0].Get<uint32>();

    HdCharDirectPExecute(
        "INSERT INTO `hd_game` (`id`, `started_at`, `ended_at`, `players`, `waves`, `result`) "
        "VALUES (%u, FROM_UNIXTIME(%u), NOW(), %u, %u, '%s')",
        id, uint32(m_startedAt), uint32(m_players.size()), m_waves, result);

    for (HdPlayerSlot const& slot : m_players)
    {
        std::string name = slot.name;
        CharacterDatabase.EscapeString(name);
        // Ucet a uroven hrdiny pro spravu uctu na strance hry (changelog 53). Hrac, ktery se
        // mezitim odpojil, je v pameti serveru aspon se jmenem, uctem a ulozenou urovni.
        uint32 account = sCharacterCache->GetCharacterAccountIdByGuid(slot.guid);
        uint32 level = sCharacterCache->GetCharacterLevelByGuid(slot.guid);
        if (Player* pPlayer = ObjectAccessor::FindPlayer(slot.guid))
        {
            account = pPlayer->GetSession()->GetAccountId();
            level = pPlayer->GetLevel();
        }
        HdCharDirectPExecute(
            "INSERT INTO `hd_game_player` (`game_id`, `player_guid`, `player_name`, `arena`, `kills`, `leaks`, "
            "`hero_damage`, `tower_damage`, `gold_earned`, `account`, `hero_level`) "
            "VALUES (%u, %u, '%s', %u, %u, %u, %u, %u, %u, %u, %u)",
            id, slot.guid.GetCounter(), name.c_str(), uint32(slot.arena + 1), slot.kills, slot.leaks,
            slot.heroDamage, slot.towerDamage, slot.goldEarned, account, level);
    }
}

// ---- areny --------------------------------------------------------------------------------------

void HdGame::SetActiveArenas(uint8 count)
{
    count = std::min<uint8>(HD_ARENA_COUNT, count); // 0 = vsechny vypnute (napr. test samotneho bosse)
    StopWave();
    m_activeCount = count;

    // Zed a znacky jen v aktivnich arenach.
    for (uint8 i = 0; i < HD_ARENA_COUNT; ++i)
    {
        bool const active = i < m_activeCount;
#if HD_TOWER_MAZE
        ActiveArena(i).SetWall(active && m_wallOn);
#endif
        ActiveArena(i).SetBounds(active && m_boundsOn);
    }

    m_castle->Say(("Aktivnich aren: " + std::to_string(m_activeCount)).c_str(), LANG_UNIVERSAL);
}

// ---- testovaci zed a ladeni ---------------------------------------------------------------------

#if HD_TOWER_MAZE  // testovaci zed statickych vezi
void HdGame::ToggleWall()
{
    m_wallOn = !m_wallOn;
    for (uint8 i = 0; i < m_activeCount; ++i)
        ActiveArena(i).SetWall(m_wallOn);
}
#endif

void HdGame::ToggleBounds()
{
    m_boundsOn = !m_boundsOn;
    for (uint8 i = 0; i < m_activeCount; ++i)
        ActiveArena(i).SetBounds(m_boundsOn);
}
