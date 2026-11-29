// Presne nahrady textu v souborech jadra AzerothCore (koren repozitare), jako pk.js pro klienta.
//   const pj = require('./pj.js'); pj('src/server/game/.../soubor.cpp', [[stare, nove], [stare, nove, 'all']]);
// Davku jde pustit znovu: nahrada, ktera uz v souboru je, se preskoci.
const fs = require('fs');
const DIR = 'E:/Git_projects/HeroDefenseWotlk/azerothcore/';
module.exports = function (file, pairs) {
    const raw = fs.readFileSync(DIR + file, 'utf8');
    const crlf = raw.includes('\r\n');
    let s = raw.replace(/\r\n/g, '\n');
    let done = 0;
    for (const [a, b, all] of pairs) {
        const n = s.split(a).length - 1;
        if (n === 0 && s.includes(b)) continue;
        if (n === 0) throw new Error(`${file}: nenalezeno: ${a.slice(0, 90)}`);
        if (n > 1 && !all) throw new Error(`${file}: vicekrat (${n}): ${a.slice(0, 90)}`);
        s = s.split(a).join(b);
        done++;
    }
    fs.writeFileSync(DIR + file, crlf ? s.replace(/\n/g, '\r\n') : s);
    console.log(`${file}: ${done} z ${pairs.length} uprav`);
};
