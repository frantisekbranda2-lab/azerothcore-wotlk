// Hero Defense: co z dat WoW hra opravdu pouziva - tvorove, objekty, predmety a jejich vzhledy.
// Vysledek (pouziva_hra.json) cte zmensit_klienta.js: modely a textury tvoru, objektu a predmetu,
// ktere tu nejsou, ve zmensenem klientovi chybi.
//
// Zdroje: databaze serveru (tabulky hry hd_*, sablony tvoru, objektu a predmetu 90000+, startovni
// vybava, obchodnici, vybava tvoru, spawny kolem hradu, modely totemu), kouzla z modulu (tabulky
// a cisla kouzel ve zdrojacich src/) a jejich navazna kouzla ze Spell.dbc (privolani tvora nebo
// objektu, promena, podoba).
//
//   node tools/klient/pouziva_hra.js [--wow "<instalace 3.3.5a>"] [--mysql <mysql.exe>]
//
// Potrebuje bezici databazi (Spustit databazi.bat). Znovu spustit po kazde zmene, ktera prida
// novy vzhled (jednotka, nepritel, predmet, kouzlo s privolanim) - a pak znovu zmensit klienta.

const fs = require("fs");
const path = require("path");
const { execFileSync } = require("child_process");
const { Chain } = require("./retez.js");

const args = process.argv.slice(2);
const arg = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const MODULE = path.join(__dirname, "..", "..");
const WORKSPACE = path.join(MODULE, "..", "..", "..");
const WOW = path.resolve(arg("--wow", process.env.WOW_INSTALL || "E:\\Git_projects\\World.of.Warcraft.3.3.5a"));
const MYSQL = arg("--mysql", path.join(WORKSPACE, "nastroje", "mysql-8.4.9-winx64", "bin", "mysql.exe"));
const DB = ["-h", arg("--host", "127.0.0.1"), "-P", arg("--port", "3307"), "-u", arg("--user", "acore"),
    `-p${arg("--pass", "acore")}`, arg("--db", "acore_world")];
const OUT = path.join(__dirname, "pouziva_hra.json");
const log = (...a) => console.log(...a);

// Hrad a polomer, ve kterem hrac muze videt cizi spawny: od hradu ho pusti nejvys HD_LEASH_RANGE
// 380 yd, dohled serveru je 100 yd, zbytek je rezerva na toulani tvoru.
const CASTLE = { map: 1, x: -6180, y: -3710 };
const SIGHT = 600;
// Class hry (hd_12_tvorba_hrdinu.sql): Warrior, Hunter, Shaman, Mage, Warlock.
const CLASSES = [1, 3, 7, 8, 9];

function sql(q) {
    const out = execFileSync(MYSQL, [...DB, "-N", "-B", "-e", q], { encoding: "utf8", stdio: ["ignore", "pipe", "ignore"] });
    return out.split(/\r?\n/).filter(Boolean).map(l => l.split("\t"));
}
const nums = q => sql(q).flat().map(Number).filter(n => Number.isInteger(n) && n > 0);

const B = "\\";
const chain = new Chain(path.join(WOW, "Data"));
const dbc = name => chain.dbc(`DBFilesClient${B}${name}.dbc`);

// ---- kouzla hry ----
const spells = new Set();
const addSpell = id => { if (id > 0) spells.add(id); };
nums("SELECT spell FROM hd_hero_create_spells").forEach(addSpell);
for (const [list] of sql("SELECT spells FROM hd_talent")) (list || "").split(/[^0-9]+/).map(Number).forEach(addSpell);
nums("SELECT projectile_spell FROM hd_tower UNION SELECT dot_spell FROM hd_tower UNION SELECT impact_spell FROM hd_tower").forEach(addSpell);
nums("SELECT spell FROM hd_tower_ability UNION SELECT visual_spell FROM hd_tower_ability").forEach(addSpell);
nums("SELECT Spell FROM creature_template_spell WHERE CreatureID BETWEEN 90000 AND 99999").forEach(addSpell);
nums("SELECT spell FROM hd_enemy_shot").forEach(addSpell);     // strely nepratel strelcu
nums(`SELECT spellid_1 FROM item_template WHERE entry >= 90000 UNION SELECT spellid_2 FROM item_template WHERE entry >= 90000
      UNION SELECT spellid_3 FROM item_template WHERE entry >= 90000 UNION SELECT spellid_4 FROM item_template WHERE entry >= 90000
      UNION SELECT spellid_5 FROM item_template WHERE entry >= 90000`).forEach(addSpell);
