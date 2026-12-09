/*
 * Hero Defense - spolecne konstanty a typy.
 *
 * Vlny (nepratele, pocty, HP, rychlost) jsou v tabulce hd_wave (hero_defense_waves.sql);
 * ostatni herni cisla jsou zatim konstanty tady, pozdeji do hd_config.
 */

#ifndef HERO_DEFENSE_DEFS_H
#define HERO_DEFENSE_DEFS_H

namespace HeroDefense
{
    enum
    {
        // Zaznamy v creature_template (viz sql/hero_defense/hero_defense_step2.sql)
        NPC_HD_CASTLE           = 90000,
        NPC_HD_RABBIT           = 90001,
        NPC_HD_TOWER_MARKER     = 90002,
        NPC_HD_BOSS             = 90003, // viz sql/hero_defense/hero_defense_boss.sql
        NPC_HD_KEEPER           = 90004, // strazce hradu, viz sql/hero_defense/hero_defense_keeper.sql
        NPC_HD_GAME_MASTER      = 90005, // Game master (hraci, hra, zebricek), viz hero_defense_game_master.sql
        NPC_HD_TEST_VENDOR_FIRST = 90070, // obchodnici pro test itemu 90070 az 90079 (hero_defense_test_vendors.sql)
        NPC_HD_TESTER           = 90006, // Tester: vse ze strazce i Game mastera + teleport, viz hero_defense_tester.sql
        NPC_HD_SPELL_MASTER     = 90007, // Spell master: uci kouzla vsech povolani, viz hero_defense_spell_master.sql
        NPC_HD_SPIRIT_HEALER    = 90008, // Spirit Healer u hrbitova za hradem, viz hero_defense_spirit.sql
        NPC_HD_BLACK_MARKET     = 90009, // Cerny trh: obchodnik v kazde arene (HdGame::SpawnMerchants), hero_defense_market.sql
        NPC_HD_CHAMPION_CALLER  = 90010, // Vyvolavac elit vedle Cerneho trhu (HdGame::CallChampion)
        HD_SPELL_MASTER_TRAINER = 900,   // npc_trainer_template Spell mastera: tato kouzla se na zacatku hry odeberou
        HD_ENTRY_LAST           = 90999, // cisla 90000 az 90999 jsou vyhrazena pro Hero Defense
        // Veze: 90300 + linie * 10 + varianta (HD_LINES, hero_defense_towers.sql), 5 ras po 7
        // liniich a linie 35 The Venture Co. (Skreti trhac) = 90300 az 90659 (misto je do 90889).
        // Vyvolane jednotky vezi (vojaci, Kodo, Enti, kostenny strelec, Infernal) 90890 az 90896, sud
        // TNT a plocha 90898 a 90899 (do changelogu 87 to byly 90590 az 90599, ty ted patri linii 29
        // Murloka).
        HD_TOWER_FIRST          = 90300,
        HD_TOWER_LAST           = 90659,
        HD_TOWER_VARIANTS       = 10,
        NPC_HD_MINION_FIRST     = 90890, // Soldier; +1 Shield Soldier, +2 Swordsman, +3 Kodo, +4 Ent
        NPC_HD_ARCHER           = 90895, // kostenny strelec (Necromancer): strili z dalky
        NPC_HD_INFERNAL         = 90896, // Infernal (Gul'dan): Immolation kolem sebe
        NPC_HD_MINION_LAST      = 90896,
        NPC_HD_TNT              = 90898,
        NPC_HD_ZONE             = 90899, // neviditelna jednotka plochy s vizualni aurou (vir, bourka)

        // Truhla po vlne a svitek zkusenosti, viz sql/hero_defense/hero_defense_loot.sql
        GO_HD_CHEST             = 90100, // gameobject_template, loot 90100
        NPC_HD_XP_SCROLL        = 90030, // neviditelne NPC: da XP tomu, kdo svitek pouzil (hd_xp_scroll)
        HD_XP_SCROLL_PCT        = 25,    // svitek da tolik % XP potrebnych do dalsiho levelu

        // Kolik NPC smi hrac vyvolat najednou (veze stavi kouzlem, server ma vychozi limit 100).
        HD_PLAYER_SUMMON_LIMIT  = 500,

        HD_CASTLE_HEALTH        = 1000,
        HD_ENEMY_HEALTH         = 60,   // jen vychozi, HP nepritele dava vlna (hd_wave)
        HD_ENEMY_DAMAGE         = 10,   // kolik HP ubere hradu vybuch jednoho nepritele
        SPELL_HD_EXPLOSION      = 13241, // Goblin Sapper Charge, pouzije se jen jeho vizualni efekt
        // Mechaniky bossu (hd_boss.cpp): jen vizualy kouzel (SMSG_SPELL_GO) a jmeno v logu poskozeni.
        HD_SPELL_AUTO_SHOT      = 75,    // Ranged ho nema (jen startovni Arcane Shot, ResetHero)
        HD_SPELL_BOSS_CHARGE    = 100,   // Charge: stopa a prach rozbehu
        HD_SPELL_BOSS_SLAM      = 20549, // War Stomp: uder do zeme (Slam, dupani, dopad kamene)
        HD_SPELL_BOSS_BOULDER   = 26616, // Boulder: jen jmeno v logu (balvan kresli klient, efekt B)
        HD_SPELL_BOSS_ROCKET    = 36238, // Fel Cannon Blast: pekelna salva Fel Reavera (jmeno v logu)
        HD_SPELL_BOSS_FLAME     = 36248, // Fel Flames: pekelny plamen (jmeno v logu)
        HD_SPELL_BOSS_MINE      = 44314, // Fel Explosion: mina (jmeno v logu)
        HD_SPELL_BOSS_BREATH    = 69649, // Frost Breath: mrazivy dech Sindragosy (vizual pri zasahu)
        HD_SPELL_BOSS_DEEP      = 69845, // Frost Bomb: hluboky dech (jmeno v logu)
        HD_SPELL_BOSS_POOL      = 72090, // Freezing Ground: zmrzla zem po dechu (jmeno v logu)
        HD_SPELL_BOSS_WHELPS    = 3361,  // Dummy NPC Summon: zablesk, kdyz se objevi mladata
        HD_BOSS_MECH_GAP_MS     = 3000,  // pauza mezi mechanikami bosse
        HD_CORPSE_DESPAWN_MS    = 5000,
        HD_LOOT_CORPSE_MS       = 30 * 60 * 1000,   // mrtvola s lootem: pojistka (jinak do vylootovani / dalsi vlny)
        HD_BOSS_LOOT_CORPSE_MS  = 3 * 60 * 1000,    // mrtvola bosse s hodem o loot (hod 60 s, pak dobrat)

        HD_BOSS_HEALTH          = 3000,
        HD_BOSS_DAMAGE          = 200,  // kolik HP ubere hradu boss, ktery dojde az k nemu
        HD_ARENA_BOSS           = 0xFF, // "cislo areny" bosse, boss do zadne areny nepatri
        HD_ARENA_NONE           = 0xFE, // hrac neni ve hre / vez neni v zadne arene

        // Kolik NPC smi hrad vyvolat najednou. Vychozi limit serveru (MaxCreatureSummonLimit)
        // je 100, pri 8 arenach jen vlna (8 x 20), zed (8 x 23) a rohy (8 x 4) daji pres 370.
        // Zatezovy test pridava az 8 x 350 vezi, proto rezerva.
        HD_CASTLE_SUMMON_LIMIT  = 5000,

        // Zatezovy test (Tester -> Cheaty): nepratel na arenu, jejich rozestup a HP (tolik,
        // aby prosli celou arenou plnou vezi a server nesl palbu vsech vezi po celou dobu).
        HD_STRESS_COUNT         = 35,
        HD_STRESS_INTERVAL_MS   = 300,
        HD_STRESS_HEALTH        = 2000000,

        // Kruh kolem hradu: 9 pozic po 40 stupnich. Pozice 0 je cesta bosse
        // (smer, kterym se diva hrad), pozice 1 az 8 jsou areny hracu.
        HD_ARENA_COUNT          = 8,
        HD_RING_SLOTS           = HD_ARENA_COUNT + 1
    };

    // Misto hradu (mapa instance 900 = vyrez mapy 1, Kalimdor, zapadni rovina Shimmering Flats;
    // HD_INSTANCE_MAP nize) a jeho natoceni (cesta
    // bosse na vychod). Teren v klientu (benilla-assets hd_zone.rs, hd_terrain.rs) je postaveny
    // presne pro tohle misto, proto si hrad po startu srovna polohu sam (hd_castleAI::SnapToPlace)
    // a nezalezi na tom, jak kdo stal pri .npc spawn add.
    static uint32 const HD_CASTLE_MAP      = 900;
    static float const HD_CASTLE_X         = -6180.0f;
    static float const HD_CASTLE_Y         = -3710.0f;
    static float const HD_CASTLE_Z         = -58.75f;
    static float const HD_CASTLE_O         = 4.7124f;
    // Hrad dal nez tohle od mista se nesrovnava: je to stary spawn (napr. hrad v Barrens
    // "vypnuty" pres patch_min = 11, ktery se stejne nacte). Srovnani by ho postavilo na hrad,
    // ktery uz na miste stoji, a dve hry by pak stavely kazdou vez dvakrat.
    static float const HD_CASTLE_SNAP_MAX  = 200.0f;

