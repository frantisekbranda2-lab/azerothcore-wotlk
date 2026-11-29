/*
 * Hero Defense - hrdina: dovednosti a bonusy class, startovni vybava, reset na zacatku hry,
 * smrt a oziveni, bonus poskozeni hrdiny. Cast tridy HdGame (hd_game.h) a volne funkce HeroDefense.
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
#include "hd_shaman.h"

using namespace HeroDefense;

// ---- bonusy class hrdiny ----------------------------------------------------------------------
// Melee (warrior) je tank: +HD_WARRIOR_HEALTH_PCT % maximalnich zivotu (modifikator jako HP talenty,
// hd_talent.cpp, s ostatnimi se nasobi). Modifikator neni ulozeny: novy objekt hrace (prihlaseni) ho
// nema, nastavi se znovu (SendHud kazdou sekundu, hrac na mape). Pozna se podle samotneho modifikatoru
// (nasobek zdravi v %), ne podle adresy objektu hrace: novy objekt po prihlaseni muze mit stejnou.

// Dovednosti zbrani a brneni z lootu: hrdina muze byt kombinace rasy a class, ktera ve vanille neexistuje
// (napr. Human Hunter, Dwarf Mage), a pak nema ani zakladni dovednosti. Uci se hned po prihlaseni (i v
// lobby, obchodnici), ne az pri startu hry. Rasa nerozhoduje (GetSkillRaceClassInfo v jadru, zbrane a
// brneni podle classy).
void HeroDefense::HdEnsureClassSkills(Player* pPlayer)
{
    auto learn = [pPlayer](uint32 spellId)
    {
        if (!pPlayer->HasSpell(spellId) && sSpellMgr->GetSpellInfo(spellId))
            pPlayer->learnSpell(spellId);
    };
    // Rasa je jen vzhled: schopnosti rasy (Berserking, Stoneform, Sword Specialization...) pryc,
    // jazyky zustavaji. Nove postavy je uz nedostanou (jadro, Player::learnSkillRewardedSpells);
    // tohle je uklid postav zalozenych driv.
    static uint32 const HD_RACIAL_SKILLS[] = { 101, 124, 125, 126, 220, 733, 753, 754, 756, 760 };
    for (uint32 skill : HD_RACIAL_SKILLS)
        for (SkillLineAbilityEntry const* pAbility : GetSkillLineAbilitiesBySkillLine(skill))
            if (pAbility && pPlayer->HasSpell(pAbility->Spell))
                HdUnlearnSpell(pPlayer, pAbility->Spell);
    // Brneni z lootu je Cloth (HERO_DEFENSE_ITEMS.md).
    learn(HD_SPELL_CLOTH);
    switch (pPlayer->getClass())
    {
        case CLASS_HUNTER:      // luk, puska a kuse (Bows, Guns, Crossbows)
            for (uint32 spellId : HD_RANGED_WEAPON_SPELLS)
                learn(spellId);
            // Strelba bez munice (ve vmangos uprava jadra, tady aura, kterou jadro zna).
            if (!pPlayer->HasAura(HD_SPELL_NO_AMMO) && sSpellMgr->GetSpellInfo(HD_SPELL_NO_AMMO))
                pPlayer->AddAura(HD_SPELL_NO_AMMO, pPlayer);
            break;
        case CLASS_WARRIOR:     // mece a sekery do jedne ruky a stit (One-Handed Axes/Swords, Shield, Block)
            for (uint32 spellId : { 196u, 201u, 9116u, 107u })
                learn(spellId);
            break;
        case CLASS_MAGE:        // hul (sila kouzel z predmetu, ne DPS); warlock ji ve vanille neumi
        case CLASS_WARLOCK:
            learn(HD_SPELL_STAVES);
            break;
        case CLASS_SHAMAN:      // sekery do jedne ruky (i dve), hul
            HdShaman::EnsureSkills(pPlayer);
            break;
        default:
            break;
    }
}

// Startovni vybava (backlog 17): nasazena, batoh prazdny. Zbran ze startu muze skoncit v batohu, kdyz
// postava pri tvorbe jeste neumela jeji dovednost (Warlock hul, puska u jine rasy nez Dwarf); nasadi
// se, jakmile dovednost umi (HdEnsureClassSkills) a slot je volny. Spotrebni veci a Hearthstone ze
// startu hry (predmety bez slotu z CharStartOutfit.dbc a z tabulky playercreateinfo_item) pryc.
// Jen predmety ze startu, korist v batohu zustava. Ve verzi 1.12 se seznam bral ze zalohy tabulky
// playercreateinfo_item; 3.3.5a ma startovni vybavu v DBC. Startovni vybava do slotu, ktere hra
// nema (kosile, plast, pasek, zbran Ranged do ruky...; jadro, Player::FindEquipSlot), pryc taky:
// ve verzi 1.12 ji tvorba postavy vubec nedavala.
static void HdTidyStartGear(Player* pPlayer)
{
    static std::unordered_set<uint32> s_startJunk;
    static std::unordered_set<uint32> s_startGear;
    static bool s_loaded = false;
    if (!s_loaded)
    {
        s_loaded = true;
        for (uint32 i = 0; i < sCharStartOutfitStore.GetNumRows(); ++i)
            if (CharStartOutfitEntry const* pOutfit = sCharStartOutfitStore.LookupEntry(i))
                for (int32 const id : pOutfit->ItemId)
                    if (id > 0)
                        if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(uint32(id)))
                        {
                            if (proto->InventoryType == INVTYPE_NON_EQUIP)
                                s_startJunk.insert(uint32(id));
                            else if (proto->InventoryType != INVTYPE_BAG)
                                s_startGear.insert(uint32(id));
                        }
        if (QueryResult result = WorldDatabase.Query(
                "SELECT DISTINCT `itemid` FROM `playercreateinfo_item`"))
        {
            do
            {
                uint32 const id = result->Fetch()[0].Get<uint32>();
                if (ItemTemplate const* proto = sObjectMgr->GetItemTemplate(id))
                    if (proto->InventoryType == INVTYPE_NON_EQUIP)
                        s_startJunk.insert(id);
            } while (result->NextRow());
        }
    }
    if (!pPlayer->IsAlive())
        return;
    PlayerInfo const* info = sObjectMgr->GetPlayerInfo(pPlayer->getRace(), pPlayer->getClass());

    std::vector<std::pair<uint8, uint8>> junk;
    auto visit = [&](uint8 bag, uint8 slot)
    {
        Item* pItem = pPlayer->GetItemByPos(bag, slot);
        if (!pItem)
            return;
        uint32 const entry = pItem->GetEntry();
        if (s_startJunk.count(entry))
        {
            junk.emplace_back(bag, slot);
            return;
        }
        // Startovni vybava, kterou hrdina nema kam nasadit (slot ve hre neni).
        if (s_startGear.count(entry) && pPlayer->FindEquipSlot(pItem->GetTemplate(), NULL_SLOT, true) == NULL_SLOT)
        {
            junk.emplace_back(bag, slot);
            return;
        }
        if (!info)
            return;
        bool start = false;
        for (PlayerCreateInfoItem const& it : info->item)
            start = start || it.item_id == entry;
        if (!start)
            return;
        // Volny slot (bez vymeny), jinak zustava v batohu.
        uint16 dest = 0;
        if (pPlayer->CanEquipItem(NULL_SLOT, dest, pItem, false) == EQUIP_ERR_OK)
            pPlayer->SwapItem(pItem->GetPos(), dest);
    };
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        visit(INVENTORY_SLOT_BAG_0, slot);
    for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
        if (Bag* pBag = dynamic_cast<Bag*>(pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, bag)))
            for (uint32 slot = 0; slot < pBag->GetBagSize(); ++slot)
                visit(bag, uint8(slot));
    for (auto const& pos : junk)
        pPlayer->DestroyItem(pos.first, pos.second, true);
}

// Itemy patri jen k jedne hre (changelog 76): s koncem hry (HdGame::EndGame) a pro jistotu i na
// zacatku dalsi (ResetHero, hrac odpojeny pred koncem) pryc vsechno nasazene, v batohu, v taskach
// (i tasky), v bance, na klicence a ve zpetnem vykupu u obchodnika. Hrdina dostane jen startovni
// vybavu (playercreateinfo_item), stit Warriora a vymenu dyky Warlocka doplni HdEnsureClassBonus.
// keepBooks: knizky kouzel (Tester je prodava v lobby) na zacatku hry zustanou.
// Warriori, kteri uz k soucasne vybave startovni stit dostali (HdEnsureClassBonus): dalsi az po HdResetGear.
static std::set<ObjectGuid> s_startShield;

void HeroDefense::HdResetGear(Player* pPlayer, bool keepBooks)
{
    s_startShield.erase(pPlayer->GetGUID());
    auto keep = [&](Item* pItem)
    {
        return keepBooks && pItem->GetEntry() >= ITEM_HD_BOOK_FIRST
            && pItem->GetEntry() < ITEM_HD_BOOK_FIRST + HD_BOOK_CATEGORIES;
    };
    auto clearBag = [&](uint8 bagSlot)
    {
        if (Bag* pBag = dynamic_cast<Bag*>(pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, bagSlot)))
            for (uint32 slot = 0; slot < pBag->GetBagSize(); ++slot)
                if (Item* pItem = pBag->GetItemByPos(uint8(slot)))
                    if (!keep(pItem))
                        pPlayer->DestroyItem(bagSlot, uint8(slot), true);
    };
    for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
        clearBag(bag);
    for (uint8 bag = BANK_SLOT_BAG_START; bag < BANK_SLOT_BAG_END; ++bag)
        clearBag(bag);
    auto isBagSlot = [](uint8 slot)
    {
        return (slot >= INVENTORY_SLOT_BAG_START && slot < INVENTORY_SLOT_BAG_END)
            || (slot >= BANK_SLOT_BAG_START && slot < BANK_SLOT_BAG_END);
    };
    auto clearSlots = [&](uint8 first, uint8 end)
    {
        for (uint8 slot = first; slot < end; ++slot)
            if (Item* pItem = pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                if (!keep(pItem) && (!isBagSlot(slot) || !pItem->IsBag() || static_cast<Bag*>(pItem)->IsEmpty()))
                    pPlayer->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
    };
    clearSlots(EQUIPMENT_SLOT_START, BANK_SLOT_BAG_END);     // vybava, tasky, batoh, banka
    clearSlots(KEYRING_SLOT_START, KEYRING_SLOT_END);
    for (uint32 slot = BUYBACK_SLOT_START; slot < BUYBACK_SLOT_END; ++slot)
        pPlayer->RemoveItemFromBuyBackSlot(slot, true);

    if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(pPlayer->getRace(), pPlayer->getClass()))
        for (PlayerCreateInfoItem const& it : info->item)
            pPlayer->StoreNewItemInBestSlots(it.item_id, it.item_amount);
}

void HeroDefense::HdEnsureClassBonus(Player* pPlayer)
{
    HdEnsureClassSkills(pPlayer);
    HdTidyStartGear(pPlayer);
    // DoT (warlock) zacina s holi jako Spell (mage), ne s dykou (hul nosi modifikatory, DPS kouzla nesili). Stara postava se startovni dykou ji vymeni za startovni hul (jen jednou: dyka zmizi).
    if (pPlayer->getClass() == CLASS_WARLOCK && pPlayer->IsAlive()
        && pPlayer->HasItemCount(HD_WARLOCK_START_DAGGER, 1, true))
    {
        pPlayer->DestroyItemCount(HD_WARLOCK_START_DAGGER, 1, true, false);
        if (!pPlayer->HasItemCount(HD_CASTER_START_STAFF, 1, true))
        {
            uint16 dest = 0;
            if (!pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND)
                && pPlayer->CanEquipNewItem(EQUIPMENT_SLOT_MAINHAND, dest, HD_CASTER_START_STAFF, false) == EQUIP_ERR_OK)
                pPlayer->EquipNewItem(dest, HD_CASTER_START_STAFF, true);
            else
            {
                ItemPosCountVec bagDest;
                if (pPlayer->CanStoreNewItem(NULL_BAG, NULL_SLOT, bagDest, HD_CASTER_START_STAFF, 1) == EQUIP_ERR_OK)
                    pPlayer->AddItem(HD_CASTER_START_STAFF, 1);
            }
        }
    }
    if (pPlayer->getClass() != CLASS_WARRIOR)
        return;
    // Delsi dosah na blizko: dosah rany = combat reach utocnika + cile + 4/3 yd. WoW ho vraci pri
    // zmene modelu (prihlaseni, promena), proto kazde volani.
    if (pPlayer->GetCombatReach() < HD_WARRIOR_COMBAT_REACH - 0.01f)
        pPlayer->SetFloatValue(UNIT_FIELD_COMBATREACH, HD_WARRIOR_COMBAT_REACH);
    // Postoje (Battle, Defensive, Berserker) jsou k nicemu: kouzla hrdinu postoj nepotrebuji
    // (gen_spells.js, stances = 0) a hrdina nema rage. Skodi: postoj prepne listu na tlacitka listy
    // postoje. WoW Battle Stance uci sam s dovednosti zbrane, proto pryc kazde volani i s aurou.
    static uint32 const HD_WARRIOR_STANCES[] = { 2457, 71, 2458 };
    for (uint32 stance : HD_WARRIOR_STANCES)
    {
        if (pPlayer->HasAura(stance))
            pPlayer->RemoveAurasDueToSpell(stance);
        if (pPlayer->HasSpell(stance))
            HdUnlearnSpell(pPlayer, stance);
    }
    // Nasobek zdravi (vsech TOTAL_PCT, talenty jen pridavaji) pod nasim bonusem = bonus chybi.
    float const want = (100.0f + float(HD_WARRIOR_HEALTH_PCT)) / 100.0f;
    if (pPlayer->GetPctModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT) < want - 0.01f)
        HdStatModifier(pPlayer, UNIT_MOD_HEALTH, TOTAL_PCT, float(HD_WARRIOR_HEALTH_PCT), true);
    // Brneni beze zmeny: tank dela pevne snizeni rany (HD_WARRIOR_DAMAGE_REDUCTION_PCT, HdDealMelee).

    // Stit: tank ho ma hned po prihlaseni v lobby i na zacatku hry. Nema-li zadny stit z poolu (nasazeny
    // ani v batohu), dostane Dreveny stit a nasadi se, kdyz je leva ruka volna.
    //   - Startovni stit je bez modifikatoru (HdItems::MarkPlain, changelog 110): je zeleny jako driv, ale
    //     nehodi si nahodny bonus, ostatni classy taky zacinaji bez nej.
    //   - Jen jednou na vybavu (s_startShield, maze HdResetGear na zacatku a konci hry): stit jde od
    //     changelogu 108 prodat a hrdina by ho jinak dostaval a prodaval dokola.
    if (!pPlayer->IsAlive())
        return;
    for (uint32 shield = HD_SHIELD_FIRST; shield <= HD_SHIELD_LAST; ++shield)
        if (pPlayer->HasItemCount(shield, 1, true))
        {
            s_startShield.insert(pPlayer->GetGUID());
            return;
        }
    if (s_startShield.count(pPlayer->GetGUID()))
        return;
    uint16 dest = 0;
    Item* pShield = nullptr;
    if (!pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND)
        && pPlayer->CanEquipNewItem(EQUIPMENT_SLOT_OFFHAND, dest, HD_WARRIOR_START_SHIELD, false) == EQUIP_ERR_OK)
        pShield = pPlayer->EquipNewItem(dest, HD_WARRIOR_START_SHIELD, true);
    else
    {
        // Do batohu jen kdyz je misto (jinak by hlaska o plnem batohu chodila kazdou sekundu).
        ItemPosCountVec bagDest;
        if (pPlayer->CanStoreNewItem(NULL_BAG, NULL_SLOT, bagDest, HD_WARRIOR_START_SHIELD, 1) == EQUIP_ERR_OK)
        {
            pShield = pPlayer->StoreNewItem(bagDest, HD_WARRIOR_START_SHIELD, true);
            if (pShield)
                pPlayer->SendNewItem(pShield, 1, true, false);
        }
    }
    if (pShield)
    {
        HdItems::MarkPlain(pPlayer, pShield);
        s_startShield.insert(pPlayer->GetGUID());
    }
}

// ---- reset hrdiny na zacatku hry ----------------------------------------------------------------

// Ranged (Hunter): prvni zbran na dalku z batohu do slotu, kdyz tam zadna neni.
static void HdEquipRangedFromBags(Player* pPlayer)
{
    if (pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_RANGED))
        return;
    auto tryEquip = [&](uint8 bag, uint8 slot)
    {
        Item* pItem = pPlayer->GetItemByPos(bag, slot);
        if (!pItem || !pItem->GetTemplate()->IsRangedWeapon())
            return false;
        uint16 dest;
        if (pPlayer->CanEquipItem(EQUIPMENT_SLOT_RANGED, dest, pItem, false) != EQUIP_ERR_OK)
            return false;
        pPlayer->SwapItem(pItem->GetPos(), dest);
        return true;
    };
    for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
        if (tryEquip(INVENTORY_SLOT_BAG_0, slot))
            return;
    for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
        if (Bag* pBag = dynamic_cast<Bag*>(pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, bag)))
            for (uint32 slot = 0; slot < pBag->GetBagSize(); ++slot)
                if (tryEquip(bag, uint8(slot)))
                    return;
}

// Zakladni kouzla class hrdiny (AzerothCore: playercreateinfo_spell_custom), ktera pri resetu zustavaji.
static std::unordered_set<uint32> HdBaseSpells(Player* pPlayer)
{
    std::unordered_set<uint32> base;
    if (PlayerInfo const* info = sObjectMgr->GetPlayerInfo(pPlayer->getRace(), pPlayer->getClass()))
        base.insert(info->customSpells.begin(), info->customSpells.end());
    return base;
}

// Rodina kouzel class hrdiny (SPELLFAMILY_*), 0 = jina classa.
static uint32 HdClassSpellFamily(Player* pPlayer)
{
    uint32 family = 0;
    switch (pPlayer->getClass())
    {
        case CLASS_WARRIOR: family = SPELLFAMILY_WARRIOR; break;
        case CLASS_HUNTER:  family = SPELLFAMILY_HUNTER; break;
        case CLASS_MAGE:    family = SPELLFAMILY_MAGE; break;
        case CLASS_WARLOCK: family = SPELLFAMILY_WARLOCK; break;
        case CLASS_SHAMAN:  family = SPELLFAMILY_SHAMAN; break;
        default: break;
    }
    return family;
}

// Kouzla hrdiny na zacatek hry: pryc kouzla od Spell mastera a kouzla puvodni class mimo zaklad, zpet
// zakladni kouzla a kouzla otevirani. Vraci pocet odebranych kouzel.
static uint32 HdResetSpells(Player* pPlayer, std::unordered_set<uint32> const& base, uint32 family)
{
    // Kouzla, ktera uci Spell master: trenerska kouzla jsou "uci X", naucene kouzlo je v jejich
    // efektu SPELL_EFFECT_LEARN_SPELL. Seznam se sestavi jednou.
    static std::unordered_set<uint32> trainerSpells;
    if (trainerSpells.empty())
        if (Trainer::Trainer const* data = sObjectMgr->GetTrainer(HD_SPELL_MASTER_TRAINER))
            for (Trainer::Spell const& entry : data->GetSpells())
                if (SpellInfo const* teach = sSpellMgr->GetSpellInfo(entry.SpellId))
                {
                    // 3.3.5a: trener uci bud primo kouzlo, nebo kouzlo "uci X" (efekt LEARN_SPELL).
                    bool taught = false;
                    for (uint32 i = 0; i < MAX_SPELL_EFFECTS; ++i)
                        if (teach->Effects[i].Effect == SPELL_EFFECT_LEARN_SPELL && teach->Effects[i].TriggerSpell)
                        {
                            trainerSpells.insert(teach->Effects[i].TriggerSpell);
                            taught = true;
                        }
                    if (!taught)
                        trainerSpells.insert(entry.SpellId);
                }

    // Pryc i kouzla puvodni class (rodina kouzel class), ktera nejsou v zakladu: starsi postavy maji
    // jeste zastupna kouzla (Shadow Bolt, Raptor Strike, postoj...). HERO_DEFENSE_HEROES.md, faze 3.
    std::vector<uint32> remove;
    for (auto const& spell : pPlayer->GetSpellMap())
    {
        if (!spell.second || spell.second->State == PLAYERSPELL_REMOVED || base.count(spell.first))
            continue;
        SpellInfo const* entry = sSpellMgr->GetSpellInfo(spell.first);
        if (trainerSpells.count(spell.first) || (family && entry && entry->SpellFamilyName == family))
            remove.push_back(spell.first);
    }
    for (uint32 spellId : remove)
        HdUnlearnSpell(pPlayer, spellId);
    // Zakladni kouzla, ktera starsi postava jeste nema (kouzlo z levelu 1 nove sady).
    for (uint32 spellId : base)
        if (!pPlayer->HasSpell(spellId))
            pPlayer->learnSpell(spellId);
    // Obecna kouzla otevirani a zavirani (truhla po vlne ma zamek, ktery otevira Opening). Normalne
    // je dava playercreateinfo_spell, ale hrdina muze byt kombinace rasy a class, ktera ve vanille
    // neexistuje (napr. Tauren Warlock), a ta nema zadna zakladni kouzla: "You can't open that".
    static uint32 const HD_OPEN_SPELLS[] = { 3365, 6233, 6246, 6247, 6477, 6478, 21651, 21652, 22810 };
    for (uint32 spellId : HD_OPEN_SPELLS)
        if (!pPlayer->HasSpell(spellId) && sSpellMgr->GetSpellInfo(spellId))
            pPlayer->learnSpell(spellId);
    return uint32(remove.size());
}

// Akcni lista hrdiny na zacatek hry (5 tlacitek kouzel).
static void HdResetActionBar(Player* pPlayer, std::unordered_set<uint32> const& base, uint32 family)
{
    // Akcni lista: tlacitka kouzel, ktera hrdina uz nema (stara kouzla class, kouzla od trenera),
    // pryc. Kouzlo z levelu 1, ktere na liste neni, na prvni volne z 5 tlacitek.
    if (Player* pMaster = pPlayer->GetSession()->GetPlayer())
    {
        ActionButtonList const buttons = HdActionButtons(pMaster);
        std::vector<uint8> drop;
        std::unordered_set<uint32> onBar;
        for (auto const& b : buttons)
        {
            if (b.second.uState == ACTIONBUTTON_DELETED || b.second.GetType() != ACTION_BUTTON_SPELL)
                continue;
            // Pryc i kouzla na listach postoju (tlacitka 72 a vys, Warrior): HD lista je ukazuje na
            // stejnem miste jako hlavni (Layout.lua), kouzlo by tam bylo dvakrat.
            // Kouzla stavby jednotek na liste hrdiny nemaji co delat (klient 3.3.5a je tam sam daval
            // postavam do levelu 10; uz to nedela, ale stare postavy je maji ulozene).
            if (!pPlayer->HasSpell(b.second.GetAction()) || b.first >= 72 || HdIsBuildSpell(b.second.GetAction()))
                drop.push_back(b.first);
            // Viditelnych 5 tlacitek (1 az 5) jen pro kouzla hrdiny: na zacatku hry se vyprazdni a
            // zakladni kouzla class se poskladaji od tlacitka 1 (kouzlo z levelu 1 prvni). Drive tam
            // zustaval Utok (6603) z tvorby postavy a Warlock mel Shadow Bolt na 2 (test 17. 11.).
            // Warrior ma z tvorby postavy prvni kouzlo (Heroic Strike) jen na tlacitku 73, liste
            // postoje, ktera bez postoje neni videt.
            else if (b.first < 5)
                drop.push_back(b.first);
        }
        for (uint8 button : drop)
            pMaster->removeActionButton(button);
        // Poradi: kouzlo z levelu 1 (HD_BOOK_SPELLS start), pak ostatni zakladni kouzla class.
        std::vector<uint32> order;
        for (HdBookSpell const& book : HD_BOOK_SPELLS)
            if (book.cls == pPlayer->getClass() && book.start && base.count(book.spell))
                order.push_back(book.spell);
        for (uint32 spellId : base)
            if (std::find(order.begin(), order.end(), spellId) == order.end())
                order.push_back(spellId);
        for (uint32 spellId : order)
        {
            SpellInfo const* entry = sSpellMgr->GetSpellInfo(spellId);
            if (!family || !entry || entry->SpellFamilyName != family || entry->IsPassive() || onBar.count(spellId)
                || !pPlayer->HasSpell(spellId))
                continue;
            for (uint8 button = 0; button < 5; ++button)
            {
                auto it = buttons.find(button);
                if (it == buttons.end() || it->second.uState == ACTIONBUTTON_DELETED)
                {
                    pMaster->addActionButton(button, spellId, ACTION_BUTTON_SPELL);
                    break;
                }
            }
        }
        pMaster->SendInitialActionButtons();
    }
}

void HdGame::ResetHero(Player* pPlayer)
{
    // Hrdina zacina hru bez kouzla: startovni si vybere (koren stromu talentu, HdSpellbook::OfferStart).
    // Kouzlo class z tvorby postavy (v zakladu zustava kvuli lobby) proto na dobu hry do zakladu nepatri
    // a HdResetSpells ho odebere jako ostatni kouzla class.
    std::unordered_set<uint32> base = HdBaseSpells(pPlayer);
    for (HdBookSpell const& book : HD_BOOK_SPELLS)
        if (book.cls == pPlayer->getClass())
            base.erase(book.spell);
    uint32 const family = HdClassSpellFamily(pPlayer);
    uint32 const removed = HdResetSpells(pPlayer, base, family);

    // Dovednosti zbrani a brneni (i v lobby, HdEnsureClassSkills z HdEnsureClassBonus).
    HdEnsureClassSkills(pPlayer);
    // Itemy z minule hry pryc, jen startovni vybava (knizky kouzel z lobby zustanou).
    HdResetGear(pPlayer, true);

    // Ranged (Hunter): Auto Shot pryc (hrdina ma jen kouzla Hero Defense).
    // Zbran na dalku z batohu se nasadi sama.
    if (pPlayer->getClass() == CLASS_HUNTER)
    {
        if (pPlayer->HasSpell(HD_SPELL_AUTO_SHOT))
            HdUnlearnSpell(pPlayer, HD_SPELL_AUTO_SHOT);
        HdEquipRangedFromBags(pPlayer);
    }

    HdResetActionBar(pPlayer, base, family);

    // Talenty ve hre a kouzla z knizek plati jen pro jednu hru.
    HdTalents::Reset(pPlayer);
    HdSpellbook::Reset(pPlayer);
    // Buffy Shamana (totemy, Bloodlust) na hrdinovi pryc.
    HdShaman::ResetHero(pPlayer);
    HdItems::Reset(pPlayer);

    // Level 1 a XP od nuly (jako cheat levelu, jen dolu). Gear je zase startovni (HdResetGear vyse).
    if (pPlayer->GetLevel() != 1)
    {
        pPlayer->GiveLevel(1);
        pPlayer->InitTalentForLevel();
    }
    pPlayer->SetUInt32Value(PLAYER_XP, 0);
    pPlayer->SetHealth(pPlayer->GetMaxHealth());
    pPlayer->SetPower(pPlayer->getPowerType(), pPlayer->GetMaxPower(pPlayer->getPowerType()));

    HdLogInfo("HeroDefense: hrdina %s od zacatku (odebrano %u kouzel)",
             pPlayer->GetName().c_str(), removed);
}

// ---- smrt a oziveni -----------------------------------------------------------------------------

bool HdGame::CanEnemyAttackPlayer(uint8 enemyArena, Player* pPlayer, bool inArena) const
{
    if (!IsRunning())
        return true;
    if (!IsJoined(pPlayer->GetGUID()))
        return false;
    return enemyArena == HD_ARENA_BOSS || !inArena || GetPlayerArena(pPlayer->GetGUID()) == enemyArena;
}

void HdGame::UpdateDeadHeroes(uint32 diff)
{
    if (!IsRunning())
    {
        m_heroDeadMs.clear();
        m_heroDeathWave.clear();
        return;
    }
    for (HdPlayerSlot const& slot : m_players)
    {
        Player* pPlayer = FindPlayer(slot.guid);
        if (!pPlayer || pPlayer->IsAlive())
        {
            m_heroDeadMs.erase(slot.guid);
            // Vlna smrti zustava i offline hraci (prihlaseni pozdeji: jina vlna = hned ozije).
            if (pPlayer)
                m_heroDeathWave.erase(slot.guid);
            continue;
        }
        uint32& ms = m_heroDeadMs[slot.guid];
        if (!ms && !m_heroDeathWave.count(slot.guid))
        {
            // Smrt stoji HD_HERO_DEATH_GOLD_PCT % goldu, ktere hrac prave ma (cele goldy). Jednou za
            // smrt (ne znovu po odhlaseni a prihlaseni mrtveho hrdiny).
            m_heroDeathWave[slot.guid] = m_waves;
            uint32 const lost = pPlayer->GetMoney() * HD_HERO_DEATH_GOLD_PCT / 100 / 10000 * 10000;
            if (lost)
            {
                pPlayer->ModifyMoney(-int32(lost));
                Notify(pPlayer, "Padl jsi! Ztracis " + std::to_string(lost / 10000) + "g. Ozijes na konci kola.", 'B');
            }
            else
                Notify(pPlayer, "Padl jsi! Ozijes na konci kola.", 'B');
        }
        ms += diff;
        // Ankh vzkriseni (trinket): na miste smrti po hodnote trinketu (s), i behem vlny.
        if (HdItems::UseAnkh(pPlayer, ms))
        {
            m_heroDeadMs.erase(slot.guid);
            m_heroDeathWave.erase(slot.guid);
            pPlayer->ResurrectPlayer(1.0f);
            pPlayer->SpawnCorpseBones();
            pPlayer->SetHealth(pPlayer->GetMaxHealth());
            pPlayer->SetPower(pPlayer->getPowerType(), pPlayer->GetMaxPower(pPlayer->getPowerType()));
            HdSysText(pPlayer, "|cffffd100Ankh vzkriseni:|r zpet do boje!");
            continue;
        }
        // Ozije na konci kola (vlna nebo boss dobojovany), ve stavebni fazi po HD_HERO_RESPAWN_MS,
        // nebo hned, kdyz uz bezi jina vlna nez ta, ve ktere padl (nova vlna; prihlaseni mrtveho
        // hrdiny, kdyz mezitim zacala dalsi vlna). Jako duch se uvolnit nemuze (HeroDefense_BlockRepop).
        if (slot.arena == HD_ARENA_NONE)
            continue;
        auto const died = m_heroDeathWave.find(slot.guid);
        bool const newWave = died != m_heroDeathWave.end() && died->second != m_waves;
        if (!newWave && (IsFighting() || ms < HD_HERO_RESPAWN_MS))
            continue;
        m_heroDeadMs.erase(slot.guid);
        m_heroDeathWave.erase(slot.guid);
        // Ozivit s plnym zdravim a manou na miste, kde padl. Duch (napr. po prihlaseni) nejdriv k telu.
        if (pPlayer->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST))
            if (Corpse* pCorpse = pPlayer->GetCorpse())
                pPlayer->NearTeleportTo(pCorpse->GetPositionX(), pCorpse->GetPositionY(), pCorpse->GetPositionZ() + 0.5f,
                    pCorpse->GetOrientation());
        pPlayer->ResurrectPlayer(1.0f);
        pPlayer->SpawnCorpseBones();
        pPlayer->SetHealth(pPlayer->GetMaxHealth());
        pPlayer->SetPower(pPlayer->getPowerType(), pPlayer->GetMaxPower(pPlayer->getPowerType()));
        // Padl mimo svou arenu (boss kolo na trase bosse, finalni cesta, cizi arena): zpet k vychodu
        // sve areny jako zivi hrdinove po bossovi (ReturnHeroes). Driv ozil na miste smrti (test 17. 11.).
        if (slot.arena < m_arenas.size())
        {
            HdArena& arena = m_arenas[slot.arena];
            HdCell cell;
            if (!arena.CellAt(pPlayer->GetPositionX(), pPlayer->GetPositionY(), cell))
            {
                HdPoint const p = arena.CellToWorld(HdGrid::ExitCell());
                pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, arena.GetDirection());
            }
        }
    }
}

HdPoint HdGame::SpiritPoint(float dist) const
{
    float const o = HdNormalizeAngle(m_castle->GetOrientation() + HD_SPIRIT_ANGLE);
    return HdPoint(m_castle->GetPositionX() + dist * cos(o), m_castle->GetPositionY() + dist * sin(o),
                   m_castle->GetPositionZ());
}

// ---- bonus poskozeni hrdiny ---------------------------------------------------------------------

uint32 HdGame::DamageBonusPct(Unit* pAttacker)
{
    if (!pAttacker)
        return 0;
    // Talenty ve hre (hd_talent.h): vez a jeji jednotky podle majitele, hrdina i mazlicek.
    bool tower;
    ObjectGuid const owner = ResolveOwner(pAttacker, tower);
    // + talent Rampage (Warrior): bonus hrdiny za zabiti, drzi jen chvili.
    uint32 const talent = HdTalents::Pct(owner, tower ? HD_TE_TOWER_DAMAGE : HD_TE_HERO_DAMAGE)
        + (tower ? 0 : HdTalents::RampagePct(owner));

    // Aura Svetice na jednotce (ally_damage, HERO_DEFENSE_UNITS.md). Prapor velitele: jednotka do
    // HD_BANNER_RANGE od sveho hrdiny s trinketem.
    if (Creature* pCreature = pAttacker->ToCreature())
        if (HdIsTower(pCreature->GetEntry()))
        {
            uint32 banner = 0;
            if (Player* pOwner = tower ? FindPlayer(owner) : nullptr)
                if (uint32 const pct = HdItems::Trinket(pOwner, HD_TR_BANNER))
                    if (pOwner->IsAlive() && pOwner->IsWithinDist2d(pCreature->GetPositionX(), pCreature->GetPositionY(), HD_BANNER_RANGE))
                        banner = pct;
            return talent + HdUnitDamageBuff(pCreature) + banner;
        }

    // Enhancement Spire a Svetice: jen sam hrdina (ne mazlicek), v aure sve jednotky.
    Player* pPlayer = pAttacker->ToPlayer();
    if (!pPlayer)
        return talent;
    return HeroBonusParts(pPlayer).Total();
}

HdGame::HeroBonus HdGame::HeroBonusParts(Player* pPlayer)
{
    HeroBonus b;
    if (!pPlayer)
        return b;
    b.talent = HdTalents::Pct(pPlayer->GetGUID(), HD_TE_HERO_DAMAGE) + HdTalents::RampagePct(pPlayer->GetGUID());
    // Hrdina sili s levelem (hd_config.hero_damage_level_pct za kazdy level nad 1): tahne zacatek hry.
    b.level = HeroLevelBonusPct(pPlayer);
    b.weapon = HeroWeaponBonusPct(pPlayer);
    for (HdAbility ability : { HD_AB_HERO_DAMAGE, HD_AB_ALLY_DAMAGE, HD_AB_COMMAND })
        for (auto const& spire : PlayerTowersWith(pPlayer->GetGUID(), ability))
            if (pPlayer->IsWithinDist2d(spire.first->GetPositionX(), spire.first->GetPositionY(), spire.second->abRadius))
                b.aura = std::max(b.aura, spire.second->abValue);
    // Totem of Power Shamana (kterehokoli): jako aura jednotky, plati nejsilnejsi.
    b.aura = std::max(b.aura, HdShaman::HeroDamagePct(pPlayer)) + HdShaman::HeroLustDamagePct(pPlayer);
    // Roh zurivosti (trinket): chvili po schopnosti s dlouhym cooldownem.
    b.horn = HdItems::HornPct(pPlayer);
    return b;
}

uint32 HdGame::HeroLevelBonusPct(Player* pPlayer) const
{
    return m_config.heroDamageLevelPct * (std::max<uint32>(1, pPlayer->GetLevel()) - 1);
}

uint32 HdGame::HeroWeaponBonusPct(Player* pPlayer) const
{
    uint32 bonus = 0;
    // Zbran z lootu sili jen fyzicke classy, jako ve WoW:
    //   Melee (Warrior): zbran v ruce, % poskozeni za kazdy bod DPS (HD_MELEE_WEAPON_PCT_PER_DPS).
    //   Ranged (Hunter): ne tady. Strely davaji poskozeni zbrane primo, ostatni schopnosti sili DPS zbrane
    //   modifikatorem kouzel (HdItems, HD_RANGED_WEAPON_PCT_PER_DPS), at se zbran nepocita dvakrat.
    //   Spell a DoT (Mage, Warlock): nic. Kouzla sili jen sila kouzel (spell damage z predmetu), ne DPS
    //   hole (do 17. 11. 2026 +4 % za bod DPS hole, Adam: casteri se podle zbrane silit nemaji).
    float pctPerDps = 0.0f;
    Item* pWeapon = nullptr;
    //   Shaman: se sekerou v hlavni ruce (Enhancement) HD_SHAMAN_WEAPON_PCT_PER_DPS, mene nez Warrior:
    //   bije dvema sekerami a ze zasahu pocita i ocarovani. S holi nic (Restoration).
    if (pPlayer->getClass() == CLASS_WARRIOR || (pPlayer->getClass() == CLASS_SHAMAN && HdShaman::HasAxe(pPlayer)))
    {
        pWeapon = pPlayer->GetWeaponForAttack(BASE_ATTACK, true);
        pctPerDps = pPlayer->getClass() == CLASS_SHAMAN ? HD_SHAMAN_WEAPON_PCT_PER_DPS : HD_MELEE_WEAPON_PCT_PER_DPS;
    }
    if (pWeapon)
        if (ItemTemplate const* proto = pWeapon->GetTemplate())
            if (proto->Delay)
            {
                float const dps = (proto->Damage[0].DamageMin + proto->Damage[0].DamageMax) * 0.5f
                    / (float(proto->Delay) / 1000.0f);
                bonus += uint32(dps * pctPerDps + 0.5f);
            }
    return bonus;
}

// Bonus k poskozeni hrdiny pro popisy kouzel v klientu (benilla hero_defense/spell_text.rs):
// radek HB;celkem;level;zbran v SMSG_DBLOOKUP, pri zmene a kazdych 10 s (novy klient po prihlaseni).
void HdGame::SendHeroBonus(Player* pPlayer)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "HB;%u;%u;%u", DamageBonusPct(pPlayer), HeroLevelBonusPct(pPlayer),
        HeroWeaponBonusPct(pPlayer));
    auto& sent = m_heroBonusSent[pPlayer->GetGUID()];
    uint32 const now = getMSTime();
    if (sent.first == buf && getMSTimeDiff(sent.second, now) < 10000)
        return;
    sent.first = buf;
    sent.second = now;
    std::string const text = buf;
    WorldPacket data(SMSG_DBLOOKUP, text.size() + 1);
    data << text;
    pPlayer->GetSession()->SendPacket(&data);
}