nums(`SELECT Spell FROM playercreateinfo_spell_custom WHERE Note LIKE 'Hero Defense:%'`).forEach(addSpell);
// Cisla kouzel ve zdrojacich modulu: kazde cislo na radku, ktery mluvi o kouzle, pokud je ve Spell.dbc.
const spellDbc = dbc("Spell");
const spellRow = new Map();
for (let i = 0; i < spellDbc.n; i++) spellRow.set(spellDbc.u32(i, 0), i);
const SRC = path.join(MODULE, "src");
for (const f of fs.readdirSync(SRC).filter(f => /\.(cpp|h)$/.test(f))) {
    for (const line of fs.readFileSync(path.join(SRC, f), "utf8").split(/\r?\n/)) {
        if (!/spell|aura|cast/i.test(line)) continue;
        for (const m of line.matchAll(/\b(\d{2,6})\b/g)) if (spellRow.has(+m[1])) spells.add(+m[1]);
    }
}
for (const line of fs.readFileSync(path.join(MODULE, "tools", "data", "spells.csv"), "utf8").split(/\r?\n/).slice(1)) {
    const id = parseInt(line, 10);
    if (spellRow.has(id)) spells.add(id);
}
// Navazna kouzla: spousteci (EffectTriggerSpell) a propojena na serveru (spell_linked_spell).
const linked = new Map();
for (const [a, b] of sql("SELECT spell_trigger, spell_effect FROM spell_linked_spell")) {
    const k = Math.abs(+a);
    if (!linked.has(k)) linked.set(k, []);
    linked.get(k).push(Math.abs(+b));
}
const queue = [...spells];
while (queue.length) {
    const id = queue.pop();
    const next = [...(linked.get(id) || [])];
    const i = spellRow.get(id);
    if (i !== undefined) for (let e = 0; e < 3; e++) next.push(spellDbc.u32(i, 116 + e));
    for (const n of next) if (n > 0 && spellRow.has(n) && !spells.has(n)) { spells.add(n); queue.push(n); }
}
for (const id of [...spells]) if (!spellRow.has(id)) spells.delete(id);
log(`kouzla hry: ${spells.size}`);

// ---- co kouzla privolavaji ----
const SUMMON_CREATURE = [28, 56];            // SUMMON, SUMMON_PET: misc = tvor
const SUMMON_GO = [50, 76, 104, 105, 106, 107]; // TRANS_DOOR, SUMMON_OBJECT_WILD, SUMMON_OBJECT_SLOT1-4
const AURA_TRANSFORM = 56, AURA_MOUNTED = 78, AURA_SHAPESHIFT = 36;
const creatures = new Set(), gos = new Set(), forms = new Set();
for (const id of spells) {
    const i = spellRow.get(id);
    for (let e = 0; e < 3; e++) {
        const eff = spellDbc.u32(i, 71 + e), aura = spellDbc.u32(i, 95 + e), misc = spellDbc.i32(i, 110 + e);
        if (misc <= 0) continue;
        if (SUMMON_CREATURE.includes(eff) || (eff === 6 && (aura === AURA_TRANSFORM || aura === AURA_MOUNTED))) creatures.add(misc);
        if (SUMMON_GO.includes(eff)) gos.add(misc);
        if (eff === 6 && aura === AURA_SHAPESHIFT) forms.add(misc);
    }
}
log(`z kouzel: ${creatures.size} tvoru, ${gos.size} objektu, ${forms.size} podob`);

