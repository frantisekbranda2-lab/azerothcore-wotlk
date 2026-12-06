/*
 * Hero Defense - jedna arena hrace (viz hd_arena.h).
 */

#include "hd_compat.h"
#include "hd_arena.h"
#include "hd_enemy.h"

using namespace HeroDefense;

HdArena::HdArena(Creature* pCastle, uint8 index, float angleOffset) :
    m_castle(pCastle), m_index(index), m_angleOffset(angleOffset), m_wallOn(false)
{
}

// ---- geometrie -------------------------------------------------------------

float HdArena::GetDirection() const
{
    return HdNormalizeAngle(m_castle->GetOrientation() + m_angleOffset);
}

HdPoint HdArena::LocalToWorld(float forward, float left) const
{
    float const o = GetDirection();
    float const x = m_castle->GetPositionX() + forward * cos(o) - left * sin(o);
    float const y = m_castle->GetPositionY() + forward * sin(o) + left * cos(o);
    // Herni plochu kresli nas klient (benilla-assets hd_zone.rs a hd_terrain.rs): plan ve vysce
    // hradu, areny na plosine, k nim rampy. Mapa serveru o tom nevi, proto se vyska z mapy
    // nepouziva. Cesta bosse vede po plani.
    float const offset = m_index == HD_ARENA_BOSS ? 0.0f : HdArenaGroundOffset(forward, left);
    return HdPoint(x, y, m_castle->GetPositionZ() + offset);
}

HdPoint HdArena::CellToWorld(HdCell const& c) const
{
    float const forward = HD_FINAL_PATH + (float(c.row) + 0.5f) * HD_CELL_SIZE;
    float const left = (float(c.col) - float(HD_COLS) / 2.0f + 0.5f) * HD_CELL_SIZE;
    return LocalToWorld(forward, left);
}

HdCell HdArena::WorldToCell(float x, float y) const
{
    float const o = GetDirection();
    float const dx = x - m_castle->GetPositionX();
    float const dy = y - m_castle->GetPositionY();
    float const forward = dx * cos(o) + dy * sin(o);
    float const left = -dx * sin(o) + dy * cos(o);

    int col = int(floor(left / HD_CELL_SIZE + float(HD_COLS) / 2.0f));
    int row = int(floor((forward - HD_FINAL_PATH) / HD_CELL_SIZE));
    col = std::max(0, std::min(int(HD_COLS) - 1, col));
    row = std::max(0, std::min(int(HD_ROWS) - 1, row));
    return HdCell(col, row);
}

bool HdArena::CellAt(float x, float y, HdCell& outCell) const
{
    float const o = GetDirection();
    float const dx = x - m_castle->GetPositionX();
    float const dy = y - m_castle->GetPositionY();
    float const forward = dx * cos(o) + dy * sin(o);
    float const left = -dx * sin(o) + dy * cos(o);

    outCell = HdCell(int(floor(left / HD_CELL_SIZE + float(HD_COLS) / 2.0f)),
                     int(floor((forward - HD_FINAL_PATH) / HD_CELL_SIZE)));
    return HdGrid::InBounds(outCell);
}

bool HdArena::InArea(float x, float y) const
{
    float const o = GetDirection();
    float const dx = x - m_castle->GetPositionX();
    float const dy = y - m_castle->GetPositionY();
    return HdArenaInArea(dx * cos(o) + dy * sin(o), -dx * sin(o) + dy * cos(o));
}