    // Rozmery v yardech
    static float const HD_CELL_SIZE        = 4.0f;   // strana jednoho pole mrizky
    static float const HD_FINAL_PATH       = 100.0f; // delka finalni cesty od vychodu z areny k hradu (kratsi nejde, areny by se prekryvaly)
    static float const HD_CASTLE_STOP_DIST = 11.0f;  // jak daleko od stredu hradu se nepritel zastavi (model hradu ma polomer asi 9 yd)
    static float const HD_ARRIVE_TOLERANCE = 2.5f;   // jak blizko bodu musi byt, aby se pocital za dosazeny
    // Cesta bosse vede rovne ve smeru, kterym se diva hrad. Start je na
    // zavodni draze (Shimmering Flats: zapadni rovinka drahy 240 yardu vychodne od hradu).
    static float const HD_BOSS_START_DIST  = 240.0f;
    static float const HD_BOSS_POINT_STEP  = 40.0f;  // rozestup bodu trasy (kratke useky, at se boss nezasekne)
    // Hra jednoho hrace: zasahy mechanik bosse do hrdiny (Charge, Slam, kameny, louze...) jen na tolik
    // procent. Mechaniky berou procenta maximalnich zivotu (Velky kodo: Charge 45 %, Slam 50 %) a sam
    // hrac dostane kazdy zasah; dva nevyhnute zasahy a jeden uder zblizka ho zabily (backlog 17).
    static uint32 const HD_BOSS_SOLO_PCT   = 60;
    // Strazce stoji pred hradem kousek stranou od cesty bosse (mezi ni a arenou 1).
    static float const HD_KEEPER_DIST      = 12.0f;
    static float const HD_KEEPER_ANGLE     = 0.349f; // 20 stupnu
    // Game master stoji zrcadlove na druhe strane cesty bosse (mezi ni a arenou 8), dal nez drive
    // strazce: klient kresli hrad modelem sirokym asi 25 yd (benilla-wotlk hero_defense.rs, castle.glb),
    // ve 12 yd stal Game master v nem (backlog 14). Za nim (mezi nim a hradem) je tabor vykopavek
    // otoceny k hracum (klient, benilla-assets hd_scenery.rs, DIG_SITE); misto tam musi souhlasit.
    static float const HD_GAME_MASTER_ANGLE = -0.349f;
    static float const HD_GAME_MASTER_DIST  = 24.0f;
    // Spell master stoji dal od cesty bosse na strane Game mastera (60 stupnu).
    static float const HD_SPELL_MASTER_ANGLE = -1.047f;
    // Tester u hradu stoji za hradem (naproti ceste bosse, mezi finalnimi cestami aren 4 a 5),
    // Tester u areny na nadvori vedle paty rampy prvni obsazovane areny (4).
    static float const HD_TESTER_CASTLE_DIST    = 16.0f;
    // Obchodnici pro test itemu: rada za hradem (za Testerem), napric, celem k hradu.
    static uint32 const HD_TEST_VENDORS         = 10;
    static float const HD_TEST_VENDOR_DIST      = 26.0f;
    static float const HD_TEST_VENDOR_GAP       = 3.5f;
    // Hrbitov: Spirit Healer za hradem kousek stranou od Testera, padly hrdina ozije pred nim.
    static float const HD_SPIRIT_ANGLE          = 2.6f;     // od smeru hradu (pi = primo za hradem)
    static float const HD_SPIRIT_DIST           = 20.0f;
    static float const HD_SPIRIT_RESPAWN_DIST   = 15.0f;    // misto oziveni (mezi hradem a Spirit Healerem)
    static float const HD_TESTER_ARENA_FORWARD  = 72.0f;    // od hradu, pod rampou (nadvori ma polomer aspon 76 yd)
    static float const HD_TESTER_ARENA_LEFT     = 10.0f;    // stranou od finalni cesty
    // Cerny trh: na okraji plosiny areny u vychodu (mimo mrizku), stranou od horni hrany rampy. Klient
    // mu kolem dela rovny vyklenek ve skale pred plosinou (benilla-assets hd_terrain.rs, MARKET); misto
    // tam musi souhlasit. Drive stal 14 yd od osy a v nekterych arenach ve svahu skaly (backlog 15).
    static float const HD_MARKET_FORWARD        = 98.5f;    // od hradu (mrizka zacina na HD_FINAL_PATH 100)
    static float const HD_MARKET_LEFT           = 20.0f;    // stranou od rampy (polovina sirky 6 yd)
    // Vyvolavac elit: vedle Cerneho trhu dal od rampy, jeste v jeho vyklenku. Klient tam ma sit terenu
    // rovnou do 2 yd od nej ve vsech arenach (benilla-assets hd_mesh_check.rs, CHAMPION_CALLER; misto tam
    // musi souhlasit); o yard dal od trhu uz by stal ve svahu skaly pred plosinou.
    static float const HD_CHAMPION_CALLER_FORWARD = 99.0f;
    static float const HD_CHAMPION_CALLER_LEFT    = 25.0f;
    // Elita na zavolani je o tolik vetsi nez ostatni nepratele vlny.
    static float const HD_CHAMPION_SCALE        = 1.3f;

    // Teren: arena lezi na plosine nad okolim hradu, z jejiho vychodu vede k hradu rampa.
    // Mezi arenami jsou skaly. Teren kresli nas klient (benilla-assets hd_terrain.rs) a cisla
    // tady musi souhlasit s nim, jinak by nepratele chodili pod terenem nebo nad nim.
    static float const HD_PLATEAU_HEIGHT   = 5.0f;   // plosina areny nad vyskou hradu
    static float const HD_PLATEAU_MARGIN   = 3.0f;   // rovny okraj plosiny kolem mrizky
    static float const HD_RAMP_HALF        = 6.0f;   // polovina sirky rampy
    static float const HD_RAMP_LENGTH      = 18.0f;  // delka rampy (od hrany plosiny k hradu)
    static float const HD_RAMP_TOP         = HD_FINAL_PATH - HD_PLATEAU_MARGIN;
    static float const HD_RAMP_BOTTOM      = HD_RAMP_TOP - HD_RAMP_LENGTH;

    // Vyska terenu nad hradem v mistnich souradnicich areny (od hradu, doleva).
    // Plati jen pro areny; cesta bosse a nadvori jsou ve vysce hradu.
    inline float HdArenaGroundOffset(float forward, float left)
    {
        if (forward >= HD_RAMP_TOP)
            return HD_PLATEAU_HEIGHT;
        if (forward >= HD_RAMP_BOTTOM && (left < 0.0f ? -left : left) <= HD_RAMP_HALF)
        {
            // Smoothstep jako v klientu: rampa se k plosine i k nadvori stacuje plynule.
            float const t = (forward - HD_RAMP_BOTTOM) / HD_RAMP_LENGTH;
            return HD_PLATEAU_HEIGHT * t * t * (3.0f - 2.0f * t);
        }
        return 0.0f;
    }

    // Oblast areny pro boj: plosina s okolnimi skalami (vysec mezi osami k sousednim arenam, az za
    // vnejsi okraj skal) a rampa s uzkym okrajem. Hrdina v ni je pro nepratele sve areny cil, i kdyz
    // nestoji na mrizce (backlog 51). Nadvori u hradu k ni nepatri.
    //
    // Vysec zacina HD_AREA_FRONT pred hranou plosiny: klient tam ma ve vysce plosiny rovny lem mrizky
    // (4,2 yd od ni) a vyklenek Cerneho trhu (9 yd pred obchodnika, tedy do 89,5 yd od hradu), viz
    // benilla-assets hd_terrain.rs, GRID_APRON a MARKET_PAD. Driv zacinala az na hrane plosiny a
    // hrdinu, ktery dobehl ke skale vedle rampy, nepratele pustili (backlog 72). Do stran presahuje
    // osu o HD_AREA_SIDE_MARGIN: pochozi zem u bocnich skal konci asi 2 yd pred osou, at o cili
    // nerozhoduje krok. Presah lezi ve skale a oblasti sousednich aren se smi prekryvat (nepritel
    // v arene bije jen jejiho hrdinu, CanEnemyAttackPlayer).
    static float const HD_AREA_FAR         = 260.0f;    // skaly konci do 252 yd od hradu
    static float const HD_AREA_TAN         = 0.36397f;  // tan 20 st.: areny jsou po 40 st., osa mezi nimi v pulce
    static float const HD_AREA_FRONT       = 10.0f;     // pred hranou plosiny smerem k hradu
    static float const HD_AREA_SIDE_MARGIN = 4.0f;      // presah pres osu k sousedni arene
    static float const HD_AREA_RAMP_MARGIN = 2.0f;      // okraj kolem rampy

    // Lezi bod v oblasti areny? Mistni souradnice areny (od hradu, doleva).
    inline bool HdArenaInArea(float forward, float left)
    {
        float const side = left < 0.0f ? -left : left;
        // Pred hranou plosiny je vysec stejne siroka jako na ni.
        if (forward >= HD_RAMP_TOP - HD_AREA_FRONT)
            return forward <= HD_AREA_FAR
                && side <= (forward > HD_RAMP_TOP ? forward : HD_RAMP_TOP) * HD_AREA_TAN + HD_AREA_SIDE_MARGIN;

        return forward >= HD_RAMP_BOTTOM && side <= HD_RAMP_HALF + HD_AREA_RAMP_MARGIN;
    }

    // Zona, kam cizi NPC nesmi: kruh kolem hradu (perimetr a areny do 202 yd) a pruh cesty
    // bosse. Spawny a pohyb NPC omezuje hero_defense_area.sql (stejna cisla), co do zony
    // presto prijde, posle hrad domu. Nas klient navic do 245 yd srovnava teren a nekresli
    // objekty mapy (do 270 yd prechod).
    static float const HD_ZONE_RADIUS      = 210.0f;
    static float const HD_BOSS_LANE_LENGTH = 250.0f;
    static float const HD_BOSS_LANE_HALF   = 15.0f;

    struct HdPoint
    {
        float x, y, z;
        HdPoint() : x(0.0f), y(0.0f), z(0.0f) {}
        HdPoint(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
    };

    // ---- varovani na zemi (HERO_DEFENSE_BALANCE.md, krok 2) --------------------------------
    // Obrazec, ktery klient (benilla hero_defense/telegraphs.rs) promitne na zem. Kdo dostal zasah,
    // pocita jen server (HdInTelegraph); klient jen ukazuje.
    enum HdTelegraphShape : char
    {
        HD_TG_CIRCLE    = 'C',  // kruh: stred x,y, polomer radius
        HD_TG_LANE      = 'R',  // pruh: od x,y smerem k tx,ty, delka radius, sirka width
        HD_TG_CONE      = 'V'   // vysec: vrchol x,y, smer k tx,ty, polomer radius, uhel arc (stupne)
    };
    struct HdTelegraph
    {
        char shape = HD_TG_CIRCLE;
        float x = 0.0f, y = 0.0f, z = 0.0f;
        float tx = 0.0f, ty = 0.0f;
        float radius = 0.0f, width = 0.0f, arc = 0.0f;
        uint32 ms = 0;          // jak dlouho je videt; 0 = dokud ho server nezrusi
        bool fill = false;      // vyplnuje se (kruh od stredu, pruh a vysec od zacatku): dopad, az je plny
        char color = 'O';       // O varovani (oranzova), R zasah (cervena)
        // Efekt klienta (benilla, hero_defense/telegraphs.rs). Dopad s naplnenim: B balvan z nebe, R bomba
        // z nebe, G pekelna strela z nebe, S uder do zeme, D ohen a I led po celem obrazci. Po dobu
        // obrazce: F plameny, E pekelne plameny, N mina, P ohniva louze, C zmrzla zem. X vybuch hned.
        char fx = 0;
    };
    // Lezi bod (px, py) v obrazci (2D, vyska se nepocita)? margin = polomer cile (hrdina ~0,5 yd).
    inline bool HdInTelegraph(HdTelegraph const& t, float px, float py, float margin = 0.5f)
    {
        float const dx = px - t.x, dy = py - t.y;
        if (t.shape == HD_TG_CIRCLE)
            return dx * dx + dy * dy <= (t.radius + margin) * (t.radius + margin);
        float const ax = t.tx - t.x, ay = t.ty - t.y;
        float const len = std::sqrt(ax * ax + ay * ay);
        if (len < 0.01f)
            return false;
        float const along = (dx * ax + dy * ay) / len;      // podel smeru
        float const side = (dx * ay - dy * ax) / len;       // kolmo
        if (t.shape == HD_TG_LANE)
            return along >= -margin && along <= t.radius + margin && std::fabs(side) <= t.width * 0.5f + margin;
        // Vysec: do polomeru a v uhlu od smeru.
        float const dist = std::sqrt(dx * dx + dy * dy);
        if (dist > t.radius + margin)
            return false;
        if (dist < 0.5f)
            return true;
        float const cosAngle = along / dist;
        return cosAngle >= std::cos(t.arc * 0.5f * float(M_PI) / 180.0f);
    }

    // ---- vlny ------------------------------------------------------------------------------

