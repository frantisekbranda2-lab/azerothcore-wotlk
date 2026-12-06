/*
 * Hero Defense - prubeh vlny a boss kola: start a konec vlny, vyvolavani nepratel, cheaty vln,
 * zatezovy test, souhrn a log vlny. Cast tridy HdGame (hd_game.h).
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

using namespace HeroDefense;

uint32 HdGame::WaveNo() const
{
    if (IsRunning() && m_nextWave && m_nextWave <= m_waveTable.size())
        return m_waveTable[m_nextWave - 1].wave;
    return std::max<uint32>(1, m_current.wave);
}

void HdGame::BuildSpawnList(HdWaveInfo const& wave)
{
    // Hlavni nepratele a skupiny: skupina rovnomerne promichana mezi hlavni (assassini nejsou
    // vsichni na kraji rady).
    m_spawnList.clear();
    HdSpawnSpec main;
    main.entry = wave.entry;
    main.traits = wave.traits;
    main.health = wave.health;
    main.damage = EnemyDamage(wave.damage);
    main.speed = wave.speed;
    main.role = HdEnemyRole(wave.traits, wave);
    m_spawnList.assign(wave.count, main);
    for (HdWaveGroup const& g : wave.groups)
    {
        HdSpawnSpec spec;
        spec.entry = g.entry;
        spec.traits = g.traits;
        spec.health = std::max<uint32>(1, uint32(uint64(wave.health) * g.healthPct / 100));
        spec.damage = EnemyDamage(uint32(uint64(wave.damage) * g.damagePct / 100));
        spec.speed = wave.speed * float(g.speedPct) / 100.0f;
        spec.role = HdEnemyRole(g.traits, wave);
        uint32 const total = uint32(m_spawnList.size()) + g.count;
        for (uint32 k = 0; k < g.count; ++k)
        {
            size_t const at = std::min<size_t>(m_spawnList.size(), size_t(total) * (2 * k + 1) / (2 * g.count));
            m_spawnList.insert(m_spawnList.begin() + at, spec);
        }
    }
}

void HdGame::BeginWaveStats()
{
    m_waveStartedAt = getMSTime();
    m_waveLogged = false;
    m_waveTicks = WaveTicks();
    m_waveCasts = WaveCasts();
    // Okno Poskozeni: za vlnu od nuly (za hru dal), hned poslat (i bez poskozeni v nove vlne).
    for (HdPlayerSlot& slot : m_players)
    {
        for (HdPlayerSlot::MeterEntry& e : slot.meter)
            e.wave = 0;
        slot.meterSent.clear();
    }
}

void HdGame::StartWave()
{
    if (m_waveRunning || !m_boss.IsEmpty())
        return;
    if (!m_activeCount)
    {
        m_castle->Say("Zadna arena neni aktivni, vlna nema kam prijit.", LANG_UNIVERSAL);
        return;
    }
    if (m_waveTable.empty() && !LoadWaves())
        return;
    // Ve hre dalsi vlna hned, v lobby (ladeni) vzdy vlna 1.
    StartWaveAt(IsRunning() ? m_nextWave : 0);
}

// Banner ohlaseni vlny (Announce): model hlavniho nepritele a ikony roli (hlavni, pak skupiny, kazda
// role jednou; boss lebka). Miniboss (HD_TRAIT_ELITE) ma u ukazatele zivotu lebku jako boss (role B),
// v banneru ale vlastni popisek (znak M, addon ROLES).
void HeroDefense::HdWaveVisual(HdWaveInfo const& wave, uint32& display, std::string& roles)
{
    display = 0;
    if (CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(wave.entry))
        display = HdDisplayId(info);
    if (wave.boss)
    {
        roles = "B";
        return;
    }
    auto bannerRole = [&](uint32 traits)
    {
        char const role = HdEnemyRole(traits, wave);
        return role == 'B' ? 'M' : role;
    };
    roles.assign(1, bannerRole(wave.traits));
    for (HdWaveGroup const& g : wave.groups)
    {
        char const role = bannerRole(g.traits);
        if (roles.find(role) == std::string::npos)
            roles += role;
    }
}

void HdGame::StartWaveAt(size_t index)
{
    if (index >= m_waveTable.size())
        return;
    HdWaveInfo const& wave = m_waveTable[index];
    m_nextWaveTimer = -1;
    m_ready.clear();        // READY plati jen pro jednu stavebni fazi
    StopWaveEndSpeed();     // vlna spustena driv nez odpocet dobehl na 5 s (Tester, READY)
    HdLogEvent("Vlna %u%s: %s", uint32(index + 1), wave.boss ? " (boss)" : "", wave.name.c_str());
    DespawnLootCorpses();   // nevylootene mrtvoly z minule vlny pryc
    if (IsRunning())
    {
        m_nextWave = index + 1;
        ++m_waves;
    }
    // Talenty na zacatek vlny (Warrior: Bloodrage, Last bastion znovu k dispozici).
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            HdTalents::OnWaveStart(pPlayer);

    if (wave.boss)
    {
        // I bossova vlna je vlna: Export balancu (LogWave) a okno Poskozeni za vlnu.
        m_championCalls.clear();    // k bossovi se elita nevola (zustala by jen po skoku Testera)
        m_current = wave;
        m_current.health = EnemyHealth(wave.health);
        BeginWaveStats();
        StartBossRun(&wave);
        return;
    }

    m_current = wave;
    m_current.health = EnemyHealth(wave.health);    // hd_config.enemy_health_pct a level hrdinu
    BuildSpawnList(m_current);
    PickChampions();        // elity na zavolani: kteremu nepriteli v ktere arene patri
    BeginWaveStats();
    m_waveGone = 0;
    m_waveLeaks = 0;
    m_waveRunning = true;
    m_toSpawn = uint32(m_spawnList.size());
    m_spawnTimer = 0;
    m_breached.assign(m_arenas.size(), false); // nova vlna: truhlu muze dostat kazdy
    m_cleared.assign(m_arenas.size(), false);
    std::string text = "Vlna " + std::to_string(wave.wave) + ": " + wave.name + " (" + std::to_string(wave.count) + ")";
    std::string const groups = HdGroupsText(wave);
    if (!groups.empty())
        text += " + " + groups;
    text += HdResistText(wave);
    uint32 traits = wave.traits;
    for (HdWaveGroup const& g : wave.groups)
        traits |= g.traits;
    uint32 display = 0;
    std::string roles;
    HdWaveVisual(wave, display, roles);
    // Assassini: cervene, dele a zvuk (addon, druh A).
    if (traits & HD_TRAIT_ASSASSIN)
        Announce(text + ". Pozor, assassini jdou po hrdinovi!", 'A', display, roles);
    else
        Announce(text, 'W', display, roles);
    Sound("Wave");      // valecny roh na zacatek vlny; bosse (rev a hudbu) si addon ohlasi sam podle HUD
}

void HdGame::StopWave()
{
    m_waveRunning = false;
    m_toSpawn = 0;
    m_championPick.clear();
    for (size_t i = 0; i < m_arenas.size(); ++i)
        m_arenas[i].DespawnEnemies();

    if (!m_boss.IsEmpty())
    {
        ObjectGuid const boss = m_boss;
        m_boss.Clear(); // pred despawnem, at OnEnemyGone nehlasi konec boss kola
        m_bossLane.ForgetEnemy(boss);
        if (Creature* pBoss = FindCreature(boss))
            pBoss->DespawnOrUnsummon();
        m_bossLane.DespawnEnemies();    // pomocnici bosse
        ClearTelegraph(0);  // varovani mechanik bosse pryc
    }
    ResetUnits();
}

void HdGame::OnEnemyGone(Creature* pCreature)
{
    if (!m_boss.IsEmpty() && pCreature->GetGUID() == m_boss)
    {
        m_boss.Clear();
        m_bossLane.ForgetEnemy(pCreature->GetGUID());
        m_bossLane.DespawnEnemies();    // pomocnici bosse (draceta) s nim
        // Konec boss kola: jednotky zpet do svych aren (pred pripadnym koncem hry).
        ResetUnits();
        ClearTelegraph(0);
        hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pCreature->AI());
        bool const atCastle = pAI && pAI->m_atCastle;
        // Boss porazeny hraci (ne ten, ktery dosel k hradu): vzdy 1 az 2 kusy, hod mezi hraci.
        if (!atCastle && IsRunning())
            BossLoot(pCreature);
        // Export balancu: i bossova vlna.
        if (IsRunning() && !m_stress.on)
            LogWave();
        if (IsRunning() && !IsFinalBoss())
        {
            // Boss uprostred hry: hra pokracuje stavebni fazi a dalsi vlnou. U hradu ubere hradu
            // zivoty (CastleHit hned po smrti, padne-li hrad, hra skonci prohrou).
            // Zivi hrdinove zpet k vychodu sve areny jako jednotky (mrtve ozivi konec kola tam).
            ReturnHeroes();
            m_nextWaveTimer = m_config.buildMs;
            RefreshMarket(MarketWave());    // Cerny trh: nova nabidka na stavbu a dalsi vlnu
            m_cleared.assign(m_arenas.size(), false);   // boss vlna m_cleared nenuluje (StartWaveAt)
            WaveEndSpeed();
            std::string const tail = " Stavba: dalsi vlna za " + std::to_string(m_config.buildMs / IN_MILLISECONDS) + " s";
            Announce(atCastle ? "Boss dosel k hradu a poskodil ho!" + tail : "Boss porazen!" + tail, 'B');
            PayIncomeAll(m_current.wave);   // prijem i po boss kole (odmenu za vlnu boss nema)
            return;
        }
        if (atCastle)
            // Prohru resi zasah hradu, ktery boss hned po smrti udela (CastleHit).
            Announce("Boss dosel k hradu!", 'B');
        else if (IsRunning())
        {
            Announce("Boss porazen! VYHRA!", 'E');
            EndGame("vyhra");
        }
        else
            m_castle->Yell("Boss porazen!", LANG_UNIVERSAL);
        return;
    }

    for (size_t i = 0; i < m_arenas.size(); ++i)
        m_arenas[i].ForgetEnemy(pCreature->GetGUID());
    m_bossLane.ForgetEnemy(pCreature->GetGUID());
    if (m_waveRunning)
        ++m_waveGone;
}

void HdGame::OnArenaBreached(uint8 arena)
{
    if (!IsRunning() || arena >= m_breached.size() || m_breached[arena])
        return;
    m_breached[arena] = true;
    for (HdPlayerSlot const& slot : m_players)
        if (slot.arena == arena)
            if (Player* pPlayer = FindPlayer(slot.guid))
                Notify(pPlayer, m_config.chests ? "Nepritel prosel z areny, truhla za tuto vlnu propadla."
                                                : "Nepritel prosel z areny, odmena za tuto vlnu propadla.", 'B');
}

uint32 HdGame::CountEnemies() const
{
    uint32 count = m_boss.IsEmpty() ? 0 : 1;
    for (HdArena const& arena : m_arenas)
        count += arena.EnemyCount();
    return count;
}

uint32 HdGame::AverageHeroLevel() const
{
    uint32 sum = 0, count = 0;
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            sum += pPlayer->GetLevel();
            ++count;
        }
    return count ? (sum + count / 2) / count : 1;
}

uint32 HdGame::EnemyHealth(uint32 base) const
{
    uint64 health = uint64(base) * m_config.enemyHealthPct / 100;
    if (IsRunning() && m_config.enemyHealthLevelPct)
        health = health * (100 + m_config.enemyHealthLevelPct * (std::max<uint32>(1, AverageHeroLevel()) - 1)) / 100;
    return std::max<uint32>(1, uint32(health));
}

uint32 HdGame::EnemyDamage(uint32 base) const
{
    return base ? std::max<uint32>(1, uint32(uint64(base) * m_config.enemyDamagePct / 100)) : 0;
}

// Vlastni arena vycistena, ve hre jeste nepratele jsou (jinde v arene nebo na ceste k hradu, i ti, kteri
// z ni prosli): hrdina dostane +100 % rychlosti na HD_CLEAR_SPEED_MS, at stihne pomoct u hradu. Jednou
// za vlnu. S koncem vlny ji vsem nahradi 3x rychlost (WaveEndSpeed). Ne pri zatezovem testu.
void HdGame::CheckClearedArenas()
{
    if (!IsRunning() || m_stress.on)
        return;
    if (m_cleared.size() != m_arenas.size())
        m_cleared.assign(m_arenas.size(), false);
    bool anyLeft = false;
    for (HdArena const& arena : m_arenas)
        anyLeft = anyLeft || arena.HasEnemies();
    if (!anyLeft)
        return;
    for (HdPlayerSlot const& slot : m_players)
    {
        if (slot.arena >= m_arenas.size() || m_cleared[slot.arena] || m_arenas[slot.arena].HasEnemiesInArena())
            continue;
        m_cleared[slot.arena] = true;
        Player* pPlayer = FindPlayer(slot.guid);
        if (!pPlayer || !pPlayer->IsAlive())
            continue;
        HdShowAura(pPlayer, HD_SPELL_CLEAR_SPEED, HD_CLEAR_SPEED_MS);
        Notify(pPlayer, "Arena vycistena! +100 % rychlost na " + std::to_string(HD_CLEAR_SPEED_MS / IN_MILLISECONDS)
            + " s, pomoz u hradu.", 'W', "Arena vycistena: +100 % rychlost.");
    }
}

// Konec vlny (i boss kola): vsichni zivi hrdinove bezi 3x rychleji (aura Rapid Gallop s hodnotou
// HD_WAVE_END_SPEED_PCT misto 100), at stihnou k obchodnikovi, k hradu a zpet. Vypne se, kdyz odpocet do
// dalsi vlny ukaze 5 s (Update), a se zacatkem vlny. Vola se az po nastaveni odpoctu. Ne pri zatezovem testu.
void HdGame::WaveEndSpeed(bool gameStart)
{
    if (!IsRunning() || m_stress.on || m_nextWaveTimer <= HD_WAVE_END_SPEED_OFF_MS)
        return;
    m_waveEndSpeed = true;
    for (HdPlayerSlot const& slot : m_players)
    {
        Player* pPlayer = FindPlayer(slot.guid);
        if (!pPlayer || !pPlayer->IsAlive())
            continue;
        ApplyWaveEndSpeed(pPlayer);
        // Jen do chatu: stred obrazovky patri oznameni konce vlny (truhla, stavba).
        if (gameStart)
            HdSysMsg(pPlayer, "|cffffd100Hra zacina:|r 3x rychlost pohybu, vypne se %u s pred prvni vlnou.",
                uint32(HD_WAVE_END_SPEED_OFF_MS / IN_MILLISECONDS));
        else
            HdSysMsg(pPlayer, "|cffffd100Vlna porazena:|r 3x rychlost pohybu, vypne se %u s pred dalsi vlnou.",
                uint32(HD_WAVE_END_SPEED_OFF_MS / IN_MILLISECONDS));
    }
}

void HdGame::ApplyWaveEndSpeed(Player* pPlayer)
{
    int32 const ms = m_nextWaveTimer - HD_WAVE_END_SPEED_OFF_MS;
    if (ms <= 0)
        return;
    // Stejne kouzlo jako rychlost po vycisteni areny: silnejsi hodnota slabsi nahradi.
    int32 const speedPct = HD_WAVE_END_SPEED_PCT;
    pPlayer->CastCustomSpell(pPlayer, HD_SPELL_CLEAR_SPEED, &speedPct, nullptr, nullptr, true);
    if (Aura* holder = pPlayer->GetAura(HD_SPELL_CLEAR_SPEED))
    {
        holder->SetMaxDuration(ms);
        holder->SetDuration(ms);
        holder->SetNeedClientUpdateForTargets();
    }
}

// Kazdou sekundu ve stavebni fazi: hrdina, ktery rychlost nema (ozil az po konci vlny, aura dobehla za
// pauzy), ji dostane na zbytek doby.
void HdGame::UpdateWaveEndSpeed()
{
    if (!m_waveEndSpeed)
        return;
    if (!IsRunning() || m_waveRunning || m_nextWaveTimer <= HD_WAVE_END_SPEED_OFF_MS)
    {
        StopWaveEndSpeed();
        return;
    }
    for (HdPlayerSlot const& slot : m_players)
    {
        Player* pPlayer = FindPlayer(slot.guid);
        if (!pPlayer || !pPlayer->IsAlive())
            continue;
        AuraEffect* pAura = pPlayer->GetAuraEffect(HD_SPELL_CLEAR_SPEED, EFFECT_0);
        if (!pAura || pAura->GetAmount() < HD_WAVE_END_SPEED_PCT)
            ApplyWaveEndSpeed(pPlayer);
    }
}

void HdGame::StopWaveEndSpeed()
{
    if (!m_waveEndSpeed)
        return;
    m_waveEndSpeed = false;
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            pPlayer->RemoveAurasDueToSpell(HD_SPELL_CLEAR_SPEED);
}

void HdGame::SendWaveSummary()
{
    uint32 units = 0, down = 0;
    for (uint8 i = 0; i < m_activeCount; ++i)
        for (auto const& tower : ActiveArena(i).GetTowers())
            if (Creature* pUnit = FindCreature(tower.first))
            {
                ++units;
                if (HdUnitIsDown(pUnit))
                    ++down;
            }
    uint32 const seconds = getMSTimeDiff(m_waveStartedAt, getMSTime()) / uint32(IN_MILLISECONDS);
    uint32 const leaks = std::min(m_waveLeaks, m_waveGone);
    char text[256];
    snprintf(text, sizeof(text), "Vlna %u (%s): %u s, zabito %u, proslo %u, padlych jednotek %u / %u, HP nepratele %u",
        m_current.wave, m_current.name.c_str(), seconds, m_waveGone - leaks, leaks, down, units, m_current.health);
    for (auto const& ref : m_castle->GetMap()->GetPlayers())
    {
        Player* pPlayer = ref.GetSource();
        if (pPlayer && pPlayer->IsInWorld() && (IsJoined(pPlayer->GetGUID())
            || pPlayer->IsWithinDist2d(m_castle->GetPositionX(), m_castle->GetPositionY(), HD_HUD_RANGE)))
            HdSysText(pPlayer, text);
    }
}

void HdGame::NoteEnemyCast(uint32 trait, uint32 units, uint32 heroes)
{
    WaveCasts& c = m_waveCasts;
    if (trait == HD_TRAIT_STUN)
    {
        ++c.stuns;
        c.stunUnits += units;
        c.stunHeroes += heroes;
    }
    else if (trait == HD_TRAIT_BLAST)
    {
        ++c.blasts;
        c.blastUnits += units;
        c.blastHeroes += heroes;
    }
    else
    {
        ++c.weakens;
        c.weakenUnits += units;
    }
}

void HdGame::LogWave()
{
    // Jednou za vlnu: konec vlny, porazeny boss i konec hry uprostred vlny (prohra).
    if (m_waveLogged)
        return;
    m_waveLogged = true;
    uint32 const seconds = getMSTimeDiff(m_waveStartedAt, getMSTime()) / uint32(IN_MILLISECONDS);
    // Vykon serveru za vlnu do centralniho logu (mereni pro ladeni vykonu, hra se podle nej neridi).
    if (m_waveTicks.ticks)
        HdLogEvent("Vlna %u hotova: %u s, hracu %u, nepratel nejvic %u, tick mapy prumer %u ms, max %u ms",
            m_current.wave, seconds, uint32(m_players.size()), m_waveTicks.peakEnemies,
            m_waveTicks.sum / m_waveTicks.ticks, m_waveTicks.max);
    // Schopnosti nepratel za vlnu: kolikrat je seslali a kolik cilu zasahli.
    WaveCasts const& c = m_waveCasts;
    if (c.stuns || c.blasts || c.weakens)
        HdLogEvent("Vlna %u schopnosti nepratel: omraceni %ux (jednotek %u, hrdinu %u), vybuch %ux (jednotek %u, "
            "hrdinu %u), oslabeni %ux (jednotek %u)", m_current.wave, c.stuns, c.stunUnits, c.stunHeroes, c.blasts,
            c.blastUnits, c.blastHeroes, c.weakens, c.weakenUnits);
    for (HdPlayerSlot& slot : m_players)
    {
        Player* pPlayer = FindPlayer(slot.guid);
        // Jednotky hrace: pocet a soucet urovni vylepseni (T1 = 0, T2 = 1, T3 = 2).
        uint32 units = 0, tiers = 0;
        if (HdArena* pArena = slot.arena == HD_ARENA_NONE ? nullptr : GetArena(slot.arena))
            for (auto const& tower : pArena->GetTowers())
                if (Creature* pUnit = FindCreature(tower.first))
                {
                    ++units;
                    // Soucet vylepseni vcetne hodnosti (mereni balancu, sloupec unit_tiers).
                    if (HdTowerStats const* stats = GetTowerStats(GetTowerVariant(pUnit)))
                        tiers += stats->tier + GetTowerRank(pUnit->GetGUID());
                }
        std::string name = slot.name;
        // Delka podle sloupcu (hero_defense_leaderboard.sql): delsi text = chyba MySQL 1406, na kterou
        // jadro spadne (assert v MySQLConnection::HandleMySQLError).
        name.resize(std::min<size_t>(name.size(), 12));
        CharacterDatabase.EscapeString(name);
        std::string waveName = m_current.name.substr(0, 64);
        CharacterDatabase.EscapeString(waveName);
        HdCharPExecute(
            "INSERT INTO `hd_balance_wave` (`game_started`, `wave`, `wave_name`, `wave_seconds`, `enemy_health`, "
            "`armor_pct`, `resist_pct`, `players`, `player_guid`, `player_name`, `class`, `level`, `hero_damage`, "
            "`unit_damage`, `kills`, `leaks`, `gold`, `gold_spent`, `units`, `unit_tiers`, `income`, `income_level`) VALUES "
            "(FROM_UNIXTIME(%u), %u, '%s', %u, %u, %u, %u, %u, %u, '%s', %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u)",
            uint32(m_startedAt), m_current.wave, waveName.c_str(), seconds, m_current.health, m_current.armorPct,
            m_current.resistPct, uint32(m_players.size()), slot.guid.GetCounter(), name.c_str(),
            pPlayer ? uint32(pPlayer->getClass()) : 0u, pPlayer ? pPlayer->GetLevel() : 0u,
            slot.heroDamage - slot.loggedHero, slot.towerDamage - slot.loggedTower, slot.kills - slot.loggedKills,
            slot.leaks - slot.loggedLeaks, pPlayer ? pPlayer->GetMoney() / 10000 : 0u, slot.goldSpent / 10000,
            units, tiers, IncomeOf(slot, m_current.wave) / 10000, uint32(slot.incomeLevel));
        slot.loggedHero = slot.heroDamage;
        slot.loggedTower = slot.towerDamage;
        slot.loggedKills = slot.kills;
        slot.loggedLeaks = slot.leaks;
    }
}

void HdGame::ReturnHeroes(bool outsideOnly)
{
    for (HdPlayerSlot const& slot : m_players)
    {
        if (slot.arena >= m_arenas.size())
            continue;
        Player* pPlayer = FindPlayer(slot.guid);
        if (!pPlayer || !pPlayer->IsAlive() || pPlayer->IsInFlight())
            continue;
        HdArena& arena = m_arenas[slot.arena];
        if (outsideOnly && arena.InArea(pPlayer->GetPositionX(), pPlayer->GetPositionY()))
            continue;
        HdPoint const p = arena.CellToWorld(HdGrid::ExitCell());
        pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, arena.GetDirection());
    }
}

void HdGame::ResetUnits()
{
    for (HdArena& arena : m_arenas)
        for (auto const& tower : arena.GetTowers())
            if (Creature* pUnit = FindCreature(tower.first))
                HdUnitResetToHome(pUnit);
    // Konec kola i pro zive hrdiny: plne zdravi a mana, jako jednotky (do dalsi vlny se jinak
    // regenerace WoW nestihne). Padli ozivaji zvlast (UpdateDeadHeroes).
    if (IsRunning())
        for (HdPlayerSlot const& slot : m_players)
            if (Player* pPlayer = FindPlayer(slot.guid))
                if (pPlayer->IsAlive())
                {
                    pPlayer->SetHealth(pPlayer->GetMaxHealth());
                    pPlayer->SetPower(pPlayer->getPowerType(), pPlayer->GetMaxPower(pPlayer->getPowerType()));
                }
}

// ---- boss ---------------------------------------------------------------------------------------

void HdGame::StartBossRun(HdWaveInfo const* wave)
{
    if (m_waveRunning || !m_boss.IsEmpty())
        return;
    // Bez vlny (Boss kolo ve vyvojarskem okne): cisla boje z prvniho bosse v tabulce vln, at se zkouska
    // chova jako boss ve hre. Driv mel ranu 0, a nepritel s ranou 0 nebojuje: sel k hradu, delal jen
    // mechaniky a hrdinu si nevsimal. Odmena a poskozeni hradu zustavaji zkusebni.
    HdWaveInfo const* stats = wave;
    if (!stats && (!m_waveTable.empty() || LoadWaves()))
        for (HdWaveInfo const& w : m_waveTable)
            if (w.boss)
            {
                stats = &w;
                break;
            }
    uint32 const entry = stats ? stats->entry : uint32(NPC_HD_BOSS);
    uint32 const players = IsRunning() ? std::max<uint32>(1, uint32(m_players.size())) : 1;
    uint32 const health = EnemyHealth(stats ? stats->health : uint32(HD_BOSS_HEALTH)) * players;
    // Posledni boss hry u hradu hrad znici; boss uprostred hry ubere castle_damage (0 = polovinu).
    uint32 damage = uint32(HD_BOSS_DAMAGE);
    if (wave)
        damage = IsFinalBoss() ? m_castle->GetMaxHealth()
            : (wave->castleDamage ? wave->castleDamage : m_castle->GetMaxHealth() / 2);

    // Body trasy po HD_BOSS_POINT_STEP yardech od startu az pred hrad (cela trasa
    // lezi na srovnane herni plose, vyska je vyska hradu).
    std::vector<HdPoint> path;
    for (float d = HD_BOSS_START_DIST - HD_BOSS_POINT_STEP; d > HD_CASTLE_STOP_DIST; d -= HD_BOSS_POINT_STEP)
        path.push_back(m_bossLane.LocalToWorld(d, 0.0f));
    path.push_back(m_bossLane.LocalToWorld(HD_CASTLE_STOP_DIST, 0.0f));

    HdPoint const s = m_bossLane.LocalToWorld(HD_BOSS_START_DIST, 0.0f);
    float const facing = HdNormalizeAngle(m_castle->GetOrientation() + M_PI_F); // celem k hradu
    Creature* pBoss = m_castle->SummonCreature(entry, s.x, s.y, s.z, facing,
                                               TEMPSUMMON_CORPSE_TIMED_DESPAWN, HD_CORPSE_DESPAWN_MS);
    if (!pBoss)
    {
        HdLogErr("HeroDefense: nepodarilo se vytvorit bosse %u (chybi SQL?)", entry);
        // Hra nesmi zustat stat (vlna 20 bez bosse, test 18. 11.): hlaska a dalsi stavebni faze.
        Announce("Boss se nepodarilo vytvorit (chybi v databazi, spust Aktualizovat.bat). Hra pokracuje dalsi vlnou.", 'X');
        if (wave && IsRunning())
            m_nextWaveTimer = m_config.buildMs;
        return;
    }

    hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pBoss->AI());
    if (!pAI)
    {
        HdLogErr("HeroDefense: NPC %u nema skript hd_enemy", entry);
        pBoss->DespawnOrUnsummon();
        return;
    }

    pBoss->SetMaxHealth(health);
    pBoss->SetHealth(health);
    if (stats)
        pBoss->SetSpeed(MOVE_RUN, stats->speed);
    pAI->m_castleDamage = damage;
    pAI->m_bounty = wave ? wave->bounty : 0;
    pAI->m_xp = wave ? wave->xp : 0;
    pAI->m_damage = stats ? EnemyDamage(stats->damage) : 0;
    pAI->m_attackMs = stats ? stats->attackMs : 2000;
    pAI->m_armorPct = stats ? stats->armorPct : 0;
    pAI->m_resistPct = stats ? stats->resistPct : 0;
    pAI->SetPath(m_castle->GetGUID(), HD_ARENA_BOSS, path, 0); // 0 bodu v arene: cela trasa je mimo areny
    pAI->InitTraits(0, 'B');    // lebka u ukazatele zivotu
    pAI->m_centerReach = HdLoadBossReach(entry);    // dosah rany od stredu (hd_boss), 0 = po staru
    // Mechaniky (hd_boss_ability), nactou se pri kazdem bossovi: ladi se bez restartu serveru.
    std::vector<HdBossAbility> abilities = HdLoadBossAbilities(entry);
    if (!abilities.empty())
        pAI->m_mechanics = std::make_unique<HdBossMechanics>(pAI, this, std::move(abilities));
    m_boss = pBoss->GetGUID();
    m_bossLane.AddEnemy(m_boss);    // jednotky na nej utoci pres linku bosse (EnemiesInRange)
    SendUnitsToBoss();

    Announce(std::string(wave ? "Vlna " + std::to_string(wave->wave) + ": " + wave->name + "! " : "")
        + "Boss se blizi po zavodni draze! Vsichni k hradu!", 'B', pBoss->GetNativeDisplayId(), "B");
}

void HdGame::SpawnBossAdds(uint32 entry, uint32 count, uint32 traits, uint32 health, uint32 damage, float x, float y, float z)
{
    if (m_boss.IsEmpty())
        return;
    Creature* pBoss = FindCreature(m_boss);
    hd_enemyAI* pBossAI = pBoss ? dynamic_cast<hd_enemyAI*>(pBoss->AI()) : nullptr;
    if (!pBossAI)
        return;
    // Cesta k hradu od nejblizsiho bodu trasy bosse pred nimi.
    size_t start = pBossAI->m_next < pBossAI->m_path.size() ? pBossAI->m_next : pBossAI->m_path.size() - 1;
    for (uint32 k = 0; k < count; ++k)
    {
        float const angle = 2.0f * M_PI_F * float(k) / float(std::max<uint32>(1, count));
        float const sx = x + 6.0f * std::cos(angle), sy = y + 6.0f * std::sin(angle);
        Creature* pAdd = m_castle->SummonCreature(entry, sx, sy, z, pBoss->GetOrientation(),
                                                  TEMPSUMMON_CORPSE_TIMED_DESPAWN, HD_CORPSE_DESPAWN_MS);
        hd_enemyAI* pAI = pAdd ? dynamic_cast<hd_enemyAI*>(pAdd->AI()) : nullptr;
        if (!pAI)
        {
            if (pAdd)
                pAdd->DespawnOrUnsummon();
            HdLogErr("HeroDefense: pomocnik bosse %u nema skript hd_enemy (chybi SQL?)", entry);
            continue;
        }
        pAdd->SetMaxHealth(health);
        pAdd->SetHealth(health);
        pAdd->SetSpeed(MOVE_RUN, HD_ENEMY_CHASE_RATE);   // o kousek rychlejsi nez hrdina
        pAI->m_add = true;
        pAI->m_castleDamage = 10;
        pAI->m_bounty = pBossAI->m_bounty / 50;
        pAI->m_xp = pBossAI->m_xp / 50;
        pAI->m_damage = damage;
        pAI->m_attackMs = 1500;
        pAI->m_armorPct = pBossAI->m_armorPct;
        pAI->m_resistPct = pBossAI->m_resistPct;
        pAI->SetPath(m_castle->GetGUID(), HD_ARENA_BOSS, pBossAI->m_path, 0, start);
        pAI->InitTraits(traits, HdEnemyRole(traits, m_current));
        m_bossLane.AddEnemy(pAdd->GetGUID());
    }
}

void HdGame::SendUnitsToBoss()
{
    // Boss jen s hrdiny (17. 11. 2026): jednotky zustanou ve svych arenach. Kazda arena ma svuj pruh
    // napric linkou (v poradi obsazovani), hrdina te areny se portne na nej.
    float const width = 2.0f * (HD_BOSS_LANE_HALF - 1.0f);
    float const slot = m_activeCount ? width / float(m_activeCount) : width;
    for (uint8 i = 0; i < m_activeCount; ++i)
    {
        float const center = -HD_BOSS_LANE_HALF + 1.0f + slot * (float(i) + 0.5f);
        // Hrdina te areny (zivy, ve hre) se portne k bossovi, at nemusi dobihat.
        for (HdPlayerSlot const& playerSlot : m_players)
        {
            if (playerSlot.arena != m_order[i])
                continue;
            Player* pPlayer = FindPlayer(playerSlot.guid);
            if (!pPlayer || !pPlayer->IsAlive() || pPlayer->IsInFlight())
                continue;
            HdPoint const p = m_bossLane.LocalToWorld(HD_UNIT_BOSS_FORMATION - HD_HERO_BOSS_BEHIND, center);
            pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, m_castle->GetOrientation());
        }
    }
}

// ---- cheaty vln a zatezovy test -----------------------------------------------------------------

void HdGame::CheatKillWave()
{
    if (!m_boss.IsEmpty())
    {
        // Smrt bez vraha: zadna odmena, OnEnemyGone vyhodnoti vyhru.
        if (Creature* pBoss = FindCreature(m_boss))
            if (pBoss->IsAlive())
                Unit::DealDamage(pBoss, pBoss, pBoss->GetHealth(), nullptr, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
        return;
    }
    if (!m_waveRunning)
    {
        m_castle->Say("Zadna vlna nebezi.", LANG_UNIVERSAL);
        return;
    }
    // Zbytek vlny se uz nevyvola, nepratele zmizi; konec vlny pozna Update.
    m_toSpawn = 0;
    for (size_t i = 0; i < m_arenas.size(); ++i)
        m_arenas[i].DespawnEnemies();
    m_castle->Say("Cheat: vlna zabita.", LANG_UNIVERSAL);
}

void HdGame::CheatNextWave()
{
    if (!m_boss.IsEmpty())
    {
        m_castle->Say("Bezi boss, dalsi vlna neni.", LANG_UNIVERSAL);
        return;
    }
    if (m_waveRunning)
    {
        m_toSpawn = 0;
        for (size_t i = 0; i < m_arenas.size(); ++i)
            m_arenas[i].DespawnEnemies();
        m_waveRunning = false;
    }
    if (IsRunning() && m_nextWave >= m_waveTable.size())
    {
        m_castle->Say("Vsechny vlny uz probehly.", LANG_UNIVERSAL);
        return;
    }
    StartWave();
}

void HdGame::CheatJumpToWave(uint32 wave)
{
    if (m_waveTable.empty() && !LoadWaves())
        return;
    size_t index = m_waveTable.size();
    for (size_t i = 0; i < m_waveTable.size(); ++i)
        if (m_waveTable[i].wave == wave)
            index = i;
    if (index == m_waveTable.size())
    {
        m_castle->Say(("Vlna " + std::to_string(wave) + " v tabulce hd_wave neni.").c_str(), LANG_UNIVERSAL);
        return;
    }
    StopWave(); // bezici vlna i boss pryc, jednotky zpet
    m_waveRunning = false;
    if (IsRunning())
        m_waves = uint32(index);    // StartWaveAt pricte tuto
    StartWaveAt(index);
}

void HdGame::CheatStressTest()
{
    if (m_waveTable.empty() && !LoadWaves())
        return;
    StopWave(); // bezici vlna i boss pryc
    m_nextWaveTimer = -1;
    if (!IsRunning())
        SetActiveArenas(HD_ARENA_COUNT); // v lobby plna zatez: vsech 8 aren

    // Nepritel z vlny 1 (prvni ne-boss vlna), jen vic a rychleji za sebou.
    HdWaveInfo wave = m_waveTable[0];
    for (HdWaveInfo const& w : m_waveTable)
        if (!w.boss)
        {
            wave = w;
            break;
        }
    wave.name = "Zatezovy test";
    wave.count = HD_STRESS_COUNT;
    wave.intervalMs = HD_STRESS_INTERVAL_MS;
    wave.castleDamage = 0;          // hrad vydrzi, test muze dobehnout
    wave.health = HD_STRESS_HEALTH; // nepratele projdou celou arenou pod palbou vsech vezi
    wave.bounty = 0;
    wave.xp = 0;

    // Areny plne vezi, volna jen cesta prostredkem (zed a dosavadni veze pryc).
#if HD_TOWER_MAZE
    if (m_wallOn)
        ToggleWall();
#endif
    DemolishTowers();
    uint32 arenas = 0;
    uint32 towers = 0;
    for (uint8 i = 0; i < m_activeCount; ++i)
    {
        if (IsRunning() && !ArenaHasOnlinePlayer(m_order[i]))
            continue;
        ++arenas;
        towers += ActiveArena(i).FillTowersForStress();
    }

    wave.groups.clear();
    wave.traits = 0;
    m_current = wave;
    BuildSpawnList(m_current);
    m_waveRunning = true;
    m_toSpawn = uint32(m_spawnList.size());
    m_spawnTimer = 0;
    m_stress = StressStats();
    m_stress.on = true;

    HdLogInfo("HD zatez: start, %u aren, %u vezi, %u x %u nepratel (entry %u, HP %u), rozestup %u ms",
             arenas, towers, arenas, wave.count, wave.entry, wave.health, wave.intervalMs);
    Announce("Zatezovy test: " + std::to_string(arenas) + " aren, " + std::to_string(towers) + " vezi, "
        + std::to_string(arenas * wave.count) + " nepratel");
}

void HdGame::UpdateStress(uint32 diff)
{
    StressStats& s = m_stress;
    uint32 enemies = 0;
    for (size_t i = 0; i < m_arenas.size(); ++i)
        enemies += m_arenas[i].EnemyCount();
    s.peakEnemies = std::max(s.peakEnemies, enemies);
    s.elapsed += diff;
    s.window += diff;
    ++s.ticks;
    s.sum += diff;
    s.max = std::max(s.max, diff);
    ++s.totalTicks;
    s.totalSum += diff;
    s.totalMax = std::max(s.totalMax, diff);

    if (s.window >= 5000)
    {
        HdLogInfo("HD zatez: %3u s, nepratel %u, tick mapy prumer %u ms, max %u ms",
                 s.elapsed / 1000, enemies, s.sum / s.ticks, s.max);
        s.window = s.ticks = s.sum = s.max = 0;
    }

    if (m_waveRunning)
        return;
    // Konec testu (vsichni nepratele dosli nebo padli, nebo vlnu ukoncil cheat).
    s.on = false;
    char buf[160];
    snprintf(buf, sizeof(buf), "Zatezovy test hotov: %u s, max %u nepratel, tick prumer %u ms, max %u ms",
             s.elapsed / 1000, s.peakEnemies, s.totalTicks ? s.totalSum / s.totalTicks : 0, s.totalMax);
    HdLogInfo("HD zatez: %s", buf);
    Announce(buf);
    DemolishTowers(); // veze testu pryc

}
