// Hleda v Spell.dbc 3.3.5a kouzla vhodna jako "nosice" stavebnich kouzel Hero Defense: mireni na
// zem, okamzita, bez ceny, cooldownu, vizualu a pozadavku, ktera hraci normalne nemaji.
//   node najdi_nosice.js [kolik]
const fs = require('fs');
const FILE = 'E:/Git_projects/HeroDefenseWotlk/server/data/dbc/Spell.dbc';
const buf = fs.readFileSync(FILE);
const count = buf.readUInt32LE(4), recSize = buf.readUInt32LE(12), strStart = 20 + count * recSize;
const str = off => { let e = strStart + off; while (buf[e]) e++; return buf.toString('utf8', strStart + off, e); };
const want = Number(process.argv[2] || 40);
const out = [];
for (let r = 0; r < count; r++) {
    const o = 20 + r * recSize;
    const u = f => buf.readUInt32LE(o + f * 4), i = f => buf.readInt32LE(o + f * 4);
    const targets = u(16);
    if (!(targets & 0x40) || (targets & ~0x40)) continue;          // jen misto na zemi
    if (u(28) !== 1) continue;                                      // okamzite
    if (u(29) || u(30) || u(205) || u(204)) continue;               // bez cooldownu a GCD kategorie
    if (u(42) || u(43) || u(44) || u(45)) continue;                 // bez many
    if (u(131) || u(132)) continue;                                 // bez vizualu
    if (u(208)) continue;                                           // bez rodiny (neni kouzlo class)
    if (u(4) & 0xC0) continue;                                      // ne pasivni, ne skryte v klientu
    if (u(5) & 0x44) continue;                                      // ne kanal
    let ok = true;
    for (let k = 0; k < 8; k++) if (i(52 + k) > 0) ok = false;      // bez reagencii
    if (i(68) >= 0 || u(50) || u(51) || u(18)) ok = false;          // bez predmetu, totemu, spell focus
    if (u(12) || u(14) || u(20) || u(21)) ok = false;               // bez postoje a stavu aury
    if (!ok) continue;
    const eff = [u(71), u(72), u(73)];
    if (![3, 28, 77].includes(eff[0]) || eff[1] || eff[2]) continue; // dummy, vyvolani nebo skript
    out.push({ id: u(0), name: str(u(136)), eff: eff[0], tA: u(86), range: u(46), dur: u(40), icon: u(133) });
}
console.log(`kandidatu: ${out.length}`);
for (const s of out.slice(0, want)) console.log(`${s.id} "${s.name}" eff=${s.eff} tA=${s.tA} range=${s.range} dur=${s.dur} icon=${s.icon}`);
