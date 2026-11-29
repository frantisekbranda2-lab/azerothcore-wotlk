#!/usr/bin/env node
// Hero Defense: itemy (HERO_DEFENSE_ITEMS.md verze 1.12). Jedina tabulka itemu a modifikatoru: z ni
// skript vyrobi
//   - SQL serveru data/sql/db-world/hd_21_predmety.sql (sablony itemu 91000+, tabulky hd_item a hd_affix),
//   - nazvy modifikatoru pro klienta (benilla-wotlk crates/benilla-app/src/hero_defense/item_names.rs)
//     a pro addon (addon/HeroDefense/ItemAffixes.lua, popisek koristi pred vylootovanim).
// Server (src/hd_items.cpp) cte tabulky pri spusteni hry; cisla typu modifikatoru (AFFIXES.id) musi
// sedet s HdAffix v hd_items.h.
//
// Prevod generatoru z verze 1.12 (tools/items/gen_items.js, stav k changelogu 127) na schema
// AzerothCore: data itemu a vypocty jsou beze zmeny, jine jsou jen sloupce tabulky item_template.
// Sablona se kopiruje z puvodniho predmetu 3.3.5a (zdroj modelu) a hodnoty, ktere do hry nepatri
// (staty, kouzla, sockety, vazba, opotrebeni), se nuluji.
//
// Spusteni: node tools/data/gen_items.js [cesta ke klientovi]
//   napr. node tools/data/gen_items.js ../../../../benilla-wotlk   (bez cesty se soubor klienta nepise)

'use strict';
const fs = require('fs');
const path = require('path');

const ROOT = path.join(__dirname, '..', '..');   // koren modulu mod-hero-defense
const BENILLA = process.argv[2];

// ---- modifikatory ------------------------------------------------------------------------------
// id = HdAffix (hd_items.h). pool: D obranne (stit), S jen stit, O utocne (zbran, luk, legendary trinket),
// C jen nabidka podle classy. Helma, hrudnik, nohy, boty a prsten maji od changelogu 120 nabidku podle
// classy hrdiny (hd_items.cpp ClassPool), sloupec pool se jich netyka. range: tier 1 [Uncommon, Rare, Epic] jako [min, max]; tier 2 a 3
// nasobi server (HD_AFFIX_TIER_FLAT, HD_AFFIX_TIER_PCT). text: radek v popisku itemu (%d = hodnota).
const AFFIXES = [
    { id: 1,  key: 'luck',        pool: 'D', pct: false, text: '+%d Stesti',               range: [[4, 8], [8, 14], [14, 22]] },   // changelog 120: driv 2-5 / 5-10 / 10-15, moc slabe
    { id: 2,  key: 'health',      pool: 'D', pct: false, text: '+%d Zivoty',               range: [[15, 30], [30, 60], [60, 100]] },
    { id: 3,  key: 'armor',       pool: 'D', pct: false, text: '+%d Brneni',               range: [[20, 50], [50, 100], [100, 180]] },
    { id: 4,  key: 'regen',       pool: 'D', pct: false, text: '+%d Zivoty za 5 s',        range: [[2, 5], [5, 10], [10, 18]] },
    { id: 5,  key: 'dodge',       pool: 'D', pct: true,  text: '+%d % Uhyb',               range: [[1, 2], [2, 4], [4, 6]] },
    { id: 6,  key: 'block',       pool: 'S', pct: true,  text: '+%d % Blok',               range: [[3, 6], [6, 10], [10, 15]] },
    { id: 7,  key: 'block_value', pool: 'S', pct: false, text: '+%d Sila bloku',           range: [[5, 10], [10, 20], [20, 35]] },
    { id: 8,  key: 'spell_power', pool: 'O', pct: false, text: '+%d Sila kouzel',          range: [[2, 6], [5, 12], [10, 20]] },
    { id: 9,  key: 'attack_power',pool: 'O', pct: false, text: '+%d Sila utoku',           range: [[5, 12], [10, 25], [20, 40]] },
    { id: 10, key: 'crit',        pool: 'O', pct: true,  text: '+%d % Kriticka sance',     range: [[1, 2], [2, 4], [4, 6]] },
    { id: 11, key: 'crit_damage', pool: 'O', pct: true,  text: '+%d % Kriticke poskozeni', range: [[5, 10], [10, 20], [20, 30]] },
    { id: 12, key: 'cooldown',    pool: 'O', pct: true,  text: '-%d % Cooldown schopnosti',range: [[2, 4], [4, 7], [7, 10]] },
    // Jen v nabidkach podle classy (pool C, hd_items.cpp ClassPool): mana Ranged, Spell a DoT, rage Melee.
    { id: 13, key: 'mana',        pool: 'C', pct: false, text: '+%d Mana',                 range: [[10, 20], [20, 40], [40, 70]] },
    { id: 14, key: 'rage',        pool: 'C', pct: false, text: '+%d Maximalni rage',       range: [[5, 10], [10, 18], [18, 30]] },
];
// Id enchantu na itemu: HD_ENCHANT_AFFIX + typ x 1000 + hodnota; uroven itemu HD_ENCHANT_TIER + tier.
const HD_ENCHANT_AFFIX = 40000;
const HD_ENCHANT_TIER = 39000;