bool HdArena::BuildRoute(HdCell const& from, std::vector<HdPoint>& outPoints, size_t& outArenaPoints) const
{
    std::vector<HdCell> cells;
    if (!m_grid.FindPath(from, HdGrid::ExitCell(), cells))
        return false;
    HdGrid::Simplify(cells);

    outPoints.clear();
    // Prvni bunka je ta, ve ktere jednotka uz stoji, tu preskocime
    // (krome pripadu, kdy je cesta jen jedna bunka).
    for (size_t i = (cells.size() > 1 ? 1 : 0); i < cells.size(); ++i)
        outPoints.push_back(CellToWorld(cells[i]));
    outArenaPoints = outPoints.size();

    // Finalni cesta: po rampe dolu (nekolik bodu, at nepritel kopiruje svah a neleti
    // vzduchem) a pak rovne k hradu.
    for (int i = 0; i <= 4; ++i)
        outPoints.push_back(LocalToWorld(HD_RAMP_TOP - HD_RAMP_LENGTH * float(i) / 4.0f, 0.0f));
    outPoints.push_back(LocalToWorld(HD_CASTLE_STOP_DIST, 0.0f));
    return true;
}

// ---- nepratele -------------------------------------------------------------

void HdArena::SpawnEnemy(HdWaveInfo const& wave, HdSpawnSpec const& spec, uint32 index, uint32 count)
{
    // Rada napric celou sirkou posledni rady areny: rovnomerne od kraje ke kraji (pul pole od okraje).
    float const width = float(HD_COLS) * HD_CELL_SIZE;
    float const left = -width / 2.0f + width * (float(index) + 0.5f) / float(std::max<uint32>(1, count));
    float const forward = HD_FINAL_PATH + (float(HD_ROWS) - 0.5f) * HD_CELL_SIZE;
    int const col = std::max(0, std::min(int(HD_COLS) - 1, int(std::floor(left / HD_CELL_SIZE + float(HD_COLS) / 2.0f))));
    HdCell const spawn(col, HD_ROWS - 1);
    std::vector<HdPoint> route;
    size_t arenaPoints = 0;
    if (!BuildRoute(spawn, route, arenaPoints))
        return;

    HdPoint const s = LocalToWorld(forward, left);
    float const facing = HdNormalizeAngle(GetDirection() + M_PI_F); // celem k hradu
    Creature* pEnemy = m_castle->SummonCreature(spec.entry, s.x, s.y, s.z, facing,
                                                TEMPSUMMON_CORPSE_TIMED_DESPAWN, HD_CORPSE_DESPAWN_MS);
    if (!pEnemy)
    {
        HdLogErr("HeroDefense: nepodarilo se vytvorit nepritele %u (chybi SQL?)", spec.entry);
        return;
    }

    if (hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pEnemy->AI()))
    {
        // HP, rychlost a poskozeni hradu dava vlna (skupina svym %); rychlost pred prvnim pohybem.
        pEnemy->SetMaxHealth(spec.health);
        pEnemy->SetHealth(spec.health);
        pEnemy->SetSpeed(MOVE_RUN, spec.speed);
        // Elita na zavolani je vetsi (jeji zivoty a ranu uz spec ma, HdGame::SpawnSpecFor).
        if (spec.scale != 1.0f)
            pEnemy->SetObjectScale(pEnemy->GetObjectScale() * spec.scale);
        pAI->m_castleDamage = wave.castleDamage;
        pAI->m_bounty = uint32(uint64(wave.bounty) * spec.rewardPct / 100);
        pAI->m_xp = uint32(uint64(wave.xp) * spec.rewardPct / 100);
        pAI->m_damage = spec.damage;        // boj s jednotkami hracu (HERO_DEFENSE_UNITS.md)
        pAI->m_attackMs = wave.attackMs;
        pAI->m_armorPct = wave.armorPct;   // odolnost (HERO_DEFENSE_BALANCE.md)
        pAI->m_resistPct = wave.resistPct;
        pAI->SetPath(m_castle->GetGUID(), m_index, route, arenaPoints);
        pAI->InitTraits(spec.traits, spec.role);
        m_enemies.push_back(pEnemy->GetGUID());
    }
    else
    {
        HdLogErr("HeroDefense: NPC %u nema skript hd_enemy", spec.entry);
        pEnemy->DespawnOrUnsummon();
    }
}

