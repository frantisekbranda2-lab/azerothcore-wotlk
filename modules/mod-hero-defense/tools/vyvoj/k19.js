// Klient, davka 19: bity rodiny kouzel hrdinu stejne jako na serveru 3.3.5a (hd_hero_spell_patches.cpp).
// Server nastavuje 64 bitu z verze 1.12 (dolni slovo puvodni bity, horni slovo vlastni bit kouzla)
// a treti slovo nuluje. Klient 3.3.5a ma v Spell.dbc 96 bitu a ve vyssich slovech bity jinych kouzel:
// modifikator jednoho naseho kouzla by pak v popiscich a cooldownech sahl i na jine. Radek
// `s.spell_family_flags |= 1u128 << N;` se proto meni na presnou hodnotu ze serveru.
const fs = require('fs');
const { execFileSync } = require('child_process');
const FILE = 'E:/Git_projects/HeroDefenseWotlk/benilla-wotlk/crates/benilla-formats/src/spells/hero_defense_heroes.rs';
const MYSQL_112 = 'C:/Program Files/MariaDB 12.3/bin/mysql.exe';

const raw = fs.readFileSync(FILE, 'utf8');
const crlf = raw.includes('\r\n');
const lines = raw.replace(/\r\n/g, '\n').split('\n');
const ids = [...raw.matchAll(/spells\.get_mut\(&(\d+)\)/g)].map(m => Number(m[1]));
const out = execFileSync(MYSQL_112, ['-umangos', '-pmangos', '-N', '-B', 'mangos', '-e',
    `SELECT entry, spellFamilyFlags FROM spell_template WHERE entry IN (${ids.join(',')}) ORDER BY entry, build DESC`], { encoding: 'utf8' });
const flags = new Map();
for (const l of out.split(/\r?\n/)) {
    const [id, f] = l.split('\t');
    if (id && !flags.has(Number(id))) flags.set(Number(id), BigInt(f));
}
let current = 0, changed = 0;
for (let i = 0; i < lines.length; i++) {
    const m = /spells\.get_mut\(&(\d+)\)/.exec(lines[i]);
    if (m) current = Number(m[1]);
    if (/^\s*s\.spell_family_flags \|= 1u128 << \d+;$/.test(lines[i])) {
        const f = flags.get(current);
        if (f === undefined) throw new Error(`kouzlo ${current} neni v databazi 1.12`);
        lines[i] = lines[i].replace(/s\.spell_family_flags \|= 1u128 << \d+;/, `s.spell_family_flags = 0x${f.toString(16)};`);
        changed++;
    }
}
fs.writeFileSync(FILE, crlf ? lines.join('\r\n') : lines.join('\n'));
console.log(`hero_defense_heroes.rs: ${changed} radku`);
