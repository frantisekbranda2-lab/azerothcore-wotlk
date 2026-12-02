// Hero Defense: zmenseny klient 3.3.5a - kopie instalace WoW jen s daty, ktera hra potrebuje.
//
// Puvodni instalace zustane netknuta. Do --out vznikne nova slozka instalace (Wow.exe, Data
// s prestavenymi MPQ a realmlist), kterou klient pouziva jako WOW_INSTALL.
//
// Z archivu vypadne (zbytek zustava cely):
//   - svet mimo oblast hry (region.json): teren (.adt) vsech dlazdic mimo oblast a jejiho okraje
//     (--okraj, vychozi 1 dlazdice) na vsech mapach (.wdt a .wdl zustavaji), budovy, dekorace
//     a textury sveta (World, Tileset, Dungeons), ktere nepouziva zadna ponechana dlazdice, budova,
//     objekt, kouzlo ani klient sam, a minimapa mimo oblast,
//   - modely a textury tvoru (Creature, Textures\BakedNpcTextures) a predmetu (Item) mimo vzhledy,
//     ktere hra pouziva (pouziva_hra.json, vyrabi pouziva_hra.js z databaze serveru),
//   - hudba a zvuky prostredi jinych zon, hlasy a zvuky tvoru a objektu, ktere hra nepouziva,
//     a zvuky filmu (Sound\Music, Ambience, Creature, Doodad, Emitters, Events, Vehicles...),
//   - mapy sveta jinych zon, nacitaci obrazovky jinych map, titulky (Interface\Glues\Credits),
//     znaky cechu, uvodni filmy (volne soubory Data\<jazyk>\Interface\Cinematics, --s-filmy je necha)
//     a archivy, ktere klient nepripojuje (backup-<jazyk>.MPQ, base-<jazyk>.MPQ).
// Cele zustavaji: DBC, rozhrani, pisma, shadery, postavy (Character), kouzla (Spells), nebe
// (Environments), World\Generic, zvuky postav, kouzel, predmetu a rozhrani.
//
// Co "pouziva": ponechane dlazdice (MTEX, MMDX, MWMO), budovy (skupiny, MOTX, MODN, MOSB), modely
// M2 (textury, zvukove udalosti, modely castic) vcetne .skin a .anim, vzhledy tvoru, objektu
// a predmetu hry, vsechny modely efektu kouzel (SpellVisualEffectName) a predmetu
// (ItemVisualEffects), cesty natvrdo v klientovi (zdrojaky benilla-wotlk), v rozhrani (FrameXML,
// addon a menu hry) a ve Wow.exe, a soubory v navic.txt (doplnene podle zkousek se zaznamem cteni).
//
//   node tools/klient/zmensit_klienta.js [--wow "<plna instalace 3.3.5a>"] [--out <nova slozka>]
//        [--okraj 1] [--zkouska] [--detail] [--s-filmy] [--benilla <slozka benilla-wotlk>]
//
//   --zkouska   jen spocita, co by vypadlo (po archivech a slozkach), nic nezapise.
//   --detail    k tomu nejvetsi ponechane slozky.
//   --s-filmy   necha uvodni filmy (volne .avi, ~530 MB).
//   --chybi <zaznam>  jen vypise soubory, ktere klient pri zkousce na zmensenych datech hledal
//               a plna instalace je ma (zaznam cteni WOW_READ_TRACE, viz CTI_ME.md); patri do navic.txt.
//
// Beh navazuje: hotove archivy (podle zmenseni.json v --out) se preskoci, prerusenou vyrobu staci
// spustit znovu. Kazdy prestaveny archiv se pred pouzitim porovna s originalem.
// Vychozi --wow je WOW_INSTALL, --out slozka klient\WoW vedle azerothcore.

const fs = require("fs");
const path = require("path");
const crypto = require("crypto");
const { Archive, packFile, writeArchive, hashName, readFull } = require("./mpq.js");
const { Chain, U } = require("./retez.js");

const args = process.argv.slice(2);
const arg = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const WORKSPACE = path.join(__dirname, "..", "..", "..", "..", "..");
const DRY = args.includes("--zkouska");
const DETAIL = args.includes("--detail");
const MOVIES = args.includes("--s-filmy");
const WOW = path.resolve(arg("--wow", process.env.WOW_INSTALL || "E:\\Git_projects\\World.of.Warcraft.3.3.5a"));
const OUT = path.resolve(arg("--out", path.join(WORKSPACE, "klient", "WoW")));
const BENILLA = path.resolve(arg("--benilla", path.join(WORKSPACE, "benilla-wotlk")));
const MODULE = path.join(__dirname, "..", "..");
const MARGIN = parseInt(arg("--okraj", "1"), 10);
const MISSING = arg("--chybi", null);
// Hudba dalsich zon: klient hraje v oblasti hry hudbu Elwynn Forest (12, benilla sound/zone.rs HD_MUSIC_AREA).
const MUSIC_ZONES = arg("--hudba-zony", "12").split(",").map(Number).filter(Boolean);
const R = JSON.parse(fs.readFileSync(path.join(__dirname, "region.json"), "utf8"));
// Hrad (hd_defs.h) a dosah hrace: od hradu ho pusti nejvys HD_LEASH_RANGE 380 yd. Zvuky interieru
// zustavaji jen budovam, ktere stoji do NEAR_WMO od hradu (do jinych hrac nevejde).
const CASTLE = { x: -6180, y: -3710 };
const NEAR_WMO = 450;
// Oblasti terenu do NEAR_AREA od hradu (dosah hrace a kus navic): jejich hudba a zvuky prostredi.
const NEAR_AREA = 480;
const USES_FILE = path.join(__dirname, "pouziva_hra.json");
const USES = JSON.parse(fs.readFileSync(USES_FILE, "utf8"));
const EXTRA_FILE = path.join(__dirname, "navic.txt");
const DATA = path.join(WOW, "Data");
const STAMP = "zmenseni.json";
if (fs.existsSync(path.join(WOW, STAMP)))
    throw new Error(`${WOW} uz je zmenseny klient; --wow musi byt plna instalace`);

const MB = n => (n / 1048576).toFixed(0) + " MB";
const log = (...a) => console.log(...a);
const B = "\\";

log(`instalace: ${WOW}`);
const chain = new Chain(DATA, log);
const { known, inArc } = chain;
log(`archivy klienta: ${chain.arcs.length}, znamych souboru: ${known.size}`);

