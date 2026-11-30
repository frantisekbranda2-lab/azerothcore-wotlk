// Hero Defense: archivy MPQ instalace 3.3.5a v poradi, v jakem je pripojuje klient (benilla-formats
// chain.rs, LAYOUT a mount_order), a cteni souboru z nich: soubor plati z archivu s nejvyssi
// prioritou, znacka smazani v patchi ho skryva. Pouziva zmensit_klienta.js.

const fs = require("fs");
const path = require("path");
const { Archive, FLAG_DELETE_MARKER } = require("./mpq.js");

const U = s => s.replace(/\//g, "\\").toUpperCase();

// Archivy od nejnizsi priority; {loc} = slozka jazyka (enUS). Povinne bez "?".
const BASE = ["{loc}/lichking-speech-{loc}.MPQ?", "{loc}/expansion-speech-{loc}.MPQ?",
    "{loc}/lichking-locale-{loc}.MPQ?", "{loc}/expansion-locale-{loc}.MPQ?",
    "{loc}/speech-{loc}.MPQ", "{loc}/locale-{loc}.MPQ", "common-2.MPQ?", "common.MPQ",
    "lichking.MPQ?", "expansion.MPQ?"];
const PATCHES = ["{loc}/patch-{loc}.MPQ", "patch.MPQ"];

// Soubory slozky Data jako "slozka/soubor" (jedna uroven podslozek, jako data_listing v chain.rs).
function listData(data) {
    const out = [];
    for (const f of fs.readdirSync(data)) {
        const p = path.join(data, f);
        if (fs.statSync(p).isDirectory()) {
            for (const g of fs.readdirSync(p)) if (fs.statSync(path.join(p, g)).isFile()) out.push(`${f}/${g}`);
        } else out.push(f);
    }
    return out;
}

// Poradi pripojeni (relativni cesty v Data, jak lezi na disku) a slozka jazyka.
function mountOrder(data) {
    const files = listData(data);
    const locDir = files.map(f => /^([^/]+)\/locale-\1\.mpq$/i.exec(f)).find(Boolean);
    if (!locDir) throw new Error(`${data}: chybi locale-<jazyk>.MPQ, neni to Data instalace 3.3.5a`);
    const loc = locDir[1];
    const find = want => files.find(f => f.toLowerCase() === want.replace(/\{loc\}/g, loc).toLowerCase());
    const order = [];
    for (const b of BASE) {
        const optional = b.endsWith("?");
        const f = find(optional ? b.slice(0, -1) : b);
        if (f) order.push(f);
        else if (!optional) throw new Error(`chybi povinny archiv Data/${b.replace(/\{loc\}/g, loc)}`);
    }
    for (const p of PATCHES) { const f = find(p); if (f) order.push(f); }
    const globs = [/^patch-.\.mpq$/i, new RegExp(`^${loc}/patch-${loc}-.\\.mpq$`, "i")];
    const extra = files.filter(f => globs.some(g => g.test(f)));
    extra.sort((a, b) => {
        const x = a.replace(/\//g, "\\").toLowerCase(), y = b.replace(/\//g, "\\").toLowerCase();
        return x < y ? -1 : x > y ? 1 : 0;
    });
    order.push(...extra);
    return { order, loc };
}

// Otevrene archivy a index jmen ze vsech (listfile).
class Chain {
    constructor(data, log = () => {}) {
        const { order, loc } = mountOrder(data);
        this.data = data;
        this.loc = loc;
        this.arcs = order.map(f => ({ file: f, arc: new Archive(path.join(data, f)), names: [] }));
        // known: KLIC -> jmeno z listfile; inArc: KLIC -> [{a, blk, marker}] od nejnizsi priority.
        this.known = new Map();
        this.inArc = new Map();
        for (const a of this.arcs) {
            const lf = a.arc.readFile("(listfile)");
            if (!lf) { log(`  ${a.file}: bez (listfile)`); continue; }
            for (const raw of lf.toString("latin1").split(/[;\r\n]+/)) {
                const name = raw.trim();
                if (!name) continue;
                const blk = a.arc.find(name);
                if (blk < 0) continue;
                const k = U(name);
                a.names.push(name);
                if (!this.known.has(k)) this.known.set(k, name);
                if (!this.inArc.has(k)) this.inArc.set(k, []);
                this.inArc.get(k).push({ a, blk, marker: (a.arc.block(blk).flags & FLAG_DELETE_MARKER) !== 0 });
            }
        }
    }
    close() { for (const a of this.arcs) a.arc.close(); }
    // Je soubor v datech (a nesmazany patchem)?
    has(k) {
        const list = this.inArc.get(k);
        return !!list && !list[list.length - 1].marker;
    }
    top(k) {
        const list = this.inArc.get(k);
        if (!list) return null;
        const t = list[list.length - 1];
        return t.marker ? null : t;
    }
    // Velikost souboru (nekomprimovana) a v archivu (komprimovana) z archivu s nejvyssi prioritou.
    sizes(k) {
        const t = this.top(k);
        if (!t) return null;
        const b = t.a.arc.block(t.blk);
        return { fsize: b.fsize, csize: b.csize };
    }
    // Postupna ctecka (mpq.js FileReader), nebo null (neni, smazany, neumime precist).
    reader(k) {
        const t = this.top(k);
        return t ? t.a.arc.reader(t.blk) : null;
    }
    read(k, maxLen) {
        const r = this.reader(k);
        if (!r) return null;
        try { return r.read(maxLen === undefined ? r.size : Math.min(maxLen, r.size)); } catch { return null; }
    }
    // Tabulka DBC: n radku, u32(i, pole), f32(i, pole), s(i, pole) = retezec.
    dbc(file) {
        const buf = this.read(U(file));
        if (!buf || buf.length < 20 || buf.toString("latin1", 0, 4) !== "WDBC") throw new Error(`${file} nelze precist`);
        const n = buf.readUInt32LE(4), fields = buf.readUInt32LE(8), rec = buf.readUInt32LE(12);
        const str = 20 + n * rec;
        return {
            n, fields, rec,
            u32: (i, f) => buf.readUInt32LE(20 + i * rec + f * 4),
            i32: (i, f) => buf.readInt32LE(20 + i * rec + f * 4),
            f32: (i, f) => buf.readFloatLE(20 + i * rec + f * 4),
            s: (i, f) => {
                const o = str + buf.readUInt32LE(20 + i * rec + f * 4);
                return o < buf.length ? buf.toString("latin1", o, buf.indexOf(0, o)) : "";
            },
        };
    }
}

module.exports = { Chain, mountOrder, U };
