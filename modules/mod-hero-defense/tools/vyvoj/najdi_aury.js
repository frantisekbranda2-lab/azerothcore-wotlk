// Hleda v Spell.dbc 3.3.5a nahrady za vizualni aury Hero Defense, ktere ve verzi 3.3.5a nejsou.
//   node najdi_aury.js dummy          neskodne aury bez vizualu (ikona buffu od hrdiny)
//   node najdi_aury.js jmeno <text>   kouzla podle casti jmena (napr. "Disease Cloud", "Roots", "Earthbind")
const fs = require('fs');
const buf = fs.readFileSync('E:/Git_projects/HeroDefenseWotlk/server/data/dbc/Spell.dbc');
const count = buf.readUInt32LE(4), recSize = buf.readUInt32LE(12), strStart = 20 + count * recSize;
const str = off => { let e = strStart + off; while (buf[e]) e++; return buf.toString('utf8', strStart + off, e); };
const [mode, text] = process.argv.slice(2);
let n = 0;
for (let r = 0; r < count && n < 60; r++) {
    const o = 20 + r * recSize;
    const u = f => buf.readUInt32LE(o + f * 4);
    const name = str(u(136));
    const eff = [u(71), u(72), u(73)], aura = [u(95), u(96), u(97)];
    if (mode === 'dummy') {
        if (eff[0] !== 6 || eff[1] || eff[2] || aura[0] !== 4) continue;
        if (u(131) || u(132) || u(208) || (u(4) & 0xC0) || u(86) !== 1) continue;
        if (u(28) !== 1 || u(42)) continue;
    } else if (!name.toLowerCase().includes(String(text).toLowerCase())) continue;
    n++;
    console.log(`${u(0)} "${name}" eff=${eff} aura=${aura} tA=${u(86)} vis=${u(131)}/${u(132)} icon=${u(133)} attr=0x${u(4).toString(16)} dur=${u(40)} fam=${u(208)}`);
}
