// Hero Defense: kouzla hrdinu (knizky kouzel) z verze 1.12 jako upravy kouzel serveru 3.3.5a.
// Druhy krok po `node tools/data/gen_spells.js`.
//
//   node tools/prevod/gen_hero_spells.js [zprava | zaloha]
//
// Cte (nic z toho nemeni):
//   - mezikrok `tools/data/kouzla_hrdinu_112.sql` (pise ho tools/data/gen_spells.js z tabulky spells.csv):
//     KTERA kouzla a KTERE sloupce Hero Defense nastavuje a na jake hodnoty (prirazeni ve tvaru SQL 1.12),
//   - zakladni (puvodni) radky techto kouzel z verze 1.12: tabulka hd_spell_backup v databazi 1.12
//     (MariaDB, mangos/mangos), nebo jejich ulozena kopie `tools/data/mistni/kouzla_zaklad_112.json`,
//     kdyz databaze 1.12 neni po ruce. Kopii zapise prikaz `zaloha`; slozka mistni/ se necommituje
//     (jsou to hodnoty z dat hry),
//   - Spell.dbc serveru 3.3.5a (server/data/dbc): k porovnani.
// Vysledne hodnoty 1.12 = zakladni radek + prirazeni z mezikroku. Na tom, co je zrovna nasazene
// v databazi 1.12, uz vysledek nezavisi (driv se cetl vysledny radek z databaze, a kdyz v ni chybely
// posledni zmeny, chybely i tady: Quick Strike zustal na hodnotach z changelogu 124).
// Pise `src/hd_hero_spell_patches.cpp`: funkci, kterou `hd_spells.cpp` vola pri startu serveru na kazde
// kouzlo (GlobalScript::OnLoadSpellCustomAttr), a v souboru klienta
// `benilla-wotlk/crates/benilla-formats/src/spells/hero_defense_heroes.rs` dosadi presnou masku rodiny.
//
// Pravidla prevodu:
//   - sloupce, ktere SQL verze 1.12 nastavuje (cena, cas, cooldown, dosah, trvani, rodina a jeji bit,
//     priznaky...), se nastavi na hodnotu z 1.12,
//   - efekty (typ, aura, cile, hodnoty, polomer, perioda) se nastavi cele podle 1.12: nase kouzlo je
//     definovane tam a stavba efektu se mezi 1.12 a 3.3.5a u casti kouzel lisi (napr. Whirlwind v 3.3.5a
//     spousti dalsi kouzlo, Blizzard dava poskozeni pres spoustene kouzlo),
//   - ostatni (vizual, skola, priznaky, ktere Hero Defense nemeni) zustava podle 3.3.5a.
// Hodnota efektu: 1.12 pocita zaklad + kostka od `baseDice`, 3.3.5a zaklad + kostka od 1; prepocet je v `points`.
// S argumentem "zprava" jen vypise, co se v kterem kouzle zmeni, a nic nezapise.
'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const MODULE = path.resolve(__dirname, '..', '..');
const SQL_112 = path.join(MODULE, 'tools', 'data', 'kouzla_hrdinu_112.sql');
const SNAPSHOT = path.join(MODULE, 'tools', 'data', 'mistni', 'kouzla_zaklad_112.json');
const CLIENT_RS = path.resolve(MODULE, '..', '..', '..', 'benilla-wotlk', 'crates', 'benilla-formats', 'src', 'spells', 'hero_defense_heroes.rs');
const MYSQL_112 = process.env.HD_MYSQL_112 || 'C:/Program Files/MariaDB 12.3/bin/mysql.exe';
const DBC = 'E:/Git_projects/HeroDefenseWotlk/server/data/dbc/Spell.dbc';
const OUT = path.join(MODULE, 'src', 'hd_hero_spell_patches.cpp');
const REPORT = process.argv[2] === 'zprava';
const SAVE_BASE = process.argv[2] === 'zaloha';

