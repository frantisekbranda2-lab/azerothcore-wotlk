// Zkouska vsech kouzel hrdinu jedne class: postava se je nauci (.learn), zapne Auto boj (server je
// sesila sam podle sve podminky, i plosna na zem) a vypise z bojoveho logu klienta, co ktere kouzlo
// udelalo. Kouzla, ktera Auto boj nesesle, zkusi nakonec sesilat klient sam (na nejblizsiho nepritele).
//   node tools/vyvoj/zkouska_kouzel.js <postava> [--snimek]
// Postavy na uctu hdtest: Hdvalecnik (Melee), Hdlovec (Ranged), Hdmag (Spell), Hdcarodej (DoT), Hdsaman.
// Klient bezi se skrytym oknem (zkouska.sh). Server musi bezet, rozehranou hru ukonci DEV;end.
//
// Prubeh: lobby, start, karta rasy a startovniho kouzla, jednotka (pro kouzla na podporu jednotek),
// .learn vsech kouzel class, hodne zivotu a sily, Auto boj, vlna 1. Pak .damage na sebe (kouzla
// obrany cekaji na nizke zivoty), dalsi vlna, rucni pokus o kouzla, ktera se nesesla, a vypis.
// Shaman dostane dve sekery (Quick Strike a ocarovani zbrani je potrebuji).
const fs = require('fs');
const path = require('path');
const { spawnSync, execFileSync } = require('child_process');

const W = 'E:/Git_projects/HeroDefenseWotlk/';
const MODULE = path.resolve(__dirname, '..', '..');
const who = process.argv[2];
const shot = process.argv.includes('--snimek');
if (!who) { console.error('pouziti: node zkouska_kouzel.js <postava> [--snimek]'); process.exit(2); }

// Class postavy z databaze.
const cls = Number(execFileSync(W + 'nastroje/mysql-8.4.9-winx64/bin/mysql.exe',
    ['--host=127.0.0.1', '--port=3307', '--user=acore', '--password=acore', '-N', '-B', 'acore_characters',
        '-e', `SELECT class FROM characters WHERE name = '${who.replace(/[^A-Za-z]/g, '')}'`],
    { encoding: 'utf8', stdio: ['ignore', 'pipe', 'ignore'] }).trim());
const CLASS = { 1: 'CLASS_WARRIOR', 3: 'CLASS_HUNTER', 7: 'CLASS_SHAMAN', 8: 'CLASS_MAGE', 9: 'CLASS_WARLOCK' }[cls];
if (!CLASS) { console.error(`postava ${who}: class ${cls} neni class hry`); process.exit(2); }

// Kouzla class z katalogu serveru (src/hd_hero_spells.h, HD_BOOK_SPELLS).
const hdr = fs.readFileSync(path.join(MODULE, 'src', 'hd_hero_spells.h'), 'utf8');
const spells = [];
for (const m of hdr.matchAll(/^\s*\{ (\d+), (CLASS_\w+), (HD_BOOK_\w+), (?:true|false), .*?, (HD_AC_\w+), (\d+), \{[^}]*\}, "([^"]*)" \},$/gm))
    if (m[2] === CLASS) spells.push({ id: Number(m[1]), cat: m[3].replace('HD_BOOK_', ''), auto: m[4].replace('HD_AC_', ''), name: m[6] });
if (!spells.length) { console.error('v katalogu nejsou kouzla pro ' + CLASS); process.exit(2); }
const ids = spells.map(s => s.id);

