// Generuje data/sql/db-world/hd_13_startovni_vybava.sql: startovni vybava hrdinu jako ve verzi 1.12.
//   node gen_start_gear.js [cesta k CharStartOutfit.dbc]
//
// Ve verzi 1.12 byla startovni vybava v tabulce playercreateinfo_item (hero_defense_heroes.sql ji
// orezal na sloty hry a pro vsechny rasy vzal vybavu "vzorove" rasy class). AzerothCore ma puvodni
// vybavu v CharStartOutfit.dbc a tabulka playercreateinfo_item ji jen doplnuje: radek s mnozstvim -1
// predmet z vybavy v DBC vyradi, kladne mnozstvi predmet prida. Modul bere startovni vybavu hrdiny
// z tabulky (HdResetGear, HdTidyStartGear), proto bez techto radku hrdina po startu hry nemel nic.
const fs = require('fs');
const path = require('path');

const DBC = process.argv[2] || 'E:/Git_projects/HeroDefenseWotlk/server/data/dbc/CharStartOutfit.dbc';
const OUT = path.join(__dirname, '../../data/sql/db-world/hd_13_startovni_vybava.sql');
const CLASSES = [1, 3, 7, 8, 9];
// Vybava z 1.12 (playercreateinfo_item po hero_defense_heroes.sql), stejna pro vsechny rasy.
// Shaman zacina bez zbrane (dostane ji podle stromu talentu), stit Warriora dava modul.
const GEAR = {
    1: [[39, "Recruit's Pants"], [40, "Recruit's Boots"], [25, 'Worn Shortsword']],
    3: [[147, "Rugged Trapper's Pants"], [129, "Rugged Trapper's Boots"], [2508, 'Old Blunderbuss']],
    7: [[153, 'Primitive Kilt']],
    8: [[56, "Apprentice's Robe"], [1395, "Apprentice's Pants"], [55, "Apprentice's Boots"], [35, 'Bent Staff']],
    9: [[57, "Acolyte's Robe"], [1396, "Acolyte's Pants"], [59, "Acolyte's Shoes"], [35, 'Bent Staff']],
};
const CLASS_NAME = { 1: 'Melee (Warrior)', 3: 'Ranged (Hunter)', 7: 'Shaman', 8: 'Spell (Mage)', 9: 'DoT (Warlock)' };

const b = fs.readFileSync(DBC);
if (b.toString('latin1', 0, 4) !== 'WDBC') throw new Error('neni DBC: ' + DBC);
const rows = b.readUInt32LE(4), size = b.readUInt32LE(12);
// Zaznam: id (4), rasa, class, pohlavi, sada (4 x 1), 24 x cislo predmetu (int32), pak vzhledy a sloty.
const remove = new Map();   // "rasa;class" -> Set(predmet)
for (let i = 0; i < rows; i++) {
    const o = 20 + i * size;
    const race = b.readUInt8(o + 4), cls = b.readUInt8(o + 5);
    if (!CLASSES.includes(cls)) continue;
    const key = race + ';' + cls;
    if (!remove.has(key)) remove.set(key, new Set());
    for (let j = 0; j < 24; j++) {
        const item = b.readInt32LE(o + 8 + j * 4);
        if (item > 0) remove.get(key).add(item);
    }
}

const out = [];
out.push('-- Hero Defense: startovni vybava hrdinu jako ve verzi 1.12. GENEROVANO: tools/prevod/gen_start_gear.js,');
out.push('-- neupravovat rucne. Jde spustit opakovane. Projevi se po restartu serveru.');
out.push('--');
out.push('-- AzerothCore ma puvodni startovni vybavu v CharStartOutfit.dbc; tabulka playercreateinfo_item ji');
out.push('-- doplnuje: mnozstvi -1 predmet z vybavy v DBC vyradi, kladne mnozstvi predmet prida. Modul bere');
out.push('-- startovni vybavu hrdiny z teto tabulky (HdResetGear na zacatku hry, HdTidyStartGear).');
out.push('--');
out.push('-- 1) Puvodni vybava 5 class hry pryc (kosile, jidlo, Hearthstone, munice, zbrane mimo sloty hry');
out.push('--    a vybava, ktera se lisi podle rasy).');
out.push('-- 2) Vybava hry, stejna pro vsechny rasy: nohy, boty, u casteru roba, a zbran (Ranged puska, Melee');
out.push('--    mec, casteri hul). Shaman zacina bez zbrane, stit Warriora dava modul (HdEnsureClassBonus).');
out.push('DELETE FROM `playercreateinfo_item` WHERE `class` IN (' + CLASSES.join(', ') + ');');
out.push('');
let n = 0;
for (const key of [...remove.keys()].sort((a, c) => {
    const [ra, ca] = a.split(';').map(Number), [rb, cb] = c.split(';').map(Number);
    return ca - cb || ra - rb;
})) {
    const [race, cls] = key.split(';').map(Number);
    const items = [...remove.get(key)].sort((x, y) => x - y);
    if (!items.length) continue;
    out.push('INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES');
    out.push(items.map(it => `(${race}, ${cls}, ${it}, -1, 'Hero Defense: puvodni vybava pryc')`).join(',\n') + ';');
    n += items.length;
}
out.push('');
for (const cls of CLASSES) {
    out.push(`-- ${CLASS_NAME[cls]}`);
    out.push('INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES');
    out.push(GEAR[cls].map(([it, name]) => `(0, ${cls}, ${it}, 1, 'Hero Defense: ${name.replace(/'/g, "''")}')`).join(',\n') + ';');
}
fs.writeFileSync(OUT, out.join('\n') + '\n');
console.log(`${path.basename(OUT)}: ${remove.size} kombinaci rasy a class, ${n} vyrazenych predmetu`);