// ---- co SQL verze 1.12 nastavuje ---------------------------------------------------------------
const assigned = new Map();   // kouzlo -> { name, cols:Set, sets:[[sloupec, vyraz]] }
// Rozdeli seznam "`a` = 1, `b` = IF(`b` > 0, 13, 0)" na prirazeni (carka v zavorce nedeli).
function splitSets(text) {
    const parts = [];
    let depth = 0, start = 0;
    for (let i = 0; i < text.length; i++) {
        const ch = text[i];
        if (ch === '(') depth++;
        else if (ch === ')') depth--;
        else if (ch === ',' && depth === 0) { parts.push(text.slice(start, i)); start = i + 1; }
    }
    parts.push(text.slice(start));
    return parts.map(p => {
        const m = /^\s*`(\w+)` = (.*)$/s.exec(p);
        if (!m) throw new Error('prirazeni nerozumim: ' + p);
        return [m[1], m[2].trim()];
    });
}
{
    let comment = '';
    for (const line of fs.readFileSync(SQL_112, 'utf8').split(/\r?\n/)) {
        if (line.startsWith('-- ')) { comment = line.slice(3).trim(); continue; }
        const m = /^UPDATE `spell_template` SET (.*) WHERE `entry` = (\d+);$/.exec(line);
        if (!m) continue;
        const id = Number(m[2]);
        // Komentar patri prvnimu kouzlu pod nim; dalsi bez vlastniho (pomocna kouzla) se pojmenuji podle 3.3.5a.
        const e = assigned.get(id) || { name: comment, cols: new Set(), sets: [] };
        comment = '';
        for (const [col, expr] of splitSets(m[1])) { e.cols.add(col); e.sets.push([col, expr]); }
        assigned.set(id, e);
    }
}
const ids = [...assigned.keys()].sort((a, b) => a - b);

// ---- vysledne radky verze 1.12 -----------------------------------------------------------------
const three = n => [1, 2, 3].map(i => n + i);
const COLS = ['entry', 'build', 'school', 'category', 'dispel', 'mechanic', 'attributes', 'attributesEx', 'attributesEx2', 'attributesEx3',
    'attributesEx4', 'stances', 'stancesNot', 'targets', 'castingTimeIndex', 'recoveryTime', 'categoryRecoveryTime', 'interruptFlags',
    'auraInterruptFlags', 'channelInterruptFlags', 'procFlags', 'procChance', 'procCharges', 'maxLevel', 'baseLevel', 'spellLevel',
    'durationIndex', 'powerType', 'manaCost', 'manCostPerLevel', 'manaPerSecond', 'manaPerSecondPerLevel', 'rangeIndex', 'speed',
    'stackAmount', 'totem1', 'totem2', ...[1, 2, 3, 4, 5, 6, 7, 8].map(i => 'reagent' + i), ...[1, 2, 3, 4, 5, 6, 7, 8].map(i => 'reagentCount' + i),
    'equippedItemClass', 'equippedItemSubClassMask', 'equippedItemInventoryTypeMask', ...three('effect'), ...three('effectDieSides'),
    ...three('effectBaseDice'), ...three('effectRealPointsPerLevel'), ...three('effectBasePoints'), ...three('effectMechanic'),
    ...three('effectImplicitTargetA'), ...three('effectImplicitTargetB'), ...three('effectRadiusIndex'), ...three('effectApplyAuraName'),
    ...three('effectAmplitude'), ...three('effectMultipleValue'), ...three('effectChainTarget'), ...three('effectItemType'),
    ...three('effectMiscValue'), ...three('effectTriggerSpell'), ...three('effectPointsPerComboPoint'), 'manaCostPercentage',
    'startRecoveryCategory', 'startRecoveryTime', 'spellFamilyName', 'spellFamilyFlags', 'maxAffectedTargets', 'dmgClass', 'preventionType',
    'customFlags'];
