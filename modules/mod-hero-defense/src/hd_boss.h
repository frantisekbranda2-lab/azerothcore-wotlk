/*
 * Hero Defense - mechaniky bossu (HERO_DEFENSE_BALANCE.md, krok 3).
 *
 * Boss je hd_enemyAI jako ostatni nepratele (jde po zavodni draze k hradu a bije jednotky
 * a hrdiny). Navic ma mechaniky z tabulky hd_boss_ability: stridaji se, nikdy dve naraz,
 * a behem mechaniky boss nejde ani neutoci. Varovani kresli klient na zem (HdGame::Telegraph),
 * kdo dostal zasah, pocita server v case dopadu.
 *
 * Mechaniky bezi, jen kdyz je nejaky hrdina do HD_BOSS_MECH_RANGE od bosse (jinak se casovace
 * zastavi). Poskozeni je pevne: damage + damage_pct % maximalnich zivotu hrdiny, at jde
 * prezit uhnutim, ne zivoty. Stity hrdinu (Ice Barrier, Mana Shield) ho pohlti.
 */

#ifndef HERO_DEFENSE_BOSS_H
#define HERO_DEFENSE_BOSS_H

#include "hd_defs.h"

struct hd_enemyAI;

namespace HeroDefense
{
    class HdGame;

    enum HdBossAbilityKind
    {
        // Velky kodo (vlna 10)
        HD_BA_CHARGE    = 1,    // sipka nad hrdinou, pruh ho sleduje warn_ms, pak boss vybehne na misto
        HD_BA_SLAM      = 2,    // plnici se kruh kolem bosse (radius), pak uder
        HD_BA_BOULDERS  = 3,    // duration_ms dupe, kazdych interval_ms kameny (kruhy radius, warn_ms)
        // Fel Reaver (vlna 20)
        HD_BA_ROCKETS   = 4,    // count salv po interval_ms: plnici se kruh radius u kazdeho hrdiny, dopad za warn_ms
        HD_BA_FLAME     = 5,    // pekelny plamen: vysec arc a radius k nahodnemu hrdinovi, warn_ms varovani, pak
                                // duration_ms hori a otaci se speed stupnu/s; tik interval_ms
        HD_BA_MINES     = 6,    // count min kolem bosse: kruh zone_radius na zone_ms, slapnuti = vybuch radius
        HD_BA_OVERHEAT  = 7,    // prehrati: duration_ms stoji a dostava o damage_pct % vic poskozeni
        // Sindragosa (vlna 30)
        HD_BA_BREATH    = 8,    // mrazivy dech: sipka nad hrdinou, vysec k nemu warn_ms, zasah; count louzi (led)
        HD_BA_DEEP      = 9,    // hluboky dech: siroky pruh (radius x width) warn_ms, zasah, prelet po pruhu; louze
        HD_BA_WHELPS    = 10,   // mladata assassin (entry) count kolem bosse, add_health HP, damage za ranu
    };

    // Radek hd_boss_ability (hero_defense_boss_abilities.sql).
    struct HdBossAbility
    {
        uint32 boss = 0;            // creature entry bosse
        uint32 kind = 0;            // HdBossAbilityKind
        std::string name;           // do oznameni (bez diakritiky)
        uint32 firstMs = 0;         // prvni pouziti od zacatku boje (hrdina v dosahu)
        uint32 cooldownMs = 0;      // znovu nejdriv po teto dobe od konce
        uint32 warnMs = 0;          // varovani: sipka a pruh (charge), plneni kruhu (slam, kamen)
        float radius = 0.0f;        // slam a kamen: polomer; charge: nejdelsi rozbeh (yd)
        float width = 0.0f;         // charge: sirka pruhu
        uint32 damage = 0;          // hrdinovi pevne
        uint32 damagePct = 0;       // hrdinovi navic % jeho maximalnich zivotu
        uint32 unitDamagePct = 0;   // jednotkam % jejich maximalnich zivotu (0 = jednotky ne)
        uint32 durationMs = 0;      // kameny: jak dlouho dupe
        uint32 intervalMs = 0;      // kameny: rozestup
        uint32 count = 0;           // kameny: navic nahodnych kamenu za tik (krome jednoho u kazdeho hrdiny)
        float speed = 0.0f;         // charge, prelet: rychlost (yd/s); pekelny plamen: otaceni (stupne/s)
        float arc = 0.0f;           // vysec: uhel ve stupnich
        uint32 entry = 0;           // mladata: nepritel (skript hd_enemy)
        float zoneRadius = 0.0f;    // miny a louze (zmrzla zem): polomer
        uint32 zoneMs = 0;          // ... jak dlouho zustanou
        uint32 zoneDamagePct = 0;   // louze: % zivotu hrdiny za sekundu (jednotkam polovina unit_damage_pct)
        uint32 addHealth = 0;       // mladata: zivoty (jako hd_wave.health, upravi hd_config)
        uint32 uses = 0;            // nejvic kolikrat za boj (0 = bez omezeni)
    };

    // Mechaniky jednoho bosse. Vlastni ho hd_enemyAI bosse.
    class HdBossMechanics
    {
    public:
        HdBossMechanics(hd_enemyAI* pAI, HdGame* pGame, std::vector<HdBossAbility> abilities);
        ~HdBossMechanics();

        // Kazdy tik AI. true = probiha mechanika: boss nejde a neutoci (AI skonci).
        bool Update(uint32 diff);
        // Boss zemrel nebo zmizel: varovani a znacky pryc.
        void Stop();