// ---- --chybi: co klient hledal a nenasel, ale plna instalace to ma ----
if (MISSING) {
    const want = new Set();
    for (const line of fs.readFileSync(MISSING, "latin1").split(/\r?\n/)) {
        if (!line.startsWith("-")) continue;
        const k = U(line.slice(1).trim());
        if (chain.has(k)) want.add(k);
    }
    const extra = readExtra();
    const fresh = [...want].filter(k => !extra.has(k)).sort();
    log(`chybi ve zmensenem klientovi: ${want.size}, z toho novych (nejsou v navic.txt): ${fresh.length}`);
    for (const k of fresh) log(known.get(k) || k);
    process.exit(0);
}
function readExtra() {
    const out = new Set();
    if (!fs.existsSync(EXTRA_FILE)) return out;
    for (const line of fs.readFileSync(EXTRA_FILE, "latin1").split(/\r?\n/)) {
        const s = line.trim();
        if (s && !s.startsWith("#")) out.add(U(s));
    }
    return out;
}

const modelName = s => U(s).replace(/\.(MDX|MDL)$/, ".M2");
const texName = s => { const k = U(s); return /\.[A-Z0-9]{3}$/.test(k) ? k : k + ".BLP"; };
const strings = (buf, ofs, len) => buf.toString("latin1", ofs, ofs + len).split("\0").filter(s => s.length);
const dirOf = k => k.slice(0, k.lastIndexOf(B) + 1);
const baseStem = k => k.slice(k.lastIndexOf(B) + 1).replace(/\.[^.]*$/, "");
function chunks(buf, stopAt) {
    const out = [];
    for (let p = 0; p + 8 <= buf.length;) {
        const id = buf.toString("latin1", p, p + 4).split("").reverse().join("");
        const size = buf.readUInt32LE(p + 4);
        if (stopAt && stopAt.includes(id)) break;
        out.push({ id, ofs: p + 8, size, whole: p + 8 + size <= buf.length });
        p += 8 + size;
    }
    return out;
}
const dbc = name => chain.dbc(`DBFilesClient${B}${name}.dbc`);
const rowsById = t => { const m = new Map(); for (let i = 0; i < t.n; i++) m.set(t.u32(i, 0), i); return m; };

// ---- oblast ----
const TILE = 1600 / 3;
const tile = v => Math.floor(32 - v / TILE);
// ADT se jmenuje Mapa_{tx}_{ty}: tx podle Y, ty podle X (benilla-wdt world_to_chunk).
const tx0 = tile(R.maxY) - MARGIN, tx1 = tile(R.minY) + MARGIN;
const ty0 = tile(R.maxX) - MARGIN, ty1 = tile(R.minX) + MARGIN;
const mapDbc = dbc("Map"), mapRows = rowsById(mapDbc);
if (!mapRows.has(R.map)) throw new Error(`mapa ${R.map} neni v Map.dbc`);
const mapDir = mapDbc.s(mapRows.get(R.map), 1);
log(`oblast: mapa ${R.map} (${mapDir}), dlazdice ${tx0}..${tx1} x ${ty0}..${ty1} (okraj ${MARGIN})`);
const keptAdt = new Set();
for (let x = tx0; x <= tx1; x++) for (let y = ty0; y <= ty1; y++)
    keptAdt.add(U(`World\\Maps\\${mapDir}\\${mapDir}_${x}_${y}.adt`));

// ---- co se smi vynechat ----
// Slozky, ktere zustavaji cele, i kdyz jsou uvnitr vynechavane casti.
const NEVER = ["WORLD\\GENERIC\\", "WORLD\\NODXT\\", "ITEM\\OBJECTCOMPONENTS\\AMMO\\",
    "ITEM\\OBJECTCOMPONENTS\\QUIVER\\", "SOUND\\MUSIC\\GLUESCREENMUSIC\\", "SOUND\\AMBIENCE\\GLUESCREEN\\"];
// Rasy hracu (Character\<rasa>) zustavaji cele; slozka jine rasy (Vrykul, Taunka...) jen kdyz ji
// pouziva vzhled tvora, pak cela.
const PLAYABLE = ["HUMAN", "ORC", "DWARF", "NIGHTELF", "SCOURGE", "TAUREN", "GNOME", "TROLL", "BLOODELF", "DRAENEI"];
const MODEL_OR_TEX = /\.(ADT|WMO|M2|MDX|MDL|BLP|SKIN|ANIM)$/;
const SOUND_DIRS = ["SOUND\\MUSIC\\", "SOUND\\AMBIENCE\\", "SOUND\\CREATURE\\", "SOUND\\DOODAD\\",
    "SOUND\\EMITTERS\\", "SOUND\\EVENTS\\", "SOUND\\EVENT SOUNDS\\", "SOUND\\EVENT\\", "SOUND\\VEHICLES\\",
    "SOUND\\ELEVATOR_TRANSPORT\\", "SOUND\\CINEMATICVOICES\\"];
// Mapa sveta: zustavaji soubory primo v Interface\WorldMap a slozky kontinentu a zony hry.
const WORLDMAP_KEEP = ["KALIMDOR", "THOUSANDNEEDLES", "WORLD", "COSMIC"];
function droppable(k) {
    if (NEVER.some(p => k.startsWith(p))) return false;
    if (k.startsWith("WORLD\\MAPS\\")) return k.endsWith(".ADT") && !keptAdt.has(k);
    if (k.startsWith("WORLD\\") || k.startsWith("TILESET\\") || k.startsWith("DUNGEONS\\")) return MODEL_OR_TEX.test(k);
    if (k.startsWith("CREATURE\\") || k.startsWith("ITEM\\")) return true;
    if (k.startsWith("CHARACTER\\")) { const p = k.split(B); return p.length > 2 && !PLAYABLE.includes(p[1]); }
    if (k.startsWith("TEXTURES\\MINIMAP\\")) return k.endsWith(".BLP");
    if (k.startsWith("TEXTURES\\BAKEDNPCTEXTURES\\") || k.startsWith("TEXTURES\\GUILDEMBLEMS\\")) return true;
    if (k.startsWith("INTERFACE\\WORLDMAP\\")) {
        const parts = k.split(B);
        return parts.length > 3 && !WORLDMAP_KEEP.includes(parts[2]);
    }
    if (k.startsWith("INTERFACE\\GLUES\\CREDITS\\") || k.startsWith("INTERFACE\\GLUES\\LOADINGSCREENS\\")) return true;
    if (k.startsWith("INTERFACE\\CINEMATICS\\")) return !MOVIES;
    if (k.startsWith("ENVIRONMENTS\\STARS\\")) return MODEL_OR_TEX.test(k);
    return SOUND_DIRS.some(p => k.startsWith(p));
}

// Doprovodne soubory modelu: .skin (pohledy) a .anim (animace mimo model) podle kmene jmena.
const companions = new Map();
for (const k of known.keys()) {
    const m = /^(.*?)\d\d\.SKIN$/.exec(k) || /^(.*?)\d{4}-\d\d\.ANIM$/.exec(k);
    if (!m) continue;
    if (!companions.has(m[1])) companions.set(m[1], []);
    companions.get(m[1]).push(k);
}