// ---- tvorove ----
nums("SELECT entry FROM creature_template WHERE entry BETWEEN 90000 AND 99999").forEach(n => creatures.add(n));
nums(`SELECT creature_entry FROM hd_wave UNION SELECT creature_entry FROM hd_wave_group UNION SELECT entry FROM hd_tower
      UNION SELECT entry FROM hd_tower_ability UNION SELECT summon_entry FROM hd_tower_ability
      UNION SELECT entry FROM hd_unit_stats UNION SELECT entry FROM hd_boss_ability`).forEach(n => creatures.add(n));
// Mapa 900 je instance hry: spawny, ktere do ni hra presunula (zavodiste, hd_30_zavodiste.sql).
const near = `map IN (${CASTLE.map}, 900) AND POW(position_x - (${CASTLE.x}), 2) + POW(position_y - (${CASTLE.y}), 2) < ${SIGHT * SIGHT}`;
// Tvorove kolem hradu i s vypnutym spawnem (hd_14_oblast_hry.sql, spawnMask 0): klient na zkouskach
// modely mistni fauny (Saltstone, Scorpid, Salt Flats Vulture) nacital, i kdyz je server nema stavet.
nums(`SELECT DISTINCT id FROM creature WHERE ${near}`).forEach(n => creatures.add(n));
// Lode a zeppeliny: server posila hraci vsechny, ktere jsou prave na jeho mape (Map::SendInitTransports),
// at jsou kdekoli. Zustavaji ty, jejichz trasa (TaxiPathNode, gameobject_template Data0) vede pres
// mapu hry, i s posadkou (spawny na mape transportu, Data6).
{
    const tpn = dbc("TaxiPathNode");
    const paths = new Set();
    for (let i = 0; i < tpn.n; i++) if (tpn.u32(i, 3) === CASTLE.map) paths.add(tpn.u32(i, 1));
    let n = 0;
    for (const [entry, path, tmap] of sql("SELECT t.entry, g.Data0, g.Data6 FROM transports t JOIN gameobject_template g ON g.entry = t.entry")) {
        if (!paths.has(+path)) continue;
        gos.add(+entry);
        n++;
        if (+tmap > 0) {
            nums(`SELECT DISTINCT id FROM creature WHERE map = ${+tmap}`).forEach(c => creatures.add(c));
            nums(`SELECT DISTINCT id FROM gameobject WHERE map = ${+tmap}`).forEach(g => gos.add(g));
        }
    }
    log(`lode a zeppeliny pres mapu hry: ${n}`);
}
const creatureList = [...creatures].sort((a, b) => a - b);
const displays = new Set(nums(`SELECT CreatureDisplayID FROM creature_template_model WHERE CreatureID IN (${creatureList.join(",")})`));
// Totemy maji model podle rasy hrace (player_totem_model), podoby (Ghost Wolf) z SpellShapeshiftForm.dbc
// a podle rasy z player_shapeshift_model.
nums("SELECT ModelID FROM player_totem_model").forEach(n => displays.add(n));
if (forms.size) {
    nums(`SELECT ModelID FROM player_shapeshift_model WHERE ShapeshiftID IN (${[...forms].join(",")})`).forEach(n => displays.add(n));
    const ssf = dbc("SpellShapeshiftForm");
    for (let i = 0; i < ssf.n; i++) if (forms.has(ssf.u32(i, 0))) for (let f = 23; f <= 26; f++) if (ssf.u32(i, f)) displays.add(ssf.u32(i, f));
}
// Server pri zrozeni tvora nahodne voli i vzhled opacneho pohlavi (creature_model_info,
// ObjectMgr::GetCreatureModelRandomGender): jednotka muze prijit jako muz i zena.
{
    const other = new Map(sql("SELECT DisplayID, DisplayID_Other_Gender FROM creature_model_info WHERE DisplayID_Other_Gender <> 0").map(([a, b]) => [+a, +b]));
    for (const d of [...displays]) if (other.get(d)) displays.add(other.get(d));
}
log(`tvorove: ${creatures.size}, vzhledy: ${displays.size}`);

