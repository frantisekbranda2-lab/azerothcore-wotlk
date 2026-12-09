// Hero Defense: popisy kouzel hrdinu pro encyklopedii (src/hd_wiki.cpp).
// Z tools/data/spells.csv vyrobi src/hd_wiki_spells.h (kouzlo -> popis). Znacky popisu, ktere klient
// v popisku kouzla pocita podle hrdiny, prepise na obecny text:
//   {dmg:N}  -> N            {dmgw:N} -> poskozeni zbrane + N
//   {zbran}  -> podle zbrane {dps}    -> DPS zbrane
// Po zmene spells.csv: node tools/data/gen_wiki_spells.js (vedle gen_spells.js).
const fs = require('fs');
const path = require('path');

const MODULE = path.join(__dirname, '..', '..');
const lines = fs.readFileSync(path.join(__dirname, 'spells.csv'), 'utf8').split(/\r?\n/);
const header = lines.shift().split(';');
const out = [];
for (const line of lines) {
    if (!line.trim() || line.startsWith('#')) continue;
    const cells = line.split(';');
    if (cells.length !== header.length) throw new Error(`spatny pocet sloupcu: ${line}`);
    const r = {};
    header.forEach((h, i) => { r[h] = cells[i].trim(); });
    const text = r.description
        // "... poskozeni zbrane ({zbran})", "Sili s DPS zbrane ({dps})": zavorka s cislem hrdiny pryc.
        .replace(/ \(\{(zbran|dps)\}\)/g, '')
        .replace(/\{dmgw:([^}]*)\}/g, 'poskozeni zbrane + $1')
        .replace(/\{dmg:([^}]*)\}/g, '$1')
        .replace(/\{zbran\}/g, 'podle zbrane')
        .replace(/\{dps\}/g, 'DPS zbrane');
    if (/[{}"]/.test(text) || text.includes(String.fromCharCode(92))) throw new Error(`neznama znacka v popisu kouzla ${r.spell}: ${text}`);
    out.push(`        { ${Number(r.spell)}, "${text}" },     // ${r.name}`);
}

const hdr = `/*
 * Hero Defense - popisy kouzel hrdinu pro encyklopedii (hd_wiki.cpp).
 * VYGENEROVANO z tools/data/spells.csv (node tools/data/gen_wiki_spells.js), rucne neupravovat.
 */

#ifndef HERO_DEFENSE_WIKI_SPELLS_H
#define HERO_DEFENSE_WIKI_SPELLS_H

namespace HeroDefense
{
    struct HdWikiSpellText
    {
        uint32 spell;
        char const* text;
    };

    static HdWikiSpellText const HD_WIKI_SPELL_TEXTS[] =
    {
${out.join('\n')}
    };
}

#endif
`;
fs.writeFileSync(path.join(MODULE, 'src', 'hd_wiki_spells.h'), hdr);
console.log(`src/hd_wiki_spells.h: ${out.length} kouzel`);
