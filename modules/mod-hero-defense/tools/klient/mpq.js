// Hero Defense: cteni a prepis MPQ archivu (format v1; archivy 3.3.5a maji hlavicku v2 s nulovymi
// hornimi castmi offsetu, ctou se stejne) pro zmensit_klienta.js. Prevzato z verze 1.12
// (core/tools/region/mpq.js, tam pro trim_client.js).
//
// Umi: hlavicku, sifrovane tabulky hashu a bloku, cteni souboru (sektory se zlib, jak je ma 1.12
// a jak je cte benilla-mpq), a zapis noveho archivu, do ktereho se bloky ponechanych souboru
// kopiruji bajt po bajtu (bez prebaleni) a tabulky se postavi znovu.

const fs = require("fs");
const zlib = require("zlib");

const MPQ_SIG = 0x1a51504d;
const FLAG_IMPLODE = 0x00000100;
const FLAG_COMPRESS = 0x00000200;
const FLAG_ENCRYPTED = 0x00010000;
const FLAG_FIX_KEY = 0x00020000;
const FLAG_SINGLE_UNIT = 0x01000000;
const FLAG_DELETE_MARKER = 0x02000000;
const FLAG_SECTOR_CRC = 0x04000000;
const FLAG_EXISTS = 0x80000000;
const HASH_EMPTY = 0xffffffff;
const HASH_DELETED = 0xfffffffe;

// ---- kryptografie Storm ----
const CT = new Uint32Array(0x500);
(() => {
    let seed = 0x00100001;
    for (let i = 0; i < 0x100; i++) {
        for (let j = i, k = 0; k < 5; k++, j += 0x100) {
            seed = (seed * 125 + 3) % 0x2aaaab;
            const t1 = (seed & 0xffff) << 16;
            seed = (seed * 125 + 3) % 0x2aaaab;
            CT[j] = (t1 | (seed & 0xffff)) >>> 0;
        }
    }
})();

// Hash jmena: velka pismena, '/' jako '\' (jak to dela Storm).
function hashName(name, type) {
    let s1 = 0x7fed7fed, s2 = 0xeeeeeeee;
    const base = type << 8;
    for (let i = 0; i < name.length; i++) {
        let c = name.charCodeAt(i) & 0xff;
        if (c >= 0x61 && c <= 0x7a) c -= 0x20;
        else if (c === 0x2f) c = 0x5c;
        s1 = (CT[base + c] ^ ((s1 + s2) >>> 0)) >>> 0;
        s2 = (c + s1 + s2 + ((s2 << 5) >>> 0) + 3) >>> 0;
    }
    return s1;
}

function cryptWords(words, key, encrypt) {
    let s2 = 0xeeeeeeee;
    for (let i = 0; i < words.length; i++) {
        s2 = (s2 + CT[0x400 + (key & 0xff)]) >>> 0;
        const inp = words[i];
        const out = (inp ^ ((key + s2) >>> 0)) >>> 0;
        words[i] = out;
        key = ((((~key << 21) >>> 0) + 0x11111111) >>> 0 | (key >>> 11)) >>> 0;
        const plain = encrypt ? inp : out;
        s2 = (plain + s2 + ((s2 << 5) >>> 0) + 3) >>> 0;
    }
}

// Buffer -> Uint32Array (kopie, little endian).
function toWords(buf) {
    const w = new Uint32Array(buf.length >>> 2);
    for (let i = 0; i < w.length; i++) w[i] = buf.readUInt32LE(i * 4);
    return w;
}
function fromWords(w) {
    const b = Buffer.alloc(w.length * 4);
    for (let i = 0; i < w.length; i++) b.writeUInt32LE(w[i], i * 4);
    return b;
}

// Cteni a zapis cele delky: jedno volani smi vratit min (sitovy nebo virtualni disk), i kdyz soubor
// nekonci. false = soubor skoncil driv.
function readFull(fd, buf, len, pos) {
    let got = 0;
    while (got < len) {
        const n = fs.readSync(fd, buf, got, len - got, pos + got);
        if (n <= 0) return false;
        got += n;
    }
    return true;
}
function writeFull(fd, buf, len, pos) {
    let done = 0;
    while (done < len) done += fs.writeSync(fd, buf, done, len - done, pos + done);
}