    // Vlastnosti nepratel (HERO_DEFENSE_BALANCE.md, krok 4): bity, v SQL sloupec trait (SET).
    enum HdEnemyTrait : uint32
    {
        HD_TRAIT_ASSASSIN = 0x01,   // jde prednostne po hrdinovi sve areny
        HD_TRAIT_HEALER   = 0x02,   // leci nejvic zranene nepratele kolem sebe
        HD_TRAIT_SHIELD   = 0x04,   // stitonos: dava okolnim nepratelum stit (pohlti poskozeni obou typu)
        HD_TRAIT_SPLIT    = 0x08,   // po smrti se rozpadne na mensi (HD_SPLIT_*)
        HD_TRAIT_REGEN    = 0x10,   // kdyz chvili nedostane zasah, leci se
        HD_TRAIT_ENRAGE   = 0x20,   // zurivost: pod polovinou zivotu rychlejsi a silnejsi
        HD_TRAIT_CHILD    = 0x40,   // vznikl rozpadem (dal se nerozpada), jen v kodu
        HD_TRAIT_ELITE    = 0x80,   // miniboss: lebka u ukazatele zivotu, kontrola na nem trva kratsi dobu (HD_ELITE_CC_PCT)
        // Backlog 75 (changelog 25): utok na dalku, oslabeni jednotek a schopnosti minibossu.
        HD_TRAIT_RANGED   = 0x100,  // strelec: strili na dostrel (HD_RANGED_REACH), k cili bliz nejde
        HD_TRAIT_WEAKEN   = 0x200,  // oslabovac: jednotky hracu kolem nej davaji mene poskozeni (HD_WEAKEN_*)
        HD_TRAIT_STUN     = 0x400,  // plosne omraceni jednotek a hrdiny kolem sebe (HD_ELITE_STUN_*)
        HD_TRAIT_BLAST    = 0x800,  // plosny vybuch: poskozeni jednotkam a hrdinovi kolem sebe (HD_ELITE_BLAST_*)
        // Elita na zavolani (changelog 30), jen v kodu: ve hre "elita", tady "champion", protoze "elite"
        // uz znamena minibosse vlny. Silnejsi nepritel s vetsi odmenou (HdGame::CallChampion).
        HD_TRAIT_CHAMPION = 0x1000,
    };
    // Bity z textu SET MySQL ("assassin,regen").
    inline uint32 HdParseTraits(std::string const& text)
    {
        static struct { char const* name; uint32 bit; } const names[] = {
            { "assassin", HD_TRAIT_ASSASSIN }, { "healer", HD_TRAIT_HEALER }, { "shield", HD_TRAIT_SHIELD },
            { "split", HD_TRAIT_SPLIT }, { "regen", HD_TRAIT_REGEN }, { "enrage", HD_TRAIT_ENRAGE },
            { "elite", HD_TRAIT_ELITE }, { "ranged", HD_TRAIT_RANGED }, { "weaken", HD_TRAIT_WEAKEN },
            { "stun", HD_TRAIT_STUN }, { "blast", HD_TRAIT_BLAST } };
        uint32 traits = 0;
        size_t start = 0;
        while (start <= text.size())
        {
            size_t end = text.find(',', start);
            if (end == std::string::npos)
                end = text.size();
            std::string const word = text.substr(start, end - start);
            for (auto const& n : names)
                if (word == n.name)
                    traits |= n.bit;
            start = end + 1;
        }
        return traits;
    }

    // Skupina nepratel ve vlne navic k hlavnim (hd_wave_group): assassini, lecitele, stitonosi.
    struct HdWaveGroup
    {
        uint32 entry = 0;           // nepritel (skript hd_enemy)
        uint32 count = 0;           // na jednu arenu
        uint32 traits = 0;          // HdEnemyTrait
        uint32 healthPct = 100;     // zivoty, poskozeni a rychlost v % hodnot vlny
        uint32 damagePct = 100;
        uint32 speedPct = 100;
        std::string name;           // jmeno nepritele (z creature_template), do oznameni
    };

    // Jedna vlna hry, radek tabulky hd_wave (sql/hero_defense/hero_defense_waves.sql).
    struct HdWaveInfo
    {
        uint32 wave = 0;            // poradi od 1
        std::string name;           // do oznameni hracum
        uint32 entry = 0;           // nepritel (skript hd_enemy)
        uint32 count = 0;           // nepratel na jednu arenu
        uint32 health = 0;          // HP jednoho nepritele (boss: x pocet hracu)
        float speed = 1.0f;         // nasobek rychlosti behu
        uint32 castleDamage = 0;    // HP hradu za prunik (boss: 0 = znici hrad)
        uint32 intervalMs = 0;      // rozestup nepratel ve vlne
        uint32 bounty = 0;          // goldy za zabiti v copper (na finalni ceste polovina)
        uint32 xp = 0;              // XP za zabiti
        bool boss = false;
        uint32 chestGold = 0;       // goldy v truhle po vlne (copper), kazdy hrac svoji
        uint32 damage = 0;          // poskozeni jednotkam hracu za ranu (HERO_DEFENSE_UNITS.md), 0 = nebojuje
        uint32 attackMs = 1500;     // cas mezi ranami
        // Odolnost (HERO_DEFENSE_BALANCE.md): o kolik % mene poskozeni dostava od fyzickeho a od
        // magickeho utoku (jednotky podle linie, hrdina podle skoly kouzla, zbran fyzicky).
        uint32 armorPct = 0;
        uint32 resistPct = 0;
        uint32 traits = 0;          // vlastnosti hlavnich nepratel (HdEnemyTrait)
        std::vector<HdWaveGroup> groups;    // skupiny navic (hd_wave_group)
        // Vsech nepratel na arenu (hlavni a skupiny).
        uint32 TotalCount() const
        {
            uint32 n = count;
            for (HdWaveGroup const& g : groups)
                n += g.count;
            return n;
        }
    };

    // Jeden nepritel k vyvolani (HdGame::BuildSpawnList): hlavni nebo ze skupiny.
    struct HdSpawnSpec
    {
        uint32 entry = 0;
        uint32 traits = 0;
        uint32 health = 0;
        uint32 damage = 0;
        float speed = 1.0f;
        char role = 'S';            // ikona u ukazatele zivotu (HdEnemyRole)
        // Elita na zavolani (HdGame::SpawnSpecFor): goldy a XP v % vlny a nasobek velikosti modelu.
        uint32 rewardPct = 100;
        float scale = 1.0f;
    };

    // Ikona role nepritele u ukazatele zivotu v klientu (benilla hero_defense/bars.rs, radek ER):
    // A assassin (dyka), H lecitel (plus), W oslabovac (Cripple), R strelec (luk), D obrance (stit:
    // stitonos, vlna s brnenim nebo odolnosti aspon HD_ROLE_DEFENSE_PCT), B boss a miniboss (lebka),
    // S bezny utocnik (mec).
    static uint32 const HD_ROLE_DEFENSE_PCT = 25;
    inline char HdEnemyRole(uint32 traits, HdWaveInfo const& wave)
    {
        if (traits & HD_TRAIT_ELITE)
            return 'B';
        if (traits & HD_TRAIT_ASSASSIN)
            return 'A';
        if (traits & HD_TRAIT_HEALER)
            return 'H';
        if (traits & HD_TRAIT_WEAKEN)
            return 'W';
        if (traits & HD_TRAIT_RANGED)
            return 'R';
        if ((traits & HD_TRAIT_SHIELD) || wave.armorPct >= HD_ROLE_DEFENSE_PCT || wave.resistPct >= HD_ROLE_DEFENSE_PCT)
            return 'D';
        return 'S';
    }

    // Schopnost veze (hd_tower_ability.ability), popis v HERO_DEFENSE_TOWERS.md.
    enum HdAbility : uint8
    {
        HD_AB_NONE = 0,
        HD_AB_AURA_SLOW,        // aura_slow: nepratele v okruhu zpomali (Earthbinding Totem, Coldwell)
        HD_AB_AURA_VULN,        // aura_vuln: nepratele v okruhu dostavaji vic poskozeni (Disease Totem)
        HD_AB_AURA_DOT,         // aura_dot: poskozeni v case v okruhu, doznivajici (Poisoned Moonwell, Lavawell)
        HD_AB_HERO_DAMAGE,      // hero_damage: hrdina v okruhu dava vic poskozeni (Enhancement Spire)
        HD_AB_GOLD,             // gold: zabiti v okruhu da vic goldu (Prosperity Spire)
        HD_AB_XP,               // xp: hrdina dostava vic XP (Experience Spire)
        HD_AB_BLOODLUST,        // bloodlust: zrychli hrdinu nebo vez v okruhu (Bloodlust Totem)
        HD_AB_SUMMON,           // summon: vyvolava jednotky (Barracks, Kodo Summoner, Ent Summoner)
        HD_AB_ZONE,             // zone: plocha u nejblizsiho nepritele (Whirlwind / Stormy Wyvern)
        HD_AB_ZONE_DENSE,       // zone_dense: plocha na nejvetsi skupinu (Stormcaller - hurikan)
        HD_AB_IMPACT_ZONE,      // impact_zone: plocha v miste dopadu strely (Spinning Glaive, Toxic Treant)
        HD_AB_TNT,              // tnt: sud TNT pod nejblizsiho nepritele (TNT factory)
        HD_AB_ROOT_NOVA,        // root_nova: zmrazi nepratele kolem veze (Nova Generator)
        HD_AB_ROOT,             // root: korinky na jednoho nepritele s poskozenim (Rooter)
        HD_AB_OVERCHARGE,       // overcharge: Arcane Explosion se sbiranim sily (Arcane Overcharger)
        HD_AB_BEAM,             // beam: paprsek, ktery na stejnem cili sili (Beam Tower)
        HD_AB_ECLIPSE,          // eclipse: sance na dalsi Moonfire (Eclipse Tower)
        HD_AB_STARFALL,         // starfall: kazdy n-ty vystrel hvezdy (Lunar Tower)
        HD_AB_CONE,             // cone: dech / blesky do kuzele pred vezi (Chimaery)
        HD_AB_VENOM,            // venom: otraveny pri smrti vybuchne a sire jed (Venomancer)
        // Aury pro spojence (HERO_DEFENSE_UNITS.md): jednotky do radius (vcetne sebe), puls kazdou sekundu.
        HD_AB_ALLY_DAMAGE,      // ally_damage: jednotky (a tvuj hrdina) davaji o value % vic poskozeni (Svetice)
        HD_AB_ALLY_ARMOR,       // ally_armor: jednotky maji o value % vic brneni (Strazce haje)
        HD_AB_ALLY_HASTE,       // ally_haste: kazdych cooldown_ms vsechny utocici jednotky do radius utoci
                                //             o value % rychleji po duration_ms (Saman krve)
        // Nemrtvi (changelog 75, HERO_DEFENSE_UNITS.md):
        HD_AB_COMMAND,          // command: aury Skeletal Commandera: jednotky a hrdinove do radius davaji o value %
                                //          vic poskozeni a obnovuji si count HP za sekundu (nestackuje se)
        HD_AB_LIFESTEAL,        // lifesteal: jednotky a hrdinove do radius si vyleci value % zpusobeneho poskozeni
        HD_AB_RAISE_DEAD,       // raise_dead: kazdych cooldown_ms ozivi nejdrazsi padlou jednotku sve areny do radius
                                //             s value % zivotu (ne vyvolanou)
        HD_AB_CURSE,            // curse: kazdych cooldown_ms kletba na nejvetsi skupinu (radius): nepratele po duration_ms
                                //        minou svuj utok s value % sanci
        HD_AB_MISSILES,         // missiles: kazdych cooldown_ms count strel na nahodne nepratele v dosahu, poskozeni
                                //           a omraceni na duration_ms (boss bez omraceni)
        HD_AB_ROT,              // rot: kazdou sekundu poskozeni (neredukovatelne) vsem nepratelum do radius (nestackuje se)
        HD_AB_CHAIN_HEAL,       // chain_heal: misto obycejneho leceni value HP nejvic zranenemu a dalsim (celkem
                                //             count), kazdy dalsi do radius od predchoziho
        // Murlok (changelog 87, HERO_DEFENSE_UNITS.md):
        HD_AB_NET,              // net: kazdych cooldown_ms sit (Net 6533) na nepritele v dosahu utoku, ktery v siti
                                //      neni, a az count dalsich do radius kolem nej. Chyceny se duration_ms nehne,
                                //      ale bije toho, kdo je na dosah rany. damage = krvaceni behem site,
                                //      value = o kolik % vic poskozeni chyceny dostava
        HD_AB_COUNT
    };