// ---- druhy itemu -------------------------------------------------------------------------------
// kind = HdItemKind (hd_items.h): 0 helma, 1 hrudnik, 2 nohy, 3 boty, 4 prsten, 5 zbran do ruky,
// 6 luk/puska, 7 stit, 8 trinket. Classy (class_mask): 1 Melee (warrior), 4 Ranged (hunter), 128 Spell
// (mage), 256 DoT (warlock), 64 Shaman; 0 = vsechny.
const MELEE = 1, RANGED = 4, SHAMAN = 64, SPELL = 128, DOT = 256;
const QUALITY = { U: 2, R: 3, E: 4, L: 5 };
const RARITY_MULT = { U: 1.0, R: 1.15, E: 1.3, L: 1.5 };   // brneni a DPS zbrane
const TIER_LEVEL = [20, 40, 60];
// Vykup u obchodnika (Cerny trh) v celych goldech podle rarity a urovne kusu [tier 1, 2, 3]. Bez ceny
// jadro prodej odmitne (ItemHandler.cpp, SellPrice 0), proto driv prodat neslo (changelog 108).
// Schvalne pod nejnizsi cenou, za jakou jde kus teze rarity koupit (vlna 1 s nejvyssi slevou za stesti:
// U 4 g, R 8 g, E 11 g, L 19 g; HD_MARKET_PRICE_GOLD a HD_MARKET_MAX_DISCOUNT_PCT v hd_items.h): koupit
// a hned prodat se nikdy nevyplati. Trinket ma uroven az na kusu (sablona ma tier 0): cena urovne 1.
const SELL_GOLD = { U: [1, 2, 3], R: [3, 5, 7], E: [5, 7, 10], L: [9, 13, 18] };

// Zakladni kusy: nazev a zdroj modelu (vanilla item, z nej se kopiruje sablona) pro tier 1, 2, 3.
// armor: brneni pro tier (x RARITY_MULT); block: sila bloku stitu.
const BASES = [
    { kind: 0, slot: 'helma',   names: ['Kozena kapuce', 'Krouzkova prilba', 'Platova helma'], src: [2275, 9394, 11729], armor: [30, 70, 110] },
    { kind: 1, slot: 'hrudnik', names: ['Kozena vesta', 'Krouzkova kosile', 'Platovy kyrys'], src: [2041, 3844, 11604], armor: [45, 100, 160] },
    { kind: 2, slot: 'nohy',    names: ['Kozene kalhoty', 'Krouzkove nohavice', 'Platove nohavice'], src: [6087, 7760, 11927], armor: [40, 90, 140] },
    { kind: 3, slot: 'boty',    names: ['Kozene boty', 'Krouzkove boty', 'Platove boty'], src: [1121, 2276, 12555], armor: [25, 60, 100] },
    { kind: 7, slot: 'stit',    names: ['Dreveny stit', 'Zelezny stit', 'Mithrilovy stit'], src: [12997, 7726, 12602], armor: [120, 250, 400], block: [8, 16, 28], classMask: MELEE },
    { kind: 4, slot: 'prsten',  names: ['Medeny prsten', 'Stribrny prsten', 'Zlaty prsten'], src: [1491, 2951, 11934] },
    // Zbrane: dps pro tier (x RARITY_MULT), delay ms. Bonus hrdiny za DPS: HdGame::DamageBonusPct.
    { kind: 5, slot: 'mec',     names: ['Kratky mec', 'Dlouhy mec', 'Runovy mec'], src: [1482, 6802, 12777], dps: [6, 10, 15], delay: 2400, classMask: MELEE, inv: [21, 0, 0] },   // Kratky mec: zdroj je v 3.3.5a jednorucni (13), v 1.12 byl do hlavni ruky
    { kind: 5, slot: 'sekera',  names: ['Sekyrka', 'Valecna sekera', 'Runova sekera'], src: [1481, 6692, 12774], dps: [6, 10, 15], delay: 2600, classMask: MELEE | SHAMAN, inv: 13 },   // inv 13: do obou rukou (Shaman nosi dve)
    { kind: 5, slot: 'hul',     names: ['Jasanova hul', 'Carodejna hul', 'Runova hul'], src: [2042, 7757, 13000], dps: [12, 20, 30], delay: 3000, classMask: SPELL | DOT | SHAMAN },
    { kind: 6, slot: 'luk',     names: ['Lovecky luk', 'Dlouhy luk', 'Runovy luk'], src: [3021, 13020, 13022], dps: [6, 10, 15], delay: 2800, classMask: RANGED },
    { kind: 6, slot: 'puska',   names: ['Puska', 'Musketa', 'Runova puska'], src: [13136, 13138, 16004], dps: [6, 10, 15], delay: 2700, classMask: RANGED },
];