function readAt(fd, pos, len) {
    const b = Buffer.alloc(len);
    if (!readFull(fd, b, len, pos)) throw new Error(`cteni za koncem souboru (${pos})`);
    return b;
}

class Archive {
    constructor(file) {
        this.file = file;
        this.fd = fs.openSync(file, "r");
        this.size = fs.fstatSync(this.fd).size;
        // Hlavicka je v 1.12 na zacatku; hledame ji po 512 B jako Storm.
        let base = -1;
        for (let p = 0; p + 32 <= this.size; p += 512) {
            if (readAt(this.fd, p, 4).readUInt32LE(0) === MPQ_SIG) { base = p; break; }
            if (p > 1 << 20) break;
        }
        if (base < 0) throw new Error(`${file}: neni MPQ`);
        const h = readAt(this.fd, base, 32);
        this.base = base;
        this.headerSize = h.readUInt32LE(4);
        this.version = h.readUInt16LE(12);
        this.sectorShift = h.readUInt16LE(14);
        this.sectorSize = 512 << this.sectorShift;
        const hashPos = h.readUInt32LE(16), blockPos = h.readUInt32LE(20);
        this.hashCount = h.readUInt32LE(24);
        this.blockCount = h.readUInt32LE(28);
        // v2 (prebalene patche) jen rozsiruje hlavicku; staci, kdyz jsou horni casti offsetu nulove
        // (archiv pod 4 GB) - tak ho cte i benilla-mpq.
        if (this.version === 1 && this.headerSize >= 44) {
            const h2 = readAt(this.fd, base + 32, 12);
            const hiBlock = h2.readUInt32LE(0) + h2.readUInt32LE(4) * 2 ** 32;
            if (hiBlock !== 0 || h2.readUInt16LE(8) || h2.readUInt16LE(10))
                throw new Error(`${file}: MPQ v2 s 64bitovymi offsety nepodporuji`);
        } else if (this.version !== 0) throw new Error(`${file}: format MPQ v${this.version + 1} nepodporuji`);

        const hw = toWords(readAt(this.fd, base + hashPos, this.hashCount * 16));
        cryptWords(hw, hashName("(hash table)", 3), false);
        this.hashes = hw;
        // Tabulka bloku muze byt v souboru zkracena (konec archivu); dopln nulami.
        const want = this.blockCount * 16;
        const avail = Math.max(0, Math.min(want, this.size - (base + blockPos)));
        const braw = Buffer.alloc(want);
        readAt(this.fd, base + blockPos, avail).copy(braw);
        const bw = toWords(braw);
        cryptWords(bw, hashName("(block table)", 3), false);
        this.blocks = bw;
    }
    close() { fs.closeSync(this.fd); }

    hashEntry(i) {
        const w = this.hashes;
        return { a: w[i * 4], b: w[i * 4 + 1], locale: w[i * 4 + 2] & 0xffff, platform: w[i * 4 + 2] >>> 16, block: w[i * 4 + 3] };
    }
    block(i) {
        const w = this.blocks;
        return { pos: w[i * 4], csize: w[i * 4 + 1], fsize: w[i * 4 + 2], flags: w[i * 4 + 3] };
    }

    // Index bloku pro jmeno (locale 0 ma prednost), nebo -1.
    find(name) {
        const n = this.hashCount;
        const start = hashName(name, 0) % n, a = hashName(name, 1), b = hashName(name, 2);
        let found = -1;
        for (let k = 0; k < n; k++) {
            const i = (start + k) % n;
            const blk = this.hashes[i * 4 + 3];
            if (blk === HASH_EMPTY) break;
            if (blk === HASH_DELETED) continue;
            if (this.hashes[i * 4] === a && this.hashes[i * 4 + 1] === b) {
                if ((this.hashes[i * 4 + 2] & 0xffff) === 0) return blk;
                if (found < 0) found = blk;
            }
        }
        return found;
    }

