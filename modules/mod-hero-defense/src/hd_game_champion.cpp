/*
 * Hero Defense - elita na zavolani (changelog 30): hrac si do pristi vlny zavola silnejsiho nepritele
 * s vetsi odmenou. Cast tridy HdGame (hd_game.h).
 *
 * Ve hre se ji rika "elita" nebo "elitni nepritel". V kodu je to "champion" (HD_TRAIT_CHAMPION), protoze
 * "elite" (HD_TRAIT_ELITE, HD_ELITE_*) uz znamena minibosse vlny.
 *
 * Vyvolavac elit (NPC_HD_CHAMPION_CALLER) stoji v arene kazdeho hrace vedle Cerneho trhu
 * (HdGame::SpawnMerchants, hd_game_loot.cpp) a slouzi jen hraci sve areny. Zavolat jde jen ve stavebni
 * fazi a jen do bezne vlny (k bossovi ne), jednou na vlnu a bez moznosti to vzit zpet: ostatni hraci
 * dostanou oznameni a zvuk (addon: druh hlasky L, zvuk Elite). Nejdriv jde do vlny hd_config
 * champion_from_wave (11, tedy az po prvnim bossovi): drive by byla elita skoro bez rizika.
 *
 * Na zacatku vlny se hraci vylosuje jeden nepritel jeho areny, hlavni i ze skupiny, tedy i miniboss
 * vlny (PickChampions). Ten ma nasobene zivoty a ranu (z rany vychazi i vybuch minibosse a strela
 * strelce), dava nasobene goldy a XP (hd_config champion_*_pct), je vetsi (HD_CHAMPION_SCALE) a klient
 * mu kresli zlaty ramecek ukazatele zivotu (radek ER, znak E za roli). Zabity v arene da vzdy kus
 * vybavy s o neco lepsi raritou (HdGame::RollLoot, HD_DROP_CHAMPION); kdyz z areny utece, nepadne
 * z nej nic jako z kazdeho uprchlika.
 */

#include "hd_compat.h"
#include "hd_game.h"
#include "hd_game_internal.h"
#include "hd_log.h"

using namespace HeroDefense;

HdWaveInfo const* HdGame::ChampionWave() const
{
    return m_nextWave < m_waveTable.size() ? &m_waveTable[m_nextWave] : nullptr;
}

std::string HdGame::CanCallChampion(Player* pPlayer, Creature* pCaller) const
{
    auto owner = pCaller ? m_championCallers.find(pCaller->GetGUID()) : m_championCallers.end();
    if (!pPlayer || !IsRunning() || owner == m_championCallers.end())
        return "Elitu jde zavolat jen ve hre.";
    if (owner->second != pPlayer->GetGUID())
        return "Vyvolavac elit slouzi jen hraci sve areny.";
    if (m_paused)
        return "Behem pauzy elitu zavolat nejde.";
    if (!Counting())
        return "Elitu jde zavolat jen ve stavebni fazi mezi vlnami.";
    HdWaveInfo const* wave = ChampionWave();
    if (!wave)
        return "Zadna dalsi vlna uz neprijde.";
    if (wave->wave < m_config.championFromWave)
        return "Elitu jde zavolat az do vlny " + std::to_string(m_config.championFromWave) + " a pozdejsich.";
    if (wave->boss)
        return "Pristi vlna je boss, k nemu elitu zavolat nejde.";
    if (m_championCalls.count(pPlayer->GetGUID()))
        return "Elitu uz mas na pristi vlnu zavolanou.";

    return "";
}

std::string HdGame::CallChampion(Player* pPlayer, Creature* pCaller)
{
    std::string const error = CanCallChampion(pPlayer, pCaller);
    if (!error.empty())
        return error;

    m_championCalls.insert(pPlayer->GetGUID());
    HdLogEvent("Elita: %s si zavolal elitu do vlny %u", pPlayer->GetName().c_str(), ChampionWave()->wave);
    Announce(std::string(pPlayer->GetName().c_str()) + " si do pristi vlny zavolal elitniho nepritele!", 'L');
    Sound("Elite");
    return "";
}

void HdGame::PickChampions()
{
    m_championPick.assign(m_arenas.size(), -1);
    if (!m_spawnList.empty())
        for (HdPlayerSlot const& slot : m_players)
        {
            if (slot.arena >= m_arenas.size() || !m_championCalls.count(slot.guid))
                continue;

            uint32 const index = urand(0, uint32(m_spawnList.size()) - 1);
            m_championPick[slot.arena] = int32(index);
            CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(m_spawnList[index].entry);
            char const* name = info ? info->Name.c_str() : "nepritel";
            HdLogEvent("Elita: %s ma ve vlne %u elitniho nepritele %s", slot.name.c_str(), m_current.wave, name);
            if (Player* pPlayer = FindPlayer(slot.guid))
                HdSysMsg(pPlayer, "|cffffd100Elita:|r v teto vlne je elitni %s.", name);
        }
    m_championCalls.clear();
}

HdSpawnSpec HdGame::SpawnSpecFor(uint8 arena, uint32 index) const
{
    HdSpawnSpec spec = m_spawnList[index];
    if (arena < m_championPick.size() && m_championPick[arena] == int32(index))
    {
        spec.traits |= HD_TRAIT_CHAMPION;
        spec.health = uint32(std::max<uint64>(1, uint64(spec.health) * m_config.championHealthPct / 100));
        spec.damage = uint32(uint64(spec.damage) * m_config.championDamagePct / 100);
        spec.rewardPct = m_config.championRewardPct;
        spec.scale = HD_CHAMPION_SCALE;
    }
    return spec;
}
