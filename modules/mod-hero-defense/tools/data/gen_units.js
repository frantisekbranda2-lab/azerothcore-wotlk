// Hero Defense: strom jednotek (HERO_DEFENSE_UNITS.md verze 1.12, cast Strom)
//   -> data/sql/db-world/hd_20_jednotky.sql
//
//   node tools/data/gen_units.js
//
// Prevod generatoru z verze 1.12 (tools/units/gen_units.js, stav k changelogu 127) na schema
// AzerothCore. Data linii a vypocty jsou beze zmeny; jine jsou jen sablony NPC na konci (model je
// v creature_template_model, zbrane v creature_equip_template podle cisla NPC a poradi 1).
// Server si soubor nahraje sam pri startu, a znovu pokazde, kdyz se zmeni.
//
// Kazda linie: T1 (zaklad, stavi se kouzlem) -> T2 -> T3 A nebo T3 B. Varianty 0 az 3, cislo
// jednotky 90300 + linie * 10 + varianta. Soubor prepise data hd_tower a hd_tower_ability (linie,
// utoky, schopnosti), modely, jmena, role a staty; sablony NPC jednotek zaklada hd_02_npc.sql.
// Schopnosti (ab) a sloupce utoku jsou popsane v HERO_DEFENSE_TOWERS.md. Texty bez diakritiky
// a bez stredniku (jdou do zprav addonu).
//
// Balanc 20. 11. 2026 (HERO_DEFENSE_BALANCE.md, kapitola 5): poskozeni variant je nastavene podle
// rozpoctu sily na gold (single target i plosne, stejne na vsech urovnich). Po zmene cisel pustit
// node tools/balance/balance.js a podivat se do HERO_DEFENSE_BALANCE_TABLES.md, jestli jednotka
// nevybocuje (DPS na 1 a na 5 nepratel na gold).

'use strict';
const fs = require('fs');
const path = require('path');
const MODULE = path.resolve(__dirname, '..', '..');
const OUT = path.join(MODULE, 'data', 'sql', 'db-world', 'hd_20_jednotky.sql');

const G = 10000; // copper za gold

// Nemrtvi (changelog 75) jsou zadani hodnotami ve hre (jak je ukazuje tabulka jednotek): poskozeni
// se do hd_tower pise vydelene hd_config.unit_damage_pct, server ho pri nacteni zase vynasobi.
// Kdyz se unit_damage_pct zmeni, zmeni se nemrtvi stejne jako ostatni rasy.
const UNIT_DAMAGE_PCT = 65;
const T = v => v ? Math.ceil(v * 100 / UNIT_DAMAGE_PCT) : 0;              // hodnota ve hre -> tabulka
const TD = (min, max) => [T(min), T(max)];
// DPS ve hre a interval -> poskozeni rany v tabulce (+-15 %).
function ug(dps, ms) {
    const avg = dps * ms / 1000;
    return TD(Math.round(avg * 0.85), Math.round(avg * 1.15));
}

// Role: zivoty (% ze zakladu podle ceny), brneni (% mene poskozeni), rychlost pohybu (%).
// armorTier: brneni navic za kazdou uroven vylepseni (T2 +1x, T3 +2x).
const ROLE = {
    tank:   { health: 200, armor: 30, armorTier: 5, speed: 100 },
    melee:  { health: 130, armor: 15, armorTier: 5, speed: 100 },
    ranged: { health: 100, armor: 0,  armorTier: 0, speed: 100 },
    caster: { health: 80,  armor: 0,  armorTier: 0, speed: 100 },
    healer: { health: 100, armor: 0,  armorTier: 0, speed: 100 },
    siege:  { health: 120, armor: 20, armorTier: 5, speed: 80 },
};

