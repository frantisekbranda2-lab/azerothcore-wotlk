// Chyby prekladace u jednoho nebo vice souboru i s radkem zdrojaku.
//   node ctx.js soubor.cpp [dalsi.cpp ...]      (bez parametru: vsechny soubory)
const fs = require('fs');
const LOG = 'E:/Git_projects/HeroDefenseWotlk/sestaveni_modulu.log';
const DIR = 'E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/src/';
const want = process.argv.slice(2);
const seen = new Set();
const byLine = new Map();
for (const line of fs.readFileSync(LOG, 'utf8').split(/\r?\n/)) {
    const m = line.match(/([\w.]+)\((\d+)(?:,(\d+))?\): (?:fatal )?error (C\d+|LNK\d+): (.*?)(?: \[E:.*\])?$/);
    if (!m) continue;
    if (want.length && !want.includes(m[1])) continue;
    if (/^\s+(with|and|\[|\]|_Ty=)/.test(m[5])) continue;     // pokracovani hlasky sablony
    const key = `${m[1]}:${m[2]}`;
    const msg = `${m[4]} ${m[5]}`;
    if (seen.has(key + msg)) continue;
    seen.add(key + msg);
    if (!byLine.has(key)) byLine.set(key, []);
    byLine.get(key).push(msg);
}
const cache = new Map();
function src(file, n) {
    if (!cache.has(file)) {
        try { cache.set(file, fs.readFileSync(DIR + file, 'utf8').split(/\r?\n/)); } catch (e) { cache.set(file, []); }
    }
    return (cache.get(file)[n - 1] || '').trim();
}
const keys = [...byLine.keys()].sort((a, b) => {
    const [fa, la] = a.split(':'), [fb, lb] = b.split(':');
    return fa === fb ? la - lb : fa.localeCompare(fb);
});
for (const key of keys) {
    const [file, n] = key.split(':');
    console.log(`${key}  | ${src(file, +n).slice(0, 170)}`);
    for (const msg of byLine.get(key).slice(0, 2)) console.log(`      ${msg.slice(0, 200)}`);
}
console.log(`-- radku s chybou: ${keys.length}`);