// ---- trinkety ----------------------------------------------------------------------------------
// id = HdTrinket (hd_items.h). value: [Uncommon, Rare, Epic] (null = v rarite nepada). cd: cooldown ms.
// display: model a ikona (ItemDisplayInfo). gender: pro privlastek (m, f, pl). text: popis v itemu
// (%v = hodnota, %b = blesk Amuletu boure v % zasahu, hd_items.cpp), bez diakritiky.
const TRINKETS = [
    { id: 1,  name: 'Ankh vzkriseni',   gender: 'm', display: 23949, value: [null, 5, null], cd: 300000,
      text: 'Kdyz padnes, za %v s te na miste ozivi. Cooldown 5 min.' },
    { id: 2,  name: 'Utheruv stit',     gender: 'm', display: 18454, value: [3, 5, 8], cd: 300000,
      text: 'Pri poklesu na 10 % zivotu Divine Shield na %v s (zadne poskozeni). Cooldown 5 min.' },
    { id: 3,  name: 'Hand of Midas',    gender: 'm', display: 6337, value: [1, 2, 3], cd: 0,
      text: '%v % sance, ze zabiti da 10x goldy a XP (i zabiti tvou jednotkou).' },
    { id: 4,  name: 'Cloak of Flames',  gender: 'm', display: 29722, value: [15, 30, 45], cd: 0,
      text: 'Ohen kolem tebe: %v poskozeni za sekundu nepratelum do 8 yd (roste s urovni predmetu).' },
    { id: 5,  name: 'Gem of Echoes',    gender: 'm', display: 6506, value: [5, 10, 15], cd: 0,
      text: '%v % sance, ze se kouzlo nebo utok provede znovu.' },
    { id: 6,  name: 'Book of Knowledge',gender: 'f', display: 7139, value: [10, 15, 20], cd: 0,
      text: '+%v % zkusenosti.' },
    { id: 7,  name: 'Four-leaf Clover', gender: 'm', display: 30650, value: [30, 50, 70], cd: 0,
      text: '+%v stesti (lepsi karty kouzel, vic itemu a lepsi rarita).' },
    { id: 8,  name: 'Building Hammer',  gender: 'm', display: 8583, value: [5, 10, 15], cd: 0,
      text: '%v % sance, ze postavena jednotka vrati svou cenu.' },
    { id: 9,  name: 'Upiri tesak',      gender: 'm', display: 959, value: [3, 5, 8], cd: 0,
      text: 'Tvoje poskozeni te leci o %v %.' },
    { id: 10, name: 'Prapor velitele',  gender: 'm', display: 23520, value: [5, 10, 15], cd: 0,
      text: 'Tve jednotky do 15 yd od tebe davaji o %v % vic poskozeni.' },
    { id: 11, name: 'Kamen strazce',    gender: 'm', display: 7261, value: [10, 15, 20], cd: 0,
      text: 'Tve jednotky do 15 yd od tebe dostavaji o %v % mene poskozeni.' },
    { id: 12, name: 'Presypaci hodiny', gender: 'pl', display: 2596, value: [2, 3, 4], cd: 0,
      text: '%v % sance, ze zabiti obnovi vsechny tve cooldowny.' },
    { id: 13, name: 'Roh zurivosti',    gender: 'm', display: 6338, value: [10, 20, 30], cd: 0,
      text: 'Po schopnosti s cooldownem aspon 20 s davas 6 s o %v % vic poskozeni.' },
    { id: 14, name: 'Mrazivy krystal',  gender: 'm', display: 6546, value: [10, 15, 20], cd: 0,
      text: '%v % sance, ze tvuj zasah zpomali cil o 30 % na 3 s.' },
    { id: 15, name: 'Amulet boure',     gender: 'm', display: 6522, value: [8, 12, 16], cd: 0,
      text: '%v % sance pri primem zasahu tve schopnosti (ne tik DoT): blesk na 3 dalsi nepratele do 10 yd, kazdemu %b % poskozeni toho zasahu (s bonusy hrdiny).' },
    { id: 16, name: 'Trnity idol',      gender: 'm', display: 2551, value: [20, 35, 50], cd: 0,
      text: 'Odrazi %v % poskozeni z ran nepratel zpet na utocnika.' },
    { id: 17, name: 'Zloduv mesec',     gender: 'm', display: 2588, value: [10, 20, 30], cd: 0,
      text: '+%v % goldu za zabiti (i tvou jednotkou).' },
];
const TRINKET_SRC = 11815;  // Hand of Justice: sablona trinketu (model a ikona z display)
// Privlastek podle rarity, at zaznamy nejsou stejne: Opotrebovany / Zarivy / Prastary.
const PREFIX = {
    m:  ['Opotrebovany', 'Zarivy', 'Prastary'],
    f:  ['Opotrebovana', 'Zariva', 'Prastara'],
    pl: ['Opotrebovane', 'Zarive', 'Prastare'],
};

