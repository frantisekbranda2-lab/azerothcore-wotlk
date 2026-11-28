// Prevod klienta: v souborech s konflikty po `git apply --3way` ponecha stranu WotLK ("ours") a vypise,
// ktere zasahy Hero Defense tim vypadly (stranu 1.12, "theirs"), aby se daly doplnit rucne.
//   node klient_konflikty.js            vyresi vsechny soubory s konflikty a zapise prehled
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');
const REPO = 'E:/Git_projects/HeroDefenseWotlk/benilla-wotlk';
const files = execFileSync('git', ['-C', REPO, 'diff', '--name-only', '--diff-filter=U'], { encoding: 'utf8' })
    .split(/\r?\n/).filter(Boolean);
let report = '';
let blocks = 0;
for (const f of files) {
    const p = path.join(REPO, f);
    const lines = fs.readFileSync(p, 'utf8').split('\n');
    const out = [];
    let mode = 0;       // 0 mimo, 1 ours, 2 theirs
    let theirs = [];
    let oursStart = 0;
    for (const line of lines) {
        if (line.startsWith('<<<<<<< ')) { mode = 1; theirs = []; oursStart = out.length + 1; continue; }
        if (mode === 1 && line.startsWith('=======')) { mode = 2; continue; }
        if (mode === 2 && line.startsWith('>>>>>>> ')) {
            mode = 0; blocks++;
            report += `\n##### ${f} (radek ${oursStart}, strana 1.12: ${theirs.length} radku)\n` + theirs.join('\n') + '\n';
            continue;
        }
        if (mode === 2) { theirs.push(line); continue; }
        out.push(line);
    }
    fs.writeFileSync(p, out.join('\n'));
}
fs.writeFileSync('E:/Git_projects/HeroDefenseWotlk/hd112_konflikty.txt', report);
console.log(`souboru: ${files.length}, bloku: ${blocks}; strana 1.12 ulozena do hd112_konflikty.txt`);
