/*
 * Hero Defense - nacitani tabulek hry z databaze (vlny, jednotky, nastaveni, loot).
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

using namespace HeroDefense;

uint32 HdGame::EnemyShot(uint32 entry) const
{
    auto itr = m_enemyShots.find(entry);
    return itr != m_enemyShots.end() ? itr->second : uint32(HD_SPELL_ENEMY_SHOT);
}

bool HdGame::LoadWaves()
{
    m_waveTable.clear();
    QueryResult result = HdWorldPQuery(
        "SELECT `wave`, `name`, `creature_entry`, `count`, `health`, `speed`, `castle_damage`, "
        "`spawn_interval_ms`, `bounty`, `xp`, `is_boss`, `chest_gold`, `damage`, `attack_ms`, `armor_pct`, `resist_pct`, `trait` "
        "FROM `hd_wave` ORDER BY `wave`");
    if (!result)
    {
        HdLogErr("HeroDefense: tabulka hd_wave je prazdna nebo chybi (hero_defense_waves.sql)");
        return false;
    }
    do
    {
        Field* f = result->Fetch();
        HdWaveInfo wave;
        wave.wave = f[0].Get<uint32>();
        wave.name = f[1].Get<std::string>();
        wave.entry = f[2].Get<uint32>();
        wave.count = f[3].Get<uint32>();
        wave.health = f[4].Get<uint32>();
        wave.speed = f[5].Get<float>();
        wave.castleDamage = f[6].Get<uint32>();
        wave.intervalMs = f[7].Get<uint32>();
        wave.bounty = f[8].Get<uint32>();
        wave.xp = f[9].Get<uint32>();
        wave.boss = f[10].Get<uint32>() != 0;
        wave.chestGold = f[11].Get<uint32>();
        wave.damage = f[12].Get<uint32>();
        wave.attackMs = std::max<uint32>(300, f[13].Get<uint32>());
        wave.armorPct = std::min(f[14].Get<uint32>(), HD_MAX_RESIST_PCT);
        wave.resistPct = std::min(f[15].Get<uint32>(), HD_MAX_RESIST_PCT);
        wave.traits = HdParseTraits(f[16].Get<std::string>());
        m_waveTable.push_back(wave);
    } while (result->NextRow());

    // Skupiny navic (assassini, lecitele, stitonosi): HERO_DEFENSE_BALANCE.md, krok 4.
    QueryResult groups = HdWorldPQuery(
        "SELECT `wave`, `creature_entry`, `count`, `trait`, `health_pct`, `damage_pct`, `speed_pct` "
        "FROM `hd_wave_group` ORDER BY `wave`, `creature_entry`");
    if (groups)
        do
        {
            Field* f = groups->Fetch();
            HdWaveGroup g;
            uint32 const waveNo = f[0].Get<uint32>();
            g.entry = f[1].Get<uint32>();
            g.count = f[2].Get<uint32>();
            g.traits = HdParseTraits(f[3].Get<std::string>());
            g.healthPct = f[4].Get<uint32>();
            g.damagePct = f[5].Get<uint32>();
            g.speedPct = f[6].Get<uint32>();
            CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(g.entry);
            if (!info || !g.count)
            {
                HdLogErr("HeroDefense: hd_wave_group vlny %u: nepritel %u chybi (hero_defense_waves.sql)", waveNo, g.entry);
                continue;
            }
            g.name = info->Name;
            for (HdWaveInfo& w : m_waveTable)
                if (w.wave == waveNo)
                    w.groups.push_back(g);
        } while (groups->NextRow());

    // Strely strelcu (HD_TRAIT_RANGED): kouzlo musi klient i server znat, jinak plati vychozi sip.
    m_enemyShots.clear();
    if (QueryResult shots = HdWorldPQuery("SELECT `creature_entry`, `spell` FROM `hd_enemy_shot`"))
        do
        {
            Field* f = shots->Fetch();
            uint32 const spell = f[1].Get<uint32>();
            if (sSpellMgr->GetSpellInfo(spell))
                m_enemyShots[f[0].Get<uint32>()] = spell;
            else
                HdLogErr("HeroDefense: hd_enemy_shot: kouzlo %u nepritele %u neexistuje", spell, f[0].Get<uint32>());
        } while (shots->NextRow());
    return true;
}

void HdGame::LoadTowerStats()
{
    m_towerStats.clear();
    m_rankedStats.clear();
    m_towerStatsLoaded = true;
    if (!LoadTowerRows())
        return;
    ComputeTowerTiers();
    LoadUnitRoles();
    LoadUnitStats();
}

// Radky hd_tower se schopnosti jednotky (hd_tower_ability). false = tabulka je prazdna nebo chybi.
bool HdGame::LoadTowerRows()
{
    QueryResult result = HdWorldPQuery(
        "SELECT `t`.`entry`, `line`, `parent`, `name`, `description`, `cost`, `t`.`damage_min`, `t`.`damage_max`, "
        "`attack_interval_ms`, `range_yd`, `targets`, `projectile_spell`, `splash_radius`, `splash_pct`, "
        "`chain_count`, `chain_radius`, `chain_pct`, `t`.`dot_pct`, `t`.`dot_ms`, `dot_chance`, `dot_spell`, "
        "`t`.`slow_pct`, `slow_ms`, `vuln_pct`, `vuln_ms`, `crit`, `melee`, `impact_spell`, "
        "COALESCE(`a`.`ability`, ''), COALESCE(`a`.`cooldown_ms`, 0), COALESCE(`a`.`radius`, 0), "
        "COALESCE(`a`.`duration_ms`, 0), COALESCE(`a`.`damage_min`, 0), COALESCE(`a`.`damage_max`, 0), "
        "COALESCE(`a`.`value`, 0), COALESCE(`a`.`count`, 0), COALESCE(`a`.`dot_pct`, 0), COALESCE(`a`.`dot_ms`, 0), "
        "COALESCE(`a`.`slow_pct`, 0), COALESCE(`a`.`summon_entry`, 0), COALESCE(`a`.`spell`, 0), "
        "COALESCE(`a`.`visual_spell`, 0), COALESCE(`a`.`health`, 0), COALESCE(`a`.`armor`, 0) "
        "FROM `hd_tower` `t` LEFT JOIN `hd_tower_ability` `a` ON `a`.`entry` = `t`.`entry`");
    if (!result)
    {
        HdLogErr("HeroDefense: tabulka hd_tower je prazdna nebo chybi (hero_defense_towers.sql)");
        return false;
    }
    do
    {
        Field* f = result->Fetch();
        HdTowerStats stats;
        stats.entry = f[0].Get<uint32>();
        stats.line = uint8(f[1].Get<uint32>());
        stats.parent = f[2].Get<uint32>();
        stats.name = f[3].Get<std::string>();
        stats.description = f[4].Get<std::string>();
        stats.cost = HdGoldUp(f[5].Get<uint32>());     // jen cele goldy
        stats.damageMin = f[6].Get<uint32>();
        stats.damageMax = std::max(stats.damageMin, f[7].Get<uint32>());
        stats.intervalMs = std::max<uint32>(100, f[8].Get<uint32>());
        stats.range = f[9].Get<float>();
        stats.targets = f[10].Get<uint32>();
        stats.spell = f[11].Get<uint32>();
        stats.splashRadius = f[12].Get<float>();
        stats.splashPct = f[13].Get<uint32>();
        stats.chainCount = f[14].Get<uint32>();
        stats.chainRadius = f[15].Get<float>();
        stats.chainPct = f[16].Get<uint32>();
        stats.dotPct = f[17].Get<uint32>();
        stats.dotMs = f[18].Get<uint32>();
        stats.dotChance = f[19].Get<uint32>();
        stats.dotSpell = f[20].Get<uint32>();
        stats.slowPct = f[21].Get<uint32>();
        stats.slowMs = f[22].Get<uint32>();
        stats.vulnPct = f[23].Get<uint32>();
        stats.vulnMs = f[24].Get<uint32>();
        stats.crit = f[25].Get<uint32>() != 0;
        stats.melee = f[26].Get<uint32>() != 0;
        stats.impactSpell = f[27].Get<uint32>();
        std::string const ability = f[28].Get<std::string>();
        stats.ability = HD_AB_NONE;
        for (uint8 i = 1; i < HD_AB_COUNT; ++i)
            if (ability == HD_ABILITY_CODES[i])
                stats.ability = HdAbility(i);
        if (!ability.empty() && stats.ability == HD_AB_NONE)
            HdLogErr("HeroDefense: vez %u ma neznamou schopnost '%s' (hd_tower_ability)", stats.entry, ability.c_str());
        stats.abCooldownMs = f[29].Get<uint32>();
        stats.abRadius = f[30].Get<float>();
        stats.abDurationMs = f[31].Get<uint32>();
        stats.abDamageMin = f[32].Get<uint32>();
        stats.abDamageMax = std::max(stats.abDamageMin, f[33].Get<uint32>());
        stats.abValue = f[34].Get<uint32>();
        stats.abCount = f[35].Get<uint32>();
        stats.abDotPct = f[36].Get<uint32>();
        stats.abDotMs = f[37].Get<uint32>();
        stats.abSlowPct = f[38].Get<uint32>();
        stats.abSummon = f[39].Get<uint32>();
        stats.abSpell = f[40].Get<uint32>();
        stats.abVisual = f[41].Get<uint32>();
        stats.abSummonHealth = f[42].Get<uint32>() * m_config.unitHealthPct / 100;   // jako zivoty jednotek
        stats.abSummonArmor = std::min<uint32>(90, f[43].Get<uint32>());
        // hd_config.unit_damage_pct: ladeni sily jednotek proti hrdinovi (HERO_DEFENSE_BALANCE.md).
        if (m_config.unitDamagePct != 100)
        {
            auto scale = [&](uint32 v) { return v ? std::max<uint32>(1, v * m_config.unitDamagePct / 100) : 0u; };
            stats.damageMin = scale(stats.damageMin);
            stats.damageMax = scale(stats.damageMax);
            stats.abDamageMin = scale(stats.abDamageMin);
            stats.abDamageMax = scale(stats.abDamageMax);
        }
        m_towerStats[stats.entry] = stats;
    } while (result->NextRow());
    return true;
}

// Uroven jednotky ve stromu vylepseni a zivoty podle ceny (po LoadTowerRows).
void HdGame::ComputeTowerTiers()
{
    // Uroven ve stromu vylepseni (pro panel veze).
    for (auto& itr : m_towerStats)
    {
        uint8 tier = 0;
        uint32 parent = itr.second.parent;
        while (parent && tier < 20)
        {
            auto p = m_towerStats.find(parent);
            if (p == m_towerStats.end())
                break;
            ++tier;
            parent = p->second.parent;
        }
        itr.second.tier = tier;
    }

    // Zivoty jednotky (HERO_DEFENSE_UNITS.md): zaklad + podle ceny stavby a vsech vylepseni k ni.
    for (auto& itr : m_towerStats)
    {
        uint32 invested = itr.second.cost;
        uint32 parent = itr.second.parent;
        for (uint8 guard = 0; parent && guard < 20; ++guard)
        {
            auto p = m_towerStats.find(parent);
            if (p == m_towerStats.end())
                break;
            invested += p->second.cost;
            parent = p->second.parent;
        }
        itr.second.treeCost = invested;
        itr.second.health = (HD_UNIT_HEALTH_BASE + invested / 10000 * HD_UNIT_HEALTH_PER_GOLD) * m_config.unitHealthPct / 100;
    }
}

void HdGame::LoadUnitRoles()
{
    // Role linii (hero_defense_units.sql): lecitel a tank. Chybejici tabulka nevadi (jednotky bez roli).
    if (QueryResult roles = HdWorldPQuery(
        "SELECT `line`, `heal_hp`, `heal_per_tier`, `heal_radius`, `heal_ms`, `tank`, `health_pct`, "
        "`taunt_radius`, `taunt_ms`, `magic`, `role` FROM `hd_unit_role`"))
    {
        do
        {
            Field* f = roles->Fetch();
            uint8 const line = uint8(f[0].Get<uint32>());
            for (auto& itr : m_towerStats)
            {
                HdTowerStats& stats = itr.second;
                if (stats.line != line)
                    continue;
                stats.healHp = f[1].Get<uint32>() + f[2].Get<uint32>() * stats.tier;
                stats.healRadius = f[3].Get<float>();
                stats.healMs = f[4].Get<uint32>();
                stats.tank = f[5].Get<uint32>() != 0;
                stats.health = stats.health * std::max<uint32>(1, f[6].Get<uint32>()) / 100;
                stats.tauntRadius = f[7].Get<float>();
                stats.tauntMs = f[8].Get<uint32>();
                stats.magic = f[9].Get<uint32>() != 0;
                stats.role = uint8(f[10].Get<uint32>());
            }
        } while (roles->NextRow());
    }
    else
        HdLogErr("HeroDefense: tabulka hd_unit_role chybi (hero_defense_units.sql), jednotky jsou bez roli");
}

void HdGame::LoadUnitStats()
{
    // Brneni a rychlost varianty (hero_defense_units.sql). Chybejici tabulka: bez brneni, rychlost 100 %.
    // Nemrtvi (changelog 75) maji navic vlastni zivoty, typ poskozeni, leceni a vlastnosti utoku.
    if (QueryResult unitStats = HdWorldPQuery(
        "SELECT `entry`, `armor_pct`, `speed_pct`, `health`, `dmg_type`, `heal_hp`, `heal_targets`, `revive_ms`, "
        "`cleave_count`, `cleave_pct`, `cleave_radius`, `enrage_chance`, `enrage_damage_pct`, `enrage_haste_pct`, "
        "`enrage_ms`, `enrage_icd_ms`, `coil_chance`, `coil_targets`, `coil_damage_min`, `coil_damage_max`, "
        "`explode_damage_min`, `explode_damage_max`, `explode_radius`, `attack_slow_pct`, `freeze_chance`, "
        "`freeze_radius`, `freeze_ms` FROM `hd_unit_stats`"))
    {
        auto scale = [&](uint32 v) { return v ? std::max<uint32>(1, v * m_config.unitDamagePct / 100) : 0u; };
        do
        {
            Field* f = unitStats->Fetch();
            auto itr = m_towerStats.find(f[0].Get<uint32>());
            if (itr == m_towerStats.end())
                continue;
            HdTowerStats& s = itr->second;
            s.armorPct = std::min<uint32>(90, f[1].Get<uint32>());
            s.speedPct = std::max<uint32>(10, f[2].Get<uint32>());
            // Vlastni zivoty misto vzorce podle ceny a role (hd_config.unit_health_pct plati dal).
            if (uint32 const health = f[3].Get<uint32>())
                s.health = std::max<uint32>(1, health * m_config.unitHealthPct / 100);
            switch (f[4].Get<uint32>())
            {
                case HD_DMG_PHYSICAL: s.magic = false; break;
                case HD_DMG_MAGIC:    s.magic = true;  break;
                case HD_DMG_PURE:     s.pure = true;   break;
                default: break;
            }
            if (uint32 const heal = f[5].Get<uint32>())
                s.healHp = heal;
            s.healTargets = f[6].Get<uint32>();
            s.reviveMs = f[7].Get<uint32>();
            s.cleaveCount = f[8].Get<uint32>();
            s.cleavePct = f[9].Get<uint32>();
            s.cleaveRadius = f[10].Get<float>();
            s.enrageChance = f[11].Get<uint32>();
            s.enrageDamagePct = f[12].Get<uint32>();
            s.enrageHastePct = f[13].Get<uint32>();
            s.enrageMs = f[14].Get<uint32>();
            s.enrageIcdMs = f[15].Get<uint32>();
            s.coilChance = f[16].Get<uint32>();
            s.coilTargets = f[17].Get<uint32>();
            // Poskozeni vlastnosti jako utok (hd_config.unit_damage_pct).
            s.coilDamageMin = scale(f[18].Get<uint32>());
            s.coilDamageMax = std::max(s.coilDamageMin, scale(f[19].Get<uint32>()));
            s.explodeDamageMin = scale(f[20].Get<uint32>());
            s.explodeDamageMax = std::max(s.explodeDamageMin, scale(f[21].Get<uint32>()));
            s.explodeRadius = f[22].Get<float>();
            s.attackSlowPct = std::min<uint32>(90, f[23].Get<uint32>());
            s.freezeChance = f[24].Get<uint32>();
            s.freezeRadius = f[25].Get<float>();
            s.freezeMs = f[26].Get<uint32>();
        } while (unitStats->NextRow());
    }
    else
        HdLogErr("HeroDefense: tabulka hd_unit_stats chybi (hero_defense_units.sql), jednotky jsou bez brneni");
}

HdTowerStats const* HdGame::GetTowerStats(uint32 entry)
{
    if (!m_towerStatsLoaded)
        LoadTowerStats();
    auto itr = m_towerStats.find(entry);
    return itr != m_towerStats.end() ? &itr->second : nullptr;
}

// Staty jedne jednotky: varianta s hodnosti (hd_config.unit_rank_*). Hodnost nasobi poskozeni utoku
// i schopnosti, zivoty (i vyvolanych) a leceni; ostatni (dosah, rychlost, aury, zpomaleni) nemeni.
// Vysledek se drzi v m_rankedStats (ukazatel plati do dalsiho nacteni tabulek).
HdTowerStats const* HdGame::GetUnitStats(Creature* pTower)
{
    if (!pTower)
        return nullptr;
    uint32 const variant = GetTowerVariant(pTower);
    HdTowerStats const* base = GetTowerStats(variant);
    uint32 const rank = GetTowerRank(pTower->GetGUID());
    if (!base || !rank || !m_config.unitRankBonusPct)
        return base;
    auto const key = std::make_pair(variant, rank);
    auto itr = m_rankedStats.find(key);
    if (itr != m_rankedStats.end())
        return &itr->second;
    HdTowerStats s = *base;
    uint32 const pct = 100 + rank * m_config.unitRankBonusPct;
    auto scale = [pct](uint32& v) { if (v) v = std::max<uint32>(1, uint32(uint64(v) * pct / 100)); };
    for (uint32* v : { &s.damageMin, &s.damageMax, &s.abDamageMin, &s.abDamageMax, &s.coilDamageMin, &s.coilDamageMax,
                       &s.explodeDamageMin, &s.explodeDamageMax, &s.healHp, &s.health, &s.abSummonHealth })
        scale(*v);
    // Hodnota schopnosti je poskozeni nebo leceni jen u nekterych: retezove leceni a Immolation Infernala.
    if (s.ability == HD_AB_CHAIN_HEAL || (s.ability == HD_AB_SUMMON && s.abSummon == NPC_HD_INFERNAL))
        scale(s.abValue);
    return &m_rankedStats.emplace(key, s).first->second;
}

uint32 HdGame::GetTowerRank(ObjectGuid tower) const
{
    auto itr = m_towerRank.find(tower);
    return itr != m_towerRank.end() ? itr->second : 0;
}

// Cena jedne hodnosti: unit_rank_cost_pct % ceny cele jednotky (stavba a vylepseni), cele goldy.
uint32 HdGame::RankCost(HdTowerStats const& stats) const
{
    return HdGoldUp(uint32(uint64(stats.treeCost) * m_config.unitRankCostPct / 100));
}

// Dalsi hodnost jde koupit jen na posledni urovni stromu (zadne dalsi vylepseni) a do unit_rank_max.
bool HdGame::CanRankUp(Creature* pTower)
{
    if (!pTower || !m_config.unitRankMax || !m_config.unitRankBonusPct)
        return false;
    uint32 const variant = GetTowerVariant(pTower);
    return GetTowerStats(variant) && GetUpgrades(variant).empty()
        && GetTowerRank(pTower->GetGUID()) < m_config.unitRankMax;
}

std::vector<HdTowerStats const*> HdGame::GetUpgrades(uint32 entry)
{
    if (!m_towerStatsLoaded)
        LoadTowerStats();
    std::vector<HdTowerStats const*> upgrades;
    for (auto const& itr : m_towerStats)
        if (itr.second.parent == entry)
            upgrades.push_back(&itr.second);
    return upgrades;
}

// Urovne Pokladnice (hd_income, hero_defense_config.sql): cena a prijem navic za vlnu v celych goldech.
void HdGame::LoadIncome()
{
    m_incomeLevels.clear();
    QueryResult result = HdWorldPQuery("SELECT `cost`, `income` FROM `hd_income` ORDER BY `level`");
    if (!result)
    {
        HdLogErr("HeroDefense: tabulka hd_income je prazdna nebo chybi (hero_defense_config.sql), Pokladnice nejde zvysovat");
        return;
    }
    do
    {
        Field* f = result->Fetch();
        HdIncomeLevel level;
        level.cost = f[0].Get<uint32>() * 10000;
        level.income = f[1].Get<uint32>() * 10000;
        m_incomeLevels.push_back(level);
    } while (result->NextRow() && m_incomeLevels.size() < 255);
}

void HdGame::LoadConfig()
{
    m_config = HdConfig();
    LoadIncome();
    QueryResult result = HdWorldPQuery("SELECT `name`, `value` FROM `hd_config`");
    if (!result)
    {
        HdLogErr("HeroDefense: tabulka hd_config je prazdna nebo chybi (hero_defense_config.sql), plati vychozi nastaveni");
        return;
    }
    do
    {
        Field* f = result->Fetch();
        std::string const name = f[0].Get<std::string>();
        uint32 const value = f[1].Get<uint32>();
        if (name == "first_build_s")
            m_config.firstBuildMs = value * IN_MILLISECONDS;
        else if (name == "build_s")
            m_config.buildMs = value * IN_MILLISECONDS;
        else if (name == "start_gold")
            m_config.startMoney = value * 10000;
        else if (name == "build_during_wave")
            m_config.buildDuringWave = value != 0;
        else if (name == "enemy_health_pct")
            m_config.enemyHealthPct = std::max<uint32>(1, value);
        else if (name == "enemy_health_level_pct")
            m_config.enemyHealthLevelPct = value;
        else if (name == "xp_pct")
            m_config.xpPct = value;
        else if (name == "unit_health_pct")
            m_config.unitHealthPct = std::max<uint32>(1, value);
        else if (name == "unit_damage_pct")
            m_config.unitDamagePct = std::max<uint32>(1, value);
        else if (name == "hero_damage_level_pct")
            m_config.heroDamageLevelPct = value;
        else if (name == "chests")
            m_config.chests = value != 0;
        else if (name == "loot_xp")
            m_config.lootXp = value;
        else if (name == "loot_normal_pct")
            m_config.lootNormalPct = std::min<uint32>(100, value);
        else if (name == "champion_health_pct")
            m_config.championHealthPct = std::max<uint32>(1, value);
        else if (name == "champion_damage_pct")
            m_config.championDamagePct = std::max<uint32>(1, value);
        else if (name == "champion_reward_pct")
            m_config.championRewardPct = value;
        else if (name == "champion_from_wave")
            m_config.championFromWave = value;
        else if (name == "income_base")
            m_config.incomeBase = value * 10000;
        else if (name == "income_step_waves")
            m_config.incomeStepWaves = value;
        else if (name == "sell_pct")
            m_config.sellPct = std::min<uint32>(100, value);
        else if (name == "rage_per_hit")
            m_config.ragePerHit = std::min<uint32>(100, value);
        else if (name == "rage_per_boss_hit")
            m_config.ragePerBossHit = std::min<uint32>(100, value);
        else if (name == "rage_per_mechanic")
            m_config.ragePerMechanic = std::min<uint32>(100, value);
        else if (name == "enemy_damage_pct")
            m_config.enemyDamagePct = std::max<uint32>(1, value);
        else if (name == "unit_rank_max")
            m_config.unitRankMax = std::min<uint32>(100, value);
        else if (name == "unit_rank_cost_pct")
            m_config.unitRankCostPct = std::max<uint32>(1, value);
        else if (name == "unit_rank_bonus_pct")
            m_config.unitRankBonusPct = value;
        else if (name == "unit_dot_rolling")
            m_config.unitDotRolling = value != 0;
        else if (name == "unit_aoe_max_targets")
            m_config.unitAoeMaxTargets = value;
        else
            HdLogErr("HeroDefense: neznamy radek hd_config '%s'", name.c_str());
    } while (result->NextRow());
}

void HdGame::LoadLoot()
{
    HdItems::Load();    // hd_item, hd_affix (hero_defense_items.sql)
}