// ---- linie ---------------------------------------------------------------------------------
// base: spolecne hodnoty linie (prebiraji vsechny varianty), v: [T1, T2, T3A, T3B]
// display a scale linie = model T1. Varianta muze mit vlastni display (changelog 99: zbroj a barva podle
// jmena a utoku vylepseni); velikost pak roste s urovni jako dosud (T2 +8 %, T3 +16 %), jen kdyz ma varianta
// i scale, plati presne (model jineho typu nez T1: tank s delem, starobyly ochrance, strazce haje).
// Modely jsou vybrane z dat klienta tak, aby je nepouzival zadny nepritel (creature_template 90001-90299).
// Od changelogu 16 (WotLK) ma kazda varianta vlastni display i scale a kde to jde, je to vzhled z TBC nebo
// WotLK (vojaci z Icecrown Citadel, Kirin Tor, Kor'kron, gorlokove, zelezni golemove, frost wyrmove...).
// Vylepseni se od sebe lisi modelem nebo barvou, ne jen velikosti. scale je spoctena z dat klienta tak, aby
// jednotka mela zamyslenou vysku nebo sirku (geometrie modelu x meritko vzhledu v CreatureDisplayInfo);
// u postav (rasy hracu) je to velikost rasy x 1 / 1,08 / 1,16. Vzhled musi mit radek v creature_model_info,
// jinak se jednotka na serveru nevytvori.
// proj (strela), impact (vybuch v miste dopadu) a spell schopnosti jsou cisla kouzel, ze kterych klient
// bere jen vizual. Od changelogu 15 (WotLK) jsou to kde to jde strely z 3.3.5a: kulka, glevy, harpuna, ostep,
// oblehaci strely, Penance, Haunt, Chaos Bolt, Starfall. Vybirat jen kouzla bez radku SpellMissile (strela
// po balisticke draze chce v paketu mireni, ktere server neposila) a u fyzickych jednotek fyzicka (podle
// skoly kouzla jednotka bud hazi, nebo sesila: hd_towerAI::Fire). Rychlost strely je z kouzla
// (HD_SPELL_SPEEDS v hd_spells.cpp a v klientu ji prepisuje).
// equip: zbrane v rukou [hlavni ruka, druha ruka, strelna zbran], cisla predmetu "Monster - ..." z item_template
// (changelog 100). Jednotka jen se strelnou zbrani ji drzi v ruce (HdApplyUnitEquipment v hd_defs.h). Tvorove
// (stroje, medvedi, golemove...) a nemrtvi, murloci a The Venture Co. zbrane nemaji.
// magic: 1 = magicky utok (vsechny utoky a schopnosti linie i jejich vyvolanych jednotek), jinak
// fyzicky. Proti odolnosti vln (hd_wave.armor_pct, resist_pct; HERO_DEFENSE_BALANCE.md). Kazda rasa
// ma 3 magicke linie (vcetne lecitele) a 4 fyzicke.
const LINES = [
    // ---- Human -------------------------------------------------------------------------------
    { line: 0, race: 'Human', role: 'ranged', display: 23077, scale: 1,
      base: { ms: 900, range: 24, proj: 61353 },
      v: [
        { name: 'Puskar', display: 23077, scale: 1, equip: [0, 0, 2552], cost: 10, dmg: [20, 27], desc: 'Strelec: strili na nejblizsiho nepritele.' },
        { name: 'Ostrostrelec', display: 24867, scale: 1.08, equip: [0, 0, 12523], cost: 15, dmg: [51, 66], range: 25, desc: 'Silnejsi strely.' },
        { name: 'Odstrelovac', display: 30528, scale: 0.773, proj: 53351, equip: [0, 0, 13924], cost: 30, dmg: [79, 106], ms: 1500, range: 34, crit: 1, desc: 'Velky dosah a kriticke zasahy (50 % x2, 25 % x3, 10 % x4).' },
        { name: 'Kulometcik', display: 30603, scale: 1.16, equip: [0, 0, 15460], cost: 30, dmg: [29, 39], ms: 450, targets: 2, desc: 'Rychla palba na 2 nepratele najednou.' },
      ] },
    { line: 1, race: 'Human', magic: 1, role: 'healer', display: 24937, scale: 1,
      base: { targets: 0, ms: 1000, range: 0 },
      v: [
        { name: 'Knez', display: 24937, scale: 1, cost: 12, desc: 'Neutoci, leci jednotky kolem sebe.' },
        { name: 'Biskup', display: 30468, scale: 0.72, equip: [2176, 0, 0], cost: 15, desc: 'Silnejsi leceni.' },
        { name: 'Svetice', display: 30467, scale: 0.773, equip: [2176, 12869, 0], cost: 30, desc: 'Leci a aura: jednotky a tvuj hrdina do 15 yd davaji o 15 % vic poskozeni.',
          ab: { ability: 'ally_damage', radius: 15, value: 15 } },
        { name: 'Inkvizitor', display: 24534, scale: 1.055, equip: [12591, 0, 0], cost: 30, targets: 1, dmg: [43, 57], ms: 1200, range: 20, proj: 47666, desc: 'Leci a navic utoci svatym svetlem.' },
      ] },
    { line: 2, race: 'Human', role: 'siege', display: 26528, scale: 5.419,
      base: { ms: 2000, range: 20, proj: 58858, impact: 7035, splash: [5, 50] },
      v: [
        { name: 'Mechano-tank', display: 26528, scale: 5.419, cost: 20, dmg: [30, 40], desc: 'Oblehaci stroj: koule s plosnym poskozenim.' },
        { name: 'Parni tank', display: 953, scale: 0.219, cost: 20, dmg: [60, 80], desc: 'Silnejsi koule.' },
        { name: 'Oblehaci stroj', display: 25292, scale: 0.244, proj: 59464, cost: 35, dmg: [102, 134], range: 36, splash: [6, 60], desc: 'Strili na velkou dalku, vetsi vybuch.' },
        { name: 'Plamenomet', display: 24947, scale: 1.195, proj: 74307, cost: 35, dmg: [78, 101], desc: 'Navic kazdych 6 s ohnivy kuzel: poskozeni a horeni vsem pred sebou.',
          ab: { ability: 'cone', cooldown: 6000, radius: 12, dmg: [56, 73], value: 60, dot: [40, 5000], spell: 9573 } },
      ] },
    { line: 3, race: 'Human', role: 'tank', display: 23364, scale: 1,
      base: { ms: 1500, range: 4, melee: 1 },
      v: [
        { name: 'Kapitan', display: 23364, scale: 1, equip: [1899, 143, 0], cost: 15, dmg: [11, 15], desc: 'Tank zblizka. Kazdych 20 s posle vojaka (zije 20 s).',
          ab: { ability: 'summon', cooldown: 20000, duration: 20000, dmg: [8, 13], count: 1, summon: 90890 } },
        { name: 'Velitel', display: 27672, scale: 1.08, equip: [5305, 143, 0], cost: 15, dmg: [21, 29], desc: 'Silnejsi utoky a vojaci.',
          ab: { ability: 'summon', cooldown: 20000, duration: 20000, dmg: [18, 26], count: 1, summon: 90890 } },
        { name: 'Ochrance', display: 30453, scale: 0.773, equip: [2178, 11041, 0], cost: 30, dmg: [46, 61], armor: 55, desc: 'Vojak se stitem provokuje nepratele.',
          ab: { ability: 'summon', cooldown: 20000, radius: 5, duration: 20000, dmg: [38, 50], value: 5000, count: 1, summon: 90891 } },
        { name: 'General', display: 24348, scale: 0.976, equip: [13160, 0, 0], cost: 30, dmg: [24, 32], desc: 'Kazdych 20 s posle 2 silne vojaky s meci.',
          ab: { ability: 'summon', cooldown: 20000, duration: 20000, dmg: [30, 40], count: 2, summon: 90892 } },
      ] },
    { line: 4, race: 'Human', magic: 1, role: 'caster', display: 28934, scale: 1,
      base: { ms: 1300, range: 20, proj: 421, chain: [1, 5, 70] },
      v: [
        { name: 'Mag boure', display: 28934, scale: 1, equip: [2176, 0, 0], cost: 15, dmg: [27, 36], desc: 'Blesk preskoci na dalsiho nepritele do 5 yd.' },
        { name: 'Arcimag boure', display: 28780, scale: 1.08, equip: [11343, 0, 0], cost: 15, dmg: [42, 57], chain: [2, 5, 70], desc: 'Blesk preskoci na 2 dalsi.' },
        { name: 'Kriticky mag', display: 25166, scale: 1.16, equip: [13050, 0, 0], cost: 30, dmg: [39, 52], chain: [2, 5, 70], crit: 1, desc: 'Kriticke zasahy (50 % x2, 25 % x3, 10 % x4).' },
        { name: 'Bourlivec', display: 30685, scale: 1.16, equip: [14873, 0, 0], cost: 30, dmg: [60, 77], chain: [2, 5, 70], desc: 'Navic kazdych 10 s bourka nad nejvetsi skupinou: 4 s blesky a zpomaleni.',
          ab: { ability: 'zone_dense', cooldown: 10000, radius: 8, duration: 4000, dmg: [12, 16], slow: 30, visual: 10092 } },
      ] },
    { line: 5, race: 'Human', magic: 1, role: 'caster', display: 18052, scale: 1,
      base: { ms: 2000, range: 18, proj: 116, splash: [5, 100], slow: [40, 3000] },
      v: [
        { name: 'Mrazivy mag', display: 18052, scale: 1, equip: [2177, 0, 0], cost: 15, dmg: [10, 15], desc: 'Ledova strela zpomali cil a vse do 5 yd o 40 % na 3 s.' },
        { name: 'Ledovy mag', display: 28935, scale: 1.08, equip: [2177, 0, 0], cost: 15, dmg: [21, 30], desc: 'Silnejsi led.' },
        { name: 'Mrazik', display: 26771, scale: 0.928, equip: [2177, 12869, 0], cost: 30, dmg: [27, 37], desc: 'Navic kazdych 6 s Frost Nova: nepratele do 5 yd zamrznou na 3 s.',
          ab: { ability: 'root_nova', cooldown: 6000, radius: 5, duration: 3000, dmg: [25, 37], spell: 122 } },
        { name: 'Ledova boure', display: 30609, scale: 0.663, equip: [14873, 0, 0], cost: 30, dmg: [29, 39], desc: 'Navic kazdych 8 s ledova plocha: 5 s poskozeni a zpomaleni o 50 %.',
          ab: { ability: 'zone', cooldown: 8000, radius: 6, duration: 5000, dmg: [13, 18], slow: 50, spell: 116 } },
      ] },
    { line: 6, race: 'Human', role: 'melee', display: 23031, scale: 1,
      base: { ms: 1200, range: 4, melee: 1 },
      v: [
        { name: 'Sermir', display: 23031, scale: 1, equip: [1899, 0, 0], cost: 12, dmg: [27, 37], desc: 'Bojovnik zblizka.' },
        { name: 'Mistr mece', display: 24361, scale: 1.08, equip: [5305, 0, 0], cost: 15, dmg: [61, 82], desc: 'Silnejsi utoky.' },
        { name: 'Duelant', display: 30457, scale: 0.773, equip: [5305, 5305, 0], cost: 30, dmg: [58, 79], crit: 1, desc: 'Kriticke zasahy (50 % x2, 25 % x3, 10 % x4).' },
        { name: 'Berserker', display: 30606, scale: 0.923, equip: [4991, 0, 0], cost: 30, dmg: [30, 40], targets: 99, desc: 'Kazdy utok zasahne vsechny nepratele kolem.' },
      ] },
    // ---- Night Elf ---------------------------------------------------------------------------
    { line: 7, race: 'Night Elf', role: 'ranged', display: 23850, scale: 1,
      base: { ms: 900, range: 26, proj: 2643 },
      v: [
        { name: 'Sentinel', display: 23850, scale: 1, equip: [0, 0, 2550], cost: 10, dmg: [20, 27], desc: 'Lucistnice s velkym dosahem.' },
        { name: 'Elitni Sentinel', display: 24363, scale: 1.08, equip: [0, 0, 13147], cost: 15, dmg: [51, 66], desc: 'Silnejsi sipy.' },
        { name: 'Strazkyne mesice', display: 30471, scale: 0.773, proj: 45219, equip: [0, 0, 14105], cost: 30, dmg: [60, 79], desc: 'Kazdy 5. vystrel Starfall: 5 hvezd na nahodne nepratele v dosahu.',
          ab: { ability: 'starfall', dmg: [56, 75], value: 5, count: 5, spell: 50288 } },
        { name: 'Stoparka', display: 24355, scale: 1.16, proj: 29120, equip: [0, 0, 5260], cost: 30, dmg: [87, 114], vuln: [20, 4000], desc: 'Zasazeny nepritel dostava 4 s o 20 % vic poskozeni od vsech.' },
      ] },
    { line: 8, race: 'Night Elf', magic: 1, role: 'healer', display: 10045, scale: 0.999,
      base: { targets: 0, ms: 1000, range: 0 },
      v: [
        { name: 'Wisp', display: 10045, scale: 0.999, cost: 12, desc: 'Neutoci, leci jednotky kolem sebe.' },
        { name: 'Pradavny wisp', display: 16587, scale: 2.318, cost: 15, desc: 'Silnejsi leceni.' },
        { name: 'Mraziva vila', display: 22120, scale: 0.611, cost: 30, desc: 'Leci a aura zpomali nepratele do 10 yd o 40 %.',
          ab: { ability: 'aura_slow', radius: 10, duration: 1500, value: 40, spell: 116 } },
        { name: 'Jedovata dryada', display: 11714, scale: 0.978, cost: 30, desc: 'Leci a aura otravuje nepratele do 10 yd.',
          ab: { ability: 'aura_dot', radius: 10, duration: 3000, dmg: [9, 12], spell: 21067 } },
      ] },
    // Gleva: mene poskozeni nez blesky Human mage (linie 4), ale odrazi se na vic nepratel a skoro bez
    // ztraty (hejna). 16. 11. 2026 (Adam, 6. test): driv 20-26 / 32-42 / 50-66 a 1 az 3 odrazy po 70 %.
    { line: 9, race: 'Night Elf', role: 'ranged', display: 14417, scale: 1,
      base: { ms: 1400, range: 20, proj: 36500, chain: [2, 7, 85] },
      v: [
        { name: 'Lovkyne', display: 14417, scale: 1, equip: [5598, 0, 0], cost: 15, dmg: [19, 25], desc: 'Gleva se odrazi na 2 dalsi nepratele do 7 yd.' },
        { name: 'Lovkyne s glevou', display: 24260, scale: 1.08, equip: [14881, 0, 0], cost: 15, dmg: [31, 42], chain: [3, 7, 85], desc: 'Odraz na 3 dalsi.' },
        { name: 'Dvojita gleva', display: 23849, scale: 0.967, proj: 39635, equip: [14882, 14882, 0], cost: 30, dmg: [63, 84], chain: [5, 8, 80], desc: 'Odraz na 5 dalsich nepratel do 8 yd.' },
        { name: 'Rotujici gleva', display: 24397, scale: 1.16, equip: [17382, 0, 0], cost: 30, dmg: [40, 53], chain: [3, 7, 85], desc: 'Odraz na 3 dalsi a v miste dopadu se 2 s toci gleva a zranuje vse do 3 yd.',
          ab: { ability: 'impact_zone', radius: 3, duration: 2000, dmg: [9, 13], visual: 8989 } },
      ] },
    { line: 10, race: 'Night Elf', magic: 1, role: 'caster', display: 15374, scale: 0.951,
      base: { ms: 1200, range: 22, proj: 8921, dot: [30, 8000, 100, 8921] },
      v: [
        { name: 'Moonkin', display: 15374, scale: 0.951, cost: 15, dmg: [31, 44], desc: 'Moonfire: zasah a horeni (30 % behem 8 s).' },
        { name: 'Moonkin bojovnik', display: 15375, scale: 1.145, cost: 15, dmg: [63, 84], desc: 'Silnejsi Moonfire.' },
        { name: 'Zatmeni', display: 12236, scale: 0.929, cost: 30, dmg: [105, 140], desc: '20 % sance na dalsi Moonfire na jineho nepritele do 10 yd.',
          ab: { ability: 'eclipse', radius: 10, value: 20 } },
        { name: 'Hvezdny dest', display: 12237, scale: 0.929, cost: 30, dmg: [76, 102], desc: 'Kazdy 5. vystrel Starfall: 5 hvezd na nepratele v dosahu.',
          ab: { ability: 'starfall', dmg: [76, 102], value: 5, count: 5, spell: 50288 } },
      ] },
    // Treant nema vojaky jako Kapitan (Human): misto nich o 40 % vic zivotu nez ostatni tanky.
    { line: 11, race: 'Night Elf', role: 'tank', health: 280, display: 864, scale: 0.699,
      base: { ms: 1600, range: 4, melee: 1 },
      v: [
        { name: 'Treant', display: 864, scale: 0.699, cost: 15, dmg: [16, 21], desc: 'Odolny tank zblizka (o 40 % vic zivotu nez jini tanci).' },
        { name: 'Stary treant', display: 9593, scale: 0.641, cost: 15, dmg: [32, 41], desc: 'Silnejsi utoky.' },
        { name: 'Strazce haje', display: 27450, scale: 0.729, cost: 30, dmg: [66, 87], armor: 45, desc: 'Aura: jednotky do 12 yd maji o 15 % vic brneni.',
          ab: { ability: 'ally_armor', radius: 12, value: 15 } },
        { name: 'Jedovaty treant', display: 10621, scale: 0.738, cost: 30, dmg: [28, 36], desc: 'Kazdy zasah zanecha 2 s jedovatou plochu (silny jed).',
          ab: { ability: 'impact_zone', radius: 4, duration: 2000, dmg: [3, 5], dot: [300, 5000], spell: 21067, visual: 12187 } },
      ] },
    { line: 12, race: 'Night Elf', magic: 1, role: 'ranged', display: 12682, scale: 0.597,
      base: { ms: 1200, range: 22, proj: 13748, targets: 2 },
      v: [
        { name: 'Chimera', display: 12682, scale: 0.597, cost: 20, dmg: [27, 36], desc: 'Dve hlavy: strili na 2 nepratele.' },
        { name: 'Dospela chimera', display: 19913, scale: 0.438, cost: 20, dmg: [55, 72], desc: 'Silnejsi strely.' },
        { name: 'Kyselinova chimera', display: 17091, scale: 0.939, cost: 35, dmg: [76, 102], dot: [40, 5000, 100, 21067], desc: 'Kyselina: 40 % zasahu behem 5 s.' },
        { name: 'Bourna chimera', display: 10810, scale: 0.625, cost: 35, dmg: [53, 70], proj: 421, chain: [2, 6, 70], desc: 'Blesky preskoci na 2 dalsi nepratele.' },
      ] },
    { line: 13, race: 'Night Elf', role: 'melee', display: 2281, scale: 1.035,
      base: { ms: 1300, range: 4, melee: 1 },
      v: [
        { name: 'Medvedi druid', display: 2281, scale: 1.035, cost: 12, dmg: [29, 40], desc: 'Bojovnik zblizka.' },
        { name: 'Druid drapu', display: 29414, scale: 1.165, cost: 15, dmg: [66, 89], desc: 'Silnejsi utoky.' },
        { name: 'Zurivy medved', display: 29440, scale: 1.294, cost: 30, dmg: [104, 140], dot: [40, 6000, 100, 0], desc: 'Krvaceni: 40 % zasahu behem 6 s.' },
        { name: 'Druid Cenaria', display: 150, scale: 0.601, cost: 30, dmg: [66, 87], desc: 'Kazdych 30 s vyvola 2 enty (ziji 30 s).',
          ab: { ability: 'summon', cooldown: 30000, duration: 30000, dmg: [46, 64], count: 2, summon: 90894 } },
      ] },
    // ---- Orc ---------------------------------------------------------------------------------
    { line: 14, race: 'Orc', role: 'ranged', display: 4580, scale: 0.833,
      base: { ms: 900, range: 22, proj: 24020 },
      v: [
        { name: 'Vrhac sekyr', display: 4580, scale: 0.833, equip: [2183, 0, 0], cost: 10, dmg: [20, 27], desc: 'Hazi sekery na nejblizsiho nepritele.' },
        { name: 'Berserker vrhac', display: 30739, scale: 1.08, equip: [11762, 0, 0], cost: 15, dmg: [51, 66], desc: 'Silnejsi sekery.' },
        { name: 'Krvavy vrhac', display: 22273, scale: 0.892, equip: [11762, 11762, 0], cost: 30, dmg: [65, 85], ms: 500, desc: 'Velmi rychle hazeni.' },
        { name: 'Jedovaty vrhac', display: 24418, scale: 1.16, equip: [1909, 0, 0], cost: 30, dmg: [77, 102], dot: [50, 16000, 100, 21067], desc: 'Jed (50 % behem 16 s). Otraveny pri smrti vybuchne a jed preskoci do 10 yd.',
          ab: { ability: 'venom', radius: 10, spell: 3339 } },
      ] },
    { line: 15, race: 'Orc', magic: 1, role: 'healer', display: 30479, scale: 0.667,
      base: { targets: 0, ms: 1000, range: 0 },
      v: [
        { name: 'Saman', display: 30479, scale: 0.667, equip: [12629, 13319, 0], cost: 12, desc: 'Neutoci, leci jednotky kolem sebe.' },
        { name: 'Starsi saman', display: 4366, scale: 1.08, equip: [5303, 0, 0], cost: 15, desc: 'Silnejsi leceni.' },
        { name: 'Saman zeme', display: 30481, scale: 0.773, equip: [13337, 0, 0], cost: 30, desc: 'Leci a aura zpomali nepratele do 10 yd o 50 %.',
          ab: { ability: 'aura_slow', radius: 10, duration: 1500, value: 50 } },
        { name: 'Saman krve', display: 4527, scale: 0.967, equip: [12183, 0, 0], cost: 30, desc: 'Leci a kazdych 20 s Bloodlust: vsechny utocici jednotky do 15 yd utoci o 30 % rychleji 10 s.',
          ab: { ability: 'ally_haste', cooldown: 20000, radius: 15, duration: 10000, value: 30, spell: 6742 } },
      ] },
    { line: 16, race: 'Orc', role: 'siege', display: 5747, scale: 0.698,
      base: { ms: 2000, range: 22, proj: 55818, impact: 7035, splash: [5, 50] },
      v: [
        { name: 'Golem', display: 5747, scale: 0.698, cost: 20, dmg: [30, 40], desc: 'Hazi balvany s plosnym poskozenim.' },
        { name: 'Tezky golem', display: 26128, scale: 1.025, cost: 20, dmg: [60, 80], desc: 'Silnejsi balvany.' },
        { name: 'Lavovy golem', display: 8179, scale: 0.683, proj: 59464, cost: 35, dmg: [79, 104], desc: 'V miste dopadu 3 s horici lava.',
          ab: { ability: 'impact_zone', radius: 4, duration: 3000, dmg: [8, 10], spell: 133 } },
        { name: 'Rozbijec', display: 26134, scale: 1.177, cost: 35, dmg: [81, 106], desc: 'Kazdych 10 s sud TNT pod nejblizsiho nepritele: velky vybuch a omraceni.',
          ab: { ability: 'tnt', cooldown: 10000, radius: 6, duration: 3000, dmg: [152, 202], value: 2000, count: 2, summon: 90898, spell: 4064 } },
      ] },
    { line: 17, race: 'Orc', magic: 1, role: 'caster', display: 6039, scale: 1,
      base: { ms: 1100, range: 22, proj: 686, vuln: [15, 4000] },
      v: [
        { name: 'Temny mag', display: 6039, scale: 1, equip: [1908, 0, 0], cost: 15, dmg: [31, 39], desc: 'Stinove strely: zasazeny dostava 4 s o 15 % vic poskozeni.' },
        { name: 'Mag stinu', display: 17145, scale: 0.9, equip: [2559, 0, 0], cost: 15, dmg: [59, 81], desc: 'Silnejsi strely.' },
        { name: 'Mag smrti', display: 30534, scale: 0.773, proj: 6789, equip: [12937, 0, 0], cost: 30, dmg: [89, 116], desc: 'Aura: nepratele do 10 yd dostavaji o 15 % vic poskozeni.',
          ab: { ability: 'aura_vuln', radius: 10, duration: 1500, value: 15 } },
        { name: 'Pan duchu', display: 16628, scale: 0.829, proj: 48181, equip: [0, 0, 13292], cost: 30, dmg: [42, 56], ms: 500, desc: 'Paprsek: kazdou sekundu na stejnem cili +10 % poskozeni.',
          ab: { ability: 'beam', value: 10 } },
      ] },
    { line: 18, race: 'Orc', role: 'melee', display: 23007, scale: 1,
      base: { ms: 1300, range: 4, melee: 1 },
      v: [
        { name: 'Grunt', display: 23007, scale: 1, equip: [5289, 0, 0], cost: 12, dmg: [29, 40], desc: 'Bojovnik zblizka.' },
        { name: 'Blademaster', display: 18545, scale: 0.771, equip: [3366, 0, 0], cost: 15, dmg: [66, 89], desc: 'Silnejsi utoky.' },
        { name: 'Mistr cepele', display: 17452, scale: 0.967, equip: [12338, 0, 0], cost: 30, dmg: [63, 85], crit: 1, desc: 'Kriticke zasahy (50 % x2, 25 % x3, 10 % x4).' },
        { name: 'Krvavy berserker', display: 30750, scale: 1.16, equip: [18419, 0, 0], cost: 30, dmg: [69, 93], ms: 800, dot: [30, 5000, 100, 0], desc: 'Rychle utoky a krvaceni (30 % behem 5 s).' },
      ] },
    { line: 19, race: 'Orc', role: 'tank', display: 7115, scale: 1,
      base: { ms: 1500, range: 5, melee: 1 },
      v: [
        { name: 'Tauren', display: 7115, scale: 1, equip: [12754, 0, 0], cost: 15, dmg: [20, 27], desc: 'Tank zblizka.' },
        { name: 'Tauren valecnik', display: 23123, scale: 1.08, equip: [3433, 0, 0], cost: 15, dmg: [40, 53], desc: 'Silnejsi utoky.' },
        { name: 'Nacelnik', display: 4307, scale: 0.967, equip: [14084, 0, 0], cost: 30, dmg: [85, 111], armor: 55, desc: 'Silne brneni.' },
        { name: 'Nicitel', display: 30745, scale: 0.773, equip: [14818, 0, 0], cost: 30, dmg: [40, 52], targets: 99, desc: 'Kazdy uder zasahne vsechny nepratele kolem.' },
      ] },
    { line: 20, race: 'Orc', magic: 1, role: 'ranged', display: 6851, scale: 0.698, speed: 120,
      base: { ms: 1000, range: 22, proj: 6917, dot: [30, 8000, 100, 6917] },
      v: [
        { name: 'Wind Rider', display: 6851, scale: 0.698, cost: 15, dmg: [26, 34], desc: 'Rychly jezdec: jedova zihadla (30 % behem 8 s).' },
        { name: 'Elitni jezdec', display: 24044, scale: 0.756, cost: 15, dmg: [52, 67], desc: 'Silnejsi zihadla.' },
        { name: 'Bourny jezdec', display: 24045, scale: 0.813, cost: 30, dmg: [67, 87], proj: 421, dot: [0, 0, 100, 0], chain: [2, 6, 70], desc: 'Blesky preskoci na 2 dalsi nepratele.' },
        { name: 'Jedovy jezdec', display: 17675, scale: 0.813, cost: 30, dmg: [62, 80], desc: 'Kazdych 7 s jedovy vir: 5 s poskozeni a jed.',
          ab: { ability: 'zone', cooldown: 7000, radius: 4, duration: 5000, dmg: [18, 25], dot: [40, 8000], spell: 6917, visual: 6982 } },
      ] },
    // ---- Undead (changelog 75, navrh Adam; HERO_DEFENSE_UNITS.md) ------------------------------
    // Zivoty (hp), poskozeni (ug: DPS ve hre) a vlastnosti jsou hodnoty ve hre. ex = vlastnosti
    // varianty (hd_unit_stats), display a scale = vlastni model varianty. Scale je presna velikost
    // modelu (OBJECT_FIELD_SCALE_X): klient Benilla ji nenasobi CreatureDisplayInfo.scale, takze modely
    // bossu (Patchwerk, Stalagg) jsou ve skutecnosti mensi, nez kdyz je pouziva boss.
    { line: 21, race: 'Undead', role: 'melee', display: 200, scale: 1.115,
      base: { ms: 1300, range: 4, melee: 1 },
      v: [
        { name: 'Skeletal Warrior', display: 200, scale: 1.115, cost: 10, hp: 90, armor: 0, dmg: ug(12, 1300), ex: { revive: 2000 }, desc: 'Kostlivec zblizka. Skeletal resurrection: 2 s po padu vstane s plnymi zivoty (jednou za vlnu).' },
        { name: 'Skeletal Reaver', display: 26851, scale: 0.928, cost: 15, hp: 150, armor: 10, dmg: ug(14, 1300), ex: { revive: 2000, cleave: [3, 50, 5] }, desc: 'Skeletal resurrection. Cleave: 50 % poskozeni dalsim 3 nepratelum kolem cile.' },
        { name: 'Skeletal Commander', display: 30810, scale: 0.344, cost: 25, hp: 480, armor: 20, targets: 0, dmg: [0, 0], desc: 'Bez utoku. Aura zurivosti: jednotky a hrdina do 15 yd davaji o 15 % vic poskozeni. Aura regenerace: 3 HP za sekundu. Nestackuji se.',
          ab: { ability: 'command', radius: 15, value: 15, count: 3 } },
        { name: 'Skeletal Berserker', display: 9784, scale: 1.213, cost: 30, hp: 315, armor: 20, dmg: ug(26, 1300),
          ex: { revive: 2000, cleave: [3, 50, 5], enrage: [10, 20, 30, 5000, 5000] }, desc: 'Skeletal resurrection a Cleave. Enrage: 10 % sance pri utoku na +20 % poskozeni a +30 % rychlosti utoku na 5 s.' },
      ] },
    { line: 22, race: 'Undead', magic: 1, role: 'caster', display: 10427, scale: 1,
      base: { ms: 1500, range: 22, proj: 686 },
      v: [
        { name: 'Necromancer', display: 10427, scale: 1, cost: 15, hp: 100, armor: 0, dmg: ug(11.5, 1500),
          desc: 'Kouzelnik: stinove strely. Kazdych 20 s vyvola kosteneho strelce (20 s, 60 HP).',
          ab: { ability: 'summon', cooldown: 20000, duration: 20000, dmg: TD(18, 23), count: 1, summon: 90895, health: 60 } },
        { name: 'Elite Necromancer', display: 23276, scale: 0.818, cost: 20, hp: 210, armor: 0, dmg: ug(27, 1500),
          desc: 'Silnejsi strely, kazdych 20 s vyvola 2 kostene strelce.',
          ab: { ability: 'summon', cooldown: 20000, duration: 20000, dmg: TD(22, 27), count: 2, summon: 90895, health: 80 } },
        { name: "Gul'dan", display: 6048, scale: 1.098, proj: 50796, cost: 35, hp: 410, armor: 0, dmg: ug(24, 1500),
          desc: 'Kazdych 30 s vyvola Infernala (30 s, 300 HP, brneni 10 %): pali nepratele kolem 22 HP za sekundu.',
          ab: { ability: 'summon', cooldown: 30000, duration: 30000, radius: 6, value: 22, dmg: TD(21, 27), count: 1, summon: 90896, health: 300, armor: 10 } },
        { name: "Kel'Thuzad", display: 15945, scale: 0.261, cost: 30, hp: 380, armor: 0, dmg: ug(25, 1500), proj: 116,
          desc: 'Raise dead: kazdych 30 s ozivi nejsilnejsi padlou jednotku do 30 yd s polovinou zivotu (ne vyvolanou).',
          ab: { ability: 'raise_dead', cooldown: 30000, radius: 30, value: 50 } },
      ] },
    { line: 23, race: 'Undead', magic: 1, role: 'ranged', display: 8782, scale: 0.822, speed: 110,
      base: { ms: 1600, range: 22, proj: 48181 },
      v: [
        { name: 'Banshee', display: 8782, scale: 0.822, cost: 20, hp: 160, armor: 0, dmg: ug(23, 1600), ex: { coil: [15, 1, 115, 115] },
          desc: 'Death Coil: 15 % sance pri utoku na 115 neredukovatelneho poskozeni nahodnemu nepriteli v dosahu.' },
        { name: 'Elite Banshee', display: 10698, scale: 0.775, cost: 25, hp: 335, armor: 0, dmg: ug(48, 1600), ex: { coil: [15, 2, 160, 160] },
          desc: 'Death Coil: 160 neredukovatelneho poskozeni 2 nahodnym nepratelum.' },
        { name: 'Cursed Spirit', display: 22701, scale: 0.929, cost: 40, hp: 615, armor: 0, dmg: ug(70, 1600),
          desc: 'Kazdych 8 s kletba na nejvetsi skupinu (8 yd): prokleti nepratele 8 s minou utok s 30 % sanci.',
          ab: { ability: 'curse', cooldown: 8000, radius: 8, duration: 8000, value: 30, spell: 5884 } },
        { name: 'Vengeful Spirit', display: 26404, scale: 0.838, cost: 45, hp: 650, armor: 0, dmg: ug(50, 1600),
          desc: 'Kazdych 9 s 3 strely na nahodne nepratele v dosahu: 250 poskozeni a omraceni na 3 s (boss bez omraceni).',
          ab: { ability: 'missiles', cooldown: 9000, count: 3, dmg: TD(250, 250), duration: 3000, spell: 7268 } },
      ] },
    { line: 24, race: 'Undead', role: 'tank', display: 7858, scale: 0.693, speed: 90,
      base: { ms: 1600, range: 5, melee: 1 },
      v: [
        { name: 'Abomination', display: 7858, scale: 0.693, cost: 30, hp: 460, armor: 20, dmg: ug(19.5, 1600), ex: { explode: [140, 140, 5] },
          desc: 'Tank. Flesh explosion: pri padu 140 poskozeni nepratelum do 5 yd.' },
        { name: 'Huge Abomination', display: 24812, scale: 1.326, cost: 30, hp: 880, armor: 30, dmg: ug(38, 1600), ex: { explode: [280, 280, 7] },
          desc: 'Huge flesh explosion: pri padu 280 poskozeni do 7 yd.' },
        { name: 'Massive Abomination', display: 16174, scale: 0.381, cost: 60, hp: 1720, armor: 35, dmg: ug(52, 1600), ex: { explode: [420, 420, 7] },
          desc: 'Massive flesh explosion: pri padu 420 poskozeni do 7 yd.' },
        { name: 'Rotting Abomination', display: 10612, scale: 0.881, cost: 70, hp: 1860, armor: 35, dmg: ug(38, 1600),
          desc: 'Rot: 25 neredukovatelneho poskozeni za sekundu nepratelum do 5 yd (nestackuje se).',
          ab: { ability: 'rot', radius: 5, dmg: TD(25, 25), spell: 12188 } },
      ] },
    { line: 25, race: 'Undead', role: 'siege', display: 15297, scale: 0.401,
      base: { ms: 2500, range: 26, proj: 59761, splash: [5, 50] },
      v: [
        { name: 'Flesh Hurler', display: 15297, scale: 0.401, cost: 25, hp: 235, armor: 10, dmg: ug(14, 2500),
          desc: 'Oblehaci: obr ze sesitych tel hazi maso s plosnym poskozenim (50 % do 5 yd).' },
        { name: 'Flesh Giant', display: 16035, scale: 0.334, cost: 25, hp: 445, armor: 10, dmg: ug(28, 2500),
          desc: 'Silnejsi zasahy.' },
        { name: 'Rotting Flesh Giant', display: 16173, scale: 0.576, cost: 45, hp: 820, armor: 10, dmg: ug(46, 2500), splash: [6, 60], ex: { dmgType: 3 },
          desc: 'Neredukovatelne poskozeni (ignoruje brneni i odolnost), splash 60 % do 6 yd.' },
        { name: 'Burning Flesh Titan', display: 16137, scale: 0.411, cost: 45, hp: 820, armor: 10, dmg: ug(29, 2500), splash: [6, 60], proj: 11366, ex: { dmgType: 2 }, desc: 'Magicke poskozeni, splash 60 % do 6 yd. Kazdy dopad necha 2 s horici zem (stackuje se).',
          ab: { ability: 'impact_zone', radius: 6, duration: 2000, dmg: TD(11, 14), spell: 133 } },
      ] },
    { line: 26, race: 'Undead', magic: 1, role: 'healer', display: 1584, scale: 1,
      base: { ms: 1000, range: 0, targets: 0 },
      v: [
        { name: 'Dark Priest', display: 1584, scale: 1, cost: 10, hp: 90, armor: 0,
          desc: 'Leci nejvic zranenou jednotku nebo hrdinu (25 HP kazde 2,5 s, 15 yd).' },
        { name: 'Elite Dark Priest', display: 1948, scale: 1.05, cost: 12, hp: 175, armor: 0,
          desc: 'Greater heal: 40 HP.' },
        { name: 'Dark Cleric', display: 1579, scale: 1.1, cost: 25, hp: 350, armor: 0,
          desc: 'Chain heal: 50 HP nejvic zranenemu a dalsim 3 (odraz do 8 yd).',
          ab: { ability: 'chain_heal', radius: 8, value: 50, count: 4 } },
        { name: 'Undead Bishop', display: 24500, scale: 0.733, cost: 25, hp: 350, armor: 0, ex: { heal: [40, 1] },
          desc: 'Leci 40 HP. Aura: jednotky a hrdina do 15 yd si vyleci 20 % zpusobeneho poskozeni.',
          ab: { ability: 'lifesteal', radius: 15, value: 20 } },
      ] },
    // Ultimatni linie: drahy, ale silny uz od T1 (pozdni hra).
    { line: 27, race: 'Undead', magic: 1, role: 'ranged', display: 25750, scale: 1.245, speed: 110,
      base: { ms: 2000, range: 24, proj: 116, splash: [5, 50], slow: [30, 3000] },
      v: [
        { name: 'Young Frost Wyrm', display: 25750, scale: 1.245, cost: 100, hp: 720, armor: 10, dmg: ug(57, 2000), ex: { attackSlow: 15 },
          desc: 'Ultimatni jednotka. Mraziva strela, splash 50 % do 5 yd, zpomali pohyb o 30 % a utok o 15 %.' },
        { name: 'Frost Wyrm', display: 21018, scale: 0.172, cost: 100, hp: 1420, armor: 20, dmg: ug(101, 2000), splash: [7, 60], slow: [40, 3000], ex: { attackSlow: 20 }, desc: 'Splash 60 % do 7 yd, zpomali pohyb o 40 % a utok o 20 %.' },
        { name: 'Dark Frost Wyrm', display: 27652, scale: 0.373, cost: 150, hp: 2470, armor: 25, dmg: ug(172, 2000), splash: [7, 60], slow: [40, 3000],
          ex: { attackSlow: 20, dmgType: 3 },
          desc: 'Neredukovatelne poskozeni i splash (ignoruje brneni i odolnost).' },
        { name: 'Chilling Frost Wyrm', display: 16033, scale: 0.19, cost: 150, hp: 2470, armor: 25, dmg: ug(154, 2000), splash: [7, 60], slow: [40, 3000],
          ex: { attackSlow: 20, freeze: [15, 7, 2500] },
          desc: 'Nova: 15 % sance zmrazit vsechny do 7 yd na 2,5 s (boss ne).' },
      ] },
    // ---- Murlok (changelog 87; HERO_DEFENSE_UNITS.md) -------------------------------------------
    // Styl: site (nepritel se nehne z mista), zpomalovaci jedy a male plosne poskozeni. Levne linie jsou
    // murloci, drahe nagy. Zadani jako nemrtvi: zivoty (hp) a DPS (ug) jsou hodnoty ve hre, kazda
    // varianta ma vlastni model, jiny nez nepratele vln (display 617 Murloc, 6747 Naga, 6749 Naga
    // Priestess, 11264 Naga Shieldbearer).
    // Na jeden cil davaji asi 60 % toho co Human, zato skoro kazdy utok zasahne i okoli.
    { line: 28, race: 'Murlok', role: 'ranged', display: 1994, scale: 1.013,
      base: { ms: 1500, range: 22, proj: 54617 },
      v: [
        { name: 'Sitar', display: 1994, scale: 1.013, cost: 8, hp: 75, dmg: ug(5.8, 1500),
          desc: 'Kazdych 20 s hodi sit: cil a 6 dalsich do 5 yd se 4 s nehnou a bijou jen toho, kdo je na dosah.',
          ab: { ability: 'net', cooldown: 20000, radius: 5, duration: 4000, count: 6, spell: 6533 } },
        { name: 'Lovec', display: 1762, scale: 1.321, cost: 12, hp: 160, dmg: ug(17, 1500),
          desc: 'Sit kazdych 18 s na 4,5 s (cil a 6 dalsich do 5 yd).',
          ab: { ability: 'net', cooldown: 18000, radius: 5, duration: 4500, count: 6, spell: 6533 } },
        { name: 'Lovec do siti', display: 391, scale: 0.738, cost: 25, hp: 335, dmg: ug(35, 1500),
          desc: 'Velka sit kazdych 15 s na 5 s: cil a 10 dalsich do 6 yd.',
          ab: { ability: 'net', cooldown: 15000, radius: 6, duration: 5000, count: 10, spell: 6533 } },
        { name: 'Ostnata sit', display: 3617, scale: 1.135, cost: 25, hp: 335, dmg: ug(29, 1500),
          desc: 'Sit kazdych 15 s na 4,5 s (cil a 6 dalsich). Chyceni krvaceji a dostavaji o 20 % vic poskozeni.',
          ab: { ability: 'net', cooldown: 15000, radius: 5, duration: 4500, count: 6, value: 20, dmg: TD(39, 54), spell: 6533 } },
      ] },
    { line: 29, race: 'Murlok', magic: 1, role: 'healer', display: 1079, scale: 0.777,
      base: { targets: 0, ms: 1000, range: 0 },
      v: [
        { name: 'Vestec', display: 1079, scale: 0.777, cost: 8, hp: 75, desc: 'Neutoci, leci jednotky kolem sebe.' },
        { name: 'Starsi vestec', display: 4920, scale: 0.88, cost: 12, hp: 160, desc: 'Silnejsi leceni.' },
        { name: 'Prilivovy vestec', display: 25016, scale: 1.166, cost: 25, hp: 335,
          desc: 'Leci a aura zpomali nepratele do 8 yd o 25 %.',
          ab: { ability: 'aura_slow', radius: 8, duration: 1500, value: 25, spell: 116 } },
        { name: 'Vestec hlubin', display: 25157, scale: 1.166, cost: 25, hp: 335,
          desc: 'Retezove leceni: 40 HP nejvic zranenemu a dalsim 2 (odraz do 8 yd).',
          ab: { ability: 'chain_heal', radius: 8, value: 40, count: 3 } },
      ] },
    { line: 30, race: 'Murlok', role: 'melee', display: 983, scale: 1.165,
      base: { ms: 1000, range: 4, melee: 1, slow: [20, 3000], dot: [30, 3000, 100, 6917] },
      v: [
        { name: 'Jedovatec', display: 983, scale: 1.165, cost: 8, hp: 100, dmg: ug(3.1, 1000), ex: { cleave: [2, 40, 4] },
          desc: 'Jed: zpomali o 20 % na 3 s a 30 % zasahu behem 3 s. Rana zasahne i 2 dalsi vedle cile za 40 %.' },
        { name: 'Plizivec', display: 346, scale: 1.321, cost: 12, hp: 210, dmg: ug(9.5, 1000), ex: { cleave: [2, 40, 4] },
          desc: 'Silnejsi jed a rany.' },
        { name: 'Paralyzer', display: 1755, scale: 1.64, cost: 25, hp: 435, dmg: ug(18.5, 1000), slow: [40, 3000], ex: { cleave: [2, 40, 4], attackSlow: 20 }, desc: 'Paralyzujici jed: zpomali o 40 % a otraveny utoci o 20 % pomaleji.' },
        { name: 'Morovy plizivec', display: 23318, scale: 0.816, cost: 25, hp: 435, dmg: ug(10.5, 1000), ex: { cleave: [2, 40, 4] },
          desc: 'Jedovy oblak: nepratele do 6 yd kolem nej jsou otraveni.',
          ab: { ability: 'aura_dot', radius: 6, duration: 3000, dmg: TD(5, 7), spell: 21067 } },
      ] },
    { line: 31, race: 'Murlok', role: 'ranged', display: 1995, scale: 0.777,
      base: { ms: 1300, range: 22, proj: 59633, splash: [3, 40] },
      v: [
        { name: 'Harpunar', display: 1995, scale: 0.777, cost: 10, hp: 90, dmg: ug(9, 1300),
          desc: 'Harpuna zrani i okoli: 40 % vsem do 3 yd od cile.' },
        { name: 'Stary harpunar', display: 478, scale: 0.755, cost: 15, hp: 195, dmg: ug(23, 1300), desc: 'Silnejsi harpuna.' },
        { name: 'Trojzubec', display: 1305, scale: 1.135, cost: 30, hp: 405, dmg: ug(35, 1300), chain: [2, 6, 70],
          desc: 'Trojzubec preskoci na 2 dalsi nepratele (70 %).' },
        { name: 'Lovec prilivu', display: 23322, scale: 0.816, cost: 30, hp: 405, dmg: ug(25, 1300), splash: [5, 60], slow: [20, 2000],
          desc: 'Vetsi vybuch (60 % do 5 yd) a zpomaleni o 20 % na 2 s.' },
      ] },
    { line: 32, race: 'Murlok', magic: 1, role: 'caster', display: 5293, scale: 0.583,
      base: { ms: 1800, range: 20, proj: 116, splash: [4, 60], slow: [25, 2000] },
      v: [
        { name: 'Privolavac prilivu', display: 5293, scale: 0.583, cost: 12, hp: 85, dmg: ug(6.5, 1800),
          desc: 'Vodni strela: 60 % vsem do 4 yd a zpomaleni o 25 % na 2 s.' },
        { name: 'Prilivovy saman', display: 3615, scale: 1.101, cost: 15, hp: 165, dmg: ug(14.5, 1800), desc: 'Silnejsi vodni strela.' },
        { name: 'Vodni smrst', display: 188, scale: 1.342, cost: 30, hp: 335, dmg: ug(19, 1800),
          desc: 'Navic kazdych 8 s vir: 5 s poskozeni a zpomaleni o 40 % do 5 yd.',
          ab: { ability: 'zone', cooldown: 8000, radius: 5, duration: 5000, dmg: TD(7, 9), slow: 40, spell: 116, visual: 6982 } },
        { name: 'Bourny privolavac', display: 23323, scale: 0.816, cost: 30, hp: 335, dmg: ug(43, 1800), proj: 421, splash: [0, 0], slow: [0, 0],
          chain: [3, 6, 70], desc: 'Blesk preskoci na 3 dalsi nepratele (70 %).' },
      ] },
    { line: 33, race: 'Murlok', role: 'tank', display: 4762, scale: 0.91,
      base: { ms: 1600, range: 5, melee: 1 },
      v: [
        { name: 'Naga Myrmidon', display: 4762, scale: 0.91, cost: 25, hp: 390, dmg: ug(9.5, 1600), ex: { cleave: [2, 50, 5] },
          desc: 'Tank. Rana zasahne i 2 dalsi nepratele vedle cile za 50 %.' },
        { name: 'Naga bojovnik', display: 4763, scale: 1.015, cost: 25, hp: 740, dmg: ug(19, 1600), ex: { cleave: [2, 50, 5] },
          desc: 'Vic zivotu a silnejsi rany.' },
        { name: 'Hadi straz', display: 17581, scale: 0.792, cost: 50, hp: 1440, dmg: ug(37, 1600), ex: { cleave: [2, 50, 5], attackSlow: 25 },
          desc: 'Zasazeni nepratele utoci o 25 % pomaleji.' },
        { name: 'Britvoocas', display: 21251, scale: 0.986, cost: 50, hp: 1440, dmg: ug(26, 1600), dot: [30, 5000, 100, 0], ex: { cleave: [4, 60, 6] },
          desc: 'Rana zasahne i 4 dalsi nepratele za 60 % a krvaceni (30 % behem 5 s).' },
      ] },
    { line: 34, race: 'Murlok', magic: 1, role: 'caster', display: 4972, scale: 0.981,
      base: { ms: 2000, range: 22, proj: 116, splash: [5, 60], slow: [30, 3000] },
      v: [
        { name: 'Naga Sirena', display: 4972, scale: 0.981, cost: 30, hp: 185, dmg: ug(13.5, 2000),
          desc: 'Ledova strela: 60 % vsem do 5 yd a zpomaleni o 30 % na 3 s.' },
        { name: 'Naga carodejka', display: 4973, scale: 1.086, cost: 30, hp: 350, dmg: ug(27, 2000), desc: 'Silnejsi ledova strela.' },
        { name: 'Morska carodejnice', display: 17582, scale: 0.721, cost: 60, hp: 690, dmg: ug(63, 2000), proj: 8435, targets: 3, splash: [0, 0], slow: [20, 2000], desc: 'Rozvetveny blesk na 3 nepratele najednou, zpomali o 20 % na 2 s.' },
        { name: 'Sirena hlubin', display: 4982, scale: 1.036, cost: 60, hp: 690, dmg: ug(40, 2000),
          desc: 'Navic kazdych 8 s vir na nejvetsi shluk: 5 s poskozeni a zpomaleni o 60 % do 6 yd.',
          ab: { ability: 'zone_dense', cooldown: 8000, radius: 6, duration: 5000, dmg: TD(9, 12), slow: 60, spell: 116, visual: 6982 } },
      ] },
    // ---- The Venture Co. (changelog 92; HERO_DEFENSE_UNITS.md) -------------------------------
    // Skreti najemnici: 6 jednotek se pri kazdem vyberu rasy vylosuje z linii ostatnich ras (server,
    // SetBuildRace), vlastni je jen tahle linie. Skreti trhac (goblin shredder): drahy a odolny tank,
    // pila zasahne i nepratele kolem cile a zpusobi krvaceni (DoT s kouzlem Rend Flesh 3147, debuff je
    // videt na neprateli). Modely jsou jine barvy trhace nez boss vlny 20 (display 1269).
    { line: 35, race: 'The Venture Co.', role: 'tank', display: 11912, scale: 0.497, speed: 90,
      base: { ms: 1800, range: 5, melee: 1, dot: [40, 6000, 100, 3147] },
      v: [
        { name: 'Skreti trhac', display: 11912, scale: 0.497, cost: 50, hp: 740, dmg: ug(15, 1800), ex: { cleave: [3, 50, 6] },
          desc: 'Drahy a odolny stroj. Pila zasahne i 3 dalsi nepratele kolem cile za 50 % a zpusobi krvaceni (40 % zasahu behem 6 s).' },
        { name: 'Tezky trhac', display: 26559, scale: 0.414, cost: 50, hp: 1440, dmg: ug(30, 1800), ex: { cleave: [3, 50, 6] },
          desc: 'Vic zivotu a silnejsi pila.' },
        { name: 'Tezebni stroj', display: 5299, scale: 0.732, cost: 80, hp: 2560, dmg: ug(40, 1800), ex: { cleave: [5, 70, 7] },
          desc: 'Velka pila: zasahne i 5 dalsich nepratel za 70 %.' },
        { name: 'Krvava pila', display: 26558, scale: 0.476, cost: 80, hp: 1535, dmg: ug(45, 1800), dot: [80, 6000, 100, 3147], ex: { cleave: [3, 50, 6] }, desc: 'Hluboke rany: krvaceni 80 % zasahu behem 6 s.' },
      ] },
];
// Wisp a Wind Rider rychlejsi, siege pomalejsi (ROLE.speed), linie muze prepsat.
LINES.find(l => l.line === 8).speed = 120;

