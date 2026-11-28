// Prevod skriptu addonu a menu z Lua 5.0 (klient 1.12) na Lua 5.1 (klient 3.3.5a).
//
//   node lua51.js            projde addon/HeroDefense/*.lua a glue/HeroDefenseGlue/*.lua
//
// Dela jen jazykove rozdily, ktere jdou prevest mechanicky:
//   for k, v in tabulka do      ->  for k, v in pairs(tabulka) do     (5.1 chce iterator)
//   string.gfind                ->  string.gmatch
//   math.mod                    ->  math.fmod
// Jde spustit opakovane (uz prevedene radky nemeni). Rozdily v API klienta (jmena oken puvodniho
// rozhrani, navratove hodnoty funkci) se opravuji rucne.
const fs = require('fs');
const path = require('path');
const ROOT = path.join(__dirname, '..', '..');
const DIRS = [path.join(ROOT, 'addon', 'HeroDefense'), path.join(ROOT, 'glue', 'HeroDefenseGlue')];

let total = 0;
for (const dir of DIRS) {
    for (const name of fs.readdirSync(dir)) {
        if (!name.endsWith('.lua')) continue;
        const file = path.join(dir, name);
        const before = fs.readFileSync(file, 'utf8');
        let n = 0;
        let text = before.replace(/\bfor(\s+[\w_, ]+?\s+)in\s+(.+?)\s+do\b/g, (all, vars, expr) => {
            const e = expr.trim();
            // Iterator je volani funkce (pairs, ipairs, string.gmatch, vlastni funkce...): nechat.
            if (/\)$/.test(e) && !/^\{/.test(e)) return all;
            if (/^(pairs|ipairs|next)\b/.test(e)) return all;
            n++;
            return `for${vars}in pairs(${e}) do`;
        });
        text = text.replace(/\bstring\.gfind\b/g, () => { n++; return 'string.gmatch'; });
        text = text.replace(/\bmath\.mod\(/g, () => { n++; return 'math.fmod('; });
        if (text !== before) fs.writeFileSync(file, text);
        if (n) console.log(`${path.basename(dir)}/${name}: ${n}`);
        total += n;
    }
}
console.log(`celkem uprav: ${total}`);