void HdArena::SpawnSplit(Creature* pParent)
{
    hd_enemyAI const* pParentAI = pParent ? dynamic_cast<hd_enemyAI const*>(pParent->AI()) : nullptr;
    if (!pParentAI || pParentAI->m_path.empty())
        return;
    uint32 const health = std::max<uint32>(1, pParent->GetMaxHealth() * HD_SPLIT_HEALTH_PCT / 100);
    float const scale = pParent->GetObjectScale() * HD_SPLIT_SCALE;
    for (uint32 k = 0; k < HD_SPLIT_COUNT; ++k)
    {
        // Vedle sebe napric smerem chuze.
        float const side = (float(k) - float(HD_SPLIT_COUNT - 1) / 2.0f) * 2.0f;
        float const o = pParent->GetOrientation() + M_PI_F / 2.0f;
        float const x = pParent->GetPositionX() + side * std::cos(o);
        float const y = pParent->GetPositionY() + side * std::sin(o);
        Creature* pChild = m_castle->SummonCreature(pParent->GetEntry(), x, y, pParent->GetPositionZ(), pParent->GetOrientation(),
                                                    TEMPSUMMON_CORPSE_TIMED_DESPAWN, HD_CORPSE_DESPAWN_MS);
        hd_enemyAI* pAI = pChild ? dynamic_cast<hd_enemyAI*>(pChild->AI()) : nullptr;
        if (!pAI)
        {
            if (pChild)
                pChild->DespawnOrUnsummon();
            continue;
        }
        pChild->SetObjectScale(scale);
        pChild->SetMaxHealth(health);
        pChild->SetHealth(health);
        pChild->SetSpeed(MOVE_RUN, pParentAI->m_waveSpeed);   // rychlost vlny (bez zurivosti a zpomaleni)
        pAI->m_castleDamage = std::max<uint32>(1, pParentAI->m_castleDamage / 2);
        pAI->m_bounty = pParentAI->m_bounty * HD_SPLIT_REWARD_PCT / 100;
        pAI->m_xp = pParentAI->m_xp * HD_SPLIT_REWARD_PCT / 100;
        pAI->m_damage = pParentAI->m_damage / 2;
        pAI->m_attackMs = pParentAI->m_attackMs;
        pAI->m_armorPct = pParentAI->m_armorPct;
        pAI->m_resistPct = pParentAI->m_resistPct;
        pAI->SetPath(m_castle->GetGUID(), m_index, pParentAI->m_path, pParentAI->m_arenaPoints,
                     std::min(pParentAI->m_next, pParentAI->m_path.size() - 1));
        // Dal se nerozpada a plosne schopnosti minibosse (omraceni, vybuch) nema; ostatni vlastnosti
        // (regenerace, zurivost) si nechava. Kusy elity na zavolani jsou take elitni (zivoty, rana
        // a odmena vychazeji z ni, klient jim da zlaty ramecek), jen jisty kus vybavy uz nedaji.
        uint32 const lost = HD_TRAIT_SPLIT | HD_TRAIT_STUN | HD_TRAIT_BLAST;
        pAI->InitTraits((pParentAI->m_traits & ~lost) | HD_TRAIT_CHILD, pParentAI->m_role);
        m_enemies.push_back(pChild->GetGUID());
    }
}

bool HdArena::HasEnemiesInArena() const
{
    for (ObjectGuid const& guid : m_enemies)
    {
        Creature* pEnemy = m_castle->GetMap()->GetCreature(guid);
        hd_enemyAI* pAI = pEnemy && pEnemy->IsAlive() ? dynamic_cast<hd_enemyAI*>(pEnemy->AI()) : nullptr;
        if (pAI && pAI->IsInArena())
            return true;
    }
    return false;
}