// Lua v klientovi: pocitadla z bojoveho logu (jen udalosti, ktere zpusobil hrac) a chybove hlasky.
const setup = "lua:HDT = { s = {}, err = {}, own = {} }; " +
    "function HDT.get(id) local e = HDT.s[id]; if not e then e = { c = 0, d = 0, dm = 0, h = 0, hm = 0, a = 0, m = 0, k = 0, x = '' }; HDT.s[id] = e end; return e end; " +
    "local f = CreateFrame('Frame'); f:RegisterEvent('COMBAT_LOG_EVENT_UNFILTERED'); f:RegisterEvent('UI_ERROR_MESSAGE'); " +
    "f:SetScript('OnEvent', function(self, ev, ...) " +
    "if ev == 'UI_ERROR_MESSAGE' then local m = tostring(select(1, ...)); HDT.err[m] = (HDT.err[m] or 0) + 1; return end " +
    "local ts, sub, sg, sn, sf, dg, dn, df, id, a2, a3, amt, a5, a6, a7, a8, a9, crit = ...; " +
    "if sn ~= UnitName('player') or not id then return end " +
    "local e = HDT.get(id); " +
    "if sub == 'SPELL_CAST_SUCCESS' then e.c = e.c + 1 " +
    "elseif sub == 'SPELL_DAMAGE' or sub == 'SPELL_PERIODIC_DAMAGE' or sub == 'RANGE_DAMAGE' then e.d = e.d + 1; e.dm = e.dm + (amt or 0); if crit then e.k = e.k + 1 end " +
    "elseif sub == 'SPELL_HEAL' or sub == 'SPELL_PERIODIC_HEAL' then e.h = e.h + 1; e.hm = e.hm + (amt or 0) " +
    "elseif sub == 'SPELL_AURA_APPLIED' or sub == 'SPELL_AURA_REFRESH' or sub == 'SPELL_SUMMON' or sub == 'SPELL_CREATE' or sub == 'SPELL_ENERGIZE' then e.a = e.a + 1 " +
    "elseif sub == 'SPELL_MISSED' or sub == 'SPELL_PERIODIC_MISSED' then e.m = e.m + 1; e.x = tostring(a5) end end); " +
    // Rucni pokus o kouzla, ktera se nesesla: jedno za krok, cil nejblizsi nepritel.
    `HDT.ids = { ${ids.join(', ')} }; HDT.i = 0; ` +
    "function HDT.try() HDT.i = HDT.i + 1; local id = HDT.ids[HDT.i]; if not id then return end; local e = HDT.get(id); if e.c > 0 then return end; " +
    "TargetNearestEnemy(); local before = HDT.last; CastSpellByID(id); if SpellIsTargeting() then e.x = 'ceka na misto na zemi'; SpellStopTargeting() end; e.r = 1 end; " +
    "function HDT.report() local out = {}; for _, id in ipairs(HDT.ids) do local e = HDT.get(id); " +
    "table.insert(out, id .. '=' .. e.c .. '/' .. e.d .. '/' .. e.dm .. '/' .. e.k .. '/' .. e.h .. '/' .. e.hm .. '/' .. e.a .. '/' .. e.m .. '/' .. (e.r or 0) .. '/' .. e.x) end; " +
    "error('HDTEST ' .. table.concat(out, ' ; ')) end; " +
    "function HDT.errors() local out = {}; for m, n in pairs(HDT.err) do table.insert(out, n .. 'x ' .. m) end; error('HDERR ' .. table.concat(out, ' ; ')) end";

const cmds = ['1:DEV;end', '3:join', '5:start', '7:' + setup, '9:P;0', '11:P;0', '12:DEV;gold'];
// Jednotka pro kouzla na podporu jednotek: prvni linie kazde rasy, projde jen linie rasy hrdiny.
[0, 7, 14, 21, 28, 35].forEach((line, i) => cmds.push(`${13 + i * 0.4}:DEV;build;${line}`));
ids.forEach((id, i) => cmds.push(`${16 + i * 0.2}:.learn ${id}`));
cmds.push('19:.modify hp 30000', cls === 1 ? '19.4:.modify rage 1000' : '19.4:.modify mana 50000');
if (cls === 7) cmds.push('19.8:.additem 91063 2', '21:lua:EquipItemByName(91063, 16)', '21.6:lua:EquipItemByName(91063, 17)');
cmds.push('22:F', '23:DEV;wave',
    // Obrana: kouzla na nizke zivoty (Shield Wall, Ice Barrier, Demon Skin...).
    // Bez apostrofu: bash z Windows je v argumentu bez mezery smaze (TargetUnit(player) = nic).
    '42:lua:TargetUnit([[player]])', '42.5:.damage 20000', '43:lua:ClearTarget()',
    '46:DEV;kill', '48:DEV;wave');