    // Postupna ctecka souboru: dekomprimuje sektory jen do potrebne delky. null = neumime precist
    // (sifrovane, implode, neznama komprese) - volajici to bere jako "nevim, co obsahuje".
    reader(blockIndex) {
        if (blockIndex < 0 || blockIndex >= this.blockCount) return null;
        const b = this.block(blockIndex);
        if (!(b.flags & FLAG_EXISTS) || (b.flags & FLAG_DELETE_MARKER)) return null;
        if (b.flags & (FLAG_ENCRYPTED | FLAG_IMPLODE)) return null;
        return new FileReader(this, b);
    }
    readFile(name, maxLen) {
        const r = this.reader(this.find(name));
        if (!r) return null;
        try { return r.read(maxLen === undefined ? r.size : Math.min(maxLen, r.size)); } catch { return null; }
    }
}

class FileReader {
    constructor(arc, b) {
        this.arc = arc; this.b = b; this.size = b.fsize;
        this.parts = []; this.have = 0; this.offs = null; this.next = 0;
    }
    // Vrati prvnich n bajtu souboru (n <= size).
    read(n) {
        const { arc, b } = this;
        n = Math.min(n, this.size);
        if (this.have >= n) return this.joined().subarray(0, n);
        const abs = arc.base + b.pos;
        const compressed = (b.flags & FLAG_COMPRESS) !== 0;
        if (b.flags & FLAG_SINGLE_UNIT || !compressed) {
            if (this.have === 0) {
                let data = readAt(arc.fd, abs, compressed ? b.csize : b.fsize);
                if (compressed && b.csize < b.fsize) data = decompress(data, b.fsize);
                this.parts = [data]; this.have = data.length;
            }
            return this.joined().subarray(0, n);
        }
        const ss = arc.sectorSize;
        const count = Math.ceil(b.fsize / ss);
        if (!this.offs) {
            const extra = b.flags & FLAG_SECTOR_CRC ? 2 : 1;
            this.offs = toWords(readAt(arc.fd, abs, (count + extra) * 4));
        }
        while (this.have < n && this.next < count) {
            const i = this.next++;
            const len = this.offs[i + 1] - this.offs[i];
            const expect = Math.min(ss, b.fsize - i * ss);
            let s = readAt(arc.fd, abs + this.offs[i], len);
            if (len < expect) s = decompress(s, expect);
            this.parts.push(s); this.have += s.length;
        }
        return this.joined().subarray(0, n);
    }
    joined() {
        if (this.parts.length > 1) this.parts = [Buffer.concat(this.parts)];
        return this.parts[0] || Buffer.alloc(0);
    }
}

function decompress(s, expect) {
    const mask = s[0];
    if (mask !== 0x02) throw new Error(`komprese 0x${mask.toString(16)} nepodporuji`);
    const out = zlib.inflateSync(s.subarray(1));
    if (out.length !== expect) throw new Error(`sektor ma ${out.length} B, cekano ${expect}`);
    return out;
}

// Soubor jako sektory se zlib (FLAG_COMPRESS), jak ho zapisuje Storm: sektor, ktery se nezmensi,
// zustava nekomprimovany.
function packFile(data, sectorSize) {
    const count = Math.ceil(data.length / sectorSize);
    const sectors = [];
    for (let i = 0; i < count; i++) {
        const raw = data.subarray(i * sectorSize, Math.min(data.length, (i + 1) * sectorSize));
        const z = Buffer.concat([Buffer.from([0x02]), zlib.deflateSync(raw, { level: 9 })]);
        sectors.push(z.length < raw.length ? z : raw);
    }
    const table = Buffer.alloc((count + 1) * 4);
    let off = table.length;
    for (let i = 0; i < count; i++) { table.writeUInt32LE(off, i * 4); off += sectors[i].length; }
    table.writeUInt32LE(off, count * 4);
    return { data: Buffer.concat([table, ...sectors]), fsize: data.length, flags: (FLAG_EXISTS | FLAG_COMPRESS) >>> 0 };
}

