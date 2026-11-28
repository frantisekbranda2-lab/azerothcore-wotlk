// Porovna stavbu kouzel hrdinu (tools/heroes/spells.csv verze 1.12) mezi databazi 1.12
// (hd_spell_backup = puvodni radek Spell.dbc 1.12) a Spell.dbc 3.3.5a serveru: efekty, aury, cile.
// Vypis rika, ktera kouzla jdou prevest stejnymi cisly efektu a ktera maji v 3.3.5a jinou stavbu.
//   node porovnej_kouzla.js [vse]      "vse" vypise i shodna kouzla
// Jen cte: databazi 1.12 (MariaDB, mangos/mangos) a server/data/dbc/Spell.dbc.
const fs = require('fs');
const { execFileSync } = require('child_process');
const { spell } = require('./spell335.js');
const MYSQL = 'C:/Program Files/MariaDB 12.3/bin/mysql.exe';
const CSV = 'E:/Git_projects/HeroDefense/core/tools/heroes/spells.csv';

const rows = fs.readFileSync(CSV, 'utf8').split(/\r?\n/).filter(l => l && !l.startsWith('#'));
const head = rows.shift().split(';');
const ids = [];
const names = new Map();
for (const r of rows) {
    const f = r.split(';');
    const id = Number(f[0]);
    if (!id) continue;
    ids.push(id);
    names.set(id, `${f[head.indexOf('name')]} (class ${f[head.indexOf('class')]}, ${f[head.indexOf('cat')]})`);
}
const cols = ['entry', 'effect1', 'effect2', 'effect3', 'effectApplyAuraName1', 'effectApplyAuraName2', 'effectApplyAuraName3',
    'effectImplicitTargetA1', 'effectImplicitTargetA2', 'effectImplicitTargetA3', 'effectTriggerSpell1', 'effectTriggerSpell2',
    'effectTriggerSpell3', 'attributes', 'attributesEx', 'castingTimeIndex', 'durationIndex', 'rangeIndex', 'spellFamilyName'];
const sql = `SELECT ${cols.join(',')} FROM hd_spell_backup WHERE entry IN (${ids.join(',')}) ORDER BY entry, build DESC`;
const out = execFileSync(MYSQL, ['-umangos', '-pmangos', '-N', '-B', 'mangos', '-e', sql], { encoding: 'utf8' });
const old = new Map();
for (const line of out.split(/\r?\n/)) {
    if (!line) continue;
    const f = line.split('\t').map(Number);
    if (!old.has(f[0])) old.set(f[0], f);   // nejnovejsi build
}
const all = process.argv[2] === 'vse';
let same = 0, diff = 0, missing = 0;
for (const id of ids) {
    const o = old.get(id), n = spell(id);
    if (!n) { console.log(`${id} ${names.get(id)}: NENI v 3.3.5a`); missing++; continue; }
    if (!o) { console.log(`${id} ${names.get(id)}: neni v zaloze 1.12`); continue; }
    const oe = `${o[1]}/${o[4]},${o[2]}/${o[5]},${o[3]}/${o[6]}`;
    const ne = `${n.effect[0]}/${n.aura[0]},${n.effect[1]}/${n.aura[1]},${n.effect[2]}/${n.aura[2]}`;
    const ot = `${o[7]},${o[8]},${o[9]}`, nt = n.targetA.join(',');
    const otr = `${o[10]},${o[11]},${o[12]}`, ntr = n.trigger.join(',');
    const equal = oe === ne && ot === nt;
    if (equal) same++; else diff++;
    if (!equal || all) {
        console.log(`${id} ${names.get(id)}${equal ? '  [shodne]' : ''}\n    1.12:   efekt/aura ${oe}  cile ${ot}  spousti ${otr}  cast ${o[15]} dur ${o[16]} range ${o[17]}` +
            `\n    3.3.5a: efekt/aura ${ne}  cile ${nt}  spousti ${ntr}  cast ${n.castIdx} dur ${n.durIdx} range ${n.rangeIdx}  "${n.name}"`);
    }
}
console.log(`\nshodna stavba efektu: ${same}, jina: ${diff}, v 3.3.5a chybi: ${missing}, celkem ${ids.length}`);
