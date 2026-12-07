// Hero Defense: seznam zasoby klienta v prohlizeci (benilla-wotlk-web, web/zasoba.txt) doplneny
// ze zmenseneho klienta.
//
// Klient v prohlizeci si soubory ze seznamu stahne predem jednim proudem. Co v seznamu neni, cte
// za hry po jednom a pri kazdem takovem souboru se hra na okamzik zastavi (docs/WEB_KLIENT.md
// v repozitari klienta, cast Zasoba). Seznam puvodne vznikal jen z odehranych her, takze v nem
// chybelo vsechno, co ty hry neukazaly. Zmenseny klient uz ale obsahuje jen to, co hra pouziva
// (zmensit_klienta.js), a tak jde seznam doplnit z nej: tenhle nastroj prida na pozadi (pod caru
// `---`) vsechny jeho soubory krome tech, ktere hra skoro jiste necte:
//   - shadery a tabulky DBC (klient ma vlastni shadery; potrebne tabulky v seznamu uz jsou),
//   - textury postav (Character\*.blp; jednotky maji tvare v BakedNpcTextures, vzhled hrdiny se
//     docte sam) a cele slozky ras, ze kterych v seznamu neni nic,
//   - hlasy ras hracu (Sound\Character\<rasa>; kroky a zvuky namahy zustavaji),
//   - zvuky kouzel, ktera hra nema: ze Sound\Spells jen zvuky kouzel z pouziva_hra.json
//     (Spell -> SpellVisual -> SpellVisualKit -> SoundEntries),
//   - menu (Interface\Glues), mapy sveta, hledani skupiny a kod rozhrani (co z toho klient
//     potrebuje, cte pred startem a v seznamu uz je),
//   - .wdt a .wdl jinych map nez mapy hry (region.json).
// Co vynecha a klient to prece cte, to se server stranky nauci sam (hd-web-nauceno.txt) a prida
// to sem volba --nauceno.
//
//   node tools/klient/zasoba_webu.js [--data <Data zmenseneho klienta>] [--seznam <web/zasoba.txt>]
//        [--nauceno <hd-web-nauceno.txt>] [--zkouska]
//
//   --nauceno   prida i soubory, ktere se naucil server stranky (lze opakovat).
//   --zkouska   jen vypise, co by pribylo (po slozkach), seznam neprepise.
//
// Co v seznamu uz je, zustava, kde bylo (pred startem nebo na pozadi); seznam se zapise serazeny
// jako z web/zasoba_pridej.sh. Potom ho dostat do slozky stranky (web/build.sh, nebo zkopirovat
// do web/dist-hraci) a pustit server stranky znovu. Vychozi --data je klient\WoW\Data a --seznam
// benilla-wotlk-web\web\zasoba.txt vedle azerothcore.

const fs = require("fs");
const path = require("path");
const { Chain } = require("./retez.js");

const args = process.argv.slice(2);
const arg = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const argAll = k => args.flatMap((a, i) => (a === k ? [args[i + 1]] : []));
const WORKSPACE = path.join(__dirname, "..", "..", "..", "..", "..");
const DATA = path.resolve(arg("--data", path.join(WORKSPACE, "klient", "WoW", "Data")));
const LIST = path.resolve(arg("--seznam", path.join(WORKSPACE, "benilla-wotlk-web", "web", "zasoba.txt")));
const LEARNED = argAll("--nauceno");
const DRY = args.includes("--zkouska");
const USES = JSON.parse(fs.readFileSync(path.join(__dirname, "pouziva_hra.json"), "utf8"));
const REGION = JSON.parse(fs.readFileSync(path.join(__dirname, "region.json"), "utf8"));
const DIVIDER = "---";
const MAX_KEY = 300;    // jako server stranky (zasoba.rs)

// Klic souboru, jak ho pocita server stranky: /data/ + cesta malymi pismeny a s lomitky.
const keyOf = name => "/data/" + name.replace(/\\/g, "/").toLowerCase();
const validKey = k => k.length <= MAX_KEY && /^\/(data|hd)\/[ -~]+$/.test(k) && !/[A-Z\\]/.test(k) && !k.startsWith("/data/__");

