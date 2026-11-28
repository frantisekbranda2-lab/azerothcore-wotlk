// Souhrn chyb prekladace MSVC z logu sestaveni modulu (anglicke hlasky, VSLANG=1033).
//   node errs.js [log] [rezim] [arg]    rezim: sum (vychozi) | list [soubor] | code Cxxxx
const fs = require('fs');
const log = process.argv[2] || 'E:/Git_projects/HeroDefenseWotlk/sestaveni_modulu.log';
const mode = process.argv[3] || 'sum';
const arg = process.argv[4] || '';
const text = fs.readFileSync(log, 'utf8');
const seen = new Set();
const errs = [];
for (const line of text.split(/\r?\n/)) {
    const m = line.match(/([\w.]+)\((\d+)(?:,(\d+))?\): (?:fatal )?error (C\d+|LNK\d+): (.*?)(?: \[E:.*\])?$/);
    if (!m) continue;
    const key = `${m[1]}:${m[2]}:${m[3]}:${m[4]}:${m[5]}`;
    if (seen.has(key)) continue;
    seen.add(key);
    errs.push({ file: m[1], line: +m[2], col: +(m[3] || 0), code: m[4], msg: m[5] });
}
function count(list, keyFn) {
    const c = new Map();
    for (const e of list) { const k = keyFn(e); if (k) c.set(k, (c.get(k) || 0) + 1); }
    return [...c.entries()].sort((a, b) => b[1] - a[1]);
}
const fmt = (list) => list.map(([k, n]) => `${k} x${n}`).join(' | ');
if (mode === 'sum') {
    console.log(`ruznych chyb: ${errs.length}`);
    console.log('== podle kodu: ' + count(errs, e => e.code).map(([k, n]) => `${k}:${n}`).join(' '));
    console.log('== podle souboru: ' + count(errs, e => e.file).map(([k, n]) => `${k}:${n}`).join(' '));
    console.log('== C2039 neni clenem: ' + fmt(count(errs.filter(e => e.code === 'C2039'), e => {
        const m = e.msg.match(/^(.+?) není členem: (.+?).?$/); return m ? `${m[2]}::${m[1]}` : e.msg; })));
    console.log('== C2065 nedeklarovano: ' + fmt(count(errs.filter(e => e.code === 'C2065'), e => (e.msg.match(/^([^:]+):/) || [])[1])));
    console.log('== C3861 funkce nenalezena: ' + fmt(count(errs.filter(e => e.code === 'C3861'), e => (e.msg.match(/^([^:]+):/) || [])[1])));
    console.log('== C2653/C2061/C2872 typy: ' + fmt(count(errs.filter(e => ['C2653', 'C2061', 'C2872', 'C2027'].includes(e.code)), e => e.code + ' ' + (e.msg.match(/^([^:]+):/) || [])[1])));
} else if (mode === 'list') {
    for (const e of errs) if (!arg || e.file === arg) console.log(`${e.file}:${e.line}: ${e.code} ${e.msg.slice(0, 190)}`);
} else if (mode === 'code') {
    for (const e of errs) if (e.code === arg) console.log(`${e.file}:${e.line}: ${e.msg.slice(0, 200)}`);
}