// ---- objekty ----
nums("SELECT entry FROM gameobject_template WHERE entry BETWEEN 90000 AND 99999 OR entry >= 400000").forEach(n => gos.add(n));
nums(`SELECT DISTINCT id FROM gameobject WHERE ${near}`).forEach(n => gos.add(n));
const goList = [...gos].sort((a, b) => a - b);
const goDisplays = new Set(goList.length ? nums(`SELECT displayId FROM gameobject_template WHERE entry IN (${goList.join(",")})`) : []);
log(`objekty: ${gos.size}, vzhledy: ${goDisplays.size}`);

// ---- predmety ----
const items = new Set();
nums("SELECT item FROM hd_item").forEach(n => items.add(n));
nums("SELECT entry FROM item_template WHERE entry >= 90000").forEach(n => items.add(n));
nums(`SELECT itemid FROM playercreateinfo_item WHERE amount > 0 AND class IN (${CLASSES.join(",")})`).forEach(n => items.add(n));
nums("SELECT item FROM npc_vendor WHERE entry BETWEEN 90000 AND 99999").forEach(n => items.add(n));
nums(`SELECT ItemID1 FROM creature_equip_template WHERE CreatureID IN (${creatureList.join(",")})
      UNION SELECT ItemID2 FROM creature_equip_template WHERE CreatureID IN (${creatureList.join(",")})
      UNION SELECT ItemID3 FROM creature_equip_template WHERE CreatureID IN (${creatureList.join(",")})`).forEach(n => items.add(n));
const itemList = [...items].sort((a, b) => a - b);
const itemDisplays = new Set(nums(`SELECT displayid FROM item_template WHERE entry IN (${itemList.join(",")})`));
// Predmety, ktere klient zna z Item.dbc (vybava tvoru, stock predmety), a startovni vybava v menu
// tvorby postavy (CharStartOutfit.dbc, jen class hry).
const itemDbc = dbc("Item");
for (let i = 0; i < itemDbc.n; i++) if (items.has(itemDbc.u32(i, 0)) && itemDbc.u32(i, 5)) itemDisplays.add(itemDbc.u32(i, 5));
const outfit = dbc("CharStartOutfit");
for (let i = 0; i < outfit.n; i++) {
    const cls = (outfit.u32(i, 1) >>> 8) & 0xff;
    if (!CLASSES.includes(cls)) continue;
    for (let f = 26; f < 50; f++) { const d = outfit.i32(i, f); if (d > 0) itemDisplays.add(d); }
}
log(`predmety: ${items.size}, vzhledy: ${itemDisplays.size}`);

const sorted = s => [...s].filter(n => n > 0).sort((a, b) => a - b);
const result = {
    popis: "Co z dat WoW hra pouziva (vygenerovano: node tools/klient/pouziva_hra.js, z databaze serveru a Spell.dbc). Cte zmensit_klienta.js.",
    kouzla: sorted(spells),
    tvorove: sorted(creatures),
    vzhledy_tvoru: sorted(displays),
    objekty: sorted(gos),
    vzhledy_objektu: sorted(goDisplays),
    predmety: sorted(items),
    vzhledy_predmetu: sorted(itemDisplays),
};
// Jeden seznam na radek, at je zmena v gitu citelna.
const json = "{\n" + Object.entries(result).map(([k, v]) => `  ${JSON.stringify(k)}: ${JSON.stringify(v)}`).join(",\n") + "\n}\n";
fs.writeFileSync(OUT, json);
chain.close();
log(`zapsano: ${OUT}`);