// ---- vystup --------------------------------------------------------------------------------
const q = s => "'" + String(s).replace(/'/g, "''") + "'";
for (const l of LINES)
    for (const v of l.v)
        if (/[^\x20-\x7e]/.test(v.name + v.desc) || /;/.test(v.name + v.desc))
            throw new Error(`diakritika nebo strednik: ${v.name}`);

// Brneni varianty: role + za kazdou uroven (T2 1x, T3 2x), varianta muze prepsat (Ochrance...).
function armorOf(l, v0, i) {
    const role = ROLE[l.role];
    if (v0.armor !== undefined)
        return v0.armor;
    return role.armor + role.armorTier * (i === 0 ? 0 : i === 1 ? 1 : 2);
}
// Popis: brneni na konec, at ho hrac vidi v panelu.
function descOf(l, v0, i) {
    const armor = armorOf(l, v0, i);
    return armor ? `${v0.desc} Brneni ${armor} %.` : v0.desc;
}

const towerRows = [], abilityRows = [], statRows = [], roleRows = [], modelRows = [], variantModelRows = [], equipRows = [];
for (const l of LINES) {
    const role = ROLE[l.role];
    l.v.forEach((v0, i) => {
        const v = Object.assign({}, l.base, v0);
        const entry = 90300 + l.line * 10 + i;
        const parent = i === 0 ? 0 : i === 1 ? entry - 1 : 90300 + l.line * 10 + 1;
        const dmg = v.dmg || [0, 0];
        const targets = v.targets === undefined ? 1 : v.targets;
        const splash = v.splash || [0, 0], chain = v.chain || [0, 0, 0];
        const dot = v.dot || [0, 0, 100, 0], slow = v.slow || [0, 0], vuln = v.vuln || [0, 0];
        towerRows.push(`    (${entry}, ${l.line}, ${parent}, ${q(v.name)}, ${v.cost * G}, ${dmg[0]}, ${dmg[1]}, ${v.ms}, ${v.range}, ${targets}, ${v.proj || 0}, ` +
            `${splash[0]}, ${splash[1]}, ${chain[0]}, ${chain[1]}, ${chain[2]}, ${dot[0]}, ${dot[1]}, ${dot[2]}, ${dot[3]}, ${slow[0]}, ${slow[1]}, ` +
            `${vuln[0]}, ${vuln[1]}, ${v.crit || 0}, ${v.melee || 0}, ${v.impact || 0}, ${q(descOf(l, v0, i))})`);
        if (v0.ab) {
            const a = v0.ab, ad = a.dmg || [0, 0], adot = a.dot || [0, 0];
            abilityRows.push(`    (${entry}, ${q(a.ability)}, ${a.cooldown || 0}, ${a.radius || 0}, ${a.duration || 0}, ${ad[0]}, ${ad[1]}, ` +
                `${a.value || 0}, ${a.count || 0}, ${adot[0]}, ${adot[1]}, ${a.slow || 0}, ${a.summon || 0}, ${a.spell || 0}, ${a.visual || 0}, ` +
                `${a.health || 0}, ${a.armor || 0})  -- ${v.name}`);
        }
        // Vlastnosti varianty (nemrtvi): zivoty, typ poskozeni, leceni a vlastnosti utoku.
        const ex = v0.ex || {};
        const heal = ex.heal || [0, 0], cleave = ex.cleave || [0, 0, 0], enrage = ex.enrage || [0, 0, 0, 0, 0];
        const coil = ex.coil || [0, 0, 0, 0], explode = ex.explode || [0, 0, 0], freeze = ex.freeze || [0, 0, 0];
        statRows.push(`    (${entry}, ${armorOf(l, v0, i)}, ${l.speed || role.speed}, ${v0.hp || 0}, ${ex.dmgType || 0}, ` +
            `${heal[0]}, ${heal[1]}, ${ex.revive || 0}, ${cleave[0]}, ${cleave[1]}, ${cleave[2]}, ${enrage.join(', ')}, ` +
            `${coil[0]}, ${coil[1]}, ${T(coil[2])}, ${T(coil[3])}, ${T(explode[0])}, ${T(explode[1])}, ${explode[2]}, ` +
            `${ex.attackSlow || 0}, ${freeze[0]}, ${freeze[1]}, ${freeze[2]})`);
        if (v0.display) {
            // Bez vlastni velikosti roste s urovni jako model linie (stejny vzorec jako UPDATE nize).
            const scale = v0.scale !== undefined ? v0.scale : +(l.scale * (1 + 0.08 * Math.min(i, 2))).toFixed(3);
            variantModelRows.push(`    (${entry}, ${v0.display}, ${scale})`);
        }
        if (v0.equip)
            equipRows.push(`    (${entry}, 1, ${v0.equip.join(', ')})`);
    });
    roleRows.push({ line: l.line, role: l.role, magic: l.magic ? 1 : 0, health: l.health });
    modelRows.push(`    (${l.line}, ${l.display}, ${l.scale})`);
}

// Cislo role v hd_unit_role.role (server HdUnitRole v hd_defs.h): The Venture Co. losuje z kazde role
// jednu linii.
const ROLE_ID = { ranged: 1, caster: 2, melee: 3, tank: 4, healer: 5, siege: 6 };
const roleSql = roleRows.map(r => {
    const h = r.health || ROLE[r.role].health;   // linie muze mit vlastni zivoty (health v %)
    const id = ROLE_ID[r.role];
    // Lecitel: kazdych 2,5 s jedna nejvic zranena jednotka (T3 dve, HD_UNIT_HEAL_TARGETS_T3), 25 HP + 15 za uroven.
    if (r.role === 'healer') return `    (${r.line}, 25, 15, 15, 2500, 0, ${h}, 0, 0, ${r.magic}, ${id})`;
    if (r.role === 'tank') return `    (${r.line}, 0, 0, 0, 0, 1, ${h}, 10, 8000, ${r.magic}, ${id})`;
    return `    (${r.line}, 0, 0, 0, 0, 0, ${h}, 0, 0, ${r.magic}, ${id})`;
});

const out = `-- Hero Defense: jednotky (HERO_DEFENSE_UNITS.md verze 1.12).
-- VYGENEROVANO z tools/data/gen_units.js (node tools/data/gen_units.js), rucne neupravovat.
-- Svetova databaze AzerothCore; server soubor nahraje sam pri startu. Jde spustit opakovane.
-- Sablony NPC jednotek (90300 az 90659) zaklada hd_02_npc.sql, tady se jen doplnuji.
--
-- Strom: kazda linie T1 (stavi se kouzlem) -> T2 -> T3 A nebo T3 B (varianty 0 az 3, cislo
-- 90300 + linie * 10 + varianta). Prepisuje data hd_tower a hd_tower_ability z
-- hero_defense_towers.sql (sloupce a schopnosti viz HERO_DEFENSE_TOWERS.md), sablony jednotek
-- (model, jmeno, rychlost), role (hd_unit_role) a brneni a rychlost variant (hd_unit_stats).

-- ---- utok a vylepseni (hd_tower) ------------------------------------------------------------
DELETE FROM \`hd_tower\`;
INSERT INTO \`hd_tower\` (\`entry\`, \`line\`, \`parent\`, \`name\`, \`cost\`, \`damage_min\`, \`damage_max\`, \`attack_interval_ms\`, \`range_yd\`, \`targets\`, \`projectile_spell\`, \`splash_radius\`, \`splash_pct\`, \`chain_count\`, \`chain_radius\`, \`chain_pct\`, \`dot_pct\`, \`dot_ms\`, \`dot_chance\`, \`dot_spell\`, \`slow_pct\`, \`slow_ms\`, \`vuln_pct\`, \`vuln_ms\`, \`crit\`, \`melee\`, \`impact_spell\`, \`description\`) VALUES
${towerRows.join(',\n')};

-- ---- schopnosti (hd_tower_ability) ----------------------------------------------------------
DELETE FROM \`hd_tower_ability\`;
INSERT INTO \`hd_tower_ability\` (\`entry\`, \`ability\`, \`cooldown_ms\`, \`radius\`, \`duration_ms\`, \`damage_min\`, \`damage_max\`, \`value\`, \`count\`, \`dot_pct\`, \`dot_ms\`, \`slow_pct\`, \`summon_entry\`, \`spell\`, \`visual_spell\`, \`health\`, \`armor\`) VALUES
${abilityRows.map((r, i) => i + 1 < abilityRows.length ? r.replace(/\)  --/, '),  --') : r.replace(/\)  --/, ');  --')).join('\n')}

-- ---- role linii: lecitel a tank, zivoty podle role (hd_unit_role) ----------------------------
-- Lecitel: kazdych heal_ms (2,5 s, 17. 11. 2026 z 5 s) vyleci heal_hp (+ heal_per_tier za kazde
-- vylepseni) nejvic zranene jednotce nebo hrdinovi sve areny do heal_radius yd (T3 dvema, HD_UNIT_HEAL_TARGETS_T3). Tank: jde do prvni linie a kazdych taunt_ms provokuje
-- nepratele do taunt_radius yd. health_pct: zivoty v % zakladu podle ceny (tank 200, zblizka 130,
-- strelec a lecitel 100, kouzelnik 80, oblehaci stroj 130).
DROP TABLE IF EXISTS \`hd_unit_role\`;
CREATE TABLE \`hd_unit_role\` (
    \`line\`          TINYINT UNSIGNED NOT NULL PRIMARY KEY,
    \`heal_hp\`       INT UNSIGNED NOT NULL DEFAULT 0,
    \`heal_per_tier\` INT UNSIGNED NOT NULL DEFAULT 0,
    \`heal_radius\`   FLOAT NOT NULL DEFAULT 0,
    \`heal_ms\`       INT UNSIGNED NOT NULL DEFAULT 0,
    \`tank\`          TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`health_pct\`    SMALLINT UNSIGNED NOT NULL DEFAULT 100,
    \`taunt_radius\`  FLOAT NOT NULL DEFAULT 0,
    \`taunt_ms\`      INT UNSIGNED NOT NULL DEFAULT 0,
    \`magic\`         TINYINT UNSIGNED NOT NULL DEFAULT 0,    -- 1 = magicky utok linie, 0 = fyzicky
    \`role\`          TINYINT UNSIGNED NOT NULL DEFAULT 0     -- 1 strelec, 2 kouzelnik, 3 zblizka, 4 tank, 5 lecitel, 6 oblehaci stroj
);
INSERT INTO \`hd_unit_role\` (\`line\`, \`heal_hp\`, \`heal_per_tier\`, \`heal_radius\`, \`heal_ms\`, \`tank\`, \`health_pct\`, \`taunt_radius\`, \`taunt_ms\`, \`magic\`, \`role\`) VALUES
${roleSql.join(',\n')};

-- ---- brneni, rychlost a vlastnosti variant (hd_unit_stats) ----------------------------------
-- armor_pct: o kolik % mene poskozeni od nepratel. speed_pct: rychlost pohybu. Dalsi sloupce maji
-- jen nemrtvi (changelog 75, HERO_DEFENSE_UNITS.md), 0 = nic: health = vlastni zivoty (misto vzorce
-- podle ceny, x hd_config.unit_health_pct), dmg_type 1 fyzicky, 2 magicky, 3 neredukovatelny (jinak
-- podle linie), heal_hp a heal_targets = leceni misto role, revive_ms = Skeletal resurrection, cleave,
-- enrage (sance %, +% poskozeni, +% rychlosti utoku, ms, vnitrni cooldown ms), coil = Death Coil
-- (sance %, cilu, poskozeni, neredukovatelne), explode = Flesh explosion pri padu, attack_slow_pct =
-- zpomaleni utoku zasazenych, freeze = Nova (sance %, polomer, ms). Poskozeni jako hd_tower (x unit_damage_pct).
DROP TABLE IF EXISTS \`hd_unit_stats\`;
CREATE TABLE \`hd_unit_stats\` (
    \`entry\`              INT UNSIGNED NOT NULL PRIMARY KEY,
    \`armor_pct\`          TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`speed_pct\`          SMALLINT UNSIGNED NOT NULL DEFAULT 100,
    \`health\`             INT UNSIGNED NOT NULL DEFAULT 0,
    \`dmg_type\`           TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`heal_hp\`            INT UNSIGNED NOT NULL DEFAULT 0,
    \`heal_targets\`       TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`revive_ms\`          INT UNSIGNED NOT NULL DEFAULT 0,
    \`cleave_count\`       TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`cleave_pct\`         TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`cleave_radius\`      FLOAT NOT NULL DEFAULT 0,
    \`enrage_chance\`      TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`enrage_damage_pct\`  SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    \`enrage_haste_pct\`   SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    \`enrage_ms\`          INT UNSIGNED NOT NULL DEFAULT 0,
    \`enrage_icd_ms\`      INT UNSIGNED NOT NULL DEFAULT 0,
    \`coil_chance\`        TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`coil_targets\`       TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`coil_damage_min\`    INT UNSIGNED NOT NULL DEFAULT 0,
    \`coil_damage_max\`    INT UNSIGNED NOT NULL DEFAULT 0,
    \`explode_damage_min\` INT UNSIGNED NOT NULL DEFAULT 0,
    \`explode_damage_max\` INT UNSIGNED NOT NULL DEFAULT 0,
    \`explode_radius\`     FLOAT NOT NULL DEFAULT 0,
    \`attack_slow_pct\`    TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`freeze_chance\`      TINYINT UNSIGNED NOT NULL DEFAULT 0,
    \`freeze_radius\`      FLOAT NOT NULL DEFAULT 0,
    \`freeze_ms\`          INT UNSIGNED NOT NULL DEFAULT 0
);
INSERT INTO \`hd_unit_stats\` (\`entry\`, \`armor_pct\`, \`speed_pct\`, \`health\`, \`dmg_type\`, \`heal_hp\`, \`heal_targets\`, \`revive_ms\`, \`cleave_count\`, \`cleave_pct\`, \`cleave_radius\`, \`enrage_chance\`, \`enrage_damage_pct\`, \`enrage_haste_pct\`, \`enrage_ms\`, \`enrage_icd_ms\`, \`coil_chance\`, \`coil_targets\`, \`coil_damage_min\`, \`coil_damage_max\`, \`explode_damage_min\`, \`explode_damage_max\`, \`explode_radius\`, \`attack_slow_pct\`, \`freeze_chance\`, \`freeze_radius\`, \`freeze_ms\`) VALUES
${statRows.join(',\n')};

-- ---- sablony: chodici model, jmeno, rychlost (creature_template) -----------------------------
-- Klient pro tato cisla nekresli GLB veze (benilla-app hero_defense.rs).
DROP TEMPORARY TABLE IF EXISTS \`hd_tmp_unit_models\`;
CREATE TEMPORARY TABLE \`hd_tmp_unit_models\` (\`line\` TINYINT UNSIGNED PRIMARY KEY, \`display\` INT UNSIGNED, \`scale\` FLOAT);
INSERT INTO \`hd_tmp_unit_models\` VALUES
${modelRows.join(',\n')};

UPDATE \`creature_template\` \`c\`
JOIN \`hd_tower\` \`t\` ON \`t\`.\`entry\` = \`c\`.\`entry\`
SET \`c\`.\`name\` = \`t\`.\`name\`,
    \`c\`.\`type\` = 7,
    \`c\`.\`speed_walk\` = 1.0,
    \`c\`.\`speed_run\` = 1.14286,
    \`c\`.\`subname\` = 'Hero Defense - jednotka'
WHERE \`c\`.\`entry\` BETWEEN 90300 AND 90659;

-- Model linie; velikost roste s urovni vylepseni (T2 +8 %, T3 +16 %).
UPDATE \`creature_template_model\` \`cm\`
JOIN \`hd_tower\` \`t\` ON \`t\`.\`entry\` = \`cm\`.\`CreatureID\`
JOIN \`hd_tmp_unit_models\` \`m\` ON \`m\`.\`line\` = \`t\`.\`line\`
SET \`cm\`.\`CreatureDisplayID\` = \`m\`.\`display\`,
    \`cm\`.\`DisplayScale\` = \`m\`.\`scale\` * (1 + 0.08 * LEAST(\`cm\`.\`CreatureID\` % 10, 2)),
    \`cm\`.\`Probability\` = 100
WHERE \`cm\`.\`CreatureID\` BETWEEN 90300 AND 90659 AND \`cm\`.\`Idx\` = 0;

-- Vlastni model varianty: velikost uz je spocitana (rust podle urovne, nebo presna u nemrtvych, murloku
-- a modelu jineho typu nez T1).
DROP TEMPORARY TABLE IF EXISTS \`hd_tmp_variant_models\`;
CREATE TEMPORARY TABLE \`hd_tmp_variant_models\` (\`entry\` INT UNSIGNED PRIMARY KEY, \`display\` INT UNSIGNED, \`scale\` FLOAT);
INSERT INTO \`hd_tmp_variant_models\` VALUES
${variantModelRows.join(',\n')};
UPDATE \`creature_template_model\` \`cm\` JOIN \`hd_tmp_variant_models\` \`m\` ON \`m\`.\`entry\` = \`cm\`.\`CreatureID\`
SET \`cm\`.\`CreatureDisplayID\` = \`m\`.\`display\`, \`cm\`.\`DisplayScale\` = \`m\`.\`scale\`
WHERE \`cm\`.\`Idx\` = 0;
DROP TEMPORARY TABLE IF EXISTS \`hd_tmp_variant_models\`;

DROP TEMPORARY TABLE IF EXISTS \`hd_tmp_unit_models\`;

-- ---- zbrane v rukou (creature_equip_template) -------------------------------------------------
-- Vybava varianty: predmety do hlavni ruky, druhe ruky a strelna zbran. AzerothCore ji hleda podle
-- cisla NPC a poradi 1; jednotka bez radku je beze zbrani. Server vybavu nacita pri startu.
DELETE FROM \`creature_equip_template\` WHERE \`CreatureID\` BETWEEN 90300 AND 90659;
INSERT INTO \`creature_equip_template\` (\`CreatureID\`, \`ID\`, \`ItemID1\`, \`ItemID2\`, \`ItemID3\`) VALUES
${equipRows.join(',\n')};

`;
// Data linii pro tools/balance/balance.js (prehled sily jednotek); SQL se pise jen pri primem spusteni.
module.exports = { LINES, ROLE, UNIT_DAMAGE_PCT, armorOf };
if (require.main === module) {
    fs.writeFileSync(OUT, out);
    console.log(`linii: ${LINES.length}, variant: ${towerRows.length}, schopnosti: ${abilityRows.length}`);
    for (const l of LINES) console.log(`${l.line}\t${l.race}\t${l.role}\t${l.v.map(v => v.name).join(' > ')}`);
}