    private:
        struct Rock
        {
            HdTelegraph shape;
            uint32 msLeft;          // do dopadu
            uint32 tgId;
            uint32 spellId;         // jmeno v logu poskozeni
        };

        Creature* Boss() const;
        // Zivi hrdinove do HD_BOSS_MECH_RANGE od bosse (ve hre hraci hry, v lobby kdokoli).
        std::vector<Player*> HeroesInRange() const;
        void Begin(size_t index, std::vector<Player*> const& heroes);
        void Finish();
        void UpdateCharge(uint32 diff);
        void UpdateSlam(uint32 diff);
        void UpdateBoulders(uint32 diff);
        void UpdateRockets(uint32 diff);
        void UpdateFlame(uint32 diff);
        void UpdateMines(uint32 diff);
        void UpdateOverheat(uint32 diff);
        void UpdateBreath(uint32 diff);
        void UpdateDeep(uint32 diff);
        // Zasah hrdiny mechanikou (pevne poskozeni, stity pohlti), vizual kouzla spellId.
        void HitHero(Player* pHero, HdBossAbility const& a, uint32 spellId);
        void HitHeroPct(Player* pHero, uint32 damage, uint32 pct, uint32 spellId);
        // Jednotky hracu v obrazci: % jejich zivotu. once = kazdou jednotku jen jednou za mechaniku (charge).
        void HitUnits(HdTelegraph const& t, HdBossAbility const& a, bool once = false);
        void HitUnitsPct(HdTelegraph const& t, uint32 pct, bool once = false);
        // Hrdinove a jednotky v obrazci: zasah.
        void HitShape(HdTelegraph const& t, HdBossAbility const& a, uint32 spellId, bool once = false);
        // Kamen (fx B) nebo pekelna strela (fx G): plnici se kruh, dopad za warn_ms.
        void DropRock(float x, float y, float z, HdBossAbility const& a, char fx = 'B', uint32 spellId = 0);
        // Dopadle kameny a strely: zasah. true = zadny uz nepada.
        bool UpdateRocks(uint32 diff, HdBossAbility const& a);
        // Vysec nebo pruh od bosse smerem angle (radiany).
        HdTelegraph Shape(char shape, float angle, float length, float width, float arc) const;
        // Miny a louze (zmrzla zem): zustanou po mechanice (zone_ms), zasahy pocita UpdateHazards.
        void AddHazard(float x, float y, float z, HdBossAbility const& a, bool mine);
        void UpdateHazards(uint32 diff);
        // count louzi rovnomerne po obrazci (vysec nebo pruh).
        void PoolsAlong(HdTelegraph const& t, HdBossAbility const& a);

        hd_enemyAI* m_ai;
        HdGame* m_game;
        std::vector<HdBossAbility> m_abilities;
        std::vector<uint32> m_ready;    // ms do dalsiho pouziti podle m_abilities
        uint32 m_gapMs;                 // pauza po mechanice
        int32 m_active = -1;            // index probihajici mechaniky
        uint32 m_phaseMs = 0;           // cas ve fazi
        uint32 m_phase = 0;
        std::vector<uint32> m_tgIds;    // varovani bez doby (pruh charge): zrusi se na konci mechaniky
        std::vector<uint32> m_timedIds; // varovani s dobou (slam): klient je dohraje sam, rusi se jen pri smrti

        // Charge
        ObjectGuid m_target;
        float m_fromX = 0.0f, m_fromY = 0.0f, m_toX = 0.0f, m_toY = 0.0f, m_toZ = 0.0f;
        uint32 m_laneId = 0;
        uint32 m_laneTimer = 0;
        std::set<ObjectGuid> m_hit;     // hrdinove a jednotky, ktere charge uz zasahl
        float m_savedSpeed = 1.0f;

        // Boulder Shower
        std::vector<Rock> m_rocks;
        uint32 m_spawnTimer = 0;
        uint32 m_stompTimer = 0;
        uint32 m_volleys = 0;           // pekelna salva: vystrelene salvy

        // Pekelny plamen, dechy: smer (radiany), otaceni (+1/-1), id obrazce, tik.
        float m_angle = 0.0f;
        float m_turn = 1.0f;
        uint32 m_shapeId = 0;
        uint32 m_tickTimer = 0;
        HdTelegraph m_shape;            // posledni poslany obrazec (zasah dechu)

        // Miny a louze (zustavaji i po mechanice, pryc se smrti bosse).
        struct Hazard
        {
            HdTelegraph shape;
            uint32 tgId = 0;
            uint32 msLeft = 0;
            uint32 tick = 0;
            bool mine = false;
            size_t ability = 0;     // index do m_abilities (poskozeni)
        };
        std::vector<Hazard> m_hazards;
        std::vector<uint32> m_usesLeft; // podle m_abilities: zbyva pouziti (uses), UINT32_MAX = bez omezeni
    };

    // Mechaniky bosse s danym entry z tabulky hd_boss_ability (prazdne = boss bez mechanik).
    std::vector<HdBossAbility> HdLoadBossAbilities(uint32 bossEntry);
    // Dosah rany bosse z tabulky hd_boss: yd od jeho stredu ke stredu cile. 0 = boss radek nema, bije
    // podle HD_BOSS_REACH. Cte se pri kazdem bossovi jako mechaniky (ladi se bez restartu serveru).
    float HdLoadBossReach(uint32 bossEntry);
}

#endif