    // Role linie jednotek (hd_unit_role.role, tools/units/gen_units.js ROLE_ID). The Venture Co. losuje
    // z kazde role jednu linii (SetBuildRace).
    enum HdUnitRole : uint8
    {
        HD_UR_NONE   = 0,
        HD_UR_RANGED = 1,   // strelec
        HD_UR_CASTER = 2,   // kouzelnik
        HD_UR_MELEE  = 3,   // zblizka
        HD_UR_TANK   = 4,
        HD_UR_HEALER = 5,
        HD_UR_SIEGE  = 6,   // oblehaci stroj
        HD_UR_COUNT
    };

    // Typ poskozeni jednotky nebo schopnosti (hd_unit_stats.dmg_type): odolnost nepratel (hd_wave
    // armor_pct proti fyzickemu, resist_pct proti magickemu). Neredukovatelne ignoruje obe.
    enum HdDamageType : uint8
    {
        HD_DMG_AUTO     = 0,    // podle zdroje (jednotka: linie, hrdina: skola kouzla)
        HD_DMG_PHYSICAL = 1,
        HD_DMG_MAGIC    = 2,
        HD_DMG_PURE     = 3,
    };

    static char const* const HD_ABILITY_CODES[HD_AB_COUNT] =
    {
        "", "aura_slow", "aura_vuln", "aura_dot", "hero_damage", "gold", "xp", "bloodlust", "summon",
        "zone", "zone_dense", "impact_zone", "tnt", "root_nova", "root", "overcharge", "beam", "eclipse",
        "starfall", "cone", "venom", "ally_damage", "ally_armor", "ally_haste",
        "command", "lifesteal", "raise_dead", "curse", "missiles", "rot", "chain_heal", "net"
    };

    // Jedna varianta veze: radek hd_tower a jeji schopnost z hd_tower_ability
    // (sql/hero_defense/hero_defense_towers.sql, popis sloupcu tam a v HERO_DEFENSE_TOWERS.md).
    struct HdTowerStats
    {
        uint32 entry = 0;
        uint8 line = 0;
        uint32 parent = 0;          // z ceho se na tuto variantu vylepsuje, 0 = zakladni vez
        uint8 tier = 0;             // hloubka ve stromu vylepseni (0 = zakladni vez)
        std::string name;
        std::string description;
        uint32 cost = 0;            // cena stavby nebo vylepseni v copper (10000 = 1 gold), plati se jen ve hre
        uint32 damageMin = 0;
        uint32 damageMax = 0;
        uint32 intervalMs = 1000;   // cas mezi vystrely
        float range = 0.0f;         // dosah (vodorovne, yd)
        uint32 targets = 1;         // na kolik nejblizsich strili najednou, 0 = neutoci
        uint32 spell = 0;           // kouzlo klienta, jehoz vizual (strela) se prehraje; jeho skola = skola poskozeni
        float splashRadius = 0.0f;  // 0 = bez splashe
        uint32 splashPct = 0;       // % poskozeni pro okolni nepratele
        uint32 chainCount = 0;      // preskoky na dalsi nepratele
        float chainRadius = 0.0f;
        uint32 chainPct = 0;        // % poskozeni pri kazdem preskoku (z predchoziho)
        uint32 dotPct = 0;          // poskozeni v case: % zasahu behem dotMs
        uint32 dotMs = 0;
        uint32 dotChance = 100;
        uint32 dotSpell = 0;        // skola poskozeni v case
        uint32 slowPct = 0;
        uint32 slowMs = 0;
        uint32 vulnPct = 0;         // zasazeny dostava o % vic poskozeni po vulnMs
        uint32 vulnMs = 0;
        bool crit = false;          // kriticke zasahy (Critical Lightning Tower)
        bool melee = false;         // utok zblizka: bez strely, zasah hned, animace utoku
        uint32 impactSpell = 0;     // vizual dopadu na zasazenem (vybuch u katapultu)

        // Schopnost (hd_tower_ability), vyznam sloupcu podle druhu.
        HdAbility ability = HD_AB_NONE;
        uint32 abCooldownMs = 0;
        float abRadius = 0.0f;
        uint32 abDurationMs = 0;
        uint32 abDamageMin = 0;
        uint32 abDamageMax = 0;
        uint32 abValue = 0;
        uint32 abCount = 0;
        uint32 abDotPct = 0;
        uint32 abDotMs = 0;
        uint32 abSlowPct = 0;
        uint32 abSummon = 0;
        uint32 abSpell = 0;
        uint32 abVisual = 0;        // plochy: vizualni aura pomocne jednotky (tornado, bourka)

        // Jednotka (HERO_DEFENSE_UNITS.md): zivoty podle toho, kolik stoji vcetne vylepseni.
        uint32 health = 0;
        // Cena cele jednotky (stavba a vsechna vylepseni k teto variante) v copper: zaklad ceny hodnosti.
        uint32 treeCost = 0;
        // Role linie (tabulka hd_unit_role, HERO_DEFENSE_UNITS.md):
        // lecitel kazdych healMs vyleci healHp nejvic zranenym jednotkam do healRadius,
        uint32 healHp = 0;
        float healRadius = 0.0f;
        uint32 healMs = 0;
        // tank: vic zivotu (uz v health), jde do prvni linie a kazdych tauntMs provokuje
        // nepratele do tauntRadius (jdou na nej).
        bool tank = false;
        float tauntRadius = 0.0f;
        uint32 tauntMs = 0;
        // Varianta (tabulka hd_unit_stats): brneni = % mene poskozeni od nepratel, rychlost pohybu v %.
        uint32 armorPct = 0;
        uint32 speedPct = 100;
        // Typ utoku linie (hd_unit_role.magic, HERO_DEFENSE_BALANCE.md): magicky, jinak fyzicky. Plati
        // pro vsechny utoky a schopnosti jednotky i jeji vyvolane jednotky.
        bool magic = false;
        // Role linie (hd_unit_role.role, HdUnitRole): strelec, kouzelnik, zblizka, tank, lecitel, oblehaci stroj.
        uint8 role = 0;
        // Neredukovatelny utok varianty (hd_unit_stats.dmg_type 3): ignoruje brneni i odolnost nepratel.
        bool pure = false;

        // ---- vlastnosti variant (hd_unit_stats, nemrtvi, changelog 75) ------------------------
        // Leceni varianty misto role (0 = podle role a urovne).
        uint32 healTargets = 0;
        // Skeletal resurrection: reviveMs po padu vstane s plnymi zivoty, jednou za vlnu.
        uint32 reviveMs = 0;
        // Cleave: zasah zblizka da cleavePct % poskozeni dalsim cleaveCount nepratelum do cleaveRadius od cile.
        uint32 cleaveCount = 0, cleavePct = 0;
        float cleaveRadius = 0.0f;
        // Enrage: pri utoku enrageChance % sance na +enrageDamagePct % poskozeni a +enrageHastePct %
        // rychlosti utoku po enrageMs, dalsi az enrageIcdMs od zacatku.
        uint32 enrageChance = 0, enrageDamagePct = 0, enrageHastePct = 0, enrageMs = 0, enrageIcdMs = 0;
        // Death Coil: pri utoku coilChance % sance, coilTargets nahodnym nepratelum v dosahu neredukovatelne poskozeni.
        uint32 coilChance = 0, coilTargets = 0, coilDamageMin = 0, coilDamageMax = 0;
        // Flesh explosion: pri padu poskozeni nepratelum do explodeRadius.
        uint32 explodeDamageMin = 0, explodeDamageMax = 0;
        float explodeRadius = 0.0f;
        // Zpomaleni utoku zasazenych (o % pomaleji utoci) po slowMs, nestackuje se.
        uint32 attackSlowPct = 0;
        // Nova: pri dopadu freezeChance % sance zmrazit nepratele do freezeRadius na freezeMs (boss ne).
        uint32 freezeChance = 0, freezeMs = 0;
        float freezeRadius = 0.0f;
        // Vyvolana jednotka (hd_tower_ability.health, armor): zivoty a brneni, 0 = ctvrtina jednotky.
        uint32 abSummonHealth = 0, abSummonArmor = 0;
    };

