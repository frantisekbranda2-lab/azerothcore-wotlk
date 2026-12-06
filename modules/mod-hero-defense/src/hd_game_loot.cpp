/*
 * Hero Defense - korist: loot z nepratel a bosse, truhla po vlne, Cerny trh.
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

// ---- loot z nepratel a bosse --------------------------------------------------------------------

void HdGame::RollLoot(Player* pPlayer, Creature* pVictim, uint32 xp, uint32 traits)
{
    if (!pVictim || !pVictim->IsSummon() || !m_config.lootXp)
        return;
    // Elita na zavolani da kus vzdy; mensi kusy po jejim rozpadu uz hazi jako ostatni.
    bool const champion = (traits & HD_TRAIT_CHAMPION) && !(traits & HD_TRAIT_CHILD);
    if (!champion)
    {
        // Stesti zvysuje sanci: XP x (1 + stesti / HD_LUCK_DROP_DIV). Bezny nepritel ma jen
        // loot_normal_pct % sance, miniboss vlny celou.
        uint32 chance = xp + xp * HdSpellbook::Luck(pPlayer) / HD_LUCK_DROP_DIV;
        if (!(traits & HD_TRAIT_ELITE))
            chance = chance * m_config.lootNormalPct / 100;
        if (!chance || urand(1, m_config.lootXp) > chance)
            return;
    }
    // Zeton prehozeni karet pada jako dalsi slot vybavy (HdItems::DropsToken), jinak kus: slot, uroven
    // a rarita podle hrdiny, vlny a stesti (HdItems::Pick). Z elity na zavolani je to vzdy kus vybavy.
    bool const token = !champion && HdItems::DropsToken(pPlayer);
    uint32 const item = token ? ITEM_HD_REROLL_TOKEN
        : HdItems::Pick(pPlayer, WaveNo(), champion ? HD_DROP_CHAMPION : HD_DROP_ENEMY);
    if (!item)
        return;

    // Loot mrtvoly misto sablony (nepratele loot_id nemaji). lootForBody = uz vygenerovano: pri
    // otevreni se nic neprepise a ve skupine se nehazi kostkou (kus je pro tohoto hrace a classu).
    pVictim->loot.clear();
    HdLootAdd(pVictim->loot, pPlayer, pVictim, item);
    pVictim->SetLootRecipient(pPlayer, false);  // jen pro nej, ne pro skupinu (spoluhrac ho nevezme)
    HdAllowLoot(pVictim);                       // i kdyz ho zabily jen jednotky
    pVictim->SetFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
    // Mrtvola nezmizi po HD_CORPSE_DESPAWN_MS: hlida ji UpdateLootCorpses a dalsi vlna.
    HdSetCorpseTimer(pVictim, HD_LOOT_CORPSE_MS);
    m_lootCorpses.push_back(pVictim->GetGUID());
    // Modifikatory hned, at je popisek v okne lootu ukaze (HdItems::PreRoll). Zeton zadne nema.
    if (!token)
        HdItems::SendLootAffixes(pPlayer, item, HdItems::PreRoll(pPlayer, item, WaveNo(), pPlayer));
    HdSendAddonTo(pPlayer, "SND;Cheer");        // zvuk koristi, jen tomuto hraci (addon Sounds.lua)
    if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item))
        HdSysMsg(pPlayer, "%s %s lezi v mrtvole, vylootuj ji do zacatku dalsi vlny.",
            champion ? "|cffffd100Korist z elity:|r" : "|cff1eff00Korist:|r", proto->Name1.c_str());
}

void HdGame::UpdateLootCorpses()
{
    if (m_lootCorpses.empty())
        return;
    std::vector<ObjectGuid> keep;
    for (ObjectGuid const& guid : m_lootCorpses)
    {
        Creature* pCorpse = FindCreature(guid);
        if (!pCorpse)
            continue;
        if (pCorpse->loot.isLooted())
        {
            if (pCorpse->IsSummon())
                pCorpse->ToTempSummon()->UnSummon();
            continue;
        }
        keep.push_back(guid);
    }
    m_lootCorpses.swap(keep);
}

void HdGame::DespawnLootCorpses()
{
    for (ObjectGuid const& guid : m_lootCorpses)
        if (Creature* pCorpse = FindCreature(guid))
            if (pCorpse->IsSummon())
                pCorpse->ToTempSummon()->UnSummon();
    m_lootCorpses.clear();
}

void HdGame::BossLoot(Creature* pBoss)
{
    // Hraci ve hre (online). Kazdy kus pro classu nahodneho z nich (HdItems::Pick, vahy bosse).
    std::vector<Player*> players;
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            players.push_back(pPlayer);
    if (players.empty())
        return;

    // Skupina hry (2 a vic hracu): kusy do mrtvoly bosse a hod WoW (okno Need / Greed / Pass).
    // Need jen ten, kdo kus pouzije (NeedBeforeGreed); vitez ho dostane rovnou do batohu.
    Group* pGroup = GetGameGroup();
    if (pGroup && pGroup->GetMembersCount() > 1 && pBoss && pBoss->IsSummon())
    {
        pBoss->loot.clear();
        uint32 const drops = urand(1, 2);
        // Modifikatory hned (spolecne, vezme je vitez hodu), at je ukaze popisek v okne hodu. Driv je
        // kus dostal az v batohu viteze (test 17. 11.).
        std::vector<std::pair<uint32, std::vector<uint32>>> rolled;
        for (uint32 n = 0; n < drops; ++n)
        {
            Player* pFor = players[urand(0, uint32(players.size()) - 1)];
            if (uint32 const item = HdItems::Pick(pFor, WaveNo(), HD_DROP_BOSS))
            {
                HdLootAdd(pBoss->loot, pFor, pBoss, item);
                rolled.emplace_back(item, HdItems::PreRoll(pFor, item, WaveNo(), nullptr));
            }
        }
        if (pBoss->loot.empty())
            return;
        for (Player* pPlayer : players)
            for (auto const& r : rolled)
                HdItems::SendLootAffixes(pPlayer, r.first, r.second);
        pBoss->SetLootRecipient(players[0]);    // cela skupina
        HdAllowLoot(pBoss);                     // i kdyz vetsinu poskozeni daly jednotky
        for (GroupReference* itr = pGroup->GetFirstMember(); itr; itr = itr->next())
            if (Player* pMember = itr->GetSource())
                pBoss->loot.FillNotNormalLootFor(pMember);
        pBoss->SetFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);
        // Mrtvola vydrzi dele nez hod (60 s), i pres zacatek dalsi vlny.
        HdSetCorpseTimer(pBoss, HD_BOSS_LOOT_CORPSE_MS);
        for (Player* pPlayer : players)
            HdSysText(pPlayer, "|cffffd100Korist bosse:|r hazi se v okne (Need / Greed / Pass).");
        pGroup->NeedBeforeGreed(&pBoss->loot, pBoss);
        return;
    }

    // Sam hrac (bez skupiny): hod mezi hraci v chatu, kus rovnou do batohu.
    struct BossDrop { uint32 item; uint32 classMask; };
    auto canUse = [](BossDrop const& e, Player* pPlayer)
    {
        return !e.classMask || (e.classMask & pPlayer->getClassMask());
    };

    auto tell = [&players](std::string const& text)
    {
        for (Player* pPlayer : players)
            HdSysText(pPlayer, text.c_str());
    };
    static char const* const QUALITY[] = { "9d9d9d", "ffffff", "1eff00", "0070dd", "a335ee", "ff8000" };

    uint32 const drops = urand(1, 2);
    for (uint32 n = 0; n < drops; ++n)
    {
        Player* pFor = players[urand(0, uint32(players.size()) - 1)];
        uint32 const item = HdItems::Pick(pFor, WaveNo(), HD_DROP_BOSS);
        HdItemDef const* def = HdItems::Find(item);
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item);
        if (!def || !proto)
            continue;
        BossDrop const e{ item, def->classMask };
        char link[256];
        snprintf(link, sizeof(link), "|cff%s|Hitem:%u:0:0:0|h[%s]|h|r",
            QUALITY[std::min<uint32>(proto->Quality, 5)], e.item, proto->Name1.c_str());
        tell(std::string("|cffffd100Korist bosse:|r ") + link + " - hazi se (1-100):");

        // Hod jako /roll: kazdy, kdo kus unese; pri shode nejvyssiho hodu se hazi znovu mezi nimi.
        std::vector<Player*> rolling;
        for (Player* pPlayer : players)
            if (canUse(e, pPlayer))
                rolling.push_back(pPlayer);
        Player* pWinner = nullptr;
        uint32 best = 0;
        while (!pWinner && !rolling.empty())
        {
            std::vector<Player*> tied;
            best = 0;
            for (Player* pPlayer : rolling)
            {
                uint32 const roll = urand(1, 100);
                tell("  " + std::string(pPlayer->GetName().c_str()) + " hodil " + std::to_string(roll) + " (1-100)");
                if (roll > best)
                {
                    best = roll;
                    tied.clear();
                }
                if (roll == best)
                    tied.push_back(pPlayer);
            }
            if (tied.size() == 1)
                pWinner = tied[0];
            else
            {
                tell("  Shoda, hazi se znovu.");
                rolling = tied;
            }
        }
        if (!pWinner)
            continue;
        tell(std::string(link) + " vyhrava |cff00ff00" + pWinner->GetName().c_str() + "|r (" + std::to_string(best) + ").");
        // Do batohu; plny batoh = hlaska vyherci a kus propadne.
        pWinner->AddItem(e.item, 1);
    }
}

// ---- prijem (changelog 104) ---------------------------------------------------------------------
// Po kazde vlne krome posledni (po ni hra konci) dostane kazdy hrac ve hre prijem, i kdyz mu nepritel
// prosel: zaklad, ktery roste s vlnou (hd_config income_base, income_step_waves), a koupene urovne
// Pokladnice (hd_income). Odmena za vlnu (hd_wave.chest_gold, SpawnChests) zustava jen za cistou vlnu.
// Bonusy ke goldum za zabiti (Zloduv mesec, talent) se na prijem nevztahuji.

uint32 HdGame::BaseIncome(uint32 wave) const
{
    uint32 const step = m_config.incomeStepWaves;
    return m_config.incomeBase + (step && wave ? (wave - 1) / step * 10000 : 0);
}

uint32 HdGame::IncomeOf(HdPlayerSlot const& slot, uint32 wave) const
{
    uint32 income = BaseIncome(wave);
    for (size_t i = 0; i < slot.incomeLevel && i < m_incomeLevels.size(); ++i)
        income += m_incomeLevels[i].income;
    return HdGoldUp(income);
}

uint32 HdGame::IncomeWave() const
{
    if (IsFighting() || m_nextWave >= m_waveTable.size())
        return m_current.wave;
    return m_waveTable[m_nextWave].wave;
}

uint32 HdGame::IncomePayoutsLeft() const
{
    // Index vlny, ktera bezi nebo prijde; vyplaci se po vsech krome posledni v tabulce.
    size_t const upcoming = IsFighting() && m_nextWave ? m_nextWave - 1 : m_nextWave;
    return m_waveTable.size() > upcoming + 1 ? uint32(m_waveTable.size() - 1 - upcoming) : 0;
}

uint32 HdGame::PayIncome(Player* pPlayer, HdPlayerSlot& slot, uint32 wave)
{
    if (!pPlayer || slot.arena >= m_arenas.size())
        return 0;
    uint32 const income = IncomeOf(slot, wave);
    if (income)
    {
        pPlayer->ModifyMoney(int32(income));
        slot.incomeEarned += income;
    }
    return income;
}

void HdGame::PayIncomeAll(uint32 wave)
{
    for (HdPlayerSlot& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            if (uint32 const income = PayIncome(pPlayer, slot, wave))
                HdSysMsg(pPlayer, "Prijem +%ug.", income / 10000);
}

char const* HdGame::Invest(Player* pPlayer)
{
    HdPlayerSlot* slot = pPlayer ? FindSlot(pPlayer->GetGUID()) : nullptr;
    if (!IsRunning() || !slot || slot->arena >= m_arenas.size())
        return "Pokladnice jde zvysit jen ve hre.";
    // Stejna pravidla jako stavba (PlaceTower): ne v pauze a ne behem vlny.
    if (m_paused)
        return "Behem pauzy se neinvestuje.";
    if (!m_config.buildDuringWave && IsFighting())
        return "Investovat se da jen ve stavebni fazi mezi vlnami.";
    if (slot->incomeLevel >= m_incomeLevels.size())
        return "Pokladnice je na nejvyssi urovni.";
    if (!IncomePayoutsLeft())
        return "Pred posledni vlnou uz by se investice nevratila.";
    HdIncomeLevel const& next = m_incomeLevels[slot->incomeLevel];
    if (pPlayer->GetMoney() < next.cost)
        return "Nemas dost goldu na investici.";
    pPlayer->ModifyMoney(-int32(next.cost));
    slot->incomeInvested += next.cost;
    ++slot->incomeLevel;
    HdSysMsg(pPlayer, "Pokladnice %u: prijem +%ug, ted %ug za vlnu.", uint32(slot->incomeLevel),
        next.income / 10000, IncomeOf(*slot, IncomeWave()) / 10000);
    SendIncome(pPlayer, *slot);     // okenko s goldy hned, ne az s dalsim HUD
    return nullptr;
}

// IN;prijem po pristi vlne;uroven;nejvyssi uroven;cena dalsi urovne;jeji prijem navic;zbyva vyplat;
//    zakladni prijem;odmena za cistou vlnu;propadla
// Penize v copper, cena a zisk 0 = nejvyssi uroven. Prijem = zakladni prijem + Pokladnice; u posledni vlny
// je 0, po ni se nevyplaci. Odmena za cistou vlnu je hd_wave.chest_gold vlny, ktera bezi nebo prijde
// (boss 0); propadla 1 = z hracovy areny v bezici vlne uz nekdo prosel (changelog 105).
// Addon: okenko s goldy (HeroDefense.lua).
void HdGame::SendIncome(Player* pPlayer, HdPlayerSlot const& slot) const
{
    if (!pPlayer || !IsRunning() || slot.arena >= m_arenas.size())
        return;
    bool const more = slot.incomeLevel < m_incomeLevels.size();
    uint32 const left = IncomePayoutsLeft();
    uint32 const wave = IncomeWave();
    HdWaveInfo const* info = IsFighting() ? &m_current : (m_nextWave < m_waveTable.size() ? &m_waveTable[m_nextWave] : nullptr);
    // m_breached se nuluje jen se zacatkem bezne vlny, mimo ni je to stav minule vlny.
    bool const breached = m_waveRunning && slot.arena < m_breached.size() && m_breached[slot.arena];
    char buf[128];
    snprintf(buf, sizeof(buf), "IN;%u;%u;%u;%u;%u;%u;%u;%u;%u", left ? IncomeOf(slot, wave) : 0u, uint32(slot.incomeLevel),
        uint32(m_incomeLevels.size()), more ? m_incomeLevels[slot.incomeLevel].cost : 0u,
        more ? m_incomeLevels[slot.incomeLevel].income : 0u, left, left ? HdGoldUp(BaseIncome(wave)) : 0u,
        left && info ? HdGoldUp(info->chestGold) : 0u, breached ? 1u : 0u);
    HdSendAddon(pPlayer, buf);
}

// ---- truhla po vlne -----------------------------------------------------------------------------

void HdGame::SpawnChests(HdWaveInfo const& wave, std::string const& tail)
{
    std::string const head = "Vlna " + std::to_string(wave.wave) + " porazena!";
    m_castle->Yell((head + tail).c_str(), LANG_UNIVERSAL);
    // Bez truhly (hd_config.chests = 0): goldy z truhly rovnou hracum, z jejichz areny nikdo neprosel.
    if (!m_config.chests)
    {
        DespawnChests();
        uint32 const gold = HdGoldUp(wave.chestGold);
        for (HdPlayerSlot& slot : m_players)
        {
            Player* pPlayer = FindPlayer(slot.guid);
            if (!pPlayer)
                continue;
            // Prijem dostane kazdy hrac ve hre, i kdyz mu nepritel prosel (changelog 104).
            uint32 const income = PayIncome(pPlayer, slot, wave.wave);
            std::string const incomeText = income ? "Prijem +" + std::to_string(income / 10000) + "g." : "";
            bool const breached = slot.arena < m_breached.size() && m_breached[slot.arena];
            if (slot.arena >= m_arenas.size() || breached || !gold)
            {
                // V chatu je "Vlna porazena" od hradu (yell), sem jen osobni cast.
                std::string const personal = std::string(breached ? "Bez odmeny za vlnu (nepritel prosel)." : "")
                    + (breached && income ? " " : "") + incomeText;
                Notify(pPlayer, head + (breached ? " Bez odmeny (nepritel prosel)." : "") + (income ? " " + incomeText : "") + tail,
                    'W', personal.c_str());
                continue;
            }
            pPlayer->ModifyMoney(gold);
            std::string const reward = "Odmena +" + std::to_string(gold / 10000) + "g." + (income ? " " + incomeText : "");
            Notify(pPlayer, head + " " + reward + tail, 'W', reward.c_str());
        }
        return;
    }
    // Truhla vydrzi jen do konce dalsiho kola: nevybrana zmizi, i kdyz hrac novou nedostane.
    DespawnChests();
    for (HdPlayerSlot& slot : m_players)
    {
        Player* pPlayer = FindPlayer(slot.guid);
        if (!pPlayer)
            continue; // offline hrac truhlu nedostane
        // Prijem i s truhlou a i po pruniku (changelog 104), hlaska do chatu.
        if (uint32 const income = PayIncome(pPlayer, slot, wave.wave))
            HdSysMsg(pPlayer, "Prijem +%ug.", income / 10000);
        bool const breached = slot.arena < m_breached.size() && m_breached[slot.arena];
        if (slot.arena >= m_arenas.size() || breached)
        {
            Notify(pPlayer, head + (breached ? " Bez truhly (nepritel prosel)." : "") + tail, 'W',
                breached ? "Bez truhly za vlnu (nepritel prosel)." : "");
            continue;
        }
        Notify(pPlayer, head + " Truhla u vychodu areny." + tail, 'W', "Truhla je u vychodu tve areny.");

        // Na vychod areny: tam veze nikdy nestoji a nepratele mezi vlnami nechodi.
        HdArena& arena = m_arenas[slot.arena];
        HdPoint const p = arena.CellToWorld(HdGrid::ExitCell());
        float const facing = HdNormalizeAngle(arena.GetDirection() + M_PI_F); // celem k hradu
        GameObject* pChest = m_castle->SummonGameObject(GO_HD_CHEST, p.x, p.y, p.z, facing, 0.0f, 0.0f, 0.0f, 0.0f, 0, false);
        if (!pChest)
        {
            HdLogErr("HeroDefense: truhla %u nejde vytvorit (chybi hero_defense_loot.sql?)", GO_HD_CHEST);
            return;
        }
        // Vlastnik = hrac areny: jen on ji otevre (Player::SendLoot), po vybrani zmizi.
        pChest->SetOwnerGUID(pPlayer->GetGUID());

        // Obsah hned pro tohoto hrace (GO_ACTIVATED: server ho pri otevreni uz nelosuje znovu).
        // Goldy podle vlny, sablona truhly zadne nema.
        pChest->loot.clear();
        pChest->loot.FillLoot(pChest->GetGOInfo()->GetLootId(), LootTemplates_Gameobject, pPlayer, true, true);
        // Kus gearu pro tohoto hrdinu (sablona truhly ma jen svitek).
        if (uint32 const item = HdItems::Pick(pPlayer, wave.wave, HD_DROP_ENEMY))
        {
            HdLootAdd(pChest->loot, pPlayer, pChest, item);
            // Modifikatory hned, at je popisek v okne lootu ukaze (HdItems::PreRoll).
            HdItems::SendLootAffixes(pPlayer, item, HdItems::PreRoll(pPlayer, item, wave.wave, pPlayer));
        }
        pChest->loot.gold = HdGoldUp(wave.chestGold);
        pChest->SetLootState(GO_ACTIVATED);
        m_chests.push_back(pChest->GetGUID());
    }
}

void HdGame::DespawnChests()
{
    for (ObjectGuid const& guid : m_chests)
        if (GameObject* pChest = m_castle->GetMap()->GetGameObject(guid))
        {
            pChest->SetRespawnTime(0);
            pChest->Delete();
        }
    m_chests.clear();
}

// ---- Cerny trh (changelog 77) -------------------------------------------------------------------

void HdGame::SpawnMerchants()
{
    DespawnMerchants();
    for (HdPlayerSlot const& slot : m_players)
    {
        if (slot.arena >= m_arenas.size())
            continue;
        HdArena& arena = m_arenas[slot.arena];
        // Okraj plosiny u vychodu areny, stranou od rampy: mimo mrizku (veze tam nestoji) a mimo
        // cestu nepratel. Celem do areny.
        HdPoint const p = arena.LocalToWorld(HD_MARKET_FORWARD, HD_MARKET_LEFT);
        Creature* pMerchant = m_castle->SummonCreature(NPC_HD_BLACK_MARKET, p.x, p.y, p.z, arena.GetDirection(),
                                                       TEMPSUMMON_MANUAL_DESPAWN, 0);
        if (!pMerchant)
        {
            HdLogErr("HeroDefense: Cerny trh %u nejde vytvorit (chybi hero_defense_market.sql?)", NPC_HD_BLACK_MARKET);
            return;
        }
        m_merchants[pMerchant->GetGUID()] = slot.guid;
        // Vyvolavac elit vedle nej, dal od rampy.
        HdPoint const c = arena.LocalToWorld(HD_CHAMPION_CALLER_FORWARD, HD_CHAMPION_CALLER_LEFT);
        Creature* pCaller = m_castle->SummonCreature(NPC_HD_CHAMPION_CALLER, c.x, c.y, c.z, arena.GetDirection(),
                                                     TEMPSUMMON_MANUAL_DESPAWN, 0);
        if (!pCaller)
        {
            // Obchodnici dalsich aren vzniknou i bez nej.
            HdLogErr("HeroDefense: Vyvolavac elit %u nejde vytvorit (chybi hd_26_elita_wotlk_30.sql?)",
                NPC_HD_CHAMPION_CALLER);
            continue;
        }
        m_championCallers[pCaller->GetGUID()] = slot.guid;
    }
}

void HdGame::DespawnMerchants()
{
    for (auto const* npcs : { &m_merchants, &m_championCallers })
        for (auto const& m : *npcs)
            if (Creature* pNpc = FindCreature(m.first))
                if (pNpc->IsSummon())
                    pNpc->ToTempSummon()->UnSummon();
    m_merchants.clear();
    m_championCallers.clear();
    m_championCalls.clear();
    m_market.clear();
}

uint32 HdGame::MarketWave() const
{
    return m_nextWave < m_waveTable.size() ? m_waveTable[m_nextWave].wave : WaveNo();
}

uint32 HdGame::MarketSlots(ObjectGuid player) const
{
    HdPlayerSlot const* slot = FindSlot(player);
    return std::min<uint32>(HD_MARKET_SLOTS_MAX, HD_MARKET_SLOTS_START + (slot ? slot->marketSlots : 0));
}

uint32 HdGame::MarketSlotPrice(ObjectGuid player) const
{
    HdPlayerSlot const* slot = FindSlot(player);
    return HD_MARKET_SLOT_GOLD * 10000 * ((slot ? slot->marketSlots : 0) + 1);
}

void HdGame::RefreshMarket(uint32 wave)
{
    m_market.clear();
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            m_market[slot.guid] = HdItems::RollMarket(pPlayer, wave, MarketSlots(slot.guid));
}

void HdGame::MarketList(Player* pPlayer, Creature* pVendor)
{
    std::vector<HdMarketOffer> const* offers = nullptr;
    auto owner = m_merchants.find(pVendor->GetGUID());
    if (!IsRunning() || owner == m_merchants.end())
        Notify(pPlayer, "Cerny trh je zavreny.", 'X');
    else if (owner->second != pPlayer->GetGUID())
        Notify(pPlayer, "Cerny trh obchoduje jen s hracem sve areny.", 'X');
    else
    {
        auto itr = m_market.find(pPlayer->GetGUID());
        if (itr == m_market.end())  // hrac byl pri losovani offline
            itr = m_market.emplace(pPlayer->GetGUID(),
                HdItems::RollMarket(pPlayer, MarketWave(), MarketSlots(pPlayer->GetGUID()))).first;
        offers = &itr->second;
    }

    // Modifikatory do popisku okna obchodu (addon Loot.lua): MR;0 smaze, MR;radek;id,id... (radek od 1
    // v poradi seznamu). MF;cena v goldech: okno je Cerny trh tohoto hrace, addon ukaze tlacitko nove nabidky.
    HdSendAddonTo(pPlayer, "MR;0");
    if (offers)
        HdSendAddonTo(pPlayer, "MF;" + std::to_string(HD_MARKET_REFRESH_GOLD));
    // 3.3.5a: polozka ma oproti 1.12 navic ExtendedCost (osm cisel misto sedmi).
    WorldPacket data(SMSG_LIST_INVENTORY, 8 + 1 + (HD_MARKET_SLOTS_MAX + 2) * 8 * 4);
    data << pVendor->GetGUID();
    size_t const countPos = data.wpos();
    data << uint8(0);
    uint8 count = 0;
    // Radek seznamu; stock = kolik kusu obchodnik ma (0xFFFFFFFF bez omezeni).
    auto addRow = [&](uint32 item, uint32 price, uint32 stock, std::vector<uint32> const& ids)
    {
        ItemTemplate const* proto = sObjectMgr->GetItemTemplate(item);
        if (!proto)
            return;
        ++count;
        std::string line = "MR;" + std::to_string(count) + ";";
        for (size_t i = 0; i < ids.size(); ++i)
            line += (i ? "," : "") + std::to_string(ids[i]);
        HdSendAddonTo(pPlayer, line);
        data << uint32(count);
        data << uint32(item);
        data << uint32(proto->DisplayInfoID);
        data << uint32(stock);
        data << uint32(price);
        data << uint32(proto->MaxDurability);
        data << uint32(1);
        data << uint32(0);                  // ExtendedCost
    };
    if (offers)
    {
        for (HdMarketOffer const& offer : *offers)
            if (!offer.sold)
                addRow(offer.item, offer.price, 1, offer.ids);  // kazdy kus jen jednou
        // Posledni polozka: dalsi slot nabidky, dokud jich hrac nema plny pocet.
        if (MarketSlots(pPlayer->GetGUID()) < HD_MARKET_SLOTS_MAX)
            addRow(ITEM_HD_MARKET_SLOT, MarketSlotPrice(pPlayer->GetGUID()), 0xFFFFFFFF, {});
    }
    if (!count)
        data << uint8(0);                       // "Vendor has no inventory"
    else
        data.put<uint8>(countPos, count);
    pPlayer->GetSession()->SendPacket(&data);
}

void HdGame::BuyMarketSlot(Player* pPlayer, Creature* pVendor)
{
    HdPlayerSlot* slot = FindSlot(pPlayer->GetGUID());
    if (!slot || MarketSlots(slot->guid) >= HD_MARKET_SLOTS_MAX)
    {
        pPlayer->SendBuyError(BUY_ERR_ITEM_ALREADY_SOLD, pVendor, ITEM_HD_MARKET_SLOT, 0);
        return;
    }
    uint32 const price = MarketSlotPrice(slot->guid);
    if (pPlayer->GetMoney() < price)
    {
        pPlayer->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, pVendor, ITEM_HD_MARKET_SLOT, 0);
        return;
    }
    pPlayer->ModifyMoney(-int32(price));
    ++slot->marketSlots;
    // Novy slot plati hned: kus navic do nabidky teto stavebni faze.
    HdItems::AddMarketOffer(pPlayer, MarketWave(), m_market[slot->guid]);
    uint32 const slots = MarketSlots(slot->guid);
    HdLogEvent("Cerny trh: %s koupil slot nabidky za %ug, ma %u", slot->name.c_str(), price / 10000, slots);
    if (slots < HD_MARKET_SLOTS_MAX)
        HdSysMsg(pPlayer, "Cerny trh: dalsi slot za %ug, nabidka ma ted %u kusu na vlnu. Pristi slot stoji %ug.",
            price / 10000, slots, MarketSlotPrice(slot->guid) / 10000);
    else
        HdSysMsg(pPlayer, "Cerny trh: dalsi slot za %ug, nabidka ma ted %u kusu na vlnu. Vic slotu uz neni.",
            price / 10000, slots);
    MarketList(pPlayer, pVendor);   // okno obchodu s novym kusem a novou cenou slotu
}

void HdGame::MarketBuy(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot)
{
    auto owner = m_merchants.find(pVendor->GetGUID());
    auto itr = m_market.find(pPlayer->GetGUID());
    if (!IsRunning() || owner == m_merchants.end() || owner->second != pPlayer->GetGUID() || itr == m_market.end())
    {
        pPlayer->SendBuyError(BUY_ERR_CANT_FIND_ITEM, pVendor, item, 0);
        return;
    }
    // Dalsi slot nabidky neni kus: do batohu nejde, jen zvetsi nabidku.
    if (item == ITEM_HD_MARKET_SLOT)
    {
        BuyMarketSlot(pPlayer, pVendor);
        return;
    }
    auto offer = std::find_if(itr->second.begin(), itr->second.end(),
        [item](HdMarketOffer const& o) { return o.item == item && !o.sold; });
    if (offer == itr->second.end())
    {
        pPlayer->SendBuyError(BUY_ERR_ITEM_ALREADY_SOLD, pVendor, item, 0);
        return;
    }
    if (pPlayer->GetMoney() < offer->price)
    {
        pPlayer->SendBuyError(BUY_ERR_NOT_ENOUGHT_MONEY, pVendor, item, 0);
        return;
    }
    // Zeton prehozeni karet: do batohu nejde, rovnou nabiti prehozeni (HdSpellbook::AddRerolls).
    if (item == ITEM_HD_REROLL_TOKEN)
        HdSpellbook::AddRerolls(pPlayer, 1);
    else if (!HdItems::GiveRolled(pPlayer, item, offer->ids, bag, slot))
        return;
    pPlayer->ModifyMoney(-int32(offer->price));
    offer->sold = true;
    MarketList(pPlayer, pVendor);   // okno obchodu bez koupeneho kusu
}

char const* HdGame::MarketRefresh(Player* pPlayer)
{
    if (!pPlayer || !IsRunning())
        return "Cerny trh je zavreny.";
    // Obchodnik hracovy areny; hrac u nej musi stat (okno obchodu je otevrene).
    Creature* pVendor = nullptr;
    for (auto const& m : m_merchants)
        if (m.second == pPlayer->GetGUID())
            pVendor = FindCreature(m.first);
    if (!pVendor)
        return "Cerny trh je zavreny.";
    if (!pPlayer->IsAlive() || !pPlayer->IsWithinDistInMap(pVendor, HD_MARKET_REFRESH_RANGE))
        return "Novou nabidku objednas u obchodnika sve areny.";
    uint32 const price = HD_MARKET_REFRESH_GOLD * 10000;
    if (pPlayer->GetMoney() < price)
        return "Nemas dost goldu na novou nabidku.";
    pPlayer->ModifyMoney(-int32(price));
    m_market[pPlayer->GetGUID()] = HdItems::RollMarket(pPlayer, MarketWave(), MarketSlots(pPlayer->GetGUID()));
    HdSysMsg(pPlayer, "Cerny trh: nova nabidka za %ug.", HD_MARKET_REFRESH_GOLD);
    MarketList(pPlayer, pVendor);
    return nullptr;
}