// ---- legendary ---------------------------------------------------------------------------------
// id = HdLegendary (hd_items.h). kind jako BASES, base: zbran podle zakladu (dps, delay); src model.
// Kazdy ve 3 urovnich (tier). text: unikatni modifikator schopnosti, bez diakritiky.
const LEGENDARY = [
    { id: 1, cls: MELEE,  kind: 5, base: 'sekera', name: 'Vichrova sekera',     src: 811,   spell: 'Whirlwind',
      text: 'Whirlwind se po 1 s zatoci podruhe. Kazdy zasazeny nepritel zkrati jeho cooldown o 0,5 s (nejvic 4 s).' },
    { id: 2, cls: MELEE,  kind: 4, name: 'Hromova pecet',       src: 18403, spell: 'Thunder Clap',
      text: 'Thunder Clap omraci zasazene na 1,5 s (bosse ne) a dava o 50 % vic poskozeni.' },
    { id: 3, cls: RANGED, kind: 6, base: 'luk', name: 'Struna tisice sipu',  src: 18713, spell: 'Multi-Shot',
      text: 'Multi-Shot zasahne o 3 cile vic. Kazdy zasah zkrati cooldown Aimed Shot o 0,5 s.' },
    { id: 4, cls: RANGED, kind: 8, name: 'Lovcova trofej',      display: 26374, spell: "Hunter's Mark",
      text: "Kdyz oznaceny nepritel zemre, Hunter's Mark preskoci na nejblizsiho do 20 yd. Oznaceni dostavaji o 10 % vic." },
    { id: 5, cls: SPELL,  kind: 5, base: 'hul', name: 'Hul plamenneho srdce', src: 944, spell: 'Pyroblast',
      text: 'Kriticky Pyroblast vybuchne kolem cile (8 yd, 60 % poskozeni). Kazdy Pyroblast zkrati svuj cooldown o 4 s.' },
    { id: 6, cls: SPELL,  kind: 4, name: 'Prsten vecne zimy',   src: 17110, spell: 'Frost Nova',
      text: 'Nepratele zmrazeni Frost Novou dostavaji o 30 % vic poskozeni. Cooldown Frost Novy o 5 s kratsi.' },
    { id: 7, cls: DOT,    kind: 5, base: 'hul', name: 'Hul morove duse',    src: 18609, spell: 'Corruption',
      text: 'Corruption tika o 30 % rychleji a po smrti cile preskoci na 2 nejblizsi nepratele bez Corruption.' },
    { id: 8, cls: DOT,    kind: 8, name: 'Lebka zatracence',    display: 6496, spell: 'Shadow Bolt',
      text: 'Shadow Bolt se odrazi na 2 dalsi nepratele do 10 yd (50 % poskozeni).' },
    // Shaman (changelog 123, ucinky v hd_shaman.cpp): sekera a prsten pro Enhancement, hul a prsten pro Restoration.
    { id: 9, cls: SHAMAN, kind: 5, base: 'sekera', name: 'Sekera bouri',     src: 811,   spell: 'Windfury Weapon',
      text: 'Vir Windfury Weapon zasahne o 3 nepratele vic do 8 yd a zkrati cooldown soku o 1 s.' },
    { id: 10, cls: SHAMAN, kind: 4, name: 'Prsten zhaveho jadra', src: 18403, spell: 'Fiery Weapon',
      text: 'Zapaleni z Fiery Weapon hori o 25 % vic a po smrti cile preskoci se zbytkem poskozeni na 2 nejblizsi nepratele.' },
    { id: 11, cls: SHAMAN, kind: 5, base: 'hul', name: 'Hul prilivu',       src: 944,   spell: 'Healing Wave',
      text: 'Healing Wave leci o 2 cile vic. Preleceni zustane 8 s jako stit (nejvys polovina leceni).' },
    { id: 12, cls: SHAMAN, kind: 4, name: 'Pecet predku',        src: 17110, spell: 'Bloodlust',
      text: 'Bloodlust dostanou i 2 nejblizsi jednotky u cile a trva o 3 s dele.' },
];