std::vector<Creature*> HdArena::EnemiesInRange(float x, float y, float range, Scope scope) const
{
    std::vector<std::pair<float, Creature*>> found;
    for (ObjectGuid const& guid : m_enemies)
    {
        Creature* pEnemy = m_castle->GetMap()->GetCreature(guid);
        hd_enemyAI* pAI = pEnemy && pEnemy->IsAlive() ? dynamic_cast<hd_enemyAI*>(pEnemy->AI()) : nullptr;
        if (!pAI)
            continue;
        if (m_index != HD_ARENA_BOSS && scope != Scope::Any && pAI->IsInArena() != (scope == Scope::InArena))
            continue;
        float const dx = pEnemy->GetPositionX() - x;
        float const dy = pEnemy->GetPositionY() - y;
        float const dist2 = dx * dx + dy * dy;
        if (dist2 <= range * range)
            found.emplace_back(dist2, pEnemy);
    }
    std::sort(found.begin(), found.end(), [](auto const& a, auto const& b) { return a.first < b.first; });
    std::vector<Creature*> result;
    result.reserve(found.size());
    for (auto const& f : found)
        result.push_back(f.second);
    return result;
}

void HdArena::AddMinion(ObjectGuid guid)
{
    // Zmizeli a padli vojaci pryc (vojaci jsou docasni, seznam by jinak rostl).
    Map* map = m_castle->GetMap();
    m_minions.erase(std::remove_if(m_minions.begin(), m_minions.end(), [map](ObjectGuid const& g)
    {
        Creature* pMinion = map->GetCreature(g);
        return !pMinion || !pMinion->IsAlive();
    }), m_minions.end());
    m_minions.push_back(guid);
}

void HdArena::ForgetEnemy(ObjectGuid guid)
{
    m_enemies.erase(std::remove(m_enemies.begin(), m_enemies.end(), guid), m_enemies.end());
}

void HdArena::DespawnAll(std::vector<ObjectGuid>& guids)
{
    std::vector<ObjectGuid> copy;
    copy.swap(guids); // despawn vola zpet ForgetEnemy, proto pracujeme s kopii
    for (size_t i = 0; i < copy.size(); ++i)
        if (Creature* pCreature = m_castle->GetMap()->GetCreature(copy[i]))
            pCreature->DespawnOrUnsummon();
}

#if HD_TOWER_MAZE  // bludiste statickych vezi: prepocet cest nepratel
void HdArena::RepathEnemies()
{
    for (size_t i = 0; i < m_enemies.size(); ++i)
    {
        Creature* pEnemy = m_castle->GetMap()->GetCreature(m_enemies[i]);
        if (!pEnemy || !pEnemy->IsAlive())
            continue;

        hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pEnemy->AI());
        if (!pAI || !pAI->IsInArena())
            continue;

        std::vector<HdPoint> route;
        size_t arenaPoints = 0;
        if (BuildRoute(WorldToCell(pEnemy->GetPositionX(), pEnemy->GetPositionY()), route, arenaPoints))
            pAI->SetPath(m_castle->GetGUID(), m_index, route, arenaPoints);
    }
}
#endif

// ---- veze ------------------------------------------------------------------

char const* HdArena::TryBuildTower(Creature* pTower)
{
    HdCell cell;
    if (!CellAt(pTower->GetPositionX(), pTower->GetPositionY(), cell))
        return "Jednotka se da postavit jen na mrizce areny.";
    if (cell.row == HD_ROWS - 1)
        return "Tady nelze stavet: spawn areny (posledni rada).";
    for (auto const& tower : m_towers)
        if (tower.second == cell)
            return "Tady nelze stavet: pole uz je obsazene.";

    // Do stredu pole, celem od hradu (ven z areny, proti nepratelum). Pole cestu neblokuje:
    // nepratele jdou po pevne lince a jednotky se jim postavi samy (HERO_DEFENSE_UNITS.md).
    HdPoint const p = CellToWorld(cell);
    pTower->NearTeleportTo(p.x, p.y, p.z, GetDirection());
    m_towers.emplace_back(pTower->GetGUID(), cell);
    return nullptr;
}

void HdArena::ForgetTower(ObjectGuid guid)
{
    for (auto itr = m_towers.begin(); itr != m_towers.end(); ++itr)
    {
        if (itr->first != guid)
            continue;
        m_grid.Unblock(itr->second);    // jen pole zatezoveho testu jsou blokovana
        m_towers.erase(itr);
        return;
    }
}

