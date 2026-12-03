/*
 * Hero Defense - spolecna banka (backlog 73): truhla na vybavu spolecna vsem hracum hry.
 * Cast tridy HdGame (hd_game.h).
 *
 * Hrac do ni odlozi kus vybavy z batohu a kterykoli hrac hry si ho vezme, odkudkoli a i kdyz hraje
 * za druhou frakci. Obchod mezi hraci (/trade) k tomu potreboval dobehnout k druhemu hrdinovi a mezi
 * frakcemi ho jadro nepovoli. Kus v bance neni predmet WoW, jen zaznam (sablona a modifikatory): pri
 * vlozeni se kus v batohu znici, pri vyberu vznikne novy se stejnymi modifikatory (HdItems::GiveRolled).
 * Banka zije s hrou: start i konec hry ji vyprazdni, vybava hrdinu se s hrou maze take (ResetHero).
 *
 * Addon (Bank.lua) posila BK (cely seznam), BD;taska;slot (vlozit kus z batohu) a BW;id (vybrat).
 * Server posila:
 *   BK;0;pocet                   seznam od zacatku (addon stary zahodi)
 *   BK;A;id;LinkInfo;kdo         kus v bance (HdItems::LinkInfo: zacatek odkazu a modifikatory)
 *   BK;R;id                      kus z banky zmizel
 */

#include "hd_compat.h"
#include "Bag.h"
#include "hd_game.h"
#include "hd_game_internal.h"
#include "hd_items.h"
#include "hd_log.h"
#include <algorithm>
#include <cstdlib>

using namespace HeroDefense;

namespace
{
    // Mist v bance; addon (Bank.lua, COLS x ROWS) jich kresli stejne.
    size_t const HD_BANK_SLOTS = 40;

    std::string BankLine(HdBankItem const& item)
    {
        return "BK;A;" + std::to_string(item.id) + ";" + HdItems::LinkInfo(item.entry, item.ids) + ";" + item.from;
    }
}

void HdGame::SendBank(Player* pPlayer) const
{
    HdSendAddon(pPlayer, "BK;0;" + std::to_string(m_bank.size()));
    for (HdBankItem const& item : m_bank)
        HdSendAddon(pPlayer, BankLine(item));
}

void HdGame::BankTell(std::string const& line, std::string const& chat) const
{
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            HdSendAddon(pPlayer, line);
            if (!chat.empty())
                HdSysText(pPlayer, chat);
        }
}

void HdGame::ClearBank()
{
    m_bank.clear();
    BankTell("BK;0;0");
}

char const* HdGame::BankCommand(Player* pPlayer, std::string const& text)
{
    if (text == "BK")
    {
        SendBank(pPlayer);      // mimo hru prazdna
        return nullptr;
    }
    if (!IsRunning() || !IsJoined(pPlayer->GetGUID()))
        return "Spolecna banka funguje jen behem hry.";

    if (text.compare(0, 3, "BW;") == 0)
        return BankWithdraw(pPlayer, uint32(std::strtoul(text.c_str() + 3, nullptr, 10)));

    if (text.compare(0, 3, "BD;") != 0)
        return nullptr;

    // BD;taska;slot jako v Lua (taska 0 = batoh, 1 az 4 tasky; slot od 1).
    char* end = nullptr;
    uint32 const bag = uint32(std::strtoul(text.c_str() + 3, &end, 10));
    uint32 const slot = *end == ';' ? uint32(std::strtoul(end + 1, nullptr, 10)) : 0;
    uint32 const bags = INVENTORY_SLOT_BAG_END - INVENTORY_SLOT_BAG_START;
    if (bag > bags || !slot || slot > MAX_BAG_SIZE)
        return "Tenhle predmet do banky nejde.";

    if (!bag)
        return BankDeposit(pPlayer, INVENTORY_SLOT_BAG_0, uint8(INVENTORY_SLOT_ITEM_START + slot - 1));

    return BankDeposit(pPlayer, uint8(INVENTORY_SLOT_BAG_START + bag - 1), uint8(slot - 1));
}

char const* HdGame::BankDeposit(Player* pPlayer, uint8 bag, uint8 slot)
{
    // Batoh konci na INVENTORY_SLOT_ITEM_END: dal jsou sloty banky WoW a klicenky.
    bool const backpack = bag == INVENTORY_SLOT_BAG_0;
    Item* pItem = backpack && slot >= INVENTORY_SLOT_ITEM_END ? nullptr : pPlayer->GetItemByPos(bag, slot);
    if (!pItem || !HdItems::Find(pItem->GetEntry()))
        return "Do banky jde jen vybava (zbrane, zbroj, prsteny a trinkety).";

    if (m_bank.size() >= HD_BANK_SLOTS)
        return "Banka je plna.";

    if (pPlayer->GetTradeData())
        return "Nejdriv dokonci obchod.";

    // Kus prave z koristi dostane modifikatory do vteriny (HdItems::Update). Bez nich by je v bance
    // dostal az ten, kdo si ho vezme, a s jeho stestim.
    std::vector<uint32> const ids = HdItems::IdsOf(pItem);
    if (ids.empty())
        return "Kus jeste nema modifikatory, zkus to za chvili.";

    HdBankItem const item{ m_bankNextId++, pItem->GetEntry(), ids, pPlayer->GetName() };
    pPlayer->DestroyItem(bag, slot, true);
    m_bank.push_back(item);
    std::string const link = HdItems::ChatLink(item.entry, item.ids);
    BankTell(BankLine(item), "|cffffd100Banka:|r " + item.from + " vlozil " + link + ".");
    HdLogEvent("Banka: %s vlozil %u (kusu v bance %u)", item.from.c_str(), item.entry, uint32(m_bank.size()));
    return nullptr;
}

char const* HdGame::BankWithdraw(Player* pPlayer, uint32 id)
{
    auto itr = std::find_if(m_bank.begin(), m_bank.end(), [id](HdBankItem const& item) { return item.id == id; });
    if (itr == m_bank.end())
        return "Tenhle kus uz v bance neni.";

    // Plny batoh: hrac dostal chybu WoW (GiveRolled), kus zustava v bance.
    if (!HdItems::GiveRolled(pPlayer, itr->entry, itr->ids, NULL_BAG, NULL_SLOT))
        return nullptr;

    std::string const link = HdItems::ChatLink(itr->entry, itr->ids);
    HdLogEvent("Banka: %s vybral %u (vlozil %s)", pPlayer->GetName().c_str(), itr->entry, itr->from.c_str());
    m_bank.erase(itr);
    BankTell("BK;R;" + std::to_string(id), "|cffffd100Banka:|r " + pPlayer->GetName() + " si vzal " + link + ".");
    return nullptr;
}