// ---- vyroba ------------------------------------------------------------------------------------
const items = [];   // { entry, src, display, name, quality, kind, tier, rarity, classMask, armor, block, dps, delay, trinket, value, cd, legendary, desc, level }
let entry = 91000;
const RARITIES = ['U', 'R', 'E'];
// Popisek sablony nerika, kolik modifikatoru kus dostane (driv "Pri ziskani dostane 1 nahodny
// modifikator."): v nabidce Cerneho trhu, v koristi i v batohu uz jsou modifikatory hozene a popisek je
// ukazuje zelene, veta jim odporovala (changelog 109). Pocet dava rarita: Uncommon 1, Rare 2, Epic
// a Legendary 3 (hd_items.cpp). Bez modifikatoru je kus videt jen u vyvojarskeho obchodnika.
for (const b of BASES)
    for (let t = 0; t < 3; ++t)
        for (const r of RARITIES)
            items.push({
                entry: entry++, src: b.src[t], name: b.names[t], quality: QUALITY[r], kind: b.kind, tier: t + 1,
                rarity: r, classMask: b.classMask || 0,
                armor: b.armor ? Math.round(b.armor[t] * RARITY_MULT[r]) : 0,
                block: b.block ? Math.round(b.block[t] * RARITY_MULT[r]) : 0,
                dps: b.dps ? b.dps[t] * RARITY_MULT[r] : 0, delay: b.delay || 0,
                inv: Array.isArray(b.inv) ? b.inv[t] : b.inv || 0,   // jedna hodnota, nebo zvlast pro kazdou uroven
                level: TIER_LEVEL[t], desc: '', comment: `${b.slot} T${t + 1} ${r}`,
            });
entry = 91200;
for (const tr of TRINKETS)
    tr.value.forEach((v, i) => {
        if (v === null)
            return;
        items.push({
            entry: entry++, src: TRINKET_SRC, display: tr.display, name: `${PREFIX[tr.gender][i]} ${tr.name}`,
            quality: QUALITY[RARITIES[i]], kind: 8, tier: 0, rarity: RARITIES[i], classMask: 0, trinket: tr.id, value: v,
            cd: tr.cd, level: 20 + 20 * i, desc: tr.text.replace('%v', String(v)).replace('%b', String(v * 625 / 100)), comment: `trinket ${tr.id} ${RARITIES[i]}`,
        });
    });
entry = 91300;
for (const l of LEGENDARY) {
    const base = l.base ? BASES.find(b => b.slot === l.base) : null;
    for (let t = 0; t < 3; ++t)
        items.push({
            entry: entry++, src: l.src || TRINKET_SRC, display: l.display, name: l.name, quality: QUALITY.L, kind: l.kind,
            tier: t + 1, rarity: 'L', classMask: l.cls, legendary: l.id,
            dps: base ? base.dps[t] * RARITY_MULT.L : 0, delay: base ? base.delay : 0, inv: base ? (Array.isArray(base.inv) ? base.inv[t] : base.inv || 0) : 0,
            level: TIER_LEVEL[t] + 5, desc: `${l.spell}: ${l.text}`, comment: `legendary ${l.id} T${t + 1}`,
        });
}