void HdArena::DemolishTowers()
{
    std::vector<std::pair<ObjectGuid, HdCell>> towers;
    towers.swap(m_towers);
    for (auto const& tower : towers)
    {
        m_grid.Unblock(tower.second);
        if (Creature* pTower = m_castle->GetMap()->GetCreature(tower.first))
            pTower->DespawnOrUnsummon();
    }
}

uint32 HdArena::FillTowersForStress()
{
    uint32 built = 0;
    uint32 type = 0;
    int const pathCol = HdGrid::SpawnCell().col; // spawn i vychod jsou v prostrednim sloupci
    // Jednotky chodi a bojuji: plna mrizka (8 aren x 336) by byla tisice jednotek v pohybu,
    // test plni prvnich HD_STRESS_ROWS rad.
    for (int row = 0; row < HD_STRESS_ROWS; ++row)
    {
        for (int col = 0; col < HD_COLS; ++col)
        {
            HdCell const cell(col, row);
            if (col == pathCol)
                continue;   // jednotky cestu neblokuji, prostredni sloupec zustava volny jako driv
            uint32 const entry = HdLineBase(uint8(type++ % HD_LINE_COUNT));
            HdPoint const p = CellToWorld(cell);
            Creature* pTower = m_castle->SummonCreature(entry, p.x, p.y, p.z, GetDirection(),
                                                        TEMPSUMMON_MANUAL_DESPAWN, 0);
            if (!pTower)
                continue;
            // Vez se pri prvnim tiku najde v m_towers a nestavi se znovu (hd_towerAI::Place).
            m_towers.emplace_back(pTower->GetGUID(), cell);
            ++built;
        }
    }
    return built;
}

// ---- testovaci zed ---------------------------------------------------------

#if HD_TOWER_MAZE  // testovaci zed statickych vezi
void HdArena::SetWall(bool on)
{
    if (on == m_wallOn)
        return;

    if (m_wallOn)
    {
        DespawnAll(m_markers);
        // Jen pole zdi: veze zustavaji.
        for (HdCell const& c : m_wallCells)
            m_grid.Unblock(c);
        m_wallCells.clear();
        m_wallOn = false;
    }
    else
    {
        for (int c = 0; c <= 11; ++c)
            BlockCell(HdCell(c, 16));
        for (int c = 3; c <= 14; ++c)
            BlockCell(HdCell(c, 8));
        m_wallOn = true;
    }
    RepathEnemies();
}
#endif

// ---- ladeni ----------------------------------------------------------------

void HdArena::SetBounds(bool on)
{
    DespawnAll(m_boundMarkers);
    if (!on)
        return;

    float const nearEdge = HD_FINAL_PATH;
    float const farEdge = HD_FINAL_PATH + float(HD_ROWS) * HD_CELL_SIZE;
    float const side = float(HD_COLS) * HD_CELL_SIZE / 2.0f;
    HdPoint const corners[4] =
    {
        LocalToWorld(nearEdge,  side), LocalToWorld(nearEdge, -side),
        LocalToWorld(farEdge,   side), LocalToWorld(farEdge,  -side)
    };

    for (int i = 0; i < 4; ++i)
        if (Creature* pMarker = m_castle->SummonCreature(NPC_HD_TOWER_MARKER, corners[i].x, corners[i].y, corners[i].z,
                                                         GetDirection(), TEMPSUMMON_MANUAL_DESPAWN, 0))
            m_boundMarkers.push_back(pMarker->GetGUID());
}

#if HD_TOWER_MAZE  // testovaci zed statickych vezi
bool HdArena::BlockCell(HdCell const& c)
{
    if (!m_grid.TryBlock(c))
        return false;
    m_wallCells.push_back(c);

    HdPoint const p = CellToWorld(c);
    if (Creature* pMarker = m_castle->SummonCreature(NPC_HD_TOWER_MARKER, p.x, p.y, p.z, GetDirection(),
                                                     TEMPSUMMON_MANUAL_DESPAWN, 0))
        m_markers.push_back(pMarker->GetGUID());
    return true;
}
#endif