// Novy archiv: `keepEntry(i)` rozhoduje o kazdem obsazenem zaznamu tabulky hashu; bloky
// ponechanych zaznamu se zkopiruji v puvodnim poradi. `replace` = Map(blockIndex -> packFile()),
// novy obsah pro dany blok (napr. upraveny (listfile)). Vraci velikost noveho souboru.
function writeArchive(arc, outFile, keepEntry, replace = new Map()) {
    const n = arc.hashCount;
    const keptBlocks = new Set();
    const entryKept = new Uint8Array(n);
    for (let i = 0; i < n; i++) {
        const blk = arc.hashes[i * 4 + 3];
        if (blk === HASH_EMPTY || blk === HASH_DELETED || blk >= arc.blockCount) continue;
        if (!(arc.blocks[blk * 4 + 3] & FLAG_EXISTS)) continue;
        if (keepEntry(i)) { entryKept[i] = 1; keptBlocks.add(blk); }
    }
    for (const blk of keptBlocks) {
        const f = arc.blocks[blk * 4 + 3];
        // Klic FIX_KEY zavisi na pozici souboru: po presunu by se neprecetl.
        if ((f & FLAG_ENCRYPTED) && (f & FLAG_FIX_KEY) && !replace.has(blk))
            throw new Error(`${arc.file}: blok ${blk} je sifrovany s klicem podle pozice, nelze presunout`);
    }
    const order = [...keptBlocks].sort((x, y) => arc.blocks[x * 4] - arc.blocks[y * 4] || x - y);
    const remap = new Map();
    const newBlocks = new Uint32Array(order.length * 4);
    const out = fs.openSync(outFile, "w");
    let pos = 32;
    const CH = 8 << 20;
    const buf = Buffer.alloc(CH);
    order.forEach((blk, j) => {
        remap.set(blk, j);
        const b = arc.block(blk);
        const rep = replace.get(blk);
        if (rep) {
            writeFull(out, rep.data, rep.data.length, pos);
            newBlocks.set([pos, rep.data.length, rep.fsize, rep.flags], j * 4);
            pos += rep.data.length;
            return;
        }
        newBlocks.set([pos, b.csize, b.fsize, b.flags], j * 4);
        let left = b.csize, src = arc.base + b.pos;
        while (left > 0) {
            const len = Math.min(CH, left);
            if (!readFull(arc.fd, buf, len, src)) throw new Error(`${arc.file}: blok ${blk} za koncem souboru`);
            writeFull(out, buf, len, pos);
            pos += len; src += len; left -= len;
        }
    });
    if (pos > 0xffffffff) throw new Error("archiv by byl vetsi nez 4 GB");
    const hw = new Uint32Array(n * 4);
    for (let i = 0; i < n; i++) {
        const blk = arc.hashes[i * 4 + 3];
        if (entryKept[i]) {
            hw.set([arc.hashes[i * 4], arc.hashes[i * 4 + 1], arc.hashes[i * 4 + 2], remap.get(blk)], i * 4);
        } else if (blk === HASH_EMPTY) {
            hw.set([HASH_EMPTY, HASH_EMPTY, HASH_EMPTY, HASH_EMPTY], i * 4);
        } else {
            // Vynechany soubor: smazany zaznam, hledani pokracuje dal (retez kolizi zustane cely).
            hw.set([HASH_EMPTY, HASH_EMPTY, HASH_EMPTY, HASH_DELETED], i * 4);
        }
    }
    cryptWords(hw, hashName("(hash table)", 3), true);
    const hashPos = pos;
    writeFull(out, fromWords(hw), n * 16, pos); pos += n * 16;
    cryptWords(newBlocks, hashName("(block table)", 3), true);
    const blockPos = pos;
    writeFull(out, fromWords(newBlocks), order.length * 16, pos); pos += order.length * 16;
    const h = Buffer.alloc(32);
    h.writeUInt32LE(MPQ_SIG, 0);
    h.writeUInt32LE(32, 4);
    h.writeUInt32LE(pos, 8);
    h.writeUInt16LE(0, 12);
    h.writeUInt16LE(arc.sectorShift, 14);
    h.writeUInt32LE(hashPos, 16);
    h.writeUInt32LE(blockPos, 20);
    h.writeUInt32LE(n, 24);
    h.writeUInt32LE(order.length, 28);
    writeFull(out, h, 32, 0);
    fs.closeSync(out);
    return pos;
}

module.exports = {
    Archive, hashName, packFile, writeArchive, readFull,
    FLAG_EXISTS, FLAG_COMPRESS, FLAG_IMPLODE, FLAG_ENCRYPTED, FLAG_FIX_KEY, FLAG_SINGLE_UNIT,
    FLAG_DELETE_MARKER, HASH_EMPTY, HASH_DELETED,
};