const q = s => "'" + String(s).replace(/\\/g, '\\\\').replace(/'/g, "\\'") + "'";
const RANK = { U: 2, R: 3, E: 4, L: 5 };

let sql = `-- Hero Defense: itemy (HERO_DEFENSE_ITEMS.md verze 1.12). VYGENEROVANO: node tools/data/gen_items.js, needitovat rucne.
-- Svetova databaze AzerothCore; server soubor nahraje sam pri startu. Jde spustit opakovane.
--
-- Sablony 91000 az 91399: kusy podle slotu, urovne (tier 1 az 3) a rarity (Uncommon, Rare, Epic),
-- trinkety (Opotrebovany / Zarivy / Prastary), legendary (3 urovne). Bez vazby (jdou tradnout), bez
-- pozadavku na level, bez statu a kouzel ze zdroje: modifikatory dava server kazdemu kusu zvlast
-- (enchanty instance itemu, hd_items.cpp). Brneni Cloth (nosi vsechny classy), stit jen Melee.
--
-- hd_item: co ktera sablona je (server losuje drop podle slotu, urovne a rarity).
-- hd_affix: rozsahy modifikatoru pro tier 1 (tier 2 a 3 nasobi server).

DELETE FROM \`item_template\` WHERE \`entry\` BETWEEN 91000 AND 91399;
DROP TEMPORARY TABLE IF EXISTS \`hd_tmp_item\`;
CREATE TEMPORARY TABLE \`hd_tmp_item\` LIKE \`item_template\`;
`;
for (const it of items) {
    sql += `INSERT INTO \`hd_tmp_item\` SELECT * FROM \`item_template\` WHERE \`entry\` = ${it.src};\n`;
    const set = [`\`entry\` = ${it.entry}`, `\`name\` = ${q(it.name)}`, `\`Quality\` = ${it.quality}`, `\`ItemLevel\` = ${it.level}`,
        `\`description\` = ${q(it.desc || '')}`, `\`SellPrice\` = ${SELL_GOLD[it.rarity][Math.max(it.tier, 1) - 1] * 10000}`];
    if (it.display)
        set.push(`\`displayid\` = ${it.display}`);
    if (it.inv)
        set.push(`\`InventoryType\` = ${it.inv}`);    // sekera: jednorucni do obou rukou (druha ruka Shamana)
    if (it.kind <= 3)
        set.push('`subclass` = 1');     // Cloth: nosi vsechny classy
    if (it.armor || it.kind <= 3 || it.kind === 7)
        set.push(`\`armor\` = ${it.armor || 0}`);
    if (it.kind === 7)
        set.push(`\`block\` = ${it.block || 0}`);
    if (it.dps) {
        const avg = it.dps * it.delay / 1000;
        set.push(`\`delay\` = ${it.delay}`, `\`dmg_min1\` = ${Math.max(1, Math.round(avg * 0.8))}`, `\`dmg_max1\` = ${Math.round(avg * 1.2)}`);
    }
    sql += `UPDATE \`hd_tmp_item\` SET ${set.join(', ')} WHERE \`entry\` = ${it.src};\n`;
}
sql += `
-- Spolecne: bez vazby, bez levelu, bez nakupni ceny (cenu urcuje Cerny trh, vykupni je u kazdeho kusu
-- vys), bez statu, kouzel, odolnosti a opotrebeni ze zdroje.
UPDATE \`hd_tmp_item\` SET \`bonding\` = 0, \`RequiredLevel\` = 0, \`RequiredSkill\` = 0,
    \`RequiredSkillRank\` = 0, \`BuyPrice\` = 0, \`AllowableClass\` = -1, \`AllowableRace\` = -1,
    \`maxcount\` = 0, \`stackable\` = 1, \`RandomProperty\` = 0, \`RandomSuffix\` = 0, \`itemset\` = 0, \`MaxDurability\` = 0,
    \`startquest\` = 0, \`PageText\` = 0, \`duration\` = 0, \`DisenchantID\` = 0, \`Flags\` = 0, \`FlagsExtra\` = 0,
    \`ScalingStatDistribution\` = 0, \`ScalingStatValue\` = 0,
    \`socketColor_1\` = 0, \`socketContent_1\` = 0, \`socketColor_2\` = 0, \`socketContent_2\` = 0,
    \`socketColor_3\` = 0, \`socketContent_3\` = 0, \`socketBonus\` = 0, \`GemProperties\` = 0,
    \`ItemLimitCategory\` = 0, \`VerifiedBuild\` = NULL,
    \`RequiredDisenchantSkill\` = -1, \`ArmorDamageModifier\` = 0, \`Material\` = GREATEST(\`Material\`, 0),
    \`requiredspell\` = 0, \`requiredhonorrank\` = 0, \`RequiredCityRank\` = 0,
    \`RequiredReputationFaction\` = 0, \`RequiredReputationRank\` = 0, \`lockid\` = 0,
    \`spelltrigger_1\` = 0, \`spellcharges_1\` = 0, \`spellppmRate_1\` = 0, \`spellcooldown_1\` = -1, \`spellcategory_1\` = 0, \`spellcategorycooldown_1\` = -1,
    \`spelltrigger_2\` = 0, \`spellcharges_2\` = 0, \`spellppmRate_2\` = 0, \`spellcooldown_2\` = -1, \`spellcategory_2\` = 0, \`spellcategorycooldown_2\` = -1,
    \`spelltrigger_3\` = 0, \`spellcharges_3\` = 0, \`spellppmRate_3\` = 0, \`spellcooldown_3\` = -1, \`spellcategory_3\` = 0, \`spellcategorycooldown_3\` = -1,
    \`spelltrigger_4\` = 0, \`spellcharges_4\` = 0, \`spellppmRate_4\` = 0, \`spellcooldown_4\` = -1, \`spellcategory_4\` = 0, \`spellcategorycooldown_4\` = -1,
    \`spelltrigger_5\` = 0, \`spellcharges_5\` = 0, \`spellppmRate_5\` = 0, \`spellcooldown_5\` = -1, \`spellcategory_5\` = 0, \`spellcategorycooldown_5\` = -1,
    \`dmg_min2\` = 0, \`dmg_max2\` = 0, \`holy_res\` = 0, \`fire_res\` = 0, \`nature_res\` = 0, \`frost_res\` = 0,
    \`shadow_res\` = 0, \`arcane_res\` = 0,
    \`stat_type1\` = 0, \`stat_value1\` = 0, \`stat_type2\` = 0, \`stat_value2\` = 0, \`stat_type3\` = 0, \`stat_value3\` = 0,
    \`stat_type4\` = 0, \`stat_value4\` = 0, \`stat_type5\` = 0, \`stat_value5\` = 0, \`stat_type6\` = 0, \`stat_value6\` = 0,
    \`stat_type7\` = 0, \`stat_value7\` = 0, \`stat_type8\` = 0, \`stat_value8\` = 0, \`stat_type9\` = 0, \`stat_value9\` = 0,
    \`stat_type10\` = 0, \`stat_value10\` = 0,
    \`spellid_1\` = 0, \`spellid_2\` = 0, \`spellid_3\` = 0, \`spellid_4\` = 0, \`spellid_5\` = 0;
INSERT INTO \`item_template\` SELECT * FROM \`hd_tmp_item\`;
DROP TEMPORARY TABLE IF EXISTS \`hd_tmp_item\`;

-- ---- hd_item -----------------------------------------------------------------------------------
DROP TABLE IF EXISTS \`hd_item\`;  -- data jsou v tomto souboru
CREATE TABLE \`hd_item\` (
    \`item\`        INT UNSIGNED NOT NULL PRIMARY KEY,   -- item_template
    \`kind\`        TINYINT UNSIGNED NOT NULL,           -- 0 helma, 1 hrudnik, 2 nohy, 3 boty, 4 prsten, 5 zbran, 6 luk/puska, 7 stit, 8 trinket
    \`tier\`        TINYINT UNSIGNED NOT NULL,           -- uroven 1 az 3 (trinket 0: uroven dostane kus pri dropu)
    \`rarity\`      TINYINT UNSIGNED NOT NULL,           -- kvalita: 2 Uncommon, 3 Rare, 4 Epic, 5 Legendary
    \`class_mask\`  INT UNSIGNED NOT NULL DEFAULT 0,     -- kdo ho muze dostat: 1 Melee, 4 Ranged, 128 Spell, 256 DoT, 0 vsichni
    \`trinket\`     TINYINT UNSIGNED NOT NULL DEFAULT 0, -- HdTrinket (hd_items.h)
    \`value\`       INT UNSIGNED NOT NULL DEFAULT 0,     -- hodnota trinketu (%, s, poskozeni...)
    \`cooldown_ms\` INT UNSIGNED NOT NULL DEFAULT 0,     -- cooldown trinketu
    \`legendary\`   TINYINT UNSIGNED NOT NULL DEFAULT 0, -- HdLegendary (hd_items.h)
    \`comment\`     VARCHAR(64) NOT NULL DEFAULT ''
);
INSERT INTO \`hd_item\` (\`item\`, \`kind\`, \`tier\`, \`rarity\`, \`class_mask\`, \`trinket\`, \`value\`, \`cooldown_ms\`, \`legendary\`, \`comment\`) VALUES
${items.map(it => `    (${it.entry}, ${it.kind}, ${it.tier}, ${RANK[it.rarity]}, ${it.classMask}, ${it.trinket || 0}, ${it.value || 0}, ${it.cd || 0}, ${it.legendary || 0}, ${q(it.name + ' (' + it.comment + ')')})`).join(',\n')};

-- ---- hd_affix ----------------------------------------------------------------------------------
-- pool: D obranne (stit), S jen stit, O utocne (zbran, luk, legendary trinket), C jen nabidka podle classy.
-- Helma, hrudnik, nohy, boty a prsten hazi z nabidky classy hrdiny (hd_items.h HD_CLASS_AFFIXES_*), ne podle pool.
-- Rozsah pro tier 1; tier 2 a 3: hodnoty x1,5 a x2, procenta (pct) x1,25 a x1,5. Legendary: horni polovina Epic.
DROP TABLE IF EXISTS \`hd_affix\`;
CREATE TABLE \`hd_affix\` (
    \`affix\`   TINYINT UNSIGNED NOT NULL,   -- HdAffix (hd_items.h)
    \`rarity\`  TINYINT UNSIGNED NOT NULL,   -- 2 Uncommon, 3 Rare, 4 Epic
    \`pool\`    CHAR(1) NOT NULL,
    \`pct\`     TINYINT UNSIGNED NOT NULL,   -- 1 = procenta (mensi nasobek urovne)
    \`min\`     INT UNSIGNED NOT NULL,
    \`max\`     INT UNSIGNED NOT NULL,
    \`name\`    VARCHAR(32) NOT NULL,
    PRIMARY KEY (\`affix\`, \`rarity\`)
);
INSERT INTO \`hd_affix\` (\`affix\`, \`rarity\`, \`pool\`, \`pct\`, \`min\`, \`max\`, \`name\`) VALUES
${AFFIXES.flatMap(a => a.range.map((r, i) => `    (${a.id}, ${i + 2}, '${a.pool}', ${a.pct ? 1 : 0}, ${r[0]}, ${r[1]}, ${q(a.key)})`)).join(',\n')};
`;
fs.writeFileSync(path.join(ROOT, 'data', 'sql', 'db-world', 'hd_21_predmety.sql'), sql);

// Addon: texty modifikatoru pro popisek koristi v okne lootu a hodu (Loot.lua, zprava LR serveru).
const lua = `-- Hero Defense: texty modifikatoru itemu (enchanty ${HD_ENCHANT_AFFIX} + typ x 1000 + hodnota, uroven
-- ${HD_ENCHANT_TIER} + tier). VYGENEROVANO: node tools/data/gen_items.js, needitovat rucne.
HD_ENCHANT_AFFIX = ${HD_ENCHANT_AFFIX}
HD_ENCHANT_TIER = ${HD_ENCHANT_TIER}
HD_AFFIX_TEXTS = {
${AFFIXES.map(a => `    [${a.id}] = ${JSON.stringify(a.text)},`).join('\n')}
}
`;
fs.writeFileSync(path.join(ROOT, 'addon', 'HeroDefense', 'ItemAffixes.lua'), lua);
console.log('addon:  addon/HeroDefense/ItemAffixes.lua');
console.log(`SQL:    data/sql/db-world/hd_21_predmety.sql (${items.length} itemu)`);

if (BENILLA) {
    const rs = `//! Hero Defense: nazvy modifikatoru itemu v popisku (enchanty instance itemu ze serveru,
//! \`core\` \`hd_items.cpp\`). VYGENEROVANO: \`node tools/items/gen_items.js\` v \`core\`, needitovat rucne.
//! Ve verzi pro WotLK: \`node tools/data/gen_items.js <benilla-wotlk>\` v modulu \`mod-hero-defense\`.
//!
//! Id enchantu: [\`HD_ENCHANT_AFFIX\`] + typ x 1000 + hodnota, uroven itemu [\`HD_ENCHANT_TIER\`] + tier.
//! Klient je nema v \`SpellItemEnchantment.dbc\`, proto je ukazatel popisku dostane odsud.

/// Zacatek id enchantu modifikatoru.
pub const HD_ENCHANT_AFFIX: u32 = ${HD_ENCHANT_AFFIX};
/// Zacatek id enchantu urovne itemu.
pub const HD_ENCHANT_TIER: u32 = ${HD_ENCHANT_TIER};

/// (typ, text s \`%d\` za hodnotu).
pub const HD_AFFIX_TEXTS: [(u32, &str); ${AFFIXES.length}] = [
${AFFIXES.map(a => `    (${a.id}, ${JSON.stringify(a.text)}),`).join('\n')}
];

/// Nazvy vsech enchantu Hero Defense (hodnoty 1 az 999, urovne 1 az 3) pro tabulku nazvu enchantu.
pub fn hd_enchant_names() -> impl Iterator<Item = (u32, String)> {
    let tiers = (1..=3).map(|t| (HD_ENCHANT_TIER + t, format!("Uroven predmetu {t}")));
    let affixes = HD_AFFIX_TEXTS.iter().flat_map(|&(id, text)| {
        (1..1000).map(move |v| {
            (
                HD_ENCHANT_AFFIX + id * 1000 + v,
                text.replace("%d", &v.to_string()),
            )
        })
    });
    tiers.chain(affixes)
}
`;
    const out = path.join(BENILLA, 'crates', 'benilla-app', 'src', 'hero_defense', 'item_names.rs');
    fs.writeFileSync(out, rs);
    console.log(`klient: ${out}`);
}