// Zakladni radky: puvodni kouzla 1.12 pred upravami Hero Defense (hd_spell_backup), nejnovejsi build.
const base = new Map();
let baseFrom = '';
try {
    const sql = `SELECT ${COLS.join(',')} FROM hd_spell_backup WHERE entry IN (${ids.join(',')}) ORDER BY entry, build DESC`;
    const out = execFileSync(MYSQL_112, ['-umangos', '-pmangos', '-N', '-B', 'mangos', '-e', sql],
        { encoding: 'utf8', maxBuffer: 64 << 20, stdio: ['ignore', 'pipe', 'ignore'] });
    for (const line of out.split(/\r?\n/)) {
        if (!line) continue;
        const f = line.split('\t');
        const row = {};
        COLS.forEach((c, i) => { row[c] = f[i]; });
        const id = Number(row.entry);
        if (!base.has(id)) base.set(id, row);   // nejnovejsi build
    }
    baseFrom = 'databaze 1.12 (hd_spell_backup)';
} catch (e) {
    if (!fs.existsSync(SNAPSHOT)) {
        console.error('Zakladni radky kouzel 1.12 nejsou k dispozici: databaze 1.12 neodpovida a chybi ' + SNAPSHOT
            + '\n(kopii zapise "node tools/prevod/gen_hero_spells.js zaloha" na pocitaci, kde databaze 1.12 bezi).');
        process.exit(2);
    }
    for (const row of JSON.parse(fs.readFileSync(SNAPSHOT, 'utf8'))) base.set(Number(row.entry), row);
    baseFrom = 'ulozena kopie ' + path.relative(MODULE, SNAPSHOT);
}
if (SAVE_BASE) {
    fs.mkdirSync(path.dirname(SNAPSHOT), { recursive: true });
    fs.writeFileSync(SNAPSHOT, JSON.stringify([...base.values()], null, 1));
    console.log(`${path.relative(MODULE, SNAPSHOT)}: ${base.size} kouzel (zdroj: ${baseFrom})`);
    process.exit(0);
}

// Vysledne radky = zaklad + prirazeni z mezikroku. Tri tvary vyrazu: cislo, `sloupec` | (1 << n)
// a IF(`sloupec` > 0, a, b).
function evalSet(row, col, expr) {
    if (/^-?\d+(\.\d+)?$/.test(expr)) return expr;
    let m = /^`(\w+)` \| \(1 << (\d+)\)$/.exec(expr);
    if (m) return String(BigInt(row[m[1]]) | (1n << BigInt(m[2])));
    m = /^IF\(`(\w+)` > 0, (-?\d+), (-?\d+)\)$/.exec(expr);
    if (m) return Number(row[m[1]]) > 0 ? m[2] : m[3];
    throw new Error(`vyrazu nerozumim (${col}): ${expr}`);
}
const final = new Map();
for (const id of ids) {
    const b = base.get(id);
    if (!b) continue;
    const row = Object.assign({}, b);
    for (const [col, expr] of assigned.get(id).sets) {
        if (!(col in row)) continue;   // sloupec, ktery prevod necte (napr. script_name)
        row[col] = evalSet(row, col, expr);
    }
    final.set(id, row);
}

// ---- Spell.dbc 3.3.5a --------------------------------------------------------------------------
const dbc = fs.readFileSync(DBC);
const dbcCount = dbc.readUInt32LE(4), dbcRec = dbc.readUInt32LE(12);
const dbcIndex = new Map();
for (let i = 0; i < dbcCount; i++) dbcIndex.set(dbc.readUInt32LE(20 + i * dbcRec), 20 + i * dbcRec);
const dbcStr = off => { let s = 20 + dbcCount * dbcRec + off, e = s; while (dbc[e]) e++; return dbc.toString('utf8', s, e); };

// ---- prevod ------------------------------------------------------------------------------------
// Hodnota efektu 1.12 (zaklad BP, kostka DS, od baseDice b) na 3.3.5a (zaklad + kostka od 1; DS 0 = bez kostky).
function points(bp, ds, b) {
    if (ds <= 1) return b >= 1 ? [bp + b - 1, 1] : [bp, 0];
    return [bp + b - 1, ds - b + 1];
}
const num = v => Number(v);
const hex = v => '0x' + (Number(v) >>> 0).toString(16).toUpperCase();
const fl = v => { const n = Number(v); return (Number.isInteger(n) ? n.toFixed(1) : String(n)) + 'f'; };