    // Nastaveni hry, tabulka hd_config (sql/hero_defense/hero_defense_config.sql), nacita se pri
    // spusteni hry. Hodnoty tady plati, kdyz tabulka nebo radek chybi.
    struct HdConfig
    {
        // Stavebni faze: cas na stavbu pred prvni vlnou a mezi vlnami (po zabiti posledniho
        // nepritele ve vsech arenach). Zadne tlacitko "ready", jen cas.
        uint32 firstBuildMs = 60000;
        uint32 buildMs = 60000;
        // Goldy, se kterymi hrac zacina hru (copper, 10000 = 1 gold). Ve hre se z nich stavi veze.
        uint32 startMoney = 300000;
        // false = veze se stavi jen ve stavebni fazi, ne behem vlny.
        bool buildDuringWave = true;
        // Zivoty nepratel v % hodnot z hd_wave (vcetne bosse): ladeni odolnosti bez upravy vln.
        uint32 enemyHealthPct = 100;
        // + % zivotu nepratel za kazdy level prumerneho hrdiny ve hre nad 1 (0 = bez skalovani).
        uint32 enemyHealthLevelPct = 0;
        // XP za zabiti v % hodnot z hd_wave (hd_wave.xp), kazdy level = vyber kouzla.
        uint32 xpPct = 100;
        // Zivoty jednotek hracu (i vyvolanych) v % vzorce (HD_UNIT_HEALTH_BASE, role).
        uint32 unitHealthPct = 100;
        // Poskozeni jednotek hracu (utoky, schopnosti, vyvolani) v % hodnot z hd_tower.
        uint32 unitDamagePct = 100;
        // + % poskozeni hrdiny za kazdy level nad 1 (kouzla, zbran, DoTy proti nepratelum).
        uint32 heroDamageLevelPct = 0;
        // Truhla po vlne (true), nebo goldy z truhly rovnou hracum bez pruniku (false).
        bool chests = true;
        // Drop gearu z nepratel: v prumeru jeden kus za tolik XP (po xp_pct, bez bonusu vezi
        // a talentu). Sance za zabiti = XP / loot_xp, u bezneho nepritele jeste x loot_normal_pct.
        // 0 = bez dropu. 6000 od 20. 11. 2026 (driv 3000); s loot_normal_pct 50 je to bez stesti asi
        // 1 kus do vlny 10, 4,5 do vlny 20 a 10,5 za celou hru na hrace (changelog 30, driv 2, 7,5 a 17).
        uint32 lootXp = 6000;
        // Bezny nepritel dropuje jen s tolika % te sance; miniboss vlny (HD_TRAIT_ELITE) s celou.
        uint32 lootNormalPct = 50;
        // Elita na zavolani (HD_TRAIT_CHAMPION): zivoty, rana (i schopnosti, ktere z ni vychazeji) a odmena
        // (goldy a XP) v % hodnot bezneho nepritele vlny.
        uint32 championHealthPct = 200;
        uint32 championDamagePct = 200;
        uint32 championRewardPct = 200;
        // Elitu jde zavolat nejdriv do vlny s timto cislem. 11 = az po prvnim bossovi: v prvnich vlnach
        // je dvakrat silnejsi nepritel skoro bez rizika a jisty kus vybavy by byl zadarmo.
        uint32 championFromWave = 11;
        // Prijem (changelog 104): po kazde vlne dostane kazdy hrac ve hre zakladni prijem, i kdyz mu
        // nepritel prosel (odmena za vlnu hd_wave.chest_gold zustava jen za cistou vlnu). Zaklad po vlne 1
        // (copper) a po kolika vlnach roste o 1 gold (0 = neroste). K nemu Pokladnice (HdIncomeLevel).
        uint32 incomeBase = 20000;
        uint32 incomeStepWaves = 3;
        // Prodej jednotky vrati tolik % goldu, kolik za ni hrac zaplatil (stavba, vylepseni a hodnosti).
        // 100 (balanc 20. 11. 2026, driv 75): zmena sestavy mezi vlnami nic nestoji.
        uint32 sellPct = 100;
        // Rage Warriora (changelog 111): jen za utoky nepratel na nej. Za kazdy utok bezneho nepritele
        // (i kdyz hrdina uhne, vykryje nebo ranu pohlti), za utok bosse a za zasah mechanikou bosse.
        // Cele body rage (plna je 100). hd_config rage_per_hit, rage_per_boss_hit, rage_per_mechanic.
        uint32 ragePerHit = 5;
        uint32 ragePerBossHit = 25;
        uint32 ragePerMechanic = 25;
        // Poskozeni nepratel (rana jednotce a hrdinovi) v % hodnot z hd_wave.damage, ladeni bez upravy vln.
        uint32 enemyDamagePct = 100;
        // Hodnosti (balanc 20. 11. 2026, HERO_DEFENSE_BALANCE.md): jednotka na posledni urovni stromu se da
        // dal vylepsovat. Kazda hodnost pridava unitRankBonusPct % poskozeni, zivotu a leceni varianty
        // a stoji unitRankCostPct % ceny cele jednotky (stavba a vylepseni). Nejvys unitRankMax hodnosti
        // (0 = hodnosti vypnute).
        uint32 unitRankMax = 3;
        uint32 unitRankCostPct = 100;
        uint32 unitRankBonusPct = 100;
        // DoT ze zasahu jednotky se pri dalsim zasahu stejne jednotky scita se zbytkem (true), nebo jen
        // obnovi (false, jak to bylo do 20. 11. 2026: "30 % zasahu behem 8 s" pak pri stale palbe
        // pridavalo jen par procent poskozeni).
        bool unitDotRolling = true;
        // Strop plosnych utoku jednotek (testy 20. 11. 2026): splash, plocha, kuzel, nova, Rot, vybuch
        // i utok "na vsechny kolem" zasahnou jednim uderem nebo tikem nejvys tolik nepratel (nejblizsich).
        // Bez stropu rostlo plosne poskozeni s poctem nepratel ve vlne (10 az 45) a jednotky s velkym
        // vybuchem davaly 2 az 3x vic, nez pocita rozpocet (ten bere 5 nepratel). 0 = bez stropu.
        // Zpomaleni a zranitelnost z aur strop nemaji.
        uint32 unitAoeMaxTargets = 6;
    };

    // Uroven Pokladnice (tabulka hd_income, hero_defense_config.sql): hrac ji koupi ve stavebni fazi
    // (tlacitko pod goldy) a do konce hry dostava po kazde vlne o `income` vic. Nejde prodat.
    struct HdIncomeLevel
    {
        uint32 cost = 0;        // cena urovne (copper)
        uint32 income = 0;      // prijem navic za vlnu (copper)
    };

    // Melee (warrior) je tank: o tolik % vic maximalnich zivotu (HdEnsureClassBonus).
    static uint32 const HD_WARRIOR_HEALTH_PCT = 100;   // dvojnasobek, roste s levelem stejnym pomerem
    // Melee tank: pevne snizeni rany nepritele v % jako tankove jednotky (30 az 55 %), nezavisle na
    // levelu; brneni z vybavy se nasobi (1 - (1 - brneni) x (1 - pevne)), strop 75 %, HdDealMelee.
    // Addon (Character.lua) ukazuje celkove snizeni se stejnym cislem.
    static uint32 const HD_WARRIOR_DAMAGE_REDUCTION_PCT = 45;
    // Melee tank zacina hru se stitem: Dreveny stit T1 Uncommon (hero_defense_items.sql, 120 brneni, blok),
    // bez modifikatoru a jen jednou na vybavu (HdEnsureClassBonus, changelog 110).
    static uint32 const HD_WARRIOR_START_SHIELD = 91036;
    // Stity v poolu itemu (hd_item.kind 7): kdo nejaky ma, novy nedostane (HdEnsureClassBonus).
    static uint32 const HD_SHIELD_FIRST = 91036;
    static uint32 const HD_SHIELD_LAST  = 91044;
    // Melee: combat reach hrdiny (hrac ma 1,5). Dosah rany na blizko = reach hrdiny + reach cile + 4/3
    // yd: s 4,5 asi 7 yd misto 4 az 5 (autoattack, Heroic Strike, Auto boj).
    static float const  HD_WARRIOR_COMBAT_REACH = 4.5f;

    // Pauza s hlasovanim (HdGame::ProposePause).
    static uint32 const HD_PAUSE_VOTE_PCT    = 60;              // % hracu online ve hre pro (nahoru)
    static uint32 const HD_PAUSE_VOTE_MS     = 30000;           // jak dlouho se hlasuje
    static uint32 const HD_PAUSE_COOLDOWN_MS = 60000;           // hrac navrhne nejvys jednou za tolik
    static uint32 const HD_PAUSE_MAX_MS      = 5 * 60 * 1000;   // pauza nejdele, pak pokracuje sama
    static uint32 const HD_PAUSE_RESUME_MS   = 5000;            // odpocet pred pokracovanim

    // Slot hrdiny pro drop (hd_loot_item.slot, hero_defense_loot.sql).
    enum HdLootSlot : uint8
    {
        HD_LOOT_HEAD = 0, HD_LOOT_CHEST, HD_LOOT_LEGS, HD_LOOT_FEET, HD_LOOT_FINGER,
        HD_LOOT_WEAPON,     // zbran do ruky (vsechny krome Ranged)
        HD_LOOT_RANGED,     // luk (jen Ranged = HUNTER)
        HD_LOOT_SLOTS
    };

    // Jak casto hra posila addonu HeroDefense stav (horni lista, statistiky hracu).
    static uint32 const HD_HUD_INTERVAL_MS = 1000;
    // Mana hrdinu ve hre: navic % maxima za sekundu (HdGame::Update), kouzla hrdinu viz tools/heroes/spells.csv.
    static uint32 const HD_HERO_MANA_REGEN_PCT = 2;
    // Smrt hrdiny stoji cast goldu, ktere prave ma (cele goldy, dolu). 0 = bez ztraty (17. 11.: 20 -> 0).
    static uint32 const HD_HERO_DEATH_GOLD_PCT = 0;
    // Nejvyssi odolnost nepratel (fyzicka i magicka), at zadna vlna neni nesmrtelna.
    static uint32 const HD_MAX_RESIST_PCT = 90;
    // Auto boj hrdiny: polomer hledani nepratel kolem hrdiny (yd) a interval rozhodovani (ms).
    static float  const HD_AUTO_RADIUS          = 30.0f;
    // Kouzla jsou okamzita s cooldownem od 1 s, krok musi byt kratky, aby je hrdina nezdrzoval.
    static uint32 const HD_AUTO_INTERVAL_MS     = 100;
    // Stav dostava i hrac, ktery neni ve hre, kdyz je do teto vzdalenosti od hradu.
    static float const HD_HUD_RANGE = 400.0f;
    // Hranice hry: hrac (ucet bez GM prav) dal od hradu se vrati k hradu (server je jen Hero Defense,
    // mimo hru nema lobby ani HUD). Uvnitr HD_HUD_RANGE, areny a cesta bosse jsou blize.
    static float const HD_LEASH_RANGE = 380.0f;
    // Vsichni hraci jsou spojenci: sablona frakce "PLAYER, Human" (1) pro kazdou rasu (hook jadra
    // HeroDefense_PlayerFaction v Player::SetFactionForRace). Tym (Aliance, Horda) a jazyk zustavaji
    // podle rasy, pratelstvi hracu, jejich jednotek a mazlicku se ridi sablonou. Nepratele (14)
    // a NPC hry (35) se ke vsem chovaji stejne.
    static uint32 const HD_PLAYER_FACTION = 1;
    // Oblast sveta, ve ktere hra bezi (plan Shimmering Flats s okrajem 150 yd, core/tools/region/region.json).
    // Server ma data map jen tady a teleport jinam odmitne (hook HeroDefense_TeleportAllowed).
    static uint32 const HD_REGION_MAP  = 1;
    // Mapa instance hry (changelog 45): vyrez Kalimdoru kolem hradu jako mapa typu dungeon, kazde
    // lobby ma vlastni kopii (data/sql/db-world/hd_29_mapa_instance.sql, tools/data/mapa_instance.sh).
    // Souradnice jsou stejne jako na mape 1.
    static uint32 const HD_INSTANCE_MAP = 900;
    static float const  HD_REGION_MIN_X = -7000.0f;
    static float const  HD_REGION_MAX_X = -5200.0f;
    static float const  HD_REGION_MIN_Y = -4700.0f;
    static float const  HD_REGION_MAX_Y = -3050.0f;
    // Teleport navic jen do zony Thousand Needles podle dat mapy (obdelnik by jinak mohl zasahnout
    // do sousedni zony).
    static uint32 const HD_REGION_ZONE = 400;

    // ---- veze ------------------------------------------------------------------------------

    // Rasa, za kterou hrac stavi veze (vybira se u Game mastera).
    enum HdBuildRace
    {
        HD_RACE_HUMAN       = 0,
        HD_RACE_NIGHT_ELF   = 1,
        HD_RACE_ORC         = 2,
        HD_RACE_UNDEAD      = 3,        // changelog 75 (navrh Adam, HERO_DEFENSE_UNITS.md)
        HD_RACE_MURLOC      = 4,        // changelog 87: murloci a nagy (site, zpomaleni, male plosne poskozeni)
        // The Venture Co. (changelog 92): vlastni ma jen jednu linii (Skreti trhac). Dalsich
        // HD_VENTURE_RANDOM_LINES jednotek se pri kazdem vyberu rasy nahodne vylosuje z linii ostatnich
        // ras (SetBuildRace, hd_gossip.cpp).
        HD_RACE_VENTURE     = 5,
        HD_RACE_COUNT       = 6,
        HD_LINES_PER_RACE   = 7,
        HD_LINE_VENTURE     = HD_RACE_VENTURE * HD_LINES_PER_RACE,  // 35: Skreti trhac
        HD_LINE_COUNT       = HD_LINE_VENTURE + 1,
        HD_VENTURE_RANDOM_LINES = 6
    };

    static char const* const HD_RACE_NAMES[HD_RACE_COUNT] = { "Human", "Night Elf", "Orc", "Undead", "Murlok", "The Venture Co." };

