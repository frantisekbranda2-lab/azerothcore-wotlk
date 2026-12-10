/*
 * Hero Defense - jednotky hrace (veze): stavba, vylepseni, prodej, vlastnik a arena jednotky.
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

char const* HdGame::PlaceTower(Creature* pTower, Player* pBuilder)
{
    HdCell cell;
    if (IsRunning())
    {
        // Ve hre jen ve vlastni arene stavitele.
        uint8 const own = pBuilder ? GetPlayerArena(pBuilder->GetGUID()) : uint8(HD_ARENA_NONE);
        if (own == HD_ARENA_NONE)
            return "Nejsi ve hre. Pripoj se v okne Statistiky.";
        HdArena& arena = m_arenas[own];
        if (!arena.CellAt(pTower->GetPositionX(), pTower->GetPositionY(), cell))
            return "Stavet muzes jen ve sve arene.";
        if (m_paused)
            return "Behem pauzy se nestavi.";
        if (!m_config.buildDuringWave && (m_waveRunning || !m_boss.IsEmpty()))
            return "Stavet se da jen ve stavebni fazi mezi vlnami.";
        // Vez stoji goldy (hd_tower.cost), zaplati se az po uspesnem postaveni.
        HdTowerStats const* stats = GetTowerStats(pTower->GetEntry());
        uint32 const cost = stats ? stats->cost : 0;
        if (pBuilder->GetMoney() < cost)
            return "Nemas dost goldu na tuto vez.";
        char const* reason = arena.TryBuildTower(pTower);
        if (!reason && cost)
        {
            pBuilder->ModifyMoney(-int32(cost));
            if (HdPlayerSlot* slot = FindSlot(pBuilder->GetGUID()))
                slot->goldSpent += cost;
            m_towerInvested[pTower->GetGUID()] = cost;
            // Building Hammer: sance, ze jednotka vrati svou cenu. Jednotka zdarma se pak pocita jako
            // nezaplacena (prodej za ni nic nevrati, jen za pozdejsi vylepseni): s prodejem za 100 % by
            // jinak stavet a prodavat dokola davalo goldy zadarmo.
            if (uint32 const hammer = HdItems::Trinket(pBuilder, HD_TR_HAMMER))
                if (roll_chance_i(int32(hammer)))
                {
                    pBuilder->ModifyMoney(int32(cost));
                    m_towerInvested[pTower->GetGUID()] = 0;
                    HdSysMsg(pBuilder, "|cffffd100Building Hammer:|r jednotka zdarma (+%ug).", cost / 10000);
                    HdItems::ShowProc(pBuilder, false, HD_TR_HAMMER, "Building Hammer: zdarma");
                }
        }
        return reason;
    }

    for (uint8 i = 0; i < m_activeCount; ++i)
    {
        HdArena& arena = ActiveArena(i);
        if (arena.CellAt(pTower->GetPositionX(), pTower->GetPositionY(), cell))
            return arena.TryBuildTower(pTower);
    }
    return "Vez se da postavit jen na mrizce aktivni areny.";
}

void HdGame::OnTowerGone(Creature* pTower)
{
    for (size_t i = 0; i < m_arenas.size(); ++i)
        m_arenas[i].ForgetTower(pTower->GetGUID());
    m_towerInvested.erase(pTower->GetGUID());
    m_towerVariant.erase(pTower->GetGUID());
    m_towerRank.erase(pTower->GetGUID());
}

uint32 HdGame::GetTowerVariant(Creature* pTower) const
{
    auto itr = m_towerVariant.find(pTower->GetGUID());
    return itr != m_towerVariant.end() ? itr->second : pTower->GetEntry();
}

ObjectGuid HdGame::GetTowerOwner(Creature* pTower)
{
    if (!pTower || !pTower->IsSummon())
        return ObjectGuid();
    ObjectGuid const summoner = pTower->ToTempSummon()->GetSummonerGUID();
    return summoner.IsPlayer() ? summoner : ObjectGuid();
}

uint8 HdGame::GetUnitTowerArena(Creature* pCreature) const
{
    if (!pCreature)
        return HD_ARENA_NONE;
    if (HdIsMinion(pCreature->GetEntry()))
    {
        if (!pCreature->IsSummon())
            return HD_ARENA_NONE;
        return GetTowerArena(pCreature->ToTempSummon()->GetSummonerGUID());
    }
    return GetTowerArena(pCreature->GetGUID());
}

uint32 HdGame::GetTowerInvested(ObjectGuid tower) const
{
    auto itr = m_towerInvested.find(tower);
    return itr != m_towerInvested.end() ? itr->second : 0;
}

uint32 HdGame::GetTowerSellValue(ObjectGuid tower) const
{
    return HdGoldUp(uint32(uint64(GetTowerInvested(tower)) * m_config.sellPct / 100));
}

char const* HdGame::CanManageTower(Player* pPlayer, Creature* pTower)
{
    if (!pTower || !pTower->IsAlive() || !HdIsTower(pTower->GetEntry()))
        return "Vyber vez.";
    uint8 const arena = GetTowerArena(pTower->GetGUID());
    if (arena == HD_ARENA_NONE)
        return "Vez jeste nestoji na mrizce.";
    if (!IsRunning())
        return nullptr; // lobby (ladeni): kdokoli, zdarma
    if (GetTowerOwner(pTower) != pPlayer->GetGUID() || GetPlayerArena(pPlayer->GetGUID()) != arena)
        return "To neni tvoje vez.";
    if (m_paused)
        return "Behem pauzy se nevylepsuje ani neprodava.";
    if (!m_config.buildDuringWave && (m_waveRunning || !m_boss.IsEmpty()))
        return "Vylepsovat a prodavat se da jen ve stavebni fazi mezi vlnami.";
    return nullptr;
}

char const* HdGame::UpgradeTower(Player* pPlayer, Creature* pTower, uint32 toEntry)
{
    if (char const* reason = CanManageTower(pPlayer, pTower))
        return reason;
    HdTowerStats const* to = GetTowerStats(toEntry);
    // Hodnost: "vylepseni" na stejnou variantu, jen na posledni urovni stromu (SendTowerInfo ho nabizi).
    if (to && toEntry == GetTowerVariant(pTower))
    {
        if (!CanRankUp(pTower))
            return "Tahle jednotka uz dalsi hodnost mit nemuze.";
        uint32 const cost = RankCost(*to);
        if (IsRunning())
        {
            if (pPlayer->GetMoney() < cost)
                return "Nemas dost goldu na dalsi hodnost.";
            pPlayer->ModifyMoney(-int32(cost));
            if (HdPlayerSlot* slot = FindSlot(pPlayer->GetGUID()))
                slot->goldSpent += cost;
            m_towerInvested[pTower->GetGUID()] += cost;
        }
        ++m_towerRank[pTower->GetGUID()];    // zivoty si jednotka prepocita sama (hd_towerAI)
        return nullptr;
    }
    if (!to || to->parent != GetTowerVariant(pTower))
        return "Tohle vylepseni pro tuto vez neni.";
    if (IsRunning())
    {
        if (pPlayer->GetMoney() < to->cost)
            return "Nemas dost goldu na vylepseni.";
        pPlayer->ModifyMoney(-int32(to->cost));
        if (HdPlayerSlot* slot = FindSlot(pPlayer->GetGUID()))
            slot->goldSpent += to->cost;
        m_towerInvested[pTower->GetGUID()] += to->cost;
    }
    // Vez zustava stejna jednotka (sablona, pole, guid, stavitel): meni se jen jeji varianta
    // (utok a schopnosti, hd_towerAI si zmenu vsimne), cislo zaznamu (jmeno v klientu) a velikost.
    // UpdateEntry nechaval klienta pri prvnim vylepseni vez znovu postavit a ztratit cil i panel.
    m_towerVariant[pTower->GetGUID()] = toEntry;
    // Jen cislo zaznamu v poli objektu (bez UpdateEntry): klient si dotahne jmeno nove varianty.
    pTower->SetUInt32Value(OBJECT_FIELD_ENTRY, toEntry);
    if (CreatureTemplate const* into = sObjectMgr->GetCreatureTemplate(toEntry))
    {
        if (HdDisplayId(into) && HdDisplayId(into) != pTower->GetNativeDisplayId())
        {
            pTower->SetNativeDisplayId(HdDisplayId(into));
            pTower->SetDisplayId(HdDisplayId(into));
        }
        if (HdDisplayScale(into) > 0.0f)
            pTower->SetObjectScale(HdDisplayScale(into));
        HdApplyUnitEquipment(pTower, into->Entry);   // zbrane nove varianty
    }
    return nullptr;
}

char const* HdGame::SellTower(Player* pPlayer, Creature* pTower)
{
    if (char const* reason = CanManageTower(pPlayer, pTower))
        return reason;
    uint32 const refund = IsRunning() ? GetTowerSellValue(pTower->GetGUID()) : 0;
    if (refund)
    {
        pPlayer->ModifyMoney(int32(refund));
        if (HdPlayerSlot* slot = FindSlot(pPlayer->GetGUID()))
            slot->goldSpent -= std::min(slot->goldSpent, refund);
    }
    OnTowerGone(pTower);    // uvolni pole, nepratele si prepocitaji cestu
    pTower->DespawnOrUnsummon();
    return nullptr;
}

// Zpravy panelu veze (cte je addon/HeroDefense/HeroDefense.lua):
//   V;0                          cil neni vez (panel se schova)
//   V;entry;jmeno;uroven;zaplaceno;prodej;muze;dmg min;dmg max;interval ms;dosah;moznosti;duvod;popis
//     muze 1 = hrac smi vez vylepsit a prodat, jinak duvod; zaplaceno a prodej v copper (lobby 0)
//   O;poradi;entry;jmeno;cena;popis   moznost vylepseni (tolik radku, kolik je moznosti)
void HdGame::SendTowerInfo(Player* pPlayer, Creature* pTower)
{
    HdTowerStats const* stats = pTower && pTower->IsAlive() ? GetUnitStats(pTower) : nullptr;
    if (!stats)
    {
        HdSendAddon(pPlayer, "V;0");
        return;
    }
    char const* reason = CanManageTower(pPlayer, pTower);
    std::vector<HdTowerStats const*> const upgrades = GetUpgrades(stats->entry);
    // Hodnost (hd_config.unit_rank_*): na posledni urovni stromu jedina moznost "vylepseni", na stejnou
    // variantu. Jmeno v panelu nese hodnost, poskozeni a zivoty uz jsou s ni (GetUnitStats).
    uint32 const rank = GetTowerRank(pTower->GetGUID());
    bool const rankUp = upgrades.empty() && CanRankUp(pTower);
    std::string name = stats->name;
    if (rank)
        name += " (hodnost " + std::to_string(rank) + ")";
    // Popis panelu: zivoty ted, stav, role a popis varianty (HERO_DEFENSE_UNITS.md).
    std::string desc = "Zivoty " + std::to_string(pTower->GetHealth()) + " / " + std::to_string(pTower->GetMaxHealth());
    if (HdUnitIsDown(pTower))
        desc += " - PADLA, na konci kola se vrati";
    desc += ". " + HdUnitRoleText(*stats) + stats->description;
    char buf[512];
    snprintf(buf, sizeof(buf), "V;%u;%s;%u;%u;%u;%u;%u;%u;%u;%.0f;%u;%s;%s", stats->entry, name.c_str(),
        uint32(stats->tier), GetTowerInvested(pTower->GetGUID()), GetTowerSellValue(pTower->GetGUID()),
        reason ? 0u : 1u, stats->targets ? stats->damageMin : 0u, stats->targets ? stats->damageMax : 0u,
        stats->intervalMs, stats->range, uint32(rankUp ? 1 : upgrades.size()), reason ? reason : "", desc.c_str());
    HdSendAddon(pPlayer, buf);
    if (rankUp)
    {
        snprintf(buf, sizeof(buf), "O;1;%u;Hodnost %u;%u;Hodnost %u z %u: +%u %% poskozeni, zivotu a leceni teto jednotky "
            "(pocita se ze zakladu, celkem +%u %%). Prodej vrati i hodnosti.", stats->entry, rank + 1,
            IsRunning() ? RankCost(*stats) : 0u, rank + 1, m_config.unitRankMax, m_config.unitRankBonusPct,
            (rank + 1) * m_config.unitRankBonusPct);
        HdSendAddon(pPlayer, buf);
    }
    for (size_t i = 0; i < upgrades.size(); ++i)
    {
        snprintf(buf, sizeof(buf), "O;%u;%u;%s;%u;%s", uint32(i + 1), upgrades[i]->entry, upgrades[i]->name.c_str(),
            IsRunning() ? upgrades[i]->cost : 0u, upgrades[i]->description.c_str());
        HdSendAddon(pPlayer, buf);
    }
}

void HdGame::DemolishTowers()
{
    for (size_t i = 0; i < m_arenas.size(); ++i)
        m_arenas[i].DemolishTowers();
    m_towerInvested.clear();
    m_towerVariant.clear();
    m_towerRank.clear();
}