// Jednoduche sloupce: 1.12 -> prikaz C++ (v = hodnota z 1.12).
const SIMPLE = {
    powerType: v => `s->PowerType = ${num(v)};`,
    manaCost: v => `s->ManaCost = ${num(v)};`,
    manCostPerLevel: v => `s->ManaCostPerlevel = ${num(v)};`,
    manaCostPercentage: v => `s->ManaCostPercentage = ${num(v)};`,
    manaPerSecond: v => `s->ManaPerSecond = ${num(v)};`,
    manaPerSecondPerLevel: v => `s->ManaPerSecondPerLevel = ${num(v)};`,
    stances: v => `s->Stances = ${hex(v)};`,
    stancesNot: v => `s->StancesNot = ${hex(v)};`,
    maxLevel: v => `s->MaxLevel = ${num(v)};`,
    baseLevel: v => `s->BaseLevel = ${num(v)};`,
    spellLevel: v => `s->SpellLevel = ${num(v)};`,
    // Pozadavek totemu: 1.12 ma jen predmet (Totem), 3.3.5a navic kategorii totemu (Earth Totem,
    // Air Totem...). Hero Defense pozadavek rusi, proto obe (bez kategorie server i klient odmitaly
    // Totem of Power a Windfury Totem: "Requires Earth Totem").
    totem1: v => `s->Totem[0] = ${num(v)}; s->TotemCategory[0] = 0;`,
    totem2: v => `s->Totem[1] = ${num(v)}; s->TotemCategory[1] = 0;`,
    equippedItemClass: v => `s->EquippedItemClass = ${num(v)};`,
    equippedItemSubClassMask: v => `s->EquippedItemSubClassMask = ${num(v)};`,
    equippedItemInventoryTypeMask: v => `s->EquippedItemInventoryTypeMask = ${num(v)};`,
    spellFamilyName: v => `s->SpellFamilyName = ${num(v)};`,
    // 64 bitu rodiny z 1.12: dolni slovo puvodni bity, horni slovo vlastni bit kouzla (32 az 63).
    spellFamilyFlags: v => { const b = BigInt(v); return `s->SpellFamilyFlags = flag96(${hex(Number(b & 0xFFFFFFFFn))}, ${hex(Number(b >> 32n))}, 0);`; },
    castingTimeIndex: v => `s->CastTimeEntry = sSpellCastTimesStore.LookupEntry(${num(v)});`,
    startRecoveryCategory: v => `s->StartRecoveryCategory = ${num(v)};`,
    startRecoveryTime: v => `s->StartRecoveryTime = ${num(v)};`,
    recoveryTime: v => `s->RecoveryTime = ${num(v)};`,
    categoryRecoveryTime: v => `s->CategoryRecoveryTime = ${num(v)};`,
    category: v => `s->CategoryEntry = ${num(v) ? `sSpellCategoryStore.LookupEntry(${num(v)})` : 'nullptr'};`,
    rangeIndex: v => `s->RangeEntry = sSpellRangeStore.LookupEntry(${num(v)});`,
    durationIndex: v => `s->DurationEntry = ${num(v) ? `sSpellDurationStore.LookupEntry(${num(v)})` : 'nullptr'};`,
    attributes: v => `s->Attributes = ${hex(v)};`,
    attributesEx: v => `s->AttributesEx = ${hex(v)};`,
    attributesEx2: v => `s->AttributesEx2 = ${hex(v)};`,
    attributesEx3: v => `s->AttributesEx3 = ${hex(v)};`,
    attributesEx4: v => `s->AttributesEx4 = ${hex(v)};`,
    mechanic: v => `s->Mechanic = ${num(v)};`,
    dispel: v => `s->Dispel = ${num(v)};`,
    targets: v => `s->Targets = ${hex(v)};`,
    procFlags: v => `s->ProcFlags = ${hex(v)};`,
    procChance: v => `s->ProcChance = ${num(v)};`,
    procCharges: v => `s->ProcCharges = ${num(v)};`,
    interruptFlags: v => `s->InterruptFlags = ${hex(v)};`,
    auraInterruptFlags: v => `s->AuraInterruptFlags = ${hex(v)};`,
    channelInterruptFlags: v => `s->ChannelInterruptFlags = ${hex(v)};`,
    stackAmount: v => `s->StackAmount = ${num(v)};`,
    maxAffectedTargets: v => `s->MaxAffectedTargets = ${num(v)};`,
    dmgClass: v => `s->DmgClass = ${num(v)};`,
    preventionType: v => `s->PreventionType = ${num(v)};`,
    speed: v => `s->Speed = ${fl(v)};`,
};
for (let i = 1; i <= 8; i++) {
    SIMPLE['reagent' + i] = v => `s->Reagent[${i - 1}] = ${num(v)};`;
    SIMPLE['reagentCount' + i] = v => `s->ReagentCount[${i - 1}] = ${num(v)};`;
}
// Sloupce efektu: resi se cele (viz nize), jednotlive se neprevadeji.
const EFFECT_COL = /^effect(DieSides|BaseDice|DicePerLevel|RealPointsPerLevel|BasePoints|BonusCoefficient|Mechanic|ImplicitTargetA|ImplicitTargetB|RadiusIndex|ApplyAuraName|Amplitude|MultipleValue|ChainTarget|ItemType|MiscValue|TriggerSpell|PointsPerComboPoint)?[123]$/;
// Priznaky vmangos (customFlags): 2 = vzdy negativni, 4 = vzdy pozitivni, 0x4000 = strela bez 0,5 s sesilani.
const CUSTOM_NEGATIVE = 2, CUSTOM_POSITIVE = 4, CUSTOM_INSTANT_SHOT = 0x4000;