// ---- dosavadni seznam a naucene soubory ----
const before = new Set(), background = new Set();
if (fs.existsSync(LIST)) {
    let below = false;
    for (const raw of fs.readFileSync(LIST, "utf8").split(/\r?\n/)) {
        const line = raw.trim();
        if (!line || line.startsWith("#")) continue;
        if (line === DIVIDER) { below = true; continue; }
        if (!validKey(line)) continue;
        if (!below) before.add(line); else if (!before.has(line)) background.add(line);
    }
}
const known = k => before.has(k) || background.has(k);
const added = new Map();    // klic -> duvod
const add = (k, why) => { if (validKey(k) && !known(k) && !added.has(k)) added.set(k, why); };
for (const file of LEARNED) {
    for (const raw of fs.readFileSync(file, "utf8").split(/\r?\n/)) add(raw.trim(), "nauceno serverem");
}

// ---- zmenseny klient ----
const chain = new Chain(DATA);
const dbc = name => chain.dbc(`DBFilesClient\\${name}.dbc`);
const rowsById = d => { const m = new Map(); for (let i = 0; i < d.n; i++) m.set(d.u32(i, 0), i); return m; };

// Slozka mapy hry (Map.dbc, pole 1) pro .wdt, .wdl a dlazdice.
const map = dbc("Map");
const mapRow = rowsById(map).get(REGION.map);
if (mapRow === undefined) throw new Error(`Map.dbc nema mapu ${REGION.map} z region.json`);
const mapDir = `world/maps/${map.s(mapRow, 1).toLowerCase()}/`;

// Zvuky kouzel hry: Spell (pole 131 a 132 = SpellVisual) -> SpellVisual (sady efektu, zvuk strely
// 11 a zvuk animace 12) -> SpellVisualKit (pole 15 = zvuk) -> SoundEntries (soubory 3..12, slozka 23).
const spellSounds = new Set();
{
    const spell = dbc("Spell"), spellRows = rowsById(spell);
    const visual = dbc("SpellVisual"), visualRows = rowsById(visual);
    const kit = dbc("SpellVisualKit"), kitRows = rowsById(kit);
    const KIT_FIELDS = [1, 2, 3, 4, 5, 6, 14, 15, 22, 23, 24, 25];
    const entries = new Set();
    let visuals = 0;
    for (const id of USES.kouzla) {
        const s = spellRows.get(id);
        if (s === undefined) continue;
        for (const f of [131, 132]) {
            const v = visualRows.get(spell.u32(s, f));
            if (v === undefined) continue;
            visuals++;
            entries.add(visual.u32(v, 11));
            entries.add(visual.u32(v, 12));
            for (const kf of KIT_FIELDS) {
                const k = kitRows.get(visual.u32(v, kf));
                if (k !== undefined) entries.add(kit.u32(k, 15));
            }
        }
    }
    entries.delete(0);
    const se = dbc("SoundEntries");
    for (let i = 0; i < se.n; i++) {
        if (!entries.has(se.u32(i, 0))) continue;
        const dir = se.s(i, 23);
        for (let f = 3; f < 13; f++) {
            const file = se.s(i, f);
            if (file) spellSounds.add(keyOf(!dir || dir.endsWith("\\") ? dir + file : dir + "\\" + file));
        }
    }
    console.log(`kouzla hry: ${USES.kouzla.length}, jejich vzhledu ${visuals}, zvuku ${entries.size}, souboru ${spellSounds.size}`);
}

// Rasy postav, ze kterych hra neco pouziva: slozky Character\<rasa>, ze kterych v seznamu neco je.
const usedRaces = new Set();
for (const k of [...before, ...background, ...added.keys()]) {
    const m = /^\/data\/character\/([^/]+)\//.exec(k);
    if (m) usedRaces.add(m[1]);
}