    // Karta rasy ve vyberu na zacatku hry (HdSpellbook::OfferRace, klient hero_defense/cards.rs): styl
    // jednou vetou, barva karty (rarita 0 az 4, 5 = zlata), linie, jejiz kouzlo stavby da karte obrazek (zastupny,
    // dokud rasy nemaji vlastni), a strom v bodech (radky oddeluje ^). Bez diakritiky a stredniku, cela
    // zprava karty se musi vejit do 255 znaku (jde do zprav addonu).
    struct HdRaceCard
    {
        char const* tag;
        uint8 rarity;
        uint8 iconLine;
        char const* text;
    };

    static HdRaceCard const HD_RACE_CARDS[HD_RACE_COUNT] =
    {
        { "Vyvazena armada", 2, 3,
          "- Vsestranne jednotky^- Kriticke zasahy^- Zpomaleni a zmrazeni^- Vojaci od Kapitana^- Aura: +15 % poskozeni" },
        { "Strelba a magie", 3, 4,
          "- Vetsina utoci z dalky^- Glevy a blesky preskakuji^- Treant: nejodolnejsi tank^- Starfall a Moonfire^- Druid vyvolava enty" },
        { "Hruba sila", 4, 4,
          "- Silne utoky zblizka^- Jedy a krvaceni^- Bloodlust pro jednotky^- Golem a TNT proti houfum^- Zranitelnost nepratel" },
        { "Drahe a silne kusy", 0, 0,
          "- Drazsi jednotky, mene kusu^- Kostlivci vstavaji z mrtvych^- Abominace pri padu vybuchne^- Kletby a omraceni^- Ledovy drak za 100 g" },
        { "Site a plosne poskozeni", 1, 0,
          "- Site: nepratele se nehnou^- Zpomalovaci jedy a led^- Utoky zasahnou i okoli^- Na jeden cil slabsi^- Nagy: tank a carodejka" },
        { "Najemnici a stroje", 5, 0,
          "- 6 jednotek jinych ras^- Z kazde role jedna nahodna^- Pri kazdem vyberu jine^- Skreti trhac: odolny, pila^- Zpusobuje krvaceni" },
    };

    // Linie vezi: zakladni vez (varianta 0) a kouzlo, kterym se stavi. Kouzla jsou existujici
    // NPC kouzla klienta s mirenim na zem a bez ceny; server je v spell_template prepisuje na
    // vyvolani veze na misto, kam hrac klikl (hero_defense_towers.sql), klient jim dava nazev
    // a ikonu veze (benilla-formats spells/hero_defense.rs). Poradi: rasa * HD_LINES_PER_RACE + vez.
    // Vylepseni linie jsou v tabulce hd_tower (sloupec parent), popis v HERO_DEFENSE_TOWERS.md.
    struct HdTowerLine
    {
        uint32 spell;
        char const* name;   // jmeno zakladni jednotky linie (= nazev kouzla v klientu), tools/units/gen_units.js
    };

    static HdTowerLine const HD_LINES[HD_LINE_COUNT] =
    {
        { 13808, "Puskar" },       // nosic: M73 Frag Grenade
        { 25823, "Knez" },             //        Spotlight
        {  8333, "Mechano-tank" },    //        Coarse Dynamite
        {  4071, "Kapitan" },          //        Target Dummy
        {  4072, "Mag boure" },   //        Advanced Target Dummy
        { 19805, "Mrazivy mag" },         //        Masterwork Target Dummy
        {  4100, "Sermir" },      //        Goblin Land Mine
        { 26462, "Sentinel" },    //        Festival Fortune!
        { 25019, "Wisp" },          //        Blizzard
        { 26540, "Lovkyne" },    //        Starfall
        { 21688, "Moonkin" },   //        Goblin Land Mine
        { 22700, "Treant" },      //        Field Repair Bot 74A
        { 27661, "Chimera" },    //        Love Fool
        { 15252, "Medvedi druid" },    //        Keg Trap
        { 19717, "Vrhac sekyr" },       //        Rain of Fire
        { 23105, "Saman" },             //        Lightning Cloud
        { 24340, "Golem" },    //        Meteor
        {  3720, "Temny mag" },      //        Throw Syndicate Bomb
        {  3823, "Grunt" },     //        Throw Proximity Bomb
        { 23056, "Tauren" },    //        Call Infernal Destroyer
        {   897, "Wind Rider" },      //        Summon Angry Programmer
        // Undead: nosice skoro bez vizualu, NPC kouzla bez skriptu a bez SPELL_ATTR_HIDDEN_CLIENTSIDE (0x80).
        {   261, "Skeletal Warrior" },  //        Summon Skeleton (20671 mel SPELL_ATTR_HIDDEN_CLIENTSIDE: skryte)
        { 42585, "Necromancer" },       //        Dark Iron Start Attack (1.12: 20734, v 3.3.5a neni)
        { 42605, "Banshee" },           //        Dark Iron Stop Attack (1.12: 26620, v 3.3.5a neni)
        { 48764, "Abomination" },       //        Burning Oil (1.12: 16771, v 3.3.5a neni)
        { 17678, "Flesh Hurler" },        //        Despawn Spectral Combatants
        { 13487, "Dark Priest" },       //        Create Relic Coffer Chest
        { 30758, "Young Frost Wyrm" },  //        aedm
        // Murlok (changelog 87): NPC kouzla s mirenim na zem, okamzita, bez ceny; prvni ctyri bez vizualu.
        {   747, "Sitar" },             //        Summon Images
        { 28018, "Vestec" },            //        [PH] Crystal Corpse Timer
        { 45277, "Jedovatec" },         //        Torch Lands (1.12: 28218, v 3.3.5a neni)
        { 42321, "Harpunar" },          //        Toss Bucket (1.12: 28535, v 3.3.5a neni)
        { 27651, "Privolavac prilivu" },//        Picnic Blanket Ritual Effect
        { 29173, "Naga Myrmidon" },     //        Ribbon Pole Ritual Effect
        { 26522, "Naga Sirena" },       //        Lunar Fortune
        // The Venture Co. (changelog 92): jedina vlastni linie (HD_LINE_VENTURE).
        { 10094, "Skreti trhac" },      //        Sand Storms
    };

    inline uint32 HdLineBase(uint8 line) { return HD_TOWER_FIRST + uint32(line) * HD_TOWER_VARIANTS; }
    // Kouzlo stavby jednotky (nektere z linii)? Patri do panelu jednotek, ne na akcni listu hrdiny.
    inline bool HdIsBuildSpell(uint32 spell)
    {
        for (HdTowerLine const& line : HD_LINES)
            if (line.spell == spell)
                return true;
        return false;
    }
    inline bool HdIsTower(uint32 entry) { return entry >= HD_TOWER_FIRST && entry <= HD_TOWER_LAST; }
    // Mena ve hre jsou jen cele goldy: castka v copper zaokrouhlena na gold nahoru (odmeny, ceny, prodej).
    inline uint32 HdGoldUp(uint32 copper) { return (copper + 9999) / 10000 * 10000; }

    inline bool HdIsMinion(uint32 entry) { return entry >= NPC_HD_MINION_FIRST && entry <= NPC_HD_MINION_LAST; }

    // Zivoty vezi a jejich jednotek. Sablona (Searing Totem) dava 0 a klient bere zmenu 0 -> vic
    // jako "oziveni" a model postavi znovu (s ztratou cile): zivoty se nastavi hned po postaveni
    // a po kazdem vylepseni. Nikdo na veze neutoci, cislo je jedno.
    static uint32 const HD_TOWER_HEALTH = 1000;
    inline void HdSetTowerHealth(Unit* pUnit)
    {
        pUnit->SetMaxHealth(HD_TOWER_HEALTH);
        pUnit->SetHealth(HD_TOWER_HEALTH);
    }

    // Zbrane v rukou jednotky podle varianty (creature_template.equipment_id -> creature_equip_template,
    // tools/units/gen_units.js equip; changelog 100). Vola se po postaveni a po vylepseni: vylepseni
    // nemeni sablonu pres UpdateEntry, takze by jednotce zustaly zbrane puvodni varianty. Jednotka jen se
    // strelnou zbrani (puska, luk, hulka) ji drzi v ruce, jinak by ji mela schovanou a ruce prazdne.
    // AzerothCore: vybava je v creature_equip_template podle cisla NPC (CreatureID, ID 1), ne podle
    // creature_template.equipment_id jako ve vmangos. templateEntry = NPC, jehoz zbrane se maji vzit.
    inline void HdApplyUnitEquipment(Creature* pUnit, uint32 templateEntry)
    {
        int8 equipId = 1;
        EquipmentInfo const* pEquip = sObjectMgr->GetEquipmentInfo(templateEntry, equipId);
        for (uint8 i = 0; i < MAX_EQUIPMENT_ITEMS; ++i)
            pUnit->SetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + i, pEquip ? pEquip->ItemEntry[i] : 0);
        bool const rangedOnly = pUnit->GetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + RANGED_ATTACK) != 0
            && pUnit->GetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + BASE_ATTACK) == 0;
        pUnit->SetSheath(rangedOnly ? SHEATH_STATE_RANGED : SHEATH_STATE_MELEE);
    }

    // Vizualni aury (hero_defense_towers.sql, cast "vizualni aury"): kouzla klienta prepsana na
    // neskodnou auru. Ucinky pocita server sam, aura je jen ikona debuffu a efekt na modelu.
    enum HdVisual : uint32
    {
        HD_VISUAL_POISON    = 12881, // Poison State: jed (zelene)
        HD_VISUAL_FIRE      = 28330, // Flameshocker - Immolate Visual: horeni
        HD_VISUAL_SHADOW    = 23072, // Seething Plague: stinove poskozeni, Dark Spirit Tower
        HD_VISUAL_FROST     = 7742,  // Frost Visual State: zpomaleni mrazem
        HD_VISUAL_SLOW      = 3600,  // Earthbind: zpomaleni (1.12: 6388, v 3.3.5a neni)
        HD_VISUAL_DISEASE   = 12627, // Disease Cloud: nemoc, zranitelnost (1.12: 28356, v 3.3.5a neni)
        HD_ICON_VULN        = 23605, // Spell Vulnerability (dummy, gen_spells.js): ikona zranitelnosti na nepriteli
        HD_VISUAL_ROOT      = 11922, // Entangling Roots (NPC): korinky (1.12: 24152, v 3.3.5a neni)
        HD_VISUAL_NET       = 6533,  // Net: sit (Sitar, HD_AB_NET), strela site i stav "v siti"
        HD_VISUAL_BLEED     = 3147,  // Rend Flesh: krvaceni od pily Skretiho trhace (DoT s timto kouzlem)
        HD_VISUAL_FREEZE    = 44572, // Deep Freeze: zamrznuti, ledovy blok z 3.3.5a (driv Frost Hold 10017)
        HD_VISUAL_STUN      = 18970, // Self Stun - (Visual only): omraceni
        // War Stomp v jine podobe nez HD_SPELL_BOSS_SLAM (ta hrdinu omracuje doopravdy): omraceni jednotky
        // hrace minibossem. Hvezdicky jako HD_VISUAL_STUN, navic ikona nad ukazatelem zivotu jednotky.
        HD_VISUAL_UNIT_STUN = 46026,
        HD_VISUAL_HASTE     = 22751, // Fury of the Frostwolf: Bloodlust na vezi
        HD_VISUAL_OVERCHARGE = 22108, // Conjure Frostwolf Rank 1 Insignia DND: sila Arcane Overcharger (stacky)
        HD_VISUAL_HERO_DAMAGE = 22805, // r-h (aura bez ucinku): buff od hrdiny, jednotka dava vic (1.12: 2189, v 3.3.5a neni)
        HD_VISUAL_HERO_ARMOR  = 26563, // Jade Owl Summoned (aura bez ucinku): jednotka dostava mene (1.12: 2194, v 3.3.5a neni)
        HD_VISUAL_FEAR      = 5782,  // Fear (kouzlo Warlocka WoW, hrdina ho nema): strach, nepritel utika (talent Terror)
        HD_VISUAL_GLAIVE_SPIN = 8989,  // Whirlwind: plocha rotujici glevy (klient ji kresli jako velkou glevu, HFX;G)
    };

    // Jen vizualy kouzel klienta (SMSG_SPELL_GO), server je nesesila.
    static uint32 const HD_SPELL_SUMMON_FLASH = 3361; // Dummy NPC Summon: zablesk pri vyvolani jednotky
    static uint32 const HD_SPELL_BOMB = 7035;          // Goblin Racer Cheer: vybuch bomby (sud TNT)

    // Vyvolane jednotky (hd_minion): rana kazdych HD_MINION_SWING_MS, hledaji nepritele do
    // dosahu sve veze. Shield Soldier provokuje kazdych HD_TAUNT_COOLDOWN_MS.
    static uint32 const HD_MINION_SWING_MS   = 1500;

    // ---- jednotky misto vezi (HERO_DEFENSE_UNITS.md) --------------------------------------
    // Stare mechaniky statickych vezi: bludiste (pole blokuje cestu, prepocet cest nepratel) a
    // testovaci zed. Jednotky je nepouzivaji, kod je vypnuty (#if HD_TOWER_MAZE), ne smazany.
    // 1 = zpet (a vratit volani v HdArena::TryBuildTower, ForgetTower, DemolishTowers z gitu).