// Rucni pokus o zbyla kouzla.
ids.forEach((id, i) => cmds.push(`${64 + i * 0.7}:lua:HDT.try()`));
const end = 64 + ids.length * 0.7 + 2;
cmds.push(`${end}:lua:HDT.report()`, `${end + 0.5}:lua:HDT.errors()`);

const name = 'kouzla_' + who;
const env = Object.assign({}, process.env, { HD_CHAR: who, HD_CLIENT_LINES: '4', HD_LOG_LINES: '4' });
if (shot) Object.assign(env, { HD_SHOT_AT: '50', HD_SHOT_COUNT: '3', HD_SHOT_EVERY: '6' });
console.log(`${who} (${CLASS}): ${spells.length} kouzel, beh ${Math.round(end + 14)} s`);
const run = spawnSync('bash', [path.join(__dirname, 'zkouska.sh'), name, String(Math.round(end + 14)), ...cmds],
    { env, encoding: 'utf8', maxBuffer: 64 << 20 });
const tail = (run.stdout || '').split('\n').filter(l => /klient rc|server bezi|Errors\.log/.test(l));
console.log(tail.join('\n'));

// Vysledek z logu klienta.
const log = fs.readFileSync(path.join(W, 'snimky', `zkouska_${name}.log`), 'utf8').replace(/\x1b\[[0-9;]*m/g, '');
// Jen radky vypisu: ucet se jmenuje HDTEST a objevuje se i v cestach k souborum, HDERR i v textu prikazu.
const test = (/HDTEST (\d+=.*)/.exec(log) || [])[1];
const errs = (/HDERR (?!' \.\.)(.*)/.exec(log) || [])[1];
if (!test) { console.log('VYSLEDEK CHYBI (klient nedobehl do vypisu)'); process.exit(1); }
console.log('\nkouzlo                     auto           seslano zasahu poskozeni krit leceni aury minuti  pozn.');
let silent = 0;
for (const part of test.replace(/\s+$/, '').split(' ; ')) {
    const [id, rest] = part.split('=');
    const [c, d, dm, k, h, hm, a, m, r, ...x] = (rest || '').split('/');
    const s = spells.find(s => String(s.id) === id) || { name: '?', auto: '?' };
    const any = Number(c) + Number(d) + Number(h) + Number(a) > 0;
    if (!any) silent++;
    const note = [Number(r) ? 'rucne' : '', x.join('/')].filter(Boolean).join(', ');
    console.log(`${(id + ' ' + s.name).padEnd(26).slice(0, 26)} ${s.auto.padEnd(14).slice(0, 14)} ${c.padStart(7)} ${d.padStart(6)} ${dm.padStart(9)} ${k.padStart(4)} ${(h + ' (' + hm + ')').padStart(10)} ${a.padStart(4)} ${m.padStart(6)}  ${any ? '' : 'NIC '}${note}`);
}
console.log(`\nchybove hlasky klienta: ${errs && errs.trim() ? errs.trim() : '-'}`);
const lua = log.split('\n').filter(l => /runtime error/.test(l) && !/HDTEST|HDERR/.test(l)).map(l => l.slice(l.indexOf('runtime error'), l.indexOf('runtime error') + 200));
if (lua.length) console.log('chyby Lua:\n  ' + [...new Set(lua)].join('\n  '));
console.log(`kouzel bez zadneho ucinku: ${silent} z ${spells.length}`);