// ---- uzaver ponechaneho ----
const keep = new Set();
const queue = [];
const unreadable = [];
const wmoIdOf = new Map();     // budova -> jeji ID (MOHD) pro WMOAreaTable
const nearWmo = new Set();     // budovy postavene do NEAR_WMO od hradu
const nearAreas = new Set();   // oblasti (AreaTable) terenu do NEAR_AREA od hradu
const m2Sounds = new Set();    // SoundEntries ze zvukovych udalosti ponechanych modelu
const why = new Map();         // proc soubor zustal (--detail)
function want(k, reason) {
    if (keep.has(k)) return;
    keep.add(k);
    queue.push(k);
    if (DETAIL && reason) why.set(k, reason);
}
// Model ze sveta, kouzla, tvora...: .m2 se svymi .skin a .anim.
function wantModel(s, reason) {
    const k = modelName(s);
    if (!known.has(k)) return false;
    want(k, reason);
    for (const c of companions.get(k.slice(0, -3)) || []) want(c, reason);
    return true;
}
// Textura; u textury terenu i jeji odlesk (_s), pokud existuje.
function wantTex(s, reason) {
    const k = texName(s);
    want(k, reason);
    const spec = k.replace(/\.BLP$/, "_S.BLP");
    if (spec !== k && known.has(spec)) want(spec, reason);
}

for (const k of keptAdt) if (inArc.has(k)) want(k, "dlazdice oblasti");

