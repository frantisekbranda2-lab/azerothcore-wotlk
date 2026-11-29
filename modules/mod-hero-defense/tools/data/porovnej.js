// Overeni vygenerovaneho SQL bez hry a bez zasahu do databaze serveru.
//   node tools/data/porovnej.js <soubor.sql> <tabulka[:podminka]> [dalsi tabulky...]
// Napr.: node tools/data/porovnej.js data/sql/db-world/hd_20_jednotky.sql hd_tower hd_tower_ability
//          "creature_template:entry BETWEEN 90300 AND 90659"
//
// Zalozi zkusebni databazi hd_zkouska, zkopiruje do ni vyjmenovane tabulky ze svetove databaze
// (acore_world, cele: generator z nich kopiruje vzorove radky), pusti nad ni soubor SQL a porovna
// tabulky radek po radku se svetovou databazi; podminka za dvojteckou zuzi jen porovnani.
// Vypise, kolik radku se lisi, a par prikladu. Zkusebni databazi nakonec smaze.
// Databaze WotLK musi bezet (port 3307); pouziva uzivatele root bez hesla, ktery je jen mistni.
const { execFileSync } = require('child_process');
const fs = require('fs');
const path = require('path');

const W = 'E:/Git_projects/HeroDefenseWotlk/';
const MYSQL = W + 'nastroje/mysql-8.4.9-winx64/bin/mysql.exe';
const BASE = ['--host=127.0.0.1', '--port=3307', '--user=root', '--batch', '--raw'];
const SCRATCH = 'hd_zkouska';
const WORLD = 'acore_world';

function sql(db, text, opts = {}) {
    const args = BASE.concat(opts.names === false ? ['--skip-column-names'] : [], db ? [db] : []);
    return execFileSync(MYSQL, args, { input: text, encoding: 'utf8', maxBuffer: 256 * 1024 * 1024 });
}

const [file, ...specs] = process.argv.slice(2);
if (!file || !specs.length) {
    console.error('pouziti: node porovnej.js <soubor.sql> <tabulka[:podminka]> ...');
    process.exit(2);
}
const tables = specs.map(s => {
    const i = s.indexOf(':');
    return i < 0 ? { name: s, where: '1' } : { name: s.slice(0, i), where: s.slice(i + 1) };
});

sql(null, `DROP DATABASE IF EXISTS \`${SCRATCH}\`; CREATE DATABASE \`${SCRATCH}\`;`);
let bad = 0;
try {
    for (const t of tables)
        sql(null, `CREATE TABLE \`${SCRATCH}\`.\`${t.name}\` LIKE \`${WORLD}\`.\`${t.name}\`;
                   INSERT INTO \`${SCRATCH}\`.\`${t.name}\` SELECT * FROM \`${WORLD}\`.\`${t.name}\`;`);
    sql(SCRATCH, fs.readFileSync(path.resolve(file), 'utf8'));
    for (const t of tables) {
        const cols = sql(null, `SELECT COLUMN_NAME FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = '${WORLD}' AND TABLE_NAME = '${t.name}' ORDER BY ORDINAL_POSITION;`, { names: false })
            .split('\n').map(c => c.trim()).filter(Boolean);
        // Cisla s desetinnou carkou porovnavat zaokrouhlena: FLOAT ulozi 1.08 jako 1.0800000429.
        const types = {};
        for (const l of sql(null, `SELECT COLUMN_NAME, DATA_TYPE FROM information_schema.COLUMNS WHERE TABLE_SCHEMA = '${WORLD}' AND TABLE_NAME = '${t.name}';`, { names: false }).split('\n')) {
            const [c, ty] = l.split('\t');
            if (c) types[c.trim()] = (ty || '').trim();
        }
        const expr = cols.map(c => (types[c] === 'float' || types[c] === 'double') ? `ROUND(\`${c}\`, 3)` : `\`${c}\``).join(', ');
        const onlyNew = sql(null, `SELECT ${expr} FROM \`${SCRATCH}\`.\`${t.name}\` WHERE ${t.where} EXCEPT SELECT ${expr} FROM \`${WORLD}\`.\`${t.name}\` WHERE ${t.where};`, { names: false }).split('\n').filter(Boolean);
        const onlyOld = sql(null, `SELECT ${expr} FROM \`${WORLD}\`.\`${t.name}\` WHERE ${t.where} EXCEPT SELECT ${expr} FROM \`${SCRATCH}\`.\`${t.name}\` WHERE ${t.where};`, { names: false }).split('\n').filter(Boolean);
        const total = sql(null, `SELECT COUNT(*) FROM \`${SCRATCH}\`.\`${t.name}\` WHERE ${t.where};`, { names: false }).trim();
        const same = onlyNew.length === 0 && onlyOld.length === 0;
        if (!same) bad++;
        console.log(`${same ? 'stejne ' : 'ROZDIL '} ${t.name}: radku ${total}, jen ve vygenerovanem ${onlyNew.length}, jen v databazi ${onlyOld.length}`);
        if (!same) {
            // Radky se stejnym klicem (prvni sloupec): ktere sloupce se lisi a kolikrat.
            const oldByKey = new Map(onlyOld.map(r => [r.split('\t')[0], r.split('\t')]));
            const byCol = new Map();
            let unmatched = 0;
            for (const r of onlyNew) {
                const n = r.split('\t'), o = oldByKey.get(n[0]);
                if (!o) { unmatched++; continue; }
                cols.forEach((c, i) => {
                    if (n[i] === o[i]) return;
                    const e = byCol.get(c) || { count: 0, sample: `${n[0]}: databaze ${o[i]}, vygenerovano ${n[i]}` };
                    e.count++;
                    byCol.set(c, e);
                });
            }
            for (const [c, e] of byCol) console.log(`   sloupec ${c}: lisi se v ${e.count} radcich (napr. ${e.sample.slice(0, 160)})`);
            if (unmatched || onlyOld.length !== onlyNew.length) {
                console.log(`   radky bez protejsku: vygenerovane ${unmatched}, v databazi ${onlyOld.length - (onlyNew.length - unmatched)}`);
                for (const r of onlyNew.filter(r => !oldByKey.has(r.split('\t')[0])).slice(0, 3)) console.log('   + ' + r.replace(/\t/g, ' | ').slice(0, 200));
            }
        }
    }
} finally {
    sql(null, `DROP DATABASE IF EXISTS \`${SCRATCH}\`;`);
}
process.exit(bad ? 1 : 0);