// Proc soubor do zasoby nepatri (null = patri). `p` je klic bez "/data/".
const INTERFACE_SKIP = ["interface/glues/", "interface/worldmap/", "interface/lfgframe/", "interface/cinematics/"];
const CHARACTER_SOUNDS = ["sound/character/footsteps/", "sound/character/playerexertions/", "sound/character/playerroars/"];
function skip(p, key) {
    if (p.startsWith("shaders/")) return "shadery";
    if (p.startsWith("dbfilesclient/")) return "tabulky DBC";
    if (p.startsWith("character/")) {
        const race = p.split("/")[1];
        if (!usedRaces.has(race)) return "postavy: rasa, kterou hra nepouziva";
        return /\.(m2|skin|anim)$/.test(p) ? null : "postavy: textury";
    }
    if (p.startsWith("sound/character/")) {
        const direct = p.indexOf("/", "sound/character/".length) < 0;
        return direct || CHARACTER_SOUNDS.some(d => p.startsWith(d)) ? null : "hlasy ras hracu";
    }
    if (p.startsWith("sound/spells/")) return spellSounds.has(key) ? null : "zvuky kouzel, ktera hra nema";
    if (p.startsWith("interface/")) {
        if (INTERFACE_SKIP.some(d => p.startsWith(d))) return "menu, mapy sveta a hledani skupiny";
        return /\.(blp|m2|skin|wav|mp3|ogg|tga)$/.test(p) ? null : "kod rozhrani";
    }
    if (p.startsWith("world/maps/")) return p.startsWith(mapDir) ? null : "jine mapy";
    return null;
}

const mb = b => (b / 1048576).toFixed(1);
const groupOf = p => { const parts = p.split("/"); return parts.slice(0, Math.min(2, parts.length - 1)).join("/") || "(koren)"; };
const addedBy = new Map(), skippedBy = new Map();
const count = (m, k, size) => { const s = m.get(k) || { n: 0, c: 0 }; s.n++; s.c += size; m.set(k, s); };    // c = velikost souboru
let have = 0, haveSize = 0;
for (const [k, name] of chain.known) {
    if (!chain.has(k)) continue;
    const key = keyOf(name);
    const size = chain.sizes(k).fsize;
    if (known(key)) { have++; haveSize += size; continue; }
    if (!validKey(key)) { count(skippedBy, "jmeno, ktere server stranky nebere", size); continue; }
    const p = key.slice("/data/".length);
    const why = added.has(key) ? null : skip(p, key);
    if (why) { count(skippedBy, why, size); continue; }
    if (!added.has(key)) added.set(key, "zmenseny klient");
    count(addedBy, groupOf(p), size);
}
chain.close();

console.log(`seznam: ${before.size} pred startem, ${background.size} na pozadi; ze zmenseneho klienta v nem je ${have} souboru (${mb(haveSize)} MB)`);
console.log("velikosti jsou velikosti souboru, jak je prohlizec ulozi (po siti jdou zabalene)");
let addN = 0, addSize = 0;
for (const s of addedBy.values()) { addN += s.n; addSize += s.c; }
console.log(`pribude na pozadi: ${added.size} klicu, z toho ${addN} souboru zmenseneho klienta (${mb(addSize)} MB)`);
for (const [g, s] of [...addedBy].sort((a, b) => b[1].c - a[1].c).slice(0, DRY ? 40 : 12)) {
    console.log(`  ${g.padEnd(32)}${String(s.n).padStart(7)}${mb(s.c).padStart(8)} MB`);
}
console.log("vynechano:");
for (const [why, s] of [...skippedBy].sort((a, b) => b[1].c - a[1].c)) {
    console.log(`  ${why.padEnd(44)}${String(s.n).padStart(7)}${mb(s.c).padStart(8)} MB`);
}

if (DRY) {
    console.log("--zkouska: seznam se nezmenil");
} else {
    for (const k of added.keys()) background.add(k);
    const sorted = set => [...set].sort((a, b) => (a < b ? -1 : a > b ? 1 : 0));
    const lines = [
        "# Soubory, ktere si klient v prohlizeci stahne do zasoby (crates/benilla-web-host/src/zasoba.rs).",
        "# Nad carou --- ty, ktere chce pred startem; pod ni ty, ktere se stahnou az za behu hry.",
        "# Jsou tu jen jmena: co z nich na serveru neni, pozna server sam. Seznam doplnuje",
        "# tools/klient/zasoba_webu.js modulu Hero Defense ze zmenseneho klienta a web/zasoba_pridej.sh",
        "# z toho, co se server stranky naucil (docs/WEB_KLIENT.md).",
        ...sorted(before),
    ];
    if (background.size) lines.push(DIVIDER, ...sorted(background));
    fs.writeFileSync(LIST, lines.join("\n") + "\n");
    console.log(`${LIST}: ${before.size} pred startem, ${background.size} na pozadi`);
}