const used = { effect: new Map(), aura: new Map(), target: new Map() };
const count = (map, v) => { if (v) map.set(v, (map.get(v) || 0) + 1); };
const notes = [];
const cases = [];
let missing = 0;
for (const id of ids) {
    const a = assigned.get(id), row = final.get(id), o = dbcIndex.get(id);
    if (!row) { notes.push(`${id} ${a.name}: neni v databazi 1.12, preskoceno`); continue; }
    if (o === undefined) { notes.push(`${id} ${a.name}: NENI v Spell.dbc 3.3.5a, preskoceno`); missing++; continue; }
    const u = f => dbc.readUInt32LE(o + f * 4), si = f => dbc.readInt32LE(o + f * 4);
    const lines = [];
    const unknown = [];
    for (const col of a.cols) {
        if (EFFECT_COL.test(col) || col === 'customFlags' || col === 'script_name') continue;
        if (!SIMPLE[col]) { unknown.push(col); continue; }
        lines.push(SIMPLE[col](row[col]));
    }
    if (unknown.length) notes.push(`${id} ${a.name}: sloupce bez prevodu: ${unknown.join(', ')}`);
    // Efekty cele podle 1.12.
    const layout = [];
    for (let i = 0; i < 3; i++) {
        const n = i + 1;
        const effect = num(row['effect' + n]);
        const aura = num(row['effectApplyAuraName' + n]);
        const old = `${u(71 + i)}/${u(95 + i)}`;
        if (!effect) {
            lines.push(`ClearEffect(s, ${i});`);
            layout.push(`0 (3.3.5a ${old})`);
            continue;
        }
        const [bp, ds] = points(num(row['effectBasePoints' + n]), num(row['effectDieSides' + n]), num(row['effectBaseDice' + n]));
        const mask = BigInt(row['effectItemType' + n]);
        const tA = num(row['effectImplicitTargetA' + n]), tB = num(row['effectImplicitTargetB' + n]);
        count(used.effect, effect); count(used.aura, aura); count(used.target, tA); count(used.target, tB);
        lines.push(`SetEffect(s, ${i}, ${effect}, ${aura}, ${bp}, ${ds}, ${tA}, ${tB}, ${num(row['effectRadiusIndex' + n])}, ` +
            `${num(row['effectAmplitude' + n])}, ${num(row['effectMiscValue' + n])}, ${num(row['effectTriggerSpell' + n])}, ` +
            `${num(row['effectMechanic' + n])}, ${num(row['effectChainTarget' + n])}, ${fl(row['effectMultipleValue' + n])}, ` +
            `${hex(Number(mask & 0xFFFFFFFFn))}, ${hex(Number(mask >> 32n))});`);
        layout.push(`${effect}/${aura}${old === `${effect}/${aura}` ? '' : ` (3.3.5a ${old})`}`);
    }
    const custom = num(row.customFlags);
    if (custom & CUSTOM_NEGATIVE) lines.push('SetPositive(s, false);');
    else if (custom & CUSTOM_POSITIVE) lines.push('SetPositive(s, true);');
    else lines.push('Recheck(s);');
    // Strela bez 0,5 s sesilani (vmangos customFlags 0x4000): AzerothCore pricita 0,5 s kouzlum ze strelne zbrane
    // v SpellInfo::CalcCastTime, vypnout to jde jen upravou jadra (docs/PREVOD.md).
    // Strela ze slotu zbrane na dalku, ale hned (ve vmangos vlastni priznak kouzla): jadro 3.3.5a
    // temto kouzlum pridava 0,5 s natazeni (SpellInfo::CalcCastTime), bez zaznamu doby sesilani vraci 0.
    if (custom & CUSTOM_INSTANT_SHOT) lines.push('s->CastTimeEntry = nullptr;   // strela hned: bez zaznamu doby sesilani jadro nepridava 0,5 s natazeni');
    const dbcName = dbcStr(u(136));
    cases.push({ id, name: a.name || ('pomocne kouzlo: ' + dbcName), dbcName, lines, layout });
}

