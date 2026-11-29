// Zkouska addonu HeroDefense bez okna a bez vykreslovani (priklad klienta addon_harness).
//   node addon_bez_okna.js [scenar] [--vse]
// Vychozi scenar je addon_scenar.txt vedle tohoto souboru. Bez --vse vypise jen kroky, ktere
// skoncily chybou, a souhrn; s --vse kazdy krok i s odpovedi.
//
// Addon se nacte do rozhrani klienta (puvodni FrameXML 3.3.5a + addon), nic se nekresli a zadny
// server neni potreba. Kroky scenare (prvni znak radku):
//   # poznamka
//   @ S;L;0;30;...        zprava serveru: udalost CHAT_MSG_ADDON ("HD", radek, "WHISPER", jmeno hrace)
//   ! JMENO|arg1|arg2     jina udalost; argument z cislic se posle jako cislo, jiny jako text
//   ~ 0.5                 jeden snimek rozhrani (OnUpdate) dane delky v sekundach
//   > kod Lua             vyhodnoti kod (musi vracet hodnotu); pokracuje na dalsich radcich
//                         odsazenych aspon jednou mezerou
// Odeslane prikazy addonu (SendAddonMessage) scenar zachyti sam: viz HDT.sent ve scenari.
// Sestaveni nastroje: v benilla-wotlk `cargo build -p benilla-app --example addon_harness`.
const fs = require('fs');
const path = require('path');
const { spawnSync } = require('child_process');

const W = 'E:/Git_projects/HeroDefenseWotlk/';
const EXE = W + 'benilla-wotlk/target/debug/examples/addon_harness.exe';
const ADDONS = W + 'azerothcore/modules/mod-hero-defense/addon';
const args = process.argv.slice(2);
const all = args.includes('--vse');
const file = args.find(a => !a.startsWith('--')) || path.join(__dirname, 'addon_scenar.txt');

const steps = [];   // { kind, text, line }
const lines = fs.readFileSync(file, 'utf8').replace(/\r/g, '').split('\n');
for (let i = 0; i < lines.length; i++) {
    const l = lines[i];
    if (!l.trim() || l[0] === '#') continue;
    const rest = l.slice(1).trim();
    if (l[0] === '@') steps.push({ kind: 'msg', text: rest, line: i + 1 });
    else if (l[0] === '!') steps.push({ kind: 'event', text: rest, line: i + 1 });
    else if (l[0] === '~') steps.push({ kind: 'tick', text: rest, line: i + 1 });
    else if (l[0] === '>') {
        let code = rest;
        while (i + 1 < lines.length && /^\s+\S/.test(lines[i + 1])) code += '\n' + lines[++i].trim();
        steps.push({ kind: 'eval', text: code, line: i + 1 });
    } else throw new Error(`${file}:${i + 1}: neznamy krok: ${l}`);
}

const argv = [ADDONS, '--probe', 'HeroDefense'];
for (const s of steps) {
    if (s.kind === 'msg') argv.push('--event', 'CHAT_MSG_ADDON', '--arg', 'HD', '--arg', s.text, '--arg', 'WHISPER', '--arg', 'Harness');
    else if (s.kind === 'event') {
        const [name, ...a] = s.text.split('|');
        argv.push('--event', name);
        // Cislo jde jako cislo (klient posila napr. cislo tasky nebo level), ostatni jako text.
        for (const x of a) argv.push(/^-?\d+(\.\d+)?$/.test(x) ? '--num' : '--arg', x);
    } else if (s.kind === 'tick') argv.push('--tick', s.text);
    else argv.push('--eval', s.text);
}

if (!fs.existsSync(EXE)) {
    console.error('Chybi ' + EXE + '\nSestav: cargo build -p benilla-app --example addon_harness (ve slozce benilla-wotlk)');
    process.exit(2);
}
const env = Object.assign({}, process.env, { WOW_INSTALL: process.env.WOW_INSTALL || 'E:\\Git_projects\\World.of.Warcraft.3.3.5a' });
const run = spawnSync(EXE, argv, { env, encoding: 'utf8', maxBuffer: 64 * 1024 * 1024 });
if (run.error) { console.error(String(run.error)); process.exit(2); }
const out = (run.stdout || '').replace(/\r/g, '');

// Hlavicka: chyby nacteni a zacatku sezeni.
const head = out.split('\n\n  ')[0];
const loadErrs = (head.match(/load errors: (\d+)/) || [])[1];
const sessErrs = (head.match(/session errors: (\d+)/) || [])[1];
console.log(`nacteni: ${loadErrs} chyb, zacatek sezeni: ${sessErrs} chyb`);
if (loadErrs !== '0' || sessErrs !== '0' || all) console.log(head.split('\n').filter(l => l.trim()).slice(1).map(l => '  ' + l.trim().slice(0, 300)).join('\n'));

// Odpovedi kroku jdou ve stejnem poradi jako kroky: "\n  <krok>\n    <odpoved>".
const blocks = out.split(/\n\n  (?=\S)/).slice(1);
let bad = 0;
blocks.forEach((b, i) => {
    const s = steps[i];
    const nl = b.lastIndexOf('\n    = ') >= 0 ? b.lastIndexOf('\n    = ') : b.search(/\n    (ERROR|SYNTAX|=)/);
    const answer = (nl >= 0 ? b.slice(nl) : b).trim();
    const failed = /ERROR:|SYNTAX:|RAISED:/.test(answer);
    if (failed) bad++;
    if (failed || all) {
        const what = s ? `${s.kind === 'msg' ? '@' : s.kind === 'event' ? '!' : s.kind === 'tick' ? '~' : '>'} ${s.text.split('\n')[0].slice(0, 110)}` : '?';
        console.log(`${failed ? 'CHYBA' : 'ok   '} radek ${s ? s.line : '?'}: ${what}`);
        console.log(answer.split('\n').map(l => '      ' + l.trim().slice(0, 400)).join('\n'));
    }
});
if (blocks.length !== steps.length) console.log(`POZOR: kroku ${steps.length}, odpovedi ${blocks.length} (vystup nastroje se neda sparovat)`);
console.log(`kroku ${steps.length}, s chybou ${bad}`);
if (run.stderr && run.stderr.trim() && all) console.log('--- stderr\n' + run.stderr.slice(-2000));
process.exit(bad || loadErrs !== '0' || sessErrs !== '0' ? 1 : 0);
