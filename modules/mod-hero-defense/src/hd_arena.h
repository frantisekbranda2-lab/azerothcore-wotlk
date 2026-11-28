/*
 * Hero Defense - jedna arena hrace.
 *
 * Arena lezi od hradu ve smeru "natoceni hradu + m_angleOffset". Mrizka zacina
 * HD_FINAL_PATH yardu od hradu, za vychodem z areny vede rovna finalni cesta
 * k hradu. Arena drzi svoji mrizku, testovaci zed a seznam nepratel, kteri
 * v ni vznikli.
 *
 * Arena neni NPC, je to obycejny objekt, ktery vlastni HdGame. Nepratele
 * a znacky vyvolava hrad (m_castle), takze udalosti o jejich smrti chodi
 * do AI hradu a ta je preda hre.
 */

#ifndef HERO_DEFENSE_ARENA_H
#define HERO_DEFENSE_ARENA_H

#include "hd_defs.h"
#include "hero_defense_grid.h"

namespace HeroDefense
{
    class HdArena
    {
    public:
        HdArena(Creature* pCastle, uint8 index, float angleOffset);

        uint8 GetIndex() const { return m_index; }

        // ---- geometrie ---------------------------------------------------

        // Smer, kterym se arena od hradu rozklada.
        float GetDirection() const;
        // Bod v mistnich souradnicich areny: "forward" je vzdalenost od hradu
        // ve smeru areny, "left" je posun doleva pri pohledu od hradu do areny.
        HdPoint LocalToWorld(float forward, float left) const;
        HdPoint CellToWorld(HdCell const& c) const;
        HdCell WorldToCell(float x, float y) const;
        // Bunka pod bodem bez prichyceni k okraji: false, kdyz bod lezi mimo mrizku.
        bool CellAt(float x, float y, HdCell& outCell) const;
        // Lezi bod v oblasti areny (plosina s okolnimi skalami a rampa, ne nadvori u hradu)?
        // Sirsi nez mrizka: viz HdArenaInArea v hd_defs.h.
        bool InArea(float x, float y) const;

        // Slozi celou trasu z dane bunky az pred hrad. Vrati false, kdyz cesta neni.
        bool BuildRoute(HdCell const& from, std::vector<HdPoint>& outPoints, size_t& outArenaPoints) const;

        // ---- nepratele ---------------------------------------------------

        // Vyvola jednoho nepritele na spawnu areny a posle ho na cestu.
        // Nepritel index z count: cela vlna stoji najednou v jedne rade napric celou sirkou
        // posledni rady areny, rovnomerne od kraje ke kraji.
        // spec: ktery nepritel a s jakymi zivoty, poskozenim a vlastnostmi (HdGame::BuildSpawnList).
        void SpawnEnemy(HdWaveInfo const& wave, HdSpawnSpec const& spec, uint32 index, uint32 count);
        // Rozpad (HD_TRAIT_SPLIT): HD_SPLIT_COUNT mensich nepratel na miste padleho, pokracuji po jeho
        // ceste (od bodu, ke kteremu sel).
        void SpawnSplit(Creature* pParent);
        void ForgetEnemy(ObjectGuid guid);
        std::vector<ObjectGuid> const& GetEnemies() const { return m_enemies; }
        // Nepritel, ktereho vyvolal nekdo jiny (boss na sve lince): od ted ho arena hlida.
        void AddEnemy(ObjectGuid guid) { m_enemies.push_back(guid); }
        // Vyvolani vojaci (Barracks, Kodo, Enti) bojujici v arene: nepratele na ne utoci.
        void AddMinion(ObjectGuid guid);
        std::vector<ObjectGuid> const& GetMinions() const { return m_minions; }
        void DespawnEnemies() { DespawnAll(m_enemies); }
        bool HasEnemies() const { return !m_enemies.empty(); }
        // Je jeste nejaky zivy nepritel areny v arene (ne uz na finalni ceste k hradu)?
        bool HasEnemiesInArena() const;
        uint32 EnemyCount() const { return uint32(m_enemies.size()); }
        // Po zmene mrizky prepocita cestu vsem nepratelum, kteri jsou jeste v arene.
#if HD_TOWER_MAZE  // bludiste statickych vezi (hd_defs.h)
        void RepathEnemies();
#endif
        // Kteri nepratele areny: jeste v arene (vychozi, strelba vezi a splash), uz na finalni ceste
        // k hradu (tam na ne smi kazdy hrdina, HdGame::CanDamage), nebo oboji.
        enum class Scope { InArena, FinalPath, Any };
        // Zivi nepratele do `range` od bodu (vodorovne), nejblizsi prvni. Linka bosse: vsichni jeji
        // nepratele bez ohledu na scope.
        std::vector<Creature*> EnemiesInRange(float x, float y, float range, Scope scope = Scope::InArena) const;

        // ---- veze --------------------------------------------------------

        // Zkusi postavit jednotku ("vez") na pole pod ni. Vrati nullptr, kdyz se povedlo (jednotka
        // se presune do stredu pole, to je jeji misto po kazdem kole), jinak duvod pro hrace.
        // Pole cestu neblokuje (HERO_DEFENSE_UNITS.md): nepratele jdou po pevne lince.
        char const* TryBuildTower(Creature* pTower);
        // Pole, na kterem jednotka stoji (jeji misto v mrizce).
        bool GetTowerCell(ObjectGuid guid, HdCell& outCell) const
        {
            for (auto const& tower : m_towers)
                if (tower.first == guid)
                {
                    outCell = tower.second;
                    return true;
                }
            return false;
        }
        // Vez zmizela nebo byla zbourana: uvolni jeji pole.
        void ForgetTower(ObjectGuid guid);
        bool HasTower(ObjectGuid guid) const
        {
            for (auto const& tower : m_towers)
                if (tower.first == guid)
                    return true;
            return false;
        }
        void DemolishTowers();
        // Veze areny (guid a pole).
        std::vector<std::pair<ObjectGuid, HdCell>> const& GetTowers() const { return m_towers; }
        // Zatezovy test: zastavi vsechna volna pole vezemi (typy po rade), volny zustane jen
        // prostredni sloupec od spawnu k vychodu. Vrati pocet postavenych vezi.
        uint32 FillTowersForStress();

        // ---- testovaci zed (v kroku 3 ji nahradi veze stavene hraci) ------

#if HD_TOWER_MAZE  // testovaci zed statickych vezi (hd_defs.h)
        void SetWall(bool on);
#endif

        // ---- ladeni ------------------------------------------------------

        // Znacky v rozich areny, aby slo z vysky zkontrolovat rozlozeni.
        void SetBounds(bool on);

    private:
#if HD_TOWER_MAZE
        bool BlockCell(HdCell const& c);
#endif
        void DespawnAll(std::vector<ObjectGuid>& guids);

        Creature* m_castle;
        uint8 m_index;
        float m_angleOffset;
        HdGrid m_grid;
        std::vector<ObjectGuid> m_enemies;
        std::vector<ObjectGuid> m_markers;
        std::vector<HdCell> m_wallCells;
        std::vector<ObjectGuid> m_boundMarkers;
        std::vector<std::pair<ObjectGuid, HdCell>> m_towers;
        std::vector<ObjectGuid> m_minions;
        bool m_wallOn;
    };
}

#endif
