// Nahled do Spell.dbc serveru 3.3.5a (server/data/dbc): existence kouzla a jeho stavba (efekty,
// cile, mireni). Pomucka pri prevodu kouzel Hero Defense z 1.12; nic nezapisuje.
//   node spell335.js 13808 25823 ...      vypise radky danych kouzel
//   const { spell } = require('./spell335.js');  spell(id) -> objekt nebo null
const fs = require('fs');
const FILE = 'E:/Git_projects/HeroDefenseWotlk/server/data/dbc/Spell.dbc';
let buf, count, fields, recSize, strStart, index;
function load() {
    if (buf) return;
    buf = fs.readFileSync(FILE);
    if (buf.toString('latin1', 0, 4) !== 'WDBC') throw new Error('Spell.dbc: spatna hlavicka');
    count = buf.readUInt32LE(4); fields = buf.readUInt32LE(8); recSize = buf.readUInt32LE(12);
    strStart = 20 + count * recSize;
    index = new Map();
    for (let i = 0; i < count; i++) index.set(buf.readUInt32LE(20 + i * recSize), 20 + i * recSize);
}
function str(off) {
    let e = strStart + off;
    while (buf[e]) e++;
    return buf.toString('utf8', strStart + off, e);
}
function spell(id) {
    load();
    const o = index.get(id);
    if (o === undefined) return null;
    const u = f => buf.readUInt32LE(o + f * 4), i = f => buf.readInt32LE(o + f * 4), fl = f => buf.readFloatLE(o + f * 4);
    const three = (f, r = u) => [r(f), r(f + 1), r(f + 2)];
    return {
        id, name: str(u(136)), attr: u(4), attrEx: u(5), attrEx2: u(6), attrEx3: u(7), targets: u(16),
        castIdx: u(28), recovery: u(29), catRecovery: u(30), durIdx: u(40), power: u(41), mana: u(42),
        rangeIdx: u(46), speed: fl(47),
        effect: three(71), dieSides: three(74, i), basePoints: three(80, i), mechanic: three(83),
        targetA: three(86), targetB: three(89), radiusIdx: three(92), aura: three(95), amplitude: three(98),
        misc: three(110, i), miscB: three(113, i), trigger: three(116),
        family: u(208), familyFlags: [u(209), u(210), u(211)], startRecovery: u(205), startCat: u(204),
    };
}
module.exports = { spell };
if (require.main === module) {
    for (const a of process.argv.slice(2)) {
        const s = spell(Number(a));
        if (!s) { console.log(`${a}: NENI v 3.3.5a`); continue; }
        console.log(`${s.id} "${s.name}" eff=${s.effect} aura=${s.aura} tA=${s.targetA} tB=${s.targetB} misc=${s.misc} miscB=${s.miscB} bp=${s.basePoints} ` +
            `targets=0x${s.targets.toString(16)} attr=0x${s.attr.toString(16)} ex=0x${s.attrEx.toString(16)} cast=${s.castIdx} cd=${s.recovery}/${s.catRecovery} dur=${s.durIdx} range=${s.rangeIdx} speed=${s.speed} fam=${s.family}`);
    }
}