// ---- cesty natvrdo: klient, rozhrani, Wow.exe ----
const PATH_RE = /[A-Za-z0-9_ .'()\-]+(?:\\{1,2}[A-Za-z0-9_ .'()\-]+)+\.(?:m2|mdx|mdl|blp|wmo|wav|mp3|ogg|skin|anim)\b/gi;
// Cesta bez pripony (textura v XML rozhrani, konstanta v klientovi): zkusi se .blp a .m2.
const BARE_RE = /\b(?:Interface|Textures|World|Creature|Spells|Sound|Character|Item|Environments|Dungeons|Tileset)(?:\\{1,2}[A-Za-z0-9_.'()\-]+)+/gi;
const literals = new Map(); // KLIC -> odkud
function addLiterals(text, from) {
    for (const re of [PATH_RE, BARE_RE]) for (const m of text.matchAll(re)) {
        const s = m[0].replace(/\\\\/g, B).trim();
        if (!literals.has(U(s))) literals.set(U(s), from);
    }
}
function walk(dir, fn) {
    for (const f of fs.readdirSync(dir, { withFileTypes: true })) {
        const p = path.join(dir, f.name);
        if (f.isDirectory()) {
            if (!["target", "tests", "examples", "benches", ".git", "third_party"].includes(f.name)) walk(p, fn);
        } else fn(p);
    }
}
if (fs.existsSync(path.join(BENILLA, "crates"))) {
    // Jen kod hry: bez testu (#[cfg(test)] az do konce souboru a moduly, ktere ho maji u deklarace)
    // a bez komentaru, ktere casto jmenuji soubory odjinud.
    const rs = [];
    walk(path.join(BENILLA, "crates"), p => { if (p.endsWith(".rs")) rs.push(p); });
    const testOnly = new Set();
    for (const p of rs) {
        const text = fs.readFileSync(p, "utf8");
        const own = /[\\/](mod|lib|main)\.rs$/.test(p) ? path.dirname(p) : p.slice(0, -3);
        for (const m of text.matchAll(/#\[cfg\(test\)\]\s*(?:pub(?:\([^)]*\))?\s+)?mod\s+(\w+)\s*;/g)) {
            testOnly.add(path.join(own, m[1] + ".rs").toLowerCase());
            testOnly.add(path.join(own, m[1]).toLowerCase() + path.sep);
        }
    }
    let files = 0;
    for (const p of rs) {
        const lp = p.toLowerCase();
        if (testOnly.has(lp) || [...testOnly].some(t => t.endsWith(path.sep) && lp.startsWith(t))) continue;
        let text = fs.readFileSync(p, "utf8");
        const cut = text.indexOf("#[cfg(test)]");
        if (cut >= 0) text = text.slice(0, cut);
        addLiterals(text.split(/\r?\n/).filter(l => !/^\s*\/\//.test(l)).join("\n"), "klient");
        files++;
    }
    log(`zdrojaky klienta: ${files} souboru (bez ${rs.length - files} testovacich)`);
} else log(`  POZOR: zdrojaky klienta nenalezeny (${BENILLA}), cesty natvrdo v klientovi chybi`);
for (const sub of ["addon", "glue"]) {
    const d = path.join(MODULE, sub);
    if (fs.existsSync(d)) walk(d, p => { if (/\.(lua|xml|toc)$/i.test(p)) addLiterals(fs.readFileSync(p, "latin1"), "addon hry"); });
}
for (const k of known.keys()) {
    if (!/^INTERFACE\\.*\.(LUA|XML)$/.test(k)) continue;
    const buf = chain.read(k);
    if (buf) addLiterals(buf.toString("latin1"), "rozhrani");
}
const exe = ["Wow.exe", "WoW.exe", "wow.exe"].map(f => path.join(WOW, f)).find(f => fs.existsSync(f));
if (exe) addLiterals(fs.readFileSync(exe).toString("latin1"), "Wow.exe");
let rootCount = 0;
for (const [k0, from] of literals) {
    const k = /\.(MDX|MDL|M2)$/.test(k0) ? modelName(k0) : k0;
    for (const c of [k, k + ".BLP", k + ".M2"]) {
        if (!known.has(c) || !droppable(c)) continue;
        if (c.endsWith(".M2")) wantModel(c, from); else want(c, from);
        rootCount++;
    }
}
log(`cest natvrdo: ${literals.size}, z toho ve vynechavanych slozkach: ${rootCount}`);
const extra = readExtra();
for (const k of extra) {
    if (!known.has(k)) { log(`  POZOR: navic.txt: ${k} neni v datech`); continue; }
    if (k.endsWith(".M2")) wantModel(k, "navic.txt"); else want(k, "navic.txt");
}
if (extra.size) log(`navic.txt: ${extra.size} souboru`);

// ---- efekty kouzel a predmetu: vsechny ----
{
    const sve = dbc("SpellVisualEffectName");
    let n = 0;
    for (let i = 0; i < sve.n; i++) if (wantModel(sve.s(i, 2), "efekt kouzla")) n++;
    const ive = dbc("ItemVisualEffects");
    for (let i = 0; i < ive.n; i++) if (wantModel(ive.s(i, 1), "efekt predmetu")) n++;
    log(`modely efektu kouzel a predmetu: ${n}`);
}

// ---- vzhledy tvoru ----
// CreatureSoundData, NPCSounds a ObjectEffectPackage ponechanych tvoru a objektu.
const sounds = { csd: new Set(), npc: new Set(), oep: new Set() };
const itemDisplays = new Set(USES.vzhledy_predmetu);
const bakes = new Set();
{
    const cdi = dbc("CreatureDisplayInfo"), cdiRows = rowsById(cdi);
    const cmd = dbc("CreatureModelData"), cmdRows = rowsById(cmd);
    const ext = dbc("CreatureDisplayInfoExtra"), extRows = rowsById(ext);
    let models = 0, missing = 0;
    for (const id of USES.vzhledy_tvoru) {
        const i = cdiRows.get(id);
        if (i === undefined) { missing++; continue; }
        const m = cmdRows.get(cdi.u32(i, 1));
        if (m !== undefined) {
            const model = modelName(cmd.s(m, 2));
            if (wantModel(model, `vzhled tvora ${id}`)) models++;
            // Varianty textur (TextureVariation) a portret lezi ve slozce modelu.
            for (const f of [6, 7, 8, 9]) { const t = cdi.s(i, f); if (t) want(texName(dirOf(model) + t), `vzhled tvora ${id}`); }
            if (cmd.u32(m, 13)) sounds.csd.add(cmd.u32(m, 13));
        }
        if (cdi.u32(i, 2)) sounds.csd.add(cdi.u32(i, 2));
        if (cdi.u32(i, 12)) sounds.npc.add(cdi.u32(i, 12));
        if (cdi.u32(i, 15)) sounds.oep.add(cdi.u32(i, 15));
        const e = extRows.get(cdi.u32(i, 3));
        if (e !== undefined) {
            const bake = ext.s(e, 20);
            if (bake) bakes.add(bake);
            for (let f = 8; f <= 18; f++) if (ext.u32(e, f)) itemDisplays.add(ext.u32(e, f));
        }
    }
    for (const b of bakes) want(texName(`Textures\\BakedNpcTextures\\${b}`), "tvar NPC");
    // Postavy hracu: zvuky modelu ras (Character\...) jako u tvoru.
    for (let m = 0; m < cmd.n; m++) if (U(cmd.s(m, 2)).startsWith("CHARACTER\\") && cmd.u32(m, 13)) sounds.csd.add(cmd.u32(m, 13));
    log(`vzhledy tvoru: ${USES.vzhledy_tvoru.length} (modelu ${models}, chybi v DBC ${missing}), tvari NPC ${bakes.size}`);
}

// ---- vzhledy objektu ----
const goSounds = new Set();
{
    const go = dbc("GameObjectDisplayInfo"), goRows = rowsById(go);
    let n = 0;
    for (const id of USES.vzhledy_objektu) {
        const i = goRows.get(id);
        if (i === undefined) continue;
        const s = go.s(i, 1);
        if (/\.wmo$/i.test(s)) want(U(s), `objekt ${id}`); else if (s && wantModel(s, `objekt ${id}`)) n++;
        for (let f = 2; f <= 11; f++) if (go.u32(i, f)) goSounds.add(go.u32(i, f));
        if (go.u32(i, 18)) sounds.oep.add(go.u32(i, 18));
    }
    log(`vzhledy objektu: ${USES.vzhledy_objektu.length} (modelu ${n})`);
}

// ---- vzhledy predmetu ----
// Modely predmetu (Item\ObjectComponents) a textury na postave (Item\TextureComponents) jsou v DBC
// jen jmenem; soubor je ve slozce podle druhu predmetu a u helem a textur s priponou rasy a pohlavi
// (Helm_Plate_D_01_HuM.m2, Generic_Sleeve_AU_M.blp). Rejstrik podle jmena a kazde jeho predpony
// pred podtrzitkem najde vse, co ke jmenu patri.
function stemIndex(prefix) {
    const idx = new Map();
    for (const k of known.keys()) {
        if (!k.startsWith(prefix)) continue;
        const parts = baseStem(k).split("_");
        for (let n = 1; n <= parts.length; n++) {
            const s = parts.slice(0, n).join("_");
            if (!idx.has(s)) idx.set(s, []);
            idx.get(s).push(k);
        }
    }
    return idx;
}
{
    const objIdx = stemIndex("ITEM\\OBJECTCOMPONENTS\\"), texIdx = stemIndex("ITEM\\TEXTURECOMPONENTS\\");
    const idi = dbc("ItemDisplayInfo"), idiRows = rowsById(idi);
    let n = 0, notFound = [];
    const take = (idx, name, id) => {
        const s = U(name).replace(/\.(MDX|MDL|M2|BLP)$/, "");
        const hits = idx.get(s) || [];
        for (const k of hits) {
            if (k.endsWith(".M2")) wantModel(k, `vzhled predmetu ${id}`);
            else if (!/\.(SKIN|ANIM)$/.test(k)) want(k, `vzhled predmetu ${id}`);
        }
        if (!hits.length) notFound.push(name);
        n += hits.length;
    };
    for (const id of itemDisplays) {
        const i = idiRows.get(id);
        if (i === undefined) continue;
        for (const f of [1, 2]) { const s = idi.s(i, f); if (s) take(objIdx, s, id); }
        for (const f of [3, 4]) { const s = idi.s(i, f); if (s) take(objIdx, s, id); }
        for (let f = 15; f <= 22; f++) { const s = idi.s(i, f); if (s) take(texIdx, s, id); }
    }
    log(`vzhledy predmetu: ${itemDisplays.size} (souboru ${n}${notFound.length ? `, nenalezeno ${notFound.length}: ${notFound.slice(0, 4).join(", ")}` : ""})`);
}

// ---- mapa sveta a nacitaci obrazovka mapy hry ----
{
    const ls = dbc("LoadingScreens"), lsRows = rowsById(ls);
    const i = lsRows.get(mapDbc.u32(mapRows.get(R.map), 57));
    if (i !== undefined) {
        const stem = U(ls.s(i, 2)).replace(/\.BLP$/, "");
        for (const k of known.keys()) if (k.startsWith(stem)) want(k, "nacitaci obrazovka");
    }
}

// ---- obloha: skyboxy svetel mapy hry a obrazovkoveho efektu ducha ----
const GHOST_EFFECT = /ghost|invis/i;
const screen = dbc("ScreenEffect");
{
    const light = dbc("Light"), params = dbc("LightParams"), paramRows = rowsById(params);
    const sky = dbc("LightSkybox"), skyRows = rowsById(sky);
    const lp = new Set();
    for (let i = 0; i < light.n; i++) if (light.u32(i, 1) === R.map) for (let f = 7; f <= 14; f++) lp.add(light.u32(i, f));
    for (let i = 0; i < screen.n; i++) if (GHOST_EFFECT.test(screen.s(i, 1))) lp.add(screen.u32(i, 7));
    let n = 0;
    for (const id of lp) {
        const p = paramRows.get(id);
        const s = p === undefined ? undefined : skyRows.get(params.u32(p, 2));
        if (s !== undefined && wantModel(sky.s(s, 1), "obloha")) n++;
    }
    log(`obloha: ${n} modelu`);
}

// ---- parsovani ----
function parseAdt(k) {
    const r = chain.reader(k);
    if (!r) return false;
    const buf = r.read(r.size);
    let mwmo = null;
    const mwid = [];
    for (const c of chunks(buf)) {
        if (!c.whole) continue;
        // Oblast (AreaTable) kazdeho ctverce terenu (MCNK: areaid +52, roh +104 = svet X, Y)
        // v dosahu hrace: jeji zvuky prostredi a hudba zustavaji.
        if (c.id === "MCNK") {
            const x = buf.readFloatLE(c.ofs + 104) - 16.67, y = buf.readFloatLE(c.ofs + 108) - 16.67;
            if (Math.hypot(x - CASTLE.x, y - CASTLE.y) < NEAR_AREA) nearAreas.add(buf.readUInt32LE(c.ofs + 52));
            continue;
        }
        if (c.id === "MTEX") strings(buf, c.ofs, c.size).forEach(s => wantTex(s, k));
        if (c.id === "MMDX") strings(buf, c.ofs, c.size).forEach(s => wantModel(s, k));
        if (c.id === "MWMO") { strings(buf, c.ofs, c.size).forEach(s => want(U(s), k)); mwmo = c; }
        if (c.id === "MWID") for (let p = 0; p + 4 <= c.size; p += 4) mwid.push(buf.readUInt32LE(c.ofs + p));
        // Rozmisteni budov (MODF, 64 B): jmeno pres MWID, pozice v souradnicich dlazdic
        // (svet X = 17066,67 - pos[2], Y = 17066,67 - pos[0]).
        if (c.id === "MODF" && mwmo) for (let p = 0; p + 64 <= c.size; p += 64) {
            const at = mwid[buf.readUInt32LE(c.ofs + p)];
            if (at === undefined) continue;
            const name = U(buf.toString("latin1", mwmo.ofs + at, buf.indexOf(0, mwmo.ofs + at)));
            const x = 17066.666 - buf.readFloatLE(c.ofs + p + 16), y = 17066.666 - buf.readFloatLE(c.ofs + p + 8);
            if (Math.hypot(x - CASTLE.x, y - CASTLE.y) < NEAR_WMO) nearWmo.add(name);
        }
    }
    return true;
}
function parseWmo(k) {
    const buf = chain.read(k);
    if (!buf) return false;
    for (const c of chunks(buf)) {
        if (!c.whole) continue;
        if (c.id === "MOHD") {
            const groups = buf.readUInt32LE(c.ofs + 4);
            wmoIdOf.set(k, buf.readUInt32LE(c.ofs + 32));
            const stem = k.slice(0, -4);
            for (let g = 0; g < groups; g++) want(`${stem}_${String(g).padStart(3, "0")}.WMO`, k);
        }
        if (c.id === "MOTX") strings(buf, c.ofs, c.size).forEach(s => wantTex(s, k));
        if (c.id === "MODN") strings(buf, c.ofs, c.size).forEach(s => wantModel(s, k));
        if (c.id === "MOSB") strings(buf, c.ofs, c.size).forEach(s => wantModel(s, k));
    }
    return true;
}
// M2 verze 264 (3.3.5a): textury (0x50), zvukove udalosti (0x100, zaznam 36 B, data = SoundEntries)
// a emitory castic (0x128, zaznam 476 B, na 0x18 a 0x20 jmena modelu, ktere emitor vrha).
const PARTICLE_SIZE = 476;
function parseM2(k) {
    const r = chain.reader(k);
    if (!r) return false;
    if (r.size < 0x130) return true;
    let buf = r.read(0x130);
    if (buf.toString("latin1", 0, 4) !== "MD20") return true;
    const tn = buf.readUInt32LE(0x50), to = buf.readUInt32LE(0x54);
    const en = buf.readUInt32LE(0x100), eo = buf.readUInt32LE(0x104);
    const pn = buf.readUInt32LE(0x128), po = buf.readUInt32LE(0x12c);
    const fits = (o, n, sz) => n > 0 && n < 100000 && o + n * sz <= r.size;
    let need = 0x130;
    if (fits(to, tn, 16)) need = Math.max(need, to + tn * 16);
    if (fits(eo, en, 36)) need = Math.max(need, eo + en * 36);
    if (fits(po, pn, PARTICLE_SIZE)) need = Math.max(need, po + pn * PARTICLE_SIZE);
    buf = r.read(need);
    const names = []; // [ofs, len, druh]
    if (fits(to, tn, 16)) for (let i = 0; i < tn; i++) {
        const p = to + i * 16;
        const type = buf.readUInt32LE(p), len = buf.readUInt32LE(p + 8), at = buf.readUInt32LE(p + 12);
        if (type === 0 && len > 1 && at + len <= r.size) names.push([at, len, "tex"]);
    }
    if (fits(eo, en, 36)) for (let i = 0; i < en; i++) {
        const data = buf.readUInt32LE(eo + i * 36 + 4);
        if (data) m2Sounds.add(data);
    }
    if (fits(po, pn, PARTICLE_SIZE)) for (let i = 0; i < pn; i++) {
        for (const off of [0x18, 0x20]) {
            const len = buf.readUInt32LE(po + i * PARTICLE_SIZE + off), at = buf.readUInt32LE(po + i * PARTICLE_SIZE + off + 4);
            if (len > 4 && len < 260 && at + len <= r.size) names.push([at, len, "model"]);
        }
    }
    const end = names.reduce((m, [at, len]) => Math.max(m, at + len), 0);
    if (end > buf.length) buf = r.read(end);
    for (const [at, len, kind] of names) {
        const s = buf.toString("latin1", at, at + len).replace(/\0.*$/, "");
        if (!s) continue;
        if (kind === "tex") wantTex(s, k);
        else if (/\.(mdx|mdl|m2)$/i.test(s)) wantModel(s, k);
    }
    return true;
}

// Kazdy model mimo vynechavane slozky (postavy, kouzla, World\Generic...) muze mit texturu, model
// castic nebo zvuk ve vynechavane slozce.
for (const k of known.keys()) if (k.endsWith(".M2") && !droppable(k)) queue.push(k);
for (const k of known.keys()) if (k.endsWith(".WMO") && !droppable(k) && !/_\d{3}\.WMO$/.test(k)) queue.push(k);
let parsed = 0;
const t0 = Date.now();
function drain() {
    while (queue.length) {
        const k = queue.pop();
        if (!chain.has(k)) continue; // neni, nebo ho patch smazal
        let ok = true;
        try {
            if (k.endsWith(".ADT")) ok = parseAdt(k);
            else if (k.endsWith(".WMO") && !/_\d{3}\.WMO$/.test(k)) ok = parseWmo(k);
            else if (k.endsWith(".M2")) ok = parseM2(k);
            else continue;
        } catch (e) { ok = false; }
        parsed++;
        if (!ok) unreadable.push(k);
    }
}
drain();
// Pouzita slozka rasy, ktera neni rasou hracu: cela (vlasy, kuze a tvare podle CharSections).
{
    const races = new Set([...keep].filter(k => k.startsWith("CHARACTER\\") && droppable(k)).map(k => k.split(B)[1]));
    for (const k of known.keys()) if (k.startsWith("CHARACTER\\") && droppable(k) && races.has(k.split(B)[1])) want(k, "rasa NPC");
    drain();
    if (races.size) log(`rasy NPC (cele slozky): ${[...races].join(", ")}`);
}
log(`prectenych modelu, budov a dlazdic: ${parsed} (${((Date.now() - t0) / 1000).toFixed(0)} s)`);
if (unreadable.length) log(`neprecteno (ponechano, odkazy neznam): ${unreadable.length}`, unreadable.slice(0, 5).join(", "));

// Minimapa: md5translate.trs mapuje "Mapa\mapX_Y.blp" na skutecny soubor.
{
    const trs = chain.read(U("Textures\\Minimap\\md5translate.trs"));
    if (trs) {
        const keptWmoStems = [...keep].filter(k => k.endsWith(".WMO") && !/_\d{3}\.WMO$/.test(k)).map(k => k.slice(0, -4));
        let n = 0;
        for (const line of trs.toString("latin1").split(/\r?\n/)) {
            const t = line.split("\t");
            if (t.length < 2) continue;
            const key = U(t[0].trim()), file = U("Textures\\Minimap\\" + t[1].trim());
            const m = /^([^\\]+)\\MAP(\d+)_(\d+)\.BLP$/.exec(key);
            let ok;
            if (m) ok = m[1] === U(mapDir) && keptAdt.has(U(`World\\Maps\\${mapDir}\\${mapDir}_${+m[2]}_${+m[3]}.adt`));
            else ok = keptWmoStems.some(st => ("WORLD\\" + key).startsWith(st + "_"));
            if (ok) { keep.add(file); n++; }
        }
        log(`minimapa: ${n} dlazdic`);
    } else {
        log("  bez md5translate.trs: minimapa zustane cela");
        for (const k of known.keys()) if (k.startsWith("TEXTURES\\MINIMAP\\")) keep.add(k);
    }
}

// ---- zvuky ----
// Hudba, prostredi, hlasy tvoru a zvuky objektu jdou pres SoundEntries. Zustavaji soubory radku, ktere
// pouziva neco ponechaneho: oblasti terenu v dosahu hrace (s nadrazenymi oblastmi, odkud klient
// bere, co oblast nema) a hudba zon MUSIC_ZONES, interiery budov u hradu, obrazovkovy efekt ducha,
// tvorove a objekty hry, zvukove udalosti ponechanych modelu, zvukove emitory v oblasti, efekty
// kouzel (SpellVisualKit, SpellVisual), emoce, hlasy rozhrani a zvuky predmetu a materialu.
{
    const keepSE = new Set(), seWhy = new Map();
    let src = "zona hry";
    const add = id => { if (id && !keepSE.has(id)) { keepSE.add(id); seWhy.set(id, src); } };
    const area = dbc("AreaTable"), parent = new Map();
    for (let i = 0; i < area.n; i++) parent.set(area.u32(i, 0), area.u32(i, 2));
    const keepAreas = new Set();
    for (const a of nearAreas) for (let x = a, g = 0; x && g < 10; x = parent.get(x), g++) keepAreas.add(x);
    const amb = dbc("SoundAmbience"), ambRows = rowsById(amb);
    const zm = dbc("ZoneMusic"), zmRows = rowsById(zm);
    const intro = dbc("ZoneIntroMusicTable"), introRows = rowsById(intro);
    const addAmb = id => { const i = ambRows.get(id); if (i !== undefined) { add(amb.u32(i, 1)); add(amb.u32(i, 2)); } };
    const addMusic = id => { const i = zmRows.get(id); if (i !== undefined) { add(zm.u32(i, 6)); add(zm.u32(i, 7)); } };
    const addIntro = id => { const i = introRows.get(id); if (i !== undefined) add(intro.u32(i, 2)); };
    for (let i = 0; i < area.n; i++) {
        const id = area.u32(i, 0);
        if (keepAreas.has(id)) { addAmb(area.u32(i, 7)); addMusic(area.u32(i, 8)); addIntro(area.u32(i, 9)); }
        else if (MUSIC_ZONES.includes(id)) { addMusic(area.u32(i, 8)); addIntro(area.u32(i, 9)); }
    }
    log(`oblasti v dosahu hrace: ${[...keepAreas].sort((a, b) => a - b).join(", ")}; hudba navic: ${MUSIC_ZONES.join(", ")}`);
    const wmoIds = new Set([...nearWmo].map(k => wmoIdOf.get(k)).filter(id => id));
    log(`budovy do ${NEAR_WMO} yd od hradu: ${nearWmo.size} (se zvuky interieru: ${wmoIds.size})`);
    const wmoArea = dbc("WMOAreaTable");
    for (let i = 0; i < wmoArea.n; i++) if (wmoIds.has(wmoArea.u32(i, 1))) {
        src = `budova ${wmoArea.u32(i, 1)}`;
        addAmb(wmoArea.u32(i, 6)); addMusic(wmoArea.u32(i, 7)); addIntro(wmoArea.u32(i, 8));
    }
    // Obrazovkove efekty: jen duch (a neviditelnost se stejnym zvukem), jine hra nema.
    src = "ScreenEffect";
    for (let i = 0; i < screen.n; i++) if (GHOST_EFFECT.test(screen.s(i, 1))) { addAmb(screen.u32(i, 8)); addMusic(screen.u32(i, 9)); }
    src = "tvorove";
    // Tvorove: CreatureSoundData (vsechna pole jsou zvuky, posledni odkazuje na data mazlicka) a NPCSounds.
    const csd = dbc("CreatureSoundData"), csdRows = rowsById(csd);
    const csdQueue = [...sounds.csd];
    while (csdQueue.length) {
        const i = csdRows.get(csdQueue.pop());
        if (i === undefined) continue;
        for (let f = 1; f < csd.fields; f++) if (f !== 25 && f !== 31 && f !== 32) add(csd.u32(i, f));
        const pet = csd.u32(i, 37);
        if (pet && !sounds.csd.has(pet)) { sounds.csd.add(pet); csdQueue.push(pet); }
    }
    const npc = dbc("NPCSounds"), npcRows = rowsById(npc);
    for (const id of sounds.npc) { const i = npcRows.get(id); if (i !== undefined) for (let f = 1; f <= 4; f++) add(npc.u32(i, f)); }
    src = "objekty";
    goSounds.forEach(add);
    src = "udalosti modelu";
    m2Sounds.forEach(add);
    src = "emitory";
    const em = dbc("SoundEmitters");
    for (let i = 0; i < em.n; i++) {
        const x = em.f32(i, 1), y = em.f32(i, 2);
        if (em.u32(i, 8) === R.map && x >= R.minX && x <= R.maxX && y >= R.minY && y <= R.maxY) add(em.u32(i, 7));
    }
    const fieldsOf = (t, fs) => { src = t; const d = dbc(t); for (let i = 0; i < d.n; i++) for (const f of fs) add(d.u32(i, f)); };
    fieldsOf("SpellVisualKit", [15]);
    fieldsOf("SpellVisual", [11, 12]);
    fieldsOf("EmotesTextSound", [4]);
    fieldsOf("Emotes", [6]);
    fieldsOf("VocalUISounds", [3, 4, 5, 6]);
    fieldsOf("UISoundLookups", [1]);
    // Pocasi (Weather.dbc, dest, snih, pisecna boure) ne: zona hry (400) v game_weather nic nema.
    // Efekty tvoru a objektu (motory, smycky): balicek -> skupiny -> ObjectEffect (pole 6 = zvuk).
    src = "ObjectEffect";
    const elem = dbc("ObjectEffectPackageElem"), oeGroups = new Set();
    for (let i = 0; i < elem.n; i++) if (sounds.oep.has(elem.u32(i, 1))) oeGroups.add(elem.u32(i, 2));
    const oe = dbc("ObjectEffect");
    for (let i = 0; i < oe.n; i++) if (oeGroups.has(oe.u32(i, 2))) add(oe.u32(i, 6));
    // Male tabulky zvuku predmetu, materialu a vody: kazde pole muze byt zvuk.
    for (const t of ["ItemGroupSounds", "WeaponImpactSounds", "WeaponSwingSounds2", "FootstepTerrainLookup",
        "SoundWaterType", "LiquidType", "Material", "DeathThudLookups"]) {
        let d;
        try { d = dbc(t); } catch { continue; }
        src = t;
        for (let i = 0; i < d.n; i++) for (let f = 1; f < d.fields; f++) add(d.u32(i, f));
    }
    const se = dbc("SoundEntries");
    let files = 0;
    for (let i = 0; i < se.n; i++) {
        if (!keepSE.has(se.u32(i, 0))) continue;
        const dir = se.s(i, 23);
        for (let f = 3; f < 13; f++) {
            const file = se.s(i, f);
            if (!file) continue;
            const k = U(!dir || dir.endsWith(B) ? dir + file : dir + B + file);
            if (droppable(k) && !keep.has(k)) {
                keep.add(k); files++;
                if (DETAIL) why.set(k, `SoundEntries ${se.u32(i, 0)} <- ${seWhy.get(se.u32(i, 0))}`);
            }
        }
    }
    log(`zvuky: ponechano ${keepSE.size} radku SoundEntries, ${files} souboru ve vynechavanych slozkach`);
}

const drop = k => droppable(k) && !keep.has(k);

// ---- prehled ----
const byDir = new Map(), keptDir = new Map();
let total = 0, dropped = 0;
for (const a of chain.arcs) {
    a.dropBytes = 0; a.dropCount = 0; a.keepCount = 0;
    const seen = new Set();
    for (const name of a.names) {
        const k = U(name);
        const blk = a.arc.find(name);
        if (seen.has(blk)) continue;
        seen.add(blk);
        const b = a.arc.block(blk);
        const parts = k.split(B);
        if (!drop(k)) {
            if (k !== "(LISTFILE)" && k !== "(ATTRIBUTES)") a.keepCount++;
            const d = parts.slice(0, Math.min(3, parts.length - 1)).join(B);
            keptDir.set(d, (keptDir.get(d) || 0) + b.csize);
            continue;
        }
        a.dropBytes += b.csize; a.dropCount++;
        const d = parts.slice(0, 2).join(B);
        byDir.set(d, (byDir.get(d) || 0) + b.csize);
    }
    a.size = a.arc.size;
    total += a.size; dropped += a.dropBytes;
    log(`  ${a.file.padEnd(32)} ${MB(a.size).padStart(8)} -> ${MB(a.size - a.dropBytes).padStart(8)}  (vypada ${a.dropCount}, zustava ${a.keepCount})`);
}
log("nejvetsi vynechane slozky:");
[...byDir].sort((x, y) => y[1] - x[1]).slice(0, 20).forEach(([d, b]) => log(`  ${MB(b).padStart(8)}  ${d}`));
if (DETAIL) {
    log("nejvetsi ponechane slozky:");
    [...keptDir].sort((x, y) => y[1] - x[1]).slice(0, 60).forEach(([d, b]) => log(`  ${MB(b).padStart(8)}  ${d}`));
    const bigKept = [...keep].filter(k => droppable(k) && chain.has(k)).map(k => [k, chain.sizes(k).csize]).sort((x, y) => y[1] - x[1]).slice(0, 40);
    log("nejvetsi ponechane soubory z vynechavanych slozek (proc):");
    for (const [k, s] of bigKept) log(`  ${MB(s).padStart(6)}  ${k}  <- ${why.get(k) || "?"}`);
    log("ponechane budovy (proc):");
    for (const k of [...keep].filter(k => k.endsWith(".WMO") && !/_\d{3}\.WMO$/.test(k)).sort()) log(`  ${k}  <- ${why.get(k) || "?"}`);
    // Soucet ponechanych souboru z vynechavanych slozek podle duvodu (prvni slovo).
    const byWhy = new Map();
    for (const k of keep) {
        if (!droppable(k) || !chain.has(k)) continue;
        const w = (why.get(k) || "?").replace(/[0-9]+/g, "N").split(" <- ").pop().split(B)[0];
        byWhy.set(w, (byWhy.get(w) || 0) + chain.sizes(k).csize);
    }
    log("ponechano z vynechavanych slozek podle duvodu:");
    [...byWhy].sort((x, y) => y[1] - x[1]).slice(0, 30).forEach(([w, b]) => log(`  ${MB(b).padStart(8)}  ${w}`));
}
log(`archivy: ${MB(total)} -> ${MB(total - dropped)}`);
if (DRY) { log("(zkouska: nic nezapsano)"); chain.close(); process.exit(0); }

// ---- zapis (navazuje: hotovy archiv se preskoci, rozpracovany .tmp se zahodi) ----
if (OUT.toLowerCase().startsWith(WOW.toLowerCase() + path.sep) || OUT.toLowerCase() === WOW.toLowerCase())
    throw new Error("--out nesmi byt uvnitr instalace");
fs.mkdirSync(path.join(OUT, "Data", chain.loc), { recursive: true });
const stampFile = path.join(OUT, STAMP);
let stamp = {};
try { stamp = JSON.parse(fs.readFileSync(stampFile, "utf8")); } catch { /* prvni beh */ }
const saveStamp = () => fs.writeFileSync(stampFile, JSON.stringify(stamp, null, 1));
const usesHash = crypto.createHash("sha1").update(fs.readFileSync(USES_FILE)).digest("hex").slice(0, 12);

// Kontrola: kazdy ponechany soubor ma v novem archivu stejny blok (velikosti, priznaky) a stejne
// bajty (prvnich 64 KB, kazdy 50. soubor cely); vynechane tam nejsou.
function verify(a, file) {
    let checked = 0, bad = 0;
    const n = new Archive(file);
    const seen = new Set();
    for (const name of a.names) {
        const k = U(name);
        if (k === "(ATTRIBUTES)" || k === "(LISTFILE)") continue;
        const ni = n.find(name);
        if (drop(k)) { if (ni >= 0) { bad++; log(`  CHYBA ${a.file}: ${name} tam zustal`); } continue; }
        const oi = a.arc.find(name);
        if (seen.has(oi)) continue;
        seen.add(oi);
        const ob = a.arc.block(oi), nb = ni >= 0 ? n.block(ni) : null;
        if (!nb || nb.csize !== ob.csize || nb.fsize !== ob.fsize || nb.flags !== ob.flags) {
            bad++; if (bad < 20) log(`  CHYBA ${a.file}: ${name}`); continue;
        }
        checked++;
        const len = checked % 50 === 0 ? ob.csize : Math.min(ob.csize, 65536);
        const x = Buffer.alloc(len), y = Buffer.alloc(len);
        const full = readFull(a.arc.fd, x, len, a.arc.base + ob.pos) && readFull(n.fd, y, len, n.base + nb.pos);
        if (!full || !x.equals(y)) { bad++; log(`  CHYBA dat ${a.file}: ${name}`); }
    }
    if (a.names.length && !n.readFile("(listfile)")) { bad++; log(`  CHYBA ${a.file}: (listfile)`); }
    n.close();
    return { checked, bad };
}

const REQUIRED = new Set([`${chain.loc}/speech-${chain.loc}.MPQ`, `${chain.loc}/locale-${chain.loc}.MPQ`, "common.MPQ"].map(s => s.toLowerCase()));
for (const a of chain.arcs) {
    const dest = path.join(OUT, "Data", a.file), tmp = dest + ".tmp";
    const sig = `${a.dropCount}/${a.dropBytes}/${usesHash}`;
    if (stamp[a.file] === sig && (fs.existsSync(dest) || !a.keepCount)) { log(`  ${a.file}: hotovy z minula`); continue; }
    if (fs.existsSync(tmp)) fs.unlinkSync(tmp);
    if (fs.existsSync(dest)) fs.unlinkSync(dest);
    const t0 = Date.now();
    if (!a.keepCount && !REQUIRED.has(a.file.toLowerCase())) {
        stamp[a.file] = sig; saveStamp();
        log(`  ${a.file}: nic nezustava, archiv vynechan`);
        continue;
    }
    if (!a.dropCount) {
        fs.copyFileSync(path.join(DATA, a.file), tmp);
        if (fs.statSync(tmp).size !== a.size) throw new Error(`${a.file}: kopie nesedi`);
        fs.renameSync(tmp, dest);
        stamp[a.file] = sig; saveStamp();
        log(`  ${a.file}: zkopirovan cely (${((Date.now() - t0) / 1000).toFixed(0)} s)`);
        continue;
    }
    const arc = a.arc;
    const dropPairs = new Set();
    for (const name of a.names) if (drop(U(name))) dropPairs.add(`${hashName(name, 1)},${hashName(name, 2)}`);
    dropPairs.add(`${hashName("(attributes)", 1)},${hashName("(attributes)", 2)}`); // CRC po blocich by nesedely
    const replace = new Map();
    const lfBlk = arc.find("(listfile)");
    if (lfBlk >= 0) {
        const lines = a.names.filter(nm => !drop(U(nm)) && U(nm) !== "(ATTRIBUTES)");
        replace.set(lfBlk, packFile(Buffer.from(lines.join("\r\n") + "\r\n", "latin1"), arc.sectorSize));
    }
    const size = writeArchive(arc, tmp, i => !dropPairs.has(`${arc.hashes[i * 4]},${arc.hashes[i * 4 + 1]}`), replace);
    const v = verify(a, tmp);
    if (v.bad) { log(`  ${a.file}: kontrola nasla ${v.bad} chyb, archiv nepouzit`); process.exit(1); }
    fs.renameSync(tmp, dest);
    stamp[a.file] = sig; saveStamp();
    log(`  ${a.file}: ${MB(size)}, zkontrolovano ${v.checked} souboru (${((Date.now() - t0) / 1000).toFixed(0)} s)`);
}
// Archiv, ktery klient nepripojuje, a stary archiv z drivejsiho behu do vystupu nepatri.
const mounted = new Set(chain.arcs.filter(a => a.keepCount || REQUIRED.has(a.file.toLowerCase())).map(a => a.file.toLowerCase()));
for (const sub of ["", chain.loc]) {
    const d = path.join(OUT, "Data", sub);
    for (const f of fs.readdirSync(d)) {
        const rel = (sub ? sub + "/" : "") + f;
        if (/\.mpq$/i.test(f) && !mounted.has(rel.toLowerCase())) { fs.unlinkSync(path.join(d, f)); log(`  odstranen ${rel} (klient ho nepripojuje)`); }
    }
}

// ---- volne soubory instalace ----
// Wow.exe: server s Wardenem se klienta pta na jeho pamet a benilla odpovida z tohoto souboru.
function copyFile(src, dst) {
    if (!fs.existsSync(dst) || fs.statSync(dst).size !== fs.statSync(src).size) fs.copyFileSync(src, dst);
}
function copyTree(src, dst) {
    if (!MOVIES && /[\\/]Cinematics$/i.test(src)) return;
    if (fs.statSync(src).isDirectory()) {
        fs.mkdirSync(dst, { recursive: true });
        for (const f of fs.readdirSync(src)) copyTree(path.join(src, f), path.join(dst, f));
    } else copyFile(src, dst);
}
if (exe) copyFile(exe, path.join(OUT, path.basename(exe)));
for (const f of fs.readdirSync(WOW)) if (/\.(wtf|ini)$/i.test(f) || /^(WTF|Interface)$/i.test(f)) copyTree(path.join(WOW, f), path.join(OUT, f));
const locDir = path.join(DATA, chain.loc);
for (const f of fs.readdirSync(locDir)) {
    const p = path.join(locDir, f);
    if (/\.(wtf|ini)$/i.test(f)) copyFile(p, path.join(OUT, "Data", chain.loc, f));
    else if (/^Interface$/i.test(f) && fs.statSync(p).isDirectory()) copyTree(p, path.join(OUT, "Data", chain.loc, f));
}
stamp["(pouziva_hra.json)"] = usesHash;
saveStamp();
let outSize = 0;
(function sum(p) { const st = fs.statSync(p); if (st.isDirectory()) fs.readdirSync(p).forEach(f => sum(path.join(p, f))); else outSize += st.size; })(OUT);
chain.close();
log(`hotovo: ${OUT} (${MB(outSize)})`);