if (REPORT) {
    for (const c of cases) console.log(`${c.id} ${c.name} [3.3.5a "${c.dbcName}"]: efekty ${c.layout.join(', ')}`);
    const list = m => [...m.entries()].sort((x, y) => x[0] - y[0]).map(([v, n]) => `${v} (${n}x)`).join(', ');
    console.log(`\nefekty: ${list(used.effect)}\naury: ${list(used.aura)}\ncile: ${list(used.target)}`);
    for (const n of notes) console.log('POZN: ' + n);
    console.log(`\nkouzel: ${cases.length}, v 3.3.5a chybi: ${missing}`);
    process.exit(0);
}

// ---- zapis C++ ---------------------------------------------------------------------------------
const out = [];
out.push(`/*
 * Hero Defense - kouzla hrdinu (knizky kouzel) jako upravy kouzel serveru 3.3.5a.
 *
 * VYGENEROVANO: node tools/prevod/gen_hero_spells.js (z kouzel verze 1.12), rucne neupravovat.
 * Pravidla prevodu jsou v hlavicce generatoru. Funkci vola hd_spells.cpp pri startu serveru.
 */

#include "hd_compat.h"
#include "DBCStores.h"
#include "SpellInfo.h"

namespace
{
    void ClearEffect(SpellInfo* s, uint8 i)
    {
        SpellEffectInfo& e = s->Effects[i];
        e.Effect = 0;
        e.ApplyAuraName = SPELL_AURA_NONE;
        e.Amplitude = 0;
        e.DieSides = 0;
        e.RealPointsPerLevel = 0.0f;
        e.BasePoints = 0;
        e.PointsPerComboPoint = 0.0f;
        e.ValueMultiplier = 0.0f;
        e.DamageMultiplier = 0.0f;
        e.BonusMultiplier = 0.0f;
        e.MiscValue = 0;
        e.MiscValueB = 0;
        e.Mechanic = MECHANIC_NONE;
        e.TargetA = SpellImplicitTargetInfo(0);
        e.TargetB = SpellImplicitTargetInfo(0);
        e.RadiusEntry = nullptr;
        e.ChainTarget = 0;
        e.ItemType = 0;
        e.TriggerSpell = 0;
        e.SpellClassMask = flag96();
    }

    // Efekt podle verze 1.12. Kdyz ma misto v 3.3.5a jiny typ efektu nebo aury, nejdriv se vycisti
    // (pole, ktera 1.12 nema, by patrila jinemu efektu).
    void SetEffect(SpellInfo* s, uint8 i, uint32 effect, uint32 aura, int32 basePoints, int32 dieSides, uint32 targetA,
        uint32 targetB, uint32 radiusIndex, uint32 amplitude, int32 misc, uint32 trigger, uint32 mechanic, uint32 chain,
        float valueMultiplier, uint32 maskLow, uint32 maskHigh)
    {
        SpellEffectInfo& e = s->Effects[i];
        if (e.Effect != effect || uint32(e.ApplyAuraName) != aura)
            ClearEffect(s, i);
        e.Effect = effect;
        e.ApplyAuraName = AuraType(aura);
        e.BasePoints = basePoints;
        e.DieSides = dieSides;
        e.RealPointsPerLevel = 0.0f;
        e.TargetA = SpellImplicitTargetInfo(targetA);
        e.TargetB = SpellImplicitTargetInfo(targetB);
        e.RadiusEntry = radiusIndex ? sSpellRadiusStore.LookupEntry(radiusIndex) : nullptr;
        e.Amplitude = amplitude;
        e.MiscValue = misc;
        e.TriggerSpell = trigger;
        e.Mechanic = Mechanics(mechanic);
        e.ChainTarget = chain;
        e.ValueMultiplier = valueMultiplier;
        e.SpellClassMask = flag96(maskLow, maskHigh, 0);
    }

    // Kouzlo vzdy negativni (debuff) nebo vzdy pozitivni, bez ohledu na efekty.
    void SetPositive(SpellInfo* s, bool positive)
    {
        s->AttributesCu &= ~(SPELL_ATTR0_CU_NEGATIVE | SPELL_ATTR0_CU_POSITIVE);
        s->AttributesCu |= positive ? SPELL_ATTR0_CU_POSITIVE : SPELL_ATTR0_CU_NEGATIVE;
    }

    // Efekty se zmenily: znovu urcit, ktere jsou negativni (jadro to pocita pred nasi upravou).
    void Recheck(SpellInfo* s)
    {
        s->AttributesCu &= ~(SPELL_ATTR0_CU_NEGATIVE | SPELL_ATTR0_CU_POSITIVE);
        if (!s->_IsPositiveEffect(EFFECT_0, false))
            s->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF0;
        if (!s->_IsPositiveEffect(EFFECT_1, false))
            s->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF1;
        if (!s->_IsPositiveEffect(EFFECT_2, false))
            s->AttributesCu |= SPELL_ATTR0_CU_NEGATIVE_EFF2;
    }
}

// Upravi kouzlo hrdiny; false = toto kouzlo mezi nimi neni.
bool HdApplyHeroSpellPatch(SpellInfo* s)
{
    switch (s->Id)
    {`);