#define HD_TOWER_MAZE 0

    // "Vez" v kodu (hd_tower, HdTowerStats, tabulky hd_tower) je jednotka: stoji na svem poli
    // mrizky, ve vlne jde po lince naproti nepratelum a bojuje, padne a na konci kola se vrati.
    // Jednotky nemaji vydrzet samy: hrdina tahne zacatek hry (HERO_DEFENSE_BALANCE.md). Puskar (10 g)
    // 90 HP, Kapitan (15 g) 115 HP x role tanku.
    // Zivoty jednotky podle ceny: 20 + 7 za gold (balanc 20. 11. 2026, driv 40 + 5 za gold: vylepsena
    // jednotka mela na gold mene zivotu nez nova T1).
    static uint32 const HD_UNIT_HEALTH_BASE      = 20;    // zivoty jednotky za 0 goldu
    static uint32 const HD_UNIT_HEALTH_PER_GOLD  = 7;     // + tolik zivotu za kazdy gold (stavba + vylepseni)
    static float const  HD_UNIT_AGGRO            = 18.0f; // na jakou vzdalenost si jednotka vsimne nepritele
    static float const  HD_UNIT_BOSS_AGGRO       = 200.0f; // v boss kole: bosse jednotky nepusti (charge ho odnese daleko)
    static float const  HD_UNIT_SUPPORT_DIST     = 10.0f; // jednotka bez utoku (aury, Barracks) se drzi tak daleko od boje
    static uint32 const HD_UNIT_THINK_MS         = 300;   // jak casto jednotka prepocita pohyb
    static float const  HD_UNIT_BOSS_FORMATION   = 30.0f; // boss kolo: formace jednotek tak daleko pred hradem
    static float const  HD_HERO_BOSS_BEHIND      = 5.0f;  // boss kolo: hrdina se portne o tolik za formaci sve areny (k hradu)
    static float const  HD_UNIT_BOSS_STOP        = 20.0f; // ... a jdou az tak blizko startu bosse
    static float const  HD_ENEMY_ENGAGE          = 4.5f;  // dosah rany nepritele (zblizka)
    // Lecitel leci jen nejvic zranenou jednotku, T3 (vlna leceni) dve.
    static uint32 const HD_UNIT_HEAL_TARGETS     = 1;
    static uint32 const HD_UNIT_HEAL_TARGETS_T3  = 2;
    static float const  HD_UNIT_SPREAD_DEG       = 35.0f;
    // Rozestupy nepratel a vojaku u cile (kolize engine nema): kazdy ma kolem cile vlastni misto,
    // odchylku od smeru, odkud prisel, podle guid (-3 .. +3 x HD_ENEMY_SPREAD_DEG).
    static float const  HD_ENEMY_SPREAD_DEG      = 30.0f;
    static float const  HD_SLOT_ARRIVE           = 1.0f;  // jak blizko sveho mista musi dojit
    // Rozestup na ceste: nepritel jde az o tolik yd stranou od stredu trasy (podle guid, 5 stop).
    // Vic ne: trasa vede stredy poli mrizky (HD_CELL_SIZE 4 yd) mezi vezemi.
    static float const  HD_LANE_SPREAD           = 1.2f;
    static int const    HD_STRESS_ROWS           = 8;     // zatezovy test: kolik rad areny zaplni jednotkami // rozestup jednotek kolem jednoho nepritele (stupne)     // lecitel leci najednou tolik nejvic zranenych jednotek
    static uint32 const HD_SPELL_UNIT_HEAL       = 2050;  // vizual leceni (Lesser Heal), rasy mimo HD_UNIT_HEALS
    // Vizual leceni lecitelu podle rasy (changelog 15, kouzla z 3.3.5a): Penance (svetelna strela),
    // Nourish, Healing Wave, Haunt (duse, ktera leci) a Riptide. Jmeno kouzla je videt v logu leceni.
    static uint32 const HD_UNIT_HEALS[HD_RACE_COUNT] = { 47750, 50464, 331, 48210, 61295, 0 };
    inline uint32 HdUnitHealSpell(uint8 line)
    {
        uint32 const race = line / HD_LINES_PER_RACE;
        return race < HD_RACE_COUNT && HD_UNIT_HEALS[race] ? HD_UNIT_HEALS[race] : HD_SPELL_UNIT_HEAL;
    }
    static uint32 const HD_SPELL_UNIT_TAUNT      = 1161;  // vizual provokace tanku (Challenging Shout)
    // Nemrtvi (changelog 75): vizualy kouzel klienta (jen SMSG_SPELL_GO, nic se nesesila).
    static uint32 const HD_SPELL_UNIT_REVIVE     = 17475; // Raise Dead: Skeletal resurrection a Raise dead
    static uint32 const HD_SPELL_UNIT_CLEAVE     = 845;   // Cleave
    static uint32 const HD_SPELL_UNIT_EXPLODE    = 61614; // Corpse Explosion z 3.3.5a: Flesh explosion abominace
    static uint32 const HD_SPELL_UNIT_COIL       = 6789;  // Death Coil (strela)
    static uint32 const HD_SPELL_UNIT_NOVA       = 122;   // Frost Nova: Nova ledoveho draka
    static uint32 const HD_SPELL_UNIT_CHAIN_HEAL = 1064;  // Chain Heal
    static uint32 const HD_SPELL_UNIT_INFERNO    = 1122;  // Inferno: Infernal dopadne z nebe
    static uint32 const HD_SPELL_UNIT_ARROW      = 2643;  // Multi-Shot (strela): kostenny strelec
    static uint32 const HD_SPELL_UNIT_IMMOLATE   = 12744; // Immolation (zasah): Infernal pali okoli
    static uint32 const HD_SPELL_LIFESTEAL       = 15290; // Vampiric Embrace: jmeno leceni z lifestealu v logu
    static uint32 const HD_SPELL_UNIT_CURSE      = 5884;  // Banshee Curse: kletba Cursed Spirit
    static uint32 const HD_SPELL_UNIT_MISSILE    = 7268;  // Arcane Missile: Spectral missile
    static float const  HD_ARCHER_RANGE          = 20.0f; // dosah kosteneho strelce (yd)
    static float const  HD_ENEMY_AGGRO           = 10.0f; // nepritel si vsimne jednotky nebo hrdiny a jde na nej
    static float const  HD_ENEMY_LEASH           = 20.0f; // dal od mista, kde zacal honit, to vzda a jde dal k hradu
    // Nepritel, ktery honi hrdinu, bezi aspon takhle rychle (nasobek behu 7 yd/s): o 12 % rychleji nez
    // hrdina, ktery chvili utika, ale nakonec ho dozenou. Zpomaleni (kouzla hrdinu, veze) plati i tak.
    static float const  HD_ENEMY_CHASE_RATE      = 1.12f;
    // Ranged: dovednosti luku, pusky a kuse (Bows, Guns, Crossbows), ResetHero.
    static uint32 const HD_RANGED_WEAPON_SPELLS[] = { 264, 266, 5011 };
    // Ranged: o kolik % vic poskozeni kouzel za bod DPS zbrane na dalku (startovni ~3 DPS = +24 %).
    static float const  HD_RANGED_WEAPON_PCT_PER_DPS = 8.0f;
    // Melee: % poskozeni za bod DPS zbrane v ruce (Worn Shortsword 1,1 DPS = +9 %, Defias Rapier 8,1 = +65 %).
    static float const  HD_MELEE_WEAPON_PCT_PER_DPS = 8.0f;
    // Sila utoku z predmetu (Melee, Ranged): tolik bodu = 1 bod DPS zbrane, jako ve WoW. Schopnostem
    // s poskozenim zbrane ji jadro pricita do poskozeni zbrane, ostatnim (Rend, Thunder Clap, Serpent
    // Sting, Volley, Explosive Trap) ji HdItems pocita jako DPS zbrane: % za bod DPS vyse, 45 bodu = +26 %
    // (changelog 103).
    static float const  HD_ATTACK_POWER_PER_DPS = 14.0f;
    // Staves: dovednost holi pro Spell a DoT (warlock ji ve vanille nema), ResetHero.
    static uint32 const HD_SPELL_STAVES = 227;
    // Startovni zbran Spell a DoT: Bent Staff jako vanilla mage (warlock mel Worn Dagger, HdEnsureClassBonus
    // ji vymeni, nove postavy playercreateinfo_item v hero_defense_heroes.sql).
    static uint32 const HD_CASTER_START_STAFF = 35;      // Bent Staff
    static uint32 const HD_WARLOCK_START_DAGGER = 2092;  // Worn Dagger
    static uint32 const HD_SPELL_CLOTH = 9078;       // dovednost Cloth (brneni z lootu, ResetHero)
    // Kriticky zasah: zakladni sance vsech schopnosti hrdiny (i DoT tiku), k ni karty, itemy a Aspect of
    // the Eagle (HdSpellbook::HeroSpellCrit, jadro HeroDefense_HeroSpellCrit). Kriticky zasah 1,5x.
    static float const  HD_HERO_BASE_CRIT_PCT = 5.0f;
    static uint32 const HD_SPELL_ASPECT_EAGLE = 13165;   // Ranged: aura +crit (hodnota efektu 1)
    // Ranged strili bez munice: pasivni aura "Requires No Ammo" (legendarni luk Thori'dal). Jadro
    // 3.3.5a s ni munici nechce ani nebere (Spell::CheckItems, TakeAmmo). Dava ji HdEnsureClassSkills.
    static uint32 const HD_SPELL_NO_AMMO = 46699;
    // Ranged: Explosive Trap (kouzlo hrdiny) polozi vybuch s horici zemi (13812) pod nejblizsiho nepritele
    // do HD_EXPLOSIVE_TRAP_RANGE yd (HdSpellbook::OnCast).
    // Ranged: Jedova strela spotrebuje Serpent Sting hrdiny na cili (HD_HE_ENVENOM, hd_enemy_effects.cpp).
    static uint32 const HD_SPELL_SERPENT_STING = 1978;
    static uint32 const HD_SPELL_ENVENOMING_SHOT = 3043;
    // DoT: kletby hrdiny; bez typu kletba WoW, aby se na cili neprepisovaly (hd_spells.cpp, backlog 9).
    static uint32 const HD_SPELL_CURSE_OF_WEAKNESS = 702;
    static uint32 const HD_SPELL_CURSE_OF_ELEMENTS = 1490;
    static uint32 const HD_SPELL_EXPLOSIVE_TRAP = 13813;
    static uint32 const HD_SPELL_EXPLOSIVE_TRAP_EFFECT = 13812;
    static float const  HD_EXPLOSIVE_TRAP_RANGE = 30.0f;
    // Frost Trap: zamrzla zem (Frost Trap Aura) pod nejblizsiho nepritele do HD_EXPLOSIVE_TRAP_RANGE yd.
    static uint32 const HD_SPELL_FROST_TRAP = 13809;
    static uint32 const HD_SPELL_FROST_TRAP_EFFECT = 13810;
    // Dosah rany bosse bez radku v tabulce hd_boss: tolik yd mezi okraji (jadro odecita combat reach
    // obou). U velkeho modelu to vyjde daleko od tela (Fel Reaver 14,6 yd od stredu, changelog 32), proto
    // ma boss v hd_boss vlastni dosah merny od stredu ke stredu (hd_enemyAI::m_centerReach).
    static float const  HD_BOSS_REACH            = 7.0f;
    // Boss jde vzdy po nejblizsim hrdinovi do HD_BOSS_AGGRO (stejne daleko jako mechaniky), jednotek si
    // nevsima a voditko nema (backlog 70). Na jineho hrdinu prejde, az kdyz je aspon o HD_BOSS_SWITCH bliz
    // (dva hrdinove u sebe by si ho jinak prehazovali kazdym krokem). Provokace hrdiny (Challenging Shout)
    // ho drzi HD_BOSS_TAUNT_MS, s vylepsenim Trvani dele; pak zas nejblizsi hrdina.
    static float const  HD_BOSS_AGGRO            = 60.0f;
    static float const  HD_BOSS_SWITCH           = 3.0f;
    static uint32 const HD_BOSS_TAUNT_MS         = 12000;
    static float const  HD_BOSS_MECH_RANGE       = 60.0f; // mechaniky bossu jen na hrdiny do teto vzdalenosti
    static float const  HD_BOSS_ROCK_SPREAD      = 25.0f; // nahodne kameny do teto vzdalenosti od bosse
    static uint32 const HD_HERO_RESPAWN_MS       = 10000; // padly hrdina ozije u vychodu sve areny na konci kola (ve stavebni fazi po tomto case)
    // Vlastnosti nepratel (HdEnemyTrait, HERO_DEFENSE_BALANCE.md krok 4). Prvni odhad, ladi se po testech.
    static float const  HD_ASSASSIN_AGGRO        = 40.0f; // assassin na finalni ceste: hrdina do teto vzdalenosti
    static uint32 const HD_HEALER_INTERVAL_MS    = 3000;  // lecitel: jak casto leci
    static float const  HD_HEALER_RADIUS         = 15.0f;
    static uint32 const HD_HEALER_PCT            = 8;     // % maximalnich zivotu cile (17. 11.: 12 -> 8)
    static uint32 const HD_HEALER_TARGETS        = 2;     // nejvic zranenych naraz
    static uint32 const HD_SHIELD_INTERVAL_MS    = 12000; // stitonos: jak casto dava stit (driv 8 s)
    // Vycistena vlastni arena (backlog 21): hrdina jeji areny +100 % rychlosti behu (Rapid Gallop),
    // aby stihl k hradu pomoct proti nepratelum, kteri prosli jinym. Jen na chvili: trvala rychlost by mu
    // v arene dovolila utikat nepratelum.
    static uint32 const HD_SPELL_CLEAR_SPEED     = 4105;
    static uint32 const HD_CLEAR_SPEED_MS        = 15000;   // do changelogu 94 10 s
    // Konec vlny (changelog 94) a zacatek hry (changelog 123): vsichni zivi hrdinove bezi 3x rychleji
    // (stejna aura s hodnotou HD_WAVE_END_SPEED_PCT), at stihnou k obchodnikovi, k hradu a zpet. Vypne se,
    // kdyz odpocet do dalsi vlny ukaze HD_WAVE_END_SPEED_OFF_MS, a se zacatkem vlny.
    static int32 const  HD_WAVE_END_SPEED_PCT    = 200;
    static int32 const  HD_WAVE_END_SPEED_OFF_MS = 5000;
    static uint32 const HD_SHIELD_LOCKOUT_MS     = 10000; // po konci stitu nepritel dalsi stit tak dlouho nedostane
    static float const  HD_SHIELD_RADIUS         = 12.0f;
    static uint32 const HD_SHIELD_PCT            = 25;    // stit pohlti tolik % maximalnich zivotu nepritele
    static uint32 const HD_SHIELD_MS             = 6000;
    static uint32 const HD_SPLIT_COUNT           = 2;     // rozpad: kolik mensich
    static uint32 const HD_SPLIT_HEALTH_PCT      = 40;    // jejich zivoty v % puvodniho maxima
    static float const  HD_SPLIT_SCALE           = 0.7f;
    static uint32 const HD_SPLIT_REWARD_PCT      = 30;    // goldy a XP mensich v % puvodnich
    // Miniboss (HD_TRAIT_ELITE, changelog 124): omraceni, zmrazeni, zakoreneni, sit a strach na nem trvaji
    // jen tolik % a odhozeni ho odhodi o tolik % (100 = jako bezny nepritel). Ve vlne se 3 nepratelskymi
    // kusy by je jinak kontrola jednotek a hrdiny drzela skoro porad.
    static uint32 const HD_ELITE_CC_PCT          = 50;
    // Strelec (HD_TRAIT_RANGED): strili z teto vzdalenosti, bliz k cili nejde. Strela je kouzlo jen pro
    // vizual, podle nepritele z tabulky hd_enemy_shot, jinak sip.
    static float const  HD_RANGED_REACH          = 18.0f;
    static uint32 const HD_SPELL_ENEMY_SHOT      = 2643;  // Multi-Shot: sip (jako Sentinel hracu)
    // Oslabovac (HD_TRAIT_WEAKEN): kazdych HD_WEAKEN_INTERVAL_MS da jednotkam hracu do HD_WEAKEN_RADIUS
    // na HD_WEAKEN_MS o HD_WEAKEN_PCT % mensi poskozeni. Hrdinu neoslabuje. Vic oslabovacu se nescita.
    // Polomer 30 yd: oslabovac bojuje zblizka v prvni rade a strelci hracu stoji 24 az 26 yd za ni;
    // s 15 yd dosahl jen na jednotky zblizka (zkouska 3. 12.).
    static uint32 const HD_WEAKEN_INTERVAL_MS    = 6000;
    static float const  HD_WEAKEN_RADIUS         = 30.0f;
    static uint32 const HD_WEAKEN_PCT            = 30;
    static uint32 const HD_WEAKEN_MS             = 5000;
    // Cripple v podobe pro NPC: seslani, fialovy efekt na oslabene jednotce po celou dobu (kouzlo ma
    // vizual stavu, Curse of Weakness ho nema) a ikona nad jejim ukazatelem zivotu. Aura je neskodny
    // nosic (hd_spells.cpp, HD_VISUAL_AURAS).
    static uint32 const HD_SPELL_ENEMY_WEAKEN    = 11443;
    // Schopnosti minibossu: plosne omraceni (HD_TRAIT_STUN) a plosny vybuch (HD_TRAIT_BLAST) kolem sebe.
    // Varovny kruh se HD_ELITE_CAST_WARN_MS plni na miste, kde miniboss zacal, pak zasahne jednotky
    // a hrdinu v nem (hrdina stihne uhnout). Po omraceni je jednotka i hrdina HD_STUN_GRACE_MS imunni:
    // vlna ma minibossu nekolik a bez toho by jednotky u nich staly omracene skoro porad.
    static uint32 const HD_ELITE_CAST_WARN_MS    = 1200;
    static uint32 const HD_ELITE_STUN_COOLDOWN_MS = 10000;
    static uint32 const HD_ELITE_STUN_MS         = 1000;
    static float const  HD_ELITE_STUN_RADIUS     = 8.0f;
    static uint32 const HD_STUN_GRACE_MS         = 4000;
    static uint32 const HD_ELITE_BLAST_COOLDOWN_MS = 8000;
    static float const  HD_ELITE_BLAST_RADIUS    = 8.0f;
    static uint32 const HD_ELITE_BLAST_PCT       = 60;    // % rany minibosse kazdemu v kruhu
    static uint32 const HD_REGEN_DELAY_MS        = 3000;  // regenerace: bez zasahu tak dlouho
    static uint32 const HD_REGEN_PCT             = 4;     // pak % maximalnich zivotu za sekundu
    static uint32 const HD_ENRAGE_HEALTH_PCT     = 50;    // zurivost pod timto % zivotu
    static uint32 const HD_ENRAGE_SPEED_PCT      = 40;    // + % rychlosti
    static uint32 const HD_ENRAGE_DAMAGE_PCT     = 50;    // + % poskozeni
    static uint32 const HD_ROLE_RESEND_MS        = 4000;  // role nepratel klientum znovu (pozdni prihlaseni)
    // Vizualy vlastnosti: aury jsou neskodne nosice (hero_defense_towers.sql, hd_tmp_visuals),
    // leceni jen SMSG_SPELL_GO.
    static uint32 const HD_SPELL_ENEMY_HEAL      = 2061;  // Flash Heal: lecitel leci
    static uint32 const HD_VISUAL_ENEMY_SHIELD   = 7121;  // Anti-Magic Shield: stit od stitonose
    static uint32 const HD_VISUAL_ENEMY_ENRAGE   = 8599;  // Enrage: zurivost
    static uint32 const HD_VISUAL_ENEMY_REGEN    = 12160; // Rejuvenation: regenerace
    static uint32 const HD_TAUNT_COOLDOWN_MS = 10000;
    // Assassina provokace tanku drzi jen tak dlouho, pak jde zas po hrdinovi (ostatni nepratele dal bijou tank).
    static uint32 const HD_ASSASSIN_TAUNT_MS = 3000;
    // Trinkety Prapor velitele a Kamen strazce: jednotky do teto vzdalenosti od hrdiny.
    static float const  HD_BANNER_RANGE = 15.0f;
    static uint32 const HD_CHARGE_STUN_MS    = 1000;

    // Sud TNT: vybuchne, kdyz je nepritel do abCount yd, zmizi po HD_TNT_LIFE_MS.
    static uint32 const HD_TNT_LIFE_MS = 20000;
    // Plochy (zone): tik poskozeni a aura vezi (aura_*): puls.
    static uint32 const HD_ZONE_TICK_MS = 1000;
    static uint32 const HD_AURA_PULSE_MS = 1000;
    // Kuzel (cone): polovina uhlu ve stupnich je abValue / 2.

    // Uhel do rozsahu 0 az 2 pi. Server odmitne vytvorit NPC s natocenim nad 4 pi
    // (IsValidMapCoord), a soucet natoceni hradu, uhlu areny a otoceni k hradu ho prekroci.
    inline float HdNormalizeAngle(float a)
    {
        float const full = 2.0f * float(M_PI);
        a = std::fmod(a, full);
        return a < 0.0f ? a + full : a;
    }

    class HdGame;
    class HdArena;
}

#endif
