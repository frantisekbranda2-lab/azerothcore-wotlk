/*
 * Hero Defense - pravidla boje a statistiky: kdo smi koho zranit, pripsani poskozeni a zabiti,
 * meric poskozeni, hledani jednotek a nepratel v okoli, propustene poskozeni. Cast tridy HdGame (hd_game.h).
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

// ---- pravidla boje ------------------------------------------------------------------------------

uint8 HdGame::GetTowerArena(ObjectGuid tower) const
{
    for (size_t i = 0; i < m_arenas.size(); ++i)
        if (m_arenas[i].HasTower(tower))
            return uint8(i);
    return HD_ARENA_NONE;
}

bool HdGame::CanDamage(uint8 enemyArena, bool enemyInArena, Unit* pAttacker) const
{
    if (!IsRunning() || !pAttacker)
        return true;

    // Vez a jeji jednotky (vojaci, Kodo, Enti): jen ve sve arene, mimo areny vubec.
    if (Creature* pCreature = pAttacker->ToCreature())
    {
        uint32 const entry = pCreature->GetEntry();
        if (HdIsTower(entry) || HdIsMinion(entry))
        {
            // Boss kolo: jednotky vsech aren bojuji na lince bosse.
            if (enemyArena == HD_ARENA_BOSS)
                return !m_boss.IsEmpty();
            return enemyInArena && GetUnitTowerArena(pCreature) == enemyArena;
        }
    }

    // Hrac nebo jeho mazlicek: mimo areny kdokoli, v arene jen jeji hrac. GM muze vse.
    Player* pPlayer = pAttacker->GetCharmerOrOwnerPlayerOrPlayerItself();
    if (!pPlayer)
        return true;
    if (pPlayer->IsGameMaster() || !enemyInArena)
        return true;
    return GetPlayerArena(pPlayer->GetGUID()) == enemyArena;
}

ObjectGuid HdGame::ResolveOwner(Unit* pUnit, bool& tower) const
{
    tower = false;
    if (Creature* pCreature = pUnit->ToCreature())
    {
        uint32 const entry = pCreature->GetEntry();
        // Jednotka vyvolana vezi se pocita vezi (a hraci, ktery vez postavil).
        if (HdIsMinion(entry) && pCreature->IsSummon())
            if (Creature* pTower = FindCreature(pCreature->ToTempSummon()->GetSummonerGUID()))
                pCreature = pTower;
        if (HdIsTower(pCreature->GetEntry()))
        {
            tower = true;
            return GetTowerOwner(pCreature);
        }
    }
    if (Player* pPlayer = pUnit->GetCharmerOrOwnerPlayerOrPlayerItself())
        return pPlayer->GetGUID();
    return ObjectGuid();
}

bool HdGame::AttackIsMagic(Unit* pAttacker)
{
    return AttackType(pAttacker) == HD_DMG_MAGIC;
}

HdDamageType HdGame::AttackType(Unit* pAttacker)
{
    Creature* pCreature = pAttacker ? pAttacker->ToCreature() : nullptr;
    if (!pCreature)
        return HD_DMG_PHYSICAL;
    // Kostenny strelec a Infernal (nemrtvi) bojuji fyzicky, i kdyz je vyvolal kouzelnik.
    if (pCreature->GetEntry() == NPC_HD_ARCHER || pCreature->GetEntry() == NPC_HD_INFERNAL)
        return HD_DMG_PHYSICAL;
    // Vyvolana jednotka (vojak, Ent, Kodo) utoci jako jeji vez.
    if (HdIsMinion(pCreature->GetEntry()) && pCreature->IsSummon())
        if (Creature* pTower = FindCreature(pCreature->ToTempSummon()->GetSummonerGUID()))
            pCreature = pTower;
    if (!HdIsTower(pCreature->GetEntry()))
        return HD_DMG_PHYSICAL;
    HdTowerStats const* stats = GetTowerStats(GetTowerVariant(pCreature));
    if (!stats)
        return HD_DMG_PHYSICAL;
    return stats->pure ? HD_DMG_PURE : stats->magic ? HD_DMG_MAGIC : HD_DMG_PHYSICAL;
}

// ---- statistiky a odmeny ------------------------------------------------------------------------

void HdGame::CreditDamage(Unit* pAttacker, uint32 damage)
{
    if (!IsRunning() || !pAttacker || !damage)
        return;
    bool tower;
    HdPlayerSlot* slot = FindSlot(ResolveOwner(pAttacker, tower));
    if (!slot)
        return;
    (tower ? slot->towerDamage : slot->heroDamage) += damage;

    // Okno Poskozeni: hrdina (i mazlicek) pod jmenem hrace, jednotka pod jmenem sve veze (vyvolany
    // vojak se pocita vezi).
    std::string name = slot->name;
    if (tower)
    {
        Creature* pUnit = pAttacker->ToCreature();
        if (pUnit && HdIsMinion(pUnit->GetEntry()) && pUnit->IsSummon())
            if (Creature* pTower = FindCreature(pUnit->ToTempSummon()->GetSummonerGUID()))
                pUnit = pTower;
        name = pUnit ? UnitMeterName(pUnit) : "?";
    }
    auto itr = std::find_if(slot->meter.begin(), slot->meter.end(),
        [&](HdPlayerSlot::MeterEntry const& e) { return e.hero == !tower && e.name == name; });
    if (itr == slot->meter.end())
    {
        HdPlayerSlot::MeterEntry entry;
        entry.name = name;
        entry.hero = !tower;
        slot->meter.push_back(entry);
        itr = slot->meter.end() - 1;
    }
    itr->wave += damage;
    itr->game += damage;
}

// Jmeno jednotky v okne Poskozeni: jeji varianta (ne sablona, se kterou vznikla: vylepsena jednotka by
// se pocitala pod jmenem T1) a hodnost, at jsou ruzne vylepsene jednotky na vlastnich radcich.
std::string HdGame::UnitMeterName(Creature* pUnit)
{
    if (!HdIsTower(pUnit->GetEntry()))
        return pUnit->GetName().c_str();
    HdTowerStats const* stats = GetTowerStats(GetTowerVariant(pUnit));
    std::string name = stats ? stats->name : std::string(pUnit->GetName().c_str());
    if (uint32 const rank = GetTowerRank(pUnit->GetGUID()))
        name += " +" + std::to_string(rank);
    return name;
}

void HdGame::SendMeter(Player* pPlayer, HdPlayerSlot& slot)
{
    // DM;pocet;cislo vlny a za nim DU;jmeno;vlna;hra;pocet jednotek;hrdina (0/1). Jen pri zmene (kazdou sekundu
    // z SendHud), addon ma posledni stav.
    std::map<std::string, uint32> standing;
    if (HdArena* pArena = slot.arena == HD_ARENA_NONE ? nullptr : GetArena(slot.arena))
        for (auto const& tower : pArena->GetTowers())
            if (Creature* pUnit = FindCreature(tower.first))
                ++standing[UnitMeterName(pUnit)];
    std::vector<std::string> lines;
    std::string all;
    char buf[256];
    for (HdPlayerSlot::MeterEntry const& e : slot.meter)
    {
        snprintf(buf, sizeof(buf), "DU;%s;%u;%u;%u;%u", e.name.c_str(), e.wave, e.game,
            e.hero ? 1u : standing[e.name], e.hero ? 1u : 0u);
        lines.push_back(buf);
        all += buf;
        all += '\n';
    }
    all += std::to_string(m_current.wave);
    if (all == slot.meterSent)
        return;
    slot.meterSent = all;
    HdSendAddon(pPlayer, "DM;" + std::to_string(lines.size()) + ";" + std::to_string(m_current.wave));
    for (std::string const& line : lines)
        HdSendAddon(pPlayer, line);
}

void HdGame::CreditKill(Unit* pKiller, Creature* pVictim, uint32 bounty, uint32 xp, uint8 fromArena)
{
    if (!IsRunning() || !pKiller)
        return;

    bool tower;
    HdPlayerSlot* slot = FindSlot(ResolveOwner(pKiller, tower));
    if (!slot)
        return;
    ++slot->kills;

    // Uprchlik k hradu, ktereho zabije spoluhrac (backlog 71): goldy dostane cele hrac, jehoz arene utekl,
    // zabijak jen XP. Driv napul. Majiteli se pocitaji jeho bonusy goldu, ktere nezavisi na miste zabiti
    // (talent, Zloduv mesec); Prosperity Spire a Hand of Midas ne. Kdo zabije sveho uprchlika sam, dostane
    // vse jako v arene.
    if (fromArena != HD_ARENA_NONE && bounty && slot->arena != fromArena)
    {
        for (HdPlayerSlot& owner : m_players)
            if (owner.arena == fromArena)
                if (Player* pOwner = FindPlayer(owner.guid))
                {
                    uint32 const bonus = HdItems::Trinket(pOwner, HD_TR_POUCH) + HdTalents::Pct(owner.guid, HD_TE_GOLD);
                    uint32 const gold = HdGoldUp(bounty + bounty * bonus / 100);
                    pOwner->ModifyMoney(int32(gold));
                    owner.goldEarned += gold;
                    std::pair<uint32, uint32>& acc = m_leakShare[owner.guid];
                    acc.first += gold;
                    ++acc.second;
                }
        bounty = 0;
    }

    // Odmena: goldy na stavbu vezi a XP (hrac leveluje jako ve WoW, kouzla uci Spell master).
    // Hrac musi byt online, za zabiti vezi offline hrace se nic neprida.
    Player* pPlayer = FindPlayer(slot->guid);
    if (!pPlayer)
        return;
    // Drop gearu do mrtvoly: sance podle XP za zabiti (pred bonusy vezi a talentu), hd_config.loot_xp,
    // a podle vlastnosti nepritele (bezny, miniboss, elita na zavolani). Boss ma vlastni loot s hodem
    // mezi hraci (BossLoot, OnEnemyGone). Z uprchlika k hradu nepadne nic, ani z elity na zavolani
    // a ani zeton prehozeni karet, at ho zabije kdokoli (backlog 67).
    if (fromArena == HD_ARENA_NONE && pVictim && pVictim->GetGUID() != m_boss)
    {
        hd_enemyAI const* pAI = dynamic_cast<hd_enemyAI const*>(pVictim->AI());
        RollLoot(pPlayer, pVictim, xp * m_config.xpPct / 100, pAI ? pAI->m_traits : 0);
    }
    // Trinkety (hd_items.h): Hand of Midas 10x goldy a XP, Presypaci hodiny (zabiti hrdinou) obnovi
    // cooldowny, Zloduv mesec goldy navic, Book of Knowledge XP navic.
    if (uint32 const midas = HdItems::Trinket(pPlayer, HD_TR_MIDAS))
        if (roll_chance_i(int32(midas)))
        {
            bounty *= 10;
            xp *= 10;
            HdSysText(pPlayer, "|cffffd100Hand of Midas:|r 10x goldy a zkusenosti!");
            HdItems::ShowProc(pPlayer, false, HD_TR_MIDAS, "Hand of Midas: 10x");
        }
    if (uint32 const hourglass = HdItems::Trinket(pPlayer, HD_TR_HOURGLASS))
        if (pKiller == pPlayer && roll_chance_i(int32(hourglass)))
        {
            HdResetAllCooldowns(pPlayer);
            HdSysText(pPlayer, "|cffffd100Presypaci hodiny:|r cooldowny obnoveny.");
            HdItems::ShowProc(pPlayer, false, HD_TR_HOURGLASS, "Presypaci hodiny");
        }
    // Prosperity Spire: zabiti hrdinou nebo vezi (i jeji jednotkou) v aure veze da vic goldu.
    if (bounty)
    {
        uint32 bonus = 0;
        for (auto const& spire : PlayerTowersWith(slot->guid, HD_AB_GOLD))
            if (pKiller->IsWithinDist2d(spire.first->GetPositionX(), spire.first->GetPositionY(), spire.second->abRadius))
                bonus = std::max(bonus, spire.second->abValue);
        bonus += HdItems::Trinket(pPlayer, HD_TR_POUCH);
        bounty += bounty * (bonus + HdTalents::Pct(slot->guid, HD_TE_GOLD)) / 100;
        bounty = HdGoldUp(bounty);      // jen cele goldy, nahoru
        pPlayer->ModifyMoney(int32(bounty));
        slot->goldEarned += bounty;
    }
    // Experience Spire: kazda vez prida % XP (bez dosahu), dohromady nejvys strop veze.
    if (xp && pPlayer->IsAlive())
    {
        uint32 pct = 0, cap = 0;
        for (auto const& spire : PlayerTowersWith(slot->guid, HD_AB_XP))
        {
            pct += spire.second->abValue;
            cap = std::max(cap, spire.second->abCount);
        }
        xp += xp * (std::min(pct, cap) + HdTalents::Pct(slot->guid, HD_TE_XP) + HdItems::Trinket(pPlayer, HD_TR_KNOWLEDGE)) / 100;
        xp = xp * m_config.xpPct / 100;     // hd_config.xp_pct
        // Bez obeti (backlog 66): Player::GiveXP v AzerothCore s obeti nic neda, kdyz obet nema majitele
        // koristi, tedy kdyz do ni zadny hrac nedal poskozeni. Nepritele, ktereho zabily jen jednotky,
        // tak hrdina XP nedostaval (jadro 1.12 tu podminku nema). Hlaska o XP pak nepritele nejmenuje.
        if (xp)
            pPlayer->GiveXP(xp, nullptr);
    }
}

// ---- hledani jednotek a nepratel ----------------------------------------------------------------

std::vector<std::pair<Creature*, HdTowerStats const*>> HdGame::PlayerTowersWith(ObjectGuid owner, HdAbility ability)
{
    std::vector<std::pair<Creature*, HdTowerStats const*>> found;
    if (owner.IsEmpty())
        return found;
    // Ve hre ma hrac veze jen ve sve arene, v lobby kdekoli.
    uint8 const own = GetPlayerArena(owner);
    for (size_t i = 0; i < m_arenas.size(); ++i)
    {
        if (own != HD_ARENA_NONE && i != own)
            continue;
        for (auto const& tower : m_arenas[i].GetTowers())
        {
            Creature* pTower = FindCreature(tower.first);
            if (!pTower || !pTower->IsAlive())
                continue;
            HdTowerStats const* stats = GetUnitStats(pTower);
            if (stats && stats->ability == ability && GetTowerOwner(pTower) == owner)
                found.emplace_back(pTower, stats);
        }
    }
    return found;
}

std::vector<Creature*> HdGame::PlayerUnitsNear(ObjectGuid owner, float x, float y, float r)
{
    std::vector<Creature*> found;
    if (owner.IsEmpty())
        return found;
    uint8 const own = GetPlayerArena(owner);
    for (size_t i = 0; i < m_arenas.size(); ++i)
    {
        if (own != HD_ARENA_NONE && i != own)
            continue;
        for (auto const& tower : m_arenas[i].GetTowers())
        {
            Creature* pUnit = FindCreature(tower.first);
            if (!pUnit || !pUnit->IsAlive() || HdUnitIsDown(pUnit) || GetTowerOwner(pUnit) != owner)
                continue;
            if (pUnit->IsWithinDist2d(x, y, r))
                found.push_back(pUnit);
        }
    }
    return found;
}

// Nejblizsi prvni (spojeni seznamu z vice aren).
static void SortByDistance(std::vector<Creature*>& list, float x, float y)
{
    std::sort(list.begin(), list.end(), [x, y](Creature* a, Creature* b)
    {
        float const ax = a->GetPositionX() - x, ay = a->GetPositionY() - y;
        float const bx = b->GetPositionX() - x, by = b->GetPositionY() - y;
        return ax * ax + ay * ay < bx * bx + by * by;
    });
}

std::vector<Creature*> HdGame::HeroEnemiesNear(Player* pPlayer, float x, float y, float r)
{
    std::vector<Creature*> found;
    HdPlayerSlot const* slot = FindSlot(pPlayer->GetGUID());
    if (slot && slot->arena != HD_ARENA_NONE)
        found = m_arenas[slot->arena].EnemiesInRange(x, y, r);
    // Na finalni ceste k hradu se sbihaji nepratele vsech aren, branit je smi kazdy (CanDamage).
    for (HdArena const& arena : m_arenas)
    {
        std::vector<Creature*> path = arena.EnemiesInRange(x, y, r, HdArena::Scope::FinalPath);
        found.insert(found.end(), path.begin(), path.end());
    }
    if (!m_boss.IsEmpty())
    {
        std::vector<Creature*> boss = m_bossLane.EnemiesInRange(x, y, r);
        found.insert(found.end(), boss.begin(), boss.end());
    }
    SortByDistance(found, x, y);
    return found;
}

std::vector<Creature*> HdGame::EnemiesAroundEnemy(uint8 arena, bool inArena, float x, float y, float r)
{
    if (arena == HD_ARENA_BOSS)
        return m_bossLane.EnemiesInRange(x, y, r);
    if (inArena)
        return arena < m_arenas.size() ? m_arenas[arena].EnemiesInRange(x, y, r) : std::vector<Creature*>();
    std::vector<Creature*> found;
    for (HdArena const& a : m_arenas)
    {
        std::vector<Creature*> path = a.EnemiesInRange(x, y, r, HdArena::Scope::FinalPath);
        found.insert(found.end(), path.begin(), path.end());
    }
    SortByDistance(found, x, y);
    return found;
}

ObjectGuid HdGame::UnitOwner(Creature* pUnit)
{
    return GetTowerOwner(pUnit);
}

std::vector<Creature*> HdGame::EnemiesNear(float x, float y, float r)
{
    std::vector<Creature*> found = m_bossLane.EnemiesInRange(x, y, r);
    for (HdArena const& a : m_arenas)
    {
        std::vector<Creature*> nearby = a.EnemiesInRange(x, y, r, HdArena::Scope::Any);
        found.insert(found.end(), nearby.begin(), nearby.end());
    }
    SortByDistance(found, x, y);
    return found;
}

// ---- propustene poskozeni -----------------------------------------------------------------------

void HdGame::FlushLeakShare()
{
    for (auto const& share : m_leakShare)
        if (Player* pPlayer = FindPlayer(share.first))
            HdNotice(pPlayer, "Spoluhraci zabili tvych uprchliku: " + std::to_string(share.second.second)
                + ", goldy za ne mas ty: +" + std::to_string(share.second.first / 10000) + " g");
    m_leakShare.clear();
}

void HdGame::CreditLeak(uint8 arena, uint32 damage)
{
    if (!IsRunning())
        return;
    for (HdPlayerSlot& slot : m_players)
    {
        if (slot.arena != arena)
            continue;
        ++slot.leaks;
        // Addon pruniky sdruzuje (L), at jich pri vice najednou neni plna obrazovka.
        if (Player* pPlayer = FindPlayer(slot.guid))
            HdSendAddon(pPlayer, "L;" + std::to_string(damage));
    }
}