for (const c of cases) {
    out.push(`        case ${c.id}:   // ${c.name}${c.dbcName && !c.name.startsWith(c.dbcName) ? ` (v 3.3.5a "${c.dbcName}")` : ''}`);
    for (const l of c.lines) out.push('            ' + l);
    out.push('            break;');
}
out.push(`        default:
            return false;
    }
    s->_InitializeExplicitTargetMask();
    return true;
}

uint32 HdHeroSpellPatchCount()
{
    return ${cases.length};
}
`);
fs.writeFileSync(OUT, out.join('\n'));
console.log(`${path.relative(MODULE, OUT)}: ${cases.length} kouzel (zaklad: ${baseFrom})`);

// Klient: generator kouzel pise masku rodiny jako "|= 1u64 << bit" (ve verzi 1.12 se bit pridaval
// k puvodni masce kouzla z dat klienta). Maska je v klientovi 3.3.5a jina (96 bitu, jine bity), proto
// se dosadi presna hodnota z 1.12: puvodni dolni slovo a vlastni bit kouzla.
if (fs.existsSync(CLIENT_RS)) {
    const raw = fs.readFileSync(CLIENT_RS, 'utf8');
    const crlf = raw.includes('\r\n');
    let id = 0, changed = 0;
    const lines = raw.replace(/\r\n/g, '\n').split('\n').map(line => {
        const h = /spells\.get_mut\(&(\d+)\)/.exec(line);
        if (h) id = Number(h[1]);
        if (/^\s*s\.spell_family_flags (\|= 1u64 << \d+|= 0x[0-9a-fA-F]+);$/.test(line) && final.has(id)) {
            const next = line.replace(/s\.spell_family_flags .*$/, 's.spell_family_flags = 0x' + BigInt(final.get(id).spellFamilyFlags).toString(16) + ';');
            if (next !== line) changed++;
            return next;
        }
        return line;
    });
    fs.writeFileSync(CLIENT_RS, lines.join(crlf ? '\r\n' : '\n'));
    console.log(`klient: ${CLIENT_RS} (maska rodiny dosazena, zmeneno radku: ${changed})`);
} else {
    console.log('klient: soubor nenalezen, maska rodiny nedosazena: ' + CLIENT_RS);
}
for (const n of notes) console.log('POZN: ' + n);
