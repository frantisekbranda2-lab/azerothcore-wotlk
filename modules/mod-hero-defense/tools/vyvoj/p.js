// Rucni upravy prelozenych souboru modulu: presne nahrady textu se zachovanim koncu radku.
//   const p = require('./p.js'); p('soubor.cpp', [[stare, nove], [stare, nove, 'all']]);
const fs = require('fs');
const DIR = 'E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/src/';
module.exports = function (file, pairs) {
    const raw = fs.readFileSync(DIR + file, 'utf8');
    const crlf = raw.includes('\r\n');
    let s = raw.replace(/\r\n/g, '\n');
    for (const [a, b, all] of pairs) {
        const n = s.split(a).length - 1;
        if (n === 0) throw new Error(`${file}: nenalezeno: ${a.slice(0, 90)}`);
        if (n > 1 && !all) throw new Error(`${file}: vicekrat (${n}): ${a.slice(0, 90)}`);
        s = s.split(a).join(b);
    }
    fs.writeFileSync(DIR + file, crlf ? s.replace(/\n/g, '\r\n') : s);
    console.log(`${file}: ${pairs.length} uprav`);
};
