// Hero Defense: generator kouzel hrdinu z knizek (HERO_DEFENSE_SPELLBOOKS.md verze 1.12) z tools/data/spells.csv.
//
//   node tools/data/gen_spells.js [cesta ke klientu benilla-wotlk]
//   node tools/prevod/gen_hero_spells.js          (druhy krok, viz nize)
//
// Prevod generatoru z verze 1.12 (tools/heroes/gen_spells.js, stav k changelogu 127). Tabulka kouzel
// (spells.csv) a vypocty jsou beze zmeny; kouzla jsou dal popsana sloupci tabulky spell_template
// verze 1.12, protoze stavba efektu vychazi z kouzel 1.12. Vyrobi (prepise):
//   tools/data/kouzla_hrdinu_112.sql        mezikrok: co ktere kouzlo meni, ve tvaru SQL verze 1.12.
//                                           Do databaze se NEpousti; cte ho druhy krok.
//   src/hd_hero_spells.h                    server: katalog, vylepseni, vlastni mechaniky
//   <klient>/crates/benilla-formats/src/spells/hero_defense_heroes.rs   klient: nazvy, popisy, cisla
// Klient se hleda ve slozce benilla-wotlk vedle azerothcore, jinak prvni argument.
//
// Druhy krok (tools/prevod/gen_hero_spells.js) z mezikroku a ze zakladnich hodnot kouzel 1.12 vyrobi
// upravy kouzel serveru 3.3.5a (src/hd_hero_spell_patches.cpp) a v souboru klienta dosadi presnou
// masku rodiny kouzla. Po zmene kouzla tedy pustit oba kroky, sestavit server i klienta.
//
// Hodnoty indexu (cas, trvani, dosah, polomer) jsou z DBC 1.12, tady opsane.

'use strict';
const fs = require('fs');
const path = require('path');

const MODULE = path.resolve(__dirname, '..', '..');   // koren modulu mod-hero-defense
const BENILLA = path.resolve(process.argv[2] || path.join(MODULE, '..', '..', '..', 'benilla-wotlk'));

// ---- DBC 1.12 --------------------------------------------------------------------------------
const CAST = { 0: 1, 250: 2, 500: 3, 1000: 4, 1500: 16, 2000: 5, 2500: 19, 3000: 14, 3500: 22, 4000: 15, 5000: 6 };
const DURATION = { 1000: 36, 2000: 39, 3000: 27, 4000: 35, 5000: 28, 6000: 32, 8000: 31, 10000: 1, 12000: 29,
    15000: 8, 18000: 85, 20000: 18, 24000: 106, 30000: 9, 45000: 22, 60000: 3, 120000: 4, 300000: 5 };
const RANGE = { 5: 2, 10: 7, 15: 11, 20: 3, 25: 34, 30: 4, 35: 35, 40: 5, 45: 36, 50: 37, 60: 14, 100: 6 };
const RADIUS = { 2: 7, 3: 15, 4: 26, 5: 8, 6: 29, 8: 14, 10: 13, 13: 17, 15: 18, 18: 19, 20: 9, 25: 20, 30: 10 };

// Rodina kouzel class (SpellFamilyName): klient i server pouzije modifikator kouzla jen na kouzlo
// rodiny class hrace.
const FAMILY = { 1: 4, 3: 9, 7: 11, 8: 3, 9: 5 };
const CLASS_NAME = { 1: 'CLASS_WARRIOR', 3: 'CLASS_HUNTER', 7: 'CLASS_SHAMAN', 8: 'CLASS_MAGE', 9: 'CLASS_WARLOCK' };
const CLASS_LIST = Object.keys(FAMILY).join(', ');
// Vlastni bit SpellFamilyFlags kazdeho kouzla katalogu: 32 + poradi v class. Bity 32 az 63 zadne
// kouzlo 1.12 techto rodin nema, takze modifikator jednoho kouzla nesahne na jine.
const FAMILY_BIT_FIRST = 32;

// ---- vylepseni podle rarity (HERO_DEFENSE_SPELLBOOKS.md, cast 4) -------------------------------
// Common, Uncommon, Rare, Epic, Legendary; 0 = tato rarita toto vylepseni nema.
const OPS = {
    dmg:     { values: [10, 15, 25, 40, 60], text: 'Poskozeni +%v %' },
    power:   { values: [10, 15, 25, 40, 60], text: 'Sila +%v %' },
    cd:      { values: [5, 8, 12, 18, 25],   text: 'Cooldown -%v %' },
    cost:    { values: [10, 15, 25, 35, 50], text: 'Cena -%v %' },
    cast:    { values: [5, 10, 15, 25, 40],  text: 'Sesilani -%v %' },
    dur:     { values: [10, 20, 30, 50, 75], text: 'Trvani +%v %' },
    radius:  { values: [10, 15, 25, 35, 50], text: 'Plocha +%v %' },
    crit:    { values: [3, 5, 8, 12, 20],    text: 'Kriticky zasah +%v %' },
    targets: { values: [0, 1, 1, 1, 1],      text: 'Cile +%v' },   // vzacne: jen +1, vyssi vaha (HD_TARGETS_WEIGHT), strop HD_MAX_EXTRA_TARGETS
    // Kriticke poskozeni (jen Aspect of the Eagle): kriticky zasah vsech schopnosti silnejsi o %v % bonusu
    // (1,5x -> 1,5x * ...), dokud aura trva (HdSpellbook::HeroCritBonusPct). Stejne jako kriticke poskozeni z itemu.
    critdmg: { values: [15, 25, 40, 60, 100], text: 'Kriticke poskozeni +%v %' },
};
const OP_NAMES = Object.keys(OPS);

// Vlastni mechaniky (sloupce custom a legend).
const KIND = {
    slow: 'HD_HE_SLOW', vuln: 'HD_HE_VULN', trap_slow: 'HD_HE_TRAP_SLOW', castle: 'HD_HE_CASTLE',
    knock: 'HD_HE_KNOCK', spread: 'HD_HE_SPREAD', weaken: 'HD_HE_WEAKEN', root: 'HD_HE_ROOT', stun: 'HD_HE_STUN',
    burn: 'HD_HE_BURN', taunt: 'HD_HE_TAUNT', units_dmg: 'HD_HE_UNITS_DMG', units_armor: 'HD_HE_UNITS_ARMOR',
    units_heal: 'HD_HE_UNITS_HEAL', heal: 'HD_HE_HEAL', envenom: 'HD_HE_ENVENOM', reset_cd: 'HD_HE_RESET_CD',
    keep_sting: 'HD_HE_KEEP_STING', atkslow: 'HD_HE_ATTACK_SLOW', shaman: 'HD_HE_SHAMAN',
};
const AUTO = {
    any: 'HD_AC_ANY', no_aura: 'HD_AC_NO_AURA', no_aura_any: 'HD_AC_NO_AURA_ANY', near: 'HD_AC_NEAR',
    multi: 'HD_AC_MULTI', ground: 'HD_AC_GROUND', execute: 'HD_AC_EXECUTE', swing: 'HD_AC_NEXT_SWING',
    low: 'HD_AC_LOW', mana: 'HD_AC_MANA', units: 'HD_AC_UNITS', self: 'HD_AC_SELF', epidemic: 'HD_AC_EPIDEMIC',
    has_aura: 'HD_AC_HAS_AURA', none: 'HD_AC_NONE', shaman: 'HD_AC_SHAMAN',
};
const CATS = { single: 'HD_BOOK_SINGLE', aoe: 'HD_BOOK_AOE', support: 'HD_BOOK_SUPPORT', defense: 'HD_BOOK_DEFENSE' };

// ---- zmeny nosicu, ktere nejsou cisla -------------------------------------------------------------
// Klice jsou sloupce spell_template; CLIENT_FIELDS je prevadi na pole SpellDisplay v klientu
// (null = klient pole nepotrebuje, napr. skola stitu).
const PATCH = {
    // Frostbolt: zpomaleni dela server (hd_enemy, rychlost z vlny), aura je jen ikona.
    116: { effectApplyAuraName1: 4 },
    // Frost Trap Aura (zamrzla zem): aura je jen ikona, zpomaleni dela server (hd_enemy, rychlost z vlny);
    // bez periodickeho spousteni 18350 (efekt 2).
    13810: { effectApplyAuraName1: 4, effect2: 0, effectApplyAuraName2: 0 },
    // Frost Trap: pasti nepolozi (pasti WoW na nepratele Hero Defense nereaguji, test 18. 11.), server
    // polozi zamrzlou zem 13810 pod nejblizsiho nepritele (HdSpellbook::OnCast); jde i v boji.
    13809: { effect1: 3, effectImplicitTargetA1: 1, attributes: 0x10000 },
    // Epidemic (nosic Death Coil): jen poskozeni, bez hruzy a leceni; sireni DoTu dela server.
    6789: { effect1: 2, effectApplyAuraName1: 0, effect2: 0, effectApplyAuraName2: 0, effectImplicitTargetA2: 0,
        mechanic: 0, effectMechanic1: 0, effectMechanic2: 0 },
    // Explosive Trap: pasti nepolozi (server polozi vybuch 13812 pod nejblizsiho nepritele, HdSpellbook::OnCast),
    // jde i v boji (attributes bez SPELL_ATTR_CANT_USED_IN_COMBAT 0x10000000).
    13813: { effect1: 3, effectImplicitTargetA1: 1, attributes: 0x10000 },
    // Explosive Trap Effect (vybuch a horici zem): poskozeni vsem kolem mista (ne kolem pasti), horici
    // zem tika kazdou sekundu. Cisla z radku Explosive Trap (LINKED).
    13812: { effectImplicitTargetA1: 16, effectImplicitTargetB1: 0, effectAmplitude2: 1000 },
    // Aspect of the Eagle (nosic Aspect of the Hawk): aura je jen ikona, kriticky zasah pridava server
    // (HdHeroCritChance), bez Quick Shots.
    13165: { effectApplyAuraName1: 4, effect2: 0, effectApplyAuraName2: 0 },
    // Rychle utoky (nosic Rapid Fire): bez zrychleni strelby (efekt 1 pryc, changelog 76), efekt 2 je aura
    // modifikatoru kouzel (108 = SPELL_AURA_ADD_PCT_MODIFIER, misc 11 = SPELLMOD_COOLDOWN) na vsechna kouzla
    // Huntera krome sebe (effectItemType2 doplni CLASS_MOD_MASK nize): cooldown kouzel pouzitych behem aury
    // je kratsi. Vylepseni Sila zvetsi zkraceni (HD_QUICK_ATTACKS_MAX_POWER_PCT).
    3045: { effect1: 0, effectApplyAuraName1: 0, effect2: 6, effectApplyAuraName2: 108, effectImplicitTargetA2: 1, effectMiscValue2: 11 },
    // Jedova strela (nosic Scorpid Sting): jen strela (dummy) bez aury, poskozeni a spotrebovani Serpent
    // Sting dela server (hd_enemyAI::ApplyHeroEffect, HD_HE_ENVENOM). Strili ze zbrane jako ostatni strely.
    3043: { effect1: 3, effectApplyAuraName1: 0, mechanic: 0, effectMechanic1: 0, customFlags: 0x4000 },
    // Dampen Magic: na sebe (jednotky posili server).
    604: { effectImplicitTargetA1: 1, effectImplicitTargetA2: 1 },
    // Kanaly bez kanalu (hrdina je nesesila stale, muze dal bojovat): plocha na zemi (Blizzard, Volley,
    // Rain of Fire) zustane po dobu kouzla sama, Drain Life a Evocation jsou aura na cili a na sobe.
    // attributesEx = puvodni bez CHANNELED_1 (0x4) a CHANNELED_2 (0x40), cisla z Spell.dbc 1.12.
    10: { attributesEx: 0x10000088, channelInterruptFlags: 0 },
    5740: { attributesEx: 0x10000088, channelInterruptFlags: 0 },
    1510: { attributesEx: 0x10000000, channelInterruptFlags: 0, customFlags: 0x4000 },
    689: { attributesEx: 0x4000, channelInterruptFlags: 0 },
    12051: { attributesEx: 0, channelInterruptFlags: 0 },
    // Heroic Strike a Cleave: okamzity uder misto "pristi uder zbrani" (attributes bez ON_NEXT_SWING 0x4).
    78: { attributes: 0x50010 },
    845: { attributes: 0x50010 },
    // Strely Ranged strili ze zbrane (USES_RANGED_SLOT: animace strelby a projektil), ale server
    // by k nim pricetl 0,5 s sesilani, ktere pohyb prerusi (SpellEntry::GetCastTime): customFlags
    // 0x4000 = SPELL_CUSTOM_HD_INSTANT_SHOT ho vypne. Poskozeni podle zbrane: HdGame::DamageBonusPct.
    // Arcane Shot: poskozeni zbrane (normalizovane) + arkanni bonus misto pevneho poskozeni.
    3044: { customFlags: 0x4000, effect1: 121 },
    1978: { customFlags: 0x4000 },
    2643: { customFlags: 0x4000 },
    19434: { customFlags: 0x4000 },
    // Curse of the Elements: zranitelnost dela server (i od jednotek), aury jen ikona.
    1490: { effectApplyAuraName1: 4, effectApplyAuraName2: 4 },
    // Frost Nova: zmrazeni nepovoli poskozeni (puvodne AuraInterruptFlags 0x8002 vcetne poskozeni,
    // nepratele hned utekli).
    122: { auraInterruptFlags: 0 },
    // Shadow Ward: stit proti vsem skolam (nepratele bijou fyzicky).
    6229: { effectMiscValue1: 127 },
    // Spell Vulnerability: jen ikona zranitelnosti na nepriteli (HD_ICON_VULN, hd_enemy ApplyVuln),
    // ucinek dela server. Aura dummy, vzdy negativni (SPELL_CUSTOM_NEGATIVE = 2): debuff slot.
    23605: { effectApplyAuraName1: 4, customFlags: 2 },
    // ---- Shaman (changelog 123, hd_shaman.cpp) ----
    // Quick Strike (nosic Stormstrike): jen uder zbrani (efekt 1), bez zranitelnosti prirode (efekt 2).
    // Jen se sekerou do jedne ruky (equippedItemClass 2 = zbran, maska podtridy 1 = sekera 1H); druhou
    // ruku pricita server (HdShaman::ModifyHit).
    17364: { effect2: 0, effectApplyAuraName2: 0, equippedItemClass: 2, equippedItemSubClassMask: 1 },
    // Fiery Weapon a Windfury Weapon (nosice Flametongue a Windfury Weapon): misto docasneho enchantu
    // zbrane aura na hrdinovi (dummy), zasahy resi server. Bez cileni na zbran (attributes bez 0x200).
    8024: { effect1: 6, effectApplyAuraName1: 4, effectImplicitTargetA1: 1, effectMiscValue1: 0, attributes: 0x50000,
        equippedItemClass: 2, equippedItemSubClassMask: 1 },
    8232: { effect1: 6, effectApplyAuraName1: 4, effectImplicitTargetA1: 1, effectMiscValue1: 0, attributes: 0x50000,
        equippedItemClass: 2, equippedItemSubClassMask: 1 },
    // Ice Shock (nosic Frost Shock): zpomaleni dela server (rychlost z vlny), aura je jen ikona.
    8056: { effectApplyAuraName1: 4 },
    // Earth Shock: misto preruseni kouzla aura s ikonou (zpomaleny utok dela server, HD_HE_ATTACK_SLOW).
    8042: { effect2: 6, effectApplyAuraName2: 4, effectImplicitTargetA2: 6 },
    // Healing Wave, totemy, stity a Bloodlust: kouzlo na sebe (dummy), cile vybira a ucinek dela server.
    331: { effect1: 3, effectImplicitTargetA1: 1 },
    8075: { effect1: 3, effectImplicitTargetA1: 1, effectMiscValue1: 0 },
    8512: { effect1: 3, effectImplicitTargetA1: 1, effectMiscValue1: 0 },
    324: { effect1: 3, effectApplyAuraName1: 0, effectTriggerSpell1: 0, procCharges: 0, procFlags: 0 },
    // Earth Shield (nosic Rockbiter Weapon, kvuli ikone): jako ostatni.
    8017: { effect1: 3, effectImplicitTargetA1: 1, effectMiscValue1: 0, attributes: 0x50000 },
    21049: { effect1: 3, effectApplyAuraName1: 0, effectImplicitTargetA1: 1 },
    // Vizual stitu na jednotce nebo hrdinovi (HdShowAura): Lightning Shield rank 2 a Power Word: Shield
    // jako aury bez ucinku (vyboje a pohlceni pocita server).
    325: { effectApplyAuraName1: 4, effectTriggerSpell1: 0, procCharges: 0, procFlags: 0 },
    17: { effectApplyAuraName1: 4, effectImplicitTargetA1: 1 },
};
// Kouzla s auru modifikatoru na ostatni kouzla sve class: pole s maskou, kterou generator doplni z bitu
// (vsechna kouzla class krome sebe).
const CLASS_MOD_MASK = { 3045: 'effectItemType2' };
// Kouzla katalogu, jejichz ucinek dela jine kouzlo (server ho sesle): cisla radku (efekty, polomer,
// trvani) a bit vylepseni z knizek patri jemu. Explosive Trap -> Explosive Trap Effect, Frost Trap -> Frost Trap Aura.
const LINKED = { 13813: 13812, 13809: 13810 };
// Kouzla bez vylepseni cd (jinak ho ma kazde): kratsi cooldown by nic nedal. Aspect of the Eagle trva do
// smrti hrdiny; Demon Skin ma trvani rovne cooldownu, opakovane seslani by auru jen obnovilo.
// Ocarovani zbrani Shamana drzi 5 minut a totem stoji stejne dlouho jako jeho cooldown.
// Quick Strike (17364) nema kartu Cooldown: kazdy uder spousti ocarovani seker (changelog 125), zkracuje ho
// jen rychlost utoku (changelog 126).
const NO_CD_OP = new Set([13165, 687, 8024, 8232, 8075, 8512, 17364]);
// Kouzla, ktera nejsou v tabulce, ale menime je (aura pasti, ikona zranitelnosti, ucinky LINKED).
const EXTRA = [13810, 23605, 325, 17, ...Object.values(LINKED)];
// Kouzla z tvorby postavy, ktera nase classy uz nemaji (postoj, Raptor Strike, Frost Armor, Demon Skin,
// Auto Shot: Ranged ma na zacatku jen Arcane Shot jako ostatni classy jedno kouzlo).
// Shadow Bolt (686) je startovni kouzlo DoT.
// Lightning Bolt (403): startovni kouzlo Shamana ve WoW.
const REMOVED_CREATE_SPELLS = [2457, 2973, 168, 687, 75, 403];
// Zastupna kouzla Melee z drivejska, ktera hero_defense_heroes.sql prepsal na manu (uz se nepouzivaji).
const OLD_PLACEHOLDERS = [6546, 100, 1715];
// Kouzla stare sady (Spell master, HERO_DEFENSE_HEROES.md faze 3) a vyrazena z katalogu (Amplify Magic),
// ktera v katalogu nejsou: zpet na puvodni.
// Mend Pet a Aspect of the Monkey: vyrazene z katalogu 17. 11. 2026 (Explosive Trap, Aspect of the Eagle),
// Feign Death a Wing Clip tyz den (Rychle utoky, Jedova strela).
const OLD_SET = [5384, 2974, 136, 13163, 284, 285, 72, 1671, 1672, 20252, 5308, 14281, 14282, 5116, 143, 145, 2136, 2137, 2138, 11113,
    6222, 6223, 699, 709, 980, 18265, 1606, 1607, 1675, 1676, 1677, 20611, 797, 5283, 1685, 14352, 14353, 5117,
    5298, 13811, 5338, 20931, 483, 502, 2141, 2142, 2143, 846, 497, 1831, 1196, 6224, 6225, 714, 725, 736, 981,
    729, 18927, 1572, 1008];

const CLIENT_FIELDS = {
    effect1: ['effects', 0], effect2: ['effects', 1], effect3: ['effects', 2],
    effectApplyAuraName1: ['effect_apply_aura', 0], effectApplyAuraName2: ['effect_apply_aura', 1],
    effectApplyAuraName3: ['effect_apply_aura', 2],
    effectImplicitTargetA1: ['effect_implicit_target_a', 0], effectImplicitTargetA2: ['effect_implicit_target_a', 1],
    effectImplicitTargetA3: ['effect_implicit_target_a', 2],
    effectMechanic1: ['effect_mechanic', 0], effectMechanic2: ['effect_mechanic', 1], effectMechanic3: ['effect_mechanic', 2],
    mechanic: ['mechanic'], attributes: ['attributes'], attributesEx: ['attributes_ex'], channelInterruptFlags: ['channel_interrupt_flags'],
    auraInterruptFlags: ['aura_interrupt_flags'],
    effectMiscValue1: null, effectMiscValue2: null, effectItemType2: null, customFlags: null, effectImplicitTargetB1: null, effectAmplitude2: null,
    dmgClass: null, attributesEx3: null, effectTriggerSpell1: null, procCharges: null, procFlags: null,
    equippedItemClass: ['equipped_item_class'], equippedItemSubClassMask: ['equipped_item_subclass_mask'],
};

// ---- nacteni tabulky ---------------------------------------------------------------------------
const lines = fs.readFileSync(path.join(__dirname, 'spells.csv'), 'utf8').split(/\r?\n/);
const header = lines.shift().split(';');
const spells = [];
for (const line of lines) {
    if (!line.trim() || line.startsWith('#')) continue;
    const cells = line.split(';');
    if (cells.length !== header.length) throw new Error(`spatny pocet sloupcu (${cells.length}): ${line}`);
    const r = {};
    header.forEach((h, i) => { r[h] = cells[i].trim(); });
    for (const k of ['spell', 'class', 'start']) r[k] = r[k] === '' ? 0 : Number(r[k]);
    if (/[^\x20-\x7e]/.test(r.name + r.description)) throw new Error(`diakritika v ${r.spell}`);
    if (!FAMILY[r.class]) throw new Error(`neznama class ${r.class} (kouzlo ${r.spell})`);
    if (!CATS[r.cat]) throw new Error(`neznama kategorie ${r.cat} (kouzlo ${r.spell})`);
    if (spells.some(s => s.spell === r.spell)) throw new Error(`kouzlo ${r.spell} je v tabulce dvakrat`);
    spells.push(r);
}

function lookup(table, value, what, spell) {
    if (value === '') return null;
    const idx = table[Number(value)];
    if (idx === undefined) throw new Error(`${what} ${value} neni v tabulce DBC (kouzlo ${spell})`);
    return idx;
}
// "min-max" nebo "n" -> [basePoints, dieSides, prumer] (hodnota = basePoints + 1..dieSides)
function effectValue(v) {
    if (v === '') return null;
    const m = v.match(/^(-?\d+)(?:-(\d+))?$/);
    if (!m) throw new Error(`spatna hodnota efektu ${v}`);
    const min = Number(m[1]), max = m[2] === undefined ? min : Number(m[2]);
    return [min - 1, max - min + 1, (min + max) / 2];
}
function mechanics(text, spell) {
    if (!text) return [];
    return text.split(',').map(s => {
        const p = s.trim().split(':');
        if (!KIND[p[0]]) throw new Error(`neznama mechanika ${s} (kouzlo ${spell})`);
        return { kind: p[0], a: Number(p[1] || 0), b: Number(p[2] || 0) };
    });
}

const perClass = {};
for (const r of spells) {
    // Vsechna kouzla jsou okamzita (jako v Azeroth Survivors): hrdina je sesila i za behu, kazde ma jen svuj cooldown.
    if (r.cast_ms !== '' && Number(r.cast_ms) !== 0) throw new Error(`kouzla jsou okamzita, cast_ms musi byt prazdne (kouzlo ${r.spell})`);
    r.castIdx = CAST[0];
    r.durIdx = lookup(DURATION, r.dur_ms, 'trvani', r.spell);
    r.rangeIdx = lookup(RANGE, r.range, 'dosah', r.spell);
    r.radiusIdx = lookup(RADIUS, r.radius, 'polomer', r.spell);
    r.values = [r.e1, r.e2, r.e3].map(effectValue);
    r.cd = r.cd_ms === '' ? null : Number(r.cd_ms);
    r.manaCost = r.mana === '' ? null : Number(r.mana);
    r.cust = mechanics(r.custom, r.spell);
    r.legendFx = mechanics(r.legend, r.spell);
    if (r.legendFx.length > 1) throw new Error(`legend muze mit jen jeden ucinek (kouzlo ${r.spell})`);
    r.ops = r.ops ? r.ops.split(',').map(s => s.trim()) : [];
    for (const op of r.ops) if (!OPS[op]) throw new Error(`nezname vylepseni ${op} (kouzlo ${r.spell})`);
    if (r.ops.includes('cast')) throw new Error(`vylepseni cast u okamziteho kouzla (kouzlo ${r.spell})`);
    if (!r.ops.includes('cd') && !NO_CD_OP.has(r.spell)) throw new Error(`kazde kouzlo ma mit vylepseni cd (kouzlo ${r.spell})`);
    if (r.ops.includes('cd') && NO_CD_OP.has(r.spell)) throw new Error(`kouzlo ${r.spell} je v NO_CD_OP, vylepseni cd nema mit`);
    if (r.ops.includes('critdmg') && r.spell !== 13165) throw new Error(`critdmg ma jen Aspect of the Eagle (kouzlo ${r.spell})`);
    const [autoKind, autoArg] = (r.auto || 'none').split(':');
    if (!AUTO[autoKind]) throw new Error(`neznamy auto ${r.auto} (kouzlo ${r.spell})`);
    r.autoKind = AUTO[autoKind];
    r.autoArg = Number(autoArg || 0);
    // Zakladni hodnota pro "burn" (% poskozeni zasahu): prumer prvniho kladneho efektu.
    r.base = Math.round((r.values.find(v => v && v[2] > 0) || [0, 0, 0])[2]);
    perClass[r.class] = (perClass[r.class] || 0);
    r.bit = FAMILY_BIT_FIRST + perClass[r.class]++;
    if (r.bit > 63) throw new Error(`class ${r.class} ma vic nez 32 kouzel`);
}
for (const [id, field] of Object.entries(CLASS_MOD_MASK)) {
    const self = spells.find(r => r.spell === Number(id));
    if (!self) throw new Error(`CLASS_MOD_MASK: kouzlo ${id} neni v tabulce`);
    let mask = 0n;
    for (const r of spells) if (r.class === self.class && r !== self) mask |= 1n << BigInt(r.bit);
    PATCH[id] = { ...(PATCH[id] || {}), [field]: mask.toString() };
}
for (const cls of Object.keys(FAMILY)) {
    const start = spells.filter(r => r.class === Number(cls) && r.start);
    if (start.length !== 1) throw new Error(`class ${cls} musi mit prave jedno startovni kouzlo (ma ${start.length})`);
}

// ---- SQL ---------------------------------------------------------------------------------------
const ids = [...spells.map(r => r.spell), ...EXTRA];
const restore = [...ids, ...OLD_SET, ...OLD_PLACEHOLDERS];
const notStart = [...REMOVED_CREATE_SPELLS, ...spells.filter(r => !r.start).map(r => r.spell)];
const sql = [];
sql.push(`-- Hero Defense: kouzla hrdinu z knizek (HERO_DEFENSE_SPELLBOOKS.md).
-- VYGENEROVANO z tools/data/spells.csv (node tools/data/gen_spells.js), rucne neupravovat.
-- MEZIKROK pro tools/prevod/gen_hero_spells.js ve tvaru SQL verze 1.12: do databaze AzerothCore se NEPOUSTI.
-- Spoustet nad svetovou databazi "mangos". Jde spustit opakovane. Po spusteni restartovat server.
--
-- Kazde nase kouzlo stoji na existujicim kouzle 1.12 (vizual, animace, zvuk), cisla se tu prepisou.
-- Kazde dostane vlastni bit spellFamilyFlags (32 az 63), na ktery miri vylepseni z knizek.
-- Klient ma stejne hodnoty v benilla-formats spells/hero_defense_heroes.rs (ze stejne tabulky).
-- Puvodni radky jsou v hd_spell_backup, vratit: REPLACE INTO spell_template SELECT * FROM hd_spell_backup;
`);
sql.push('-- ---- zaloha a navrat k puvodnim radkum (opakovane spusteni, i kouzla stare sady) ----');
sql.push('CREATE TABLE IF NOT EXISTS `hd_spell_backup` LIKE `spell_template`;');
sql.push(`INSERT IGNORE INTO \`hd_spell_backup\` SELECT * FROM \`spell_template\` WHERE \`entry\` IN (${ids.join(', ')});`);
sql.push(`REPLACE INTO \`spell_template\` SELECT * FROM \`hd_spell_backup\` WHERE \`entry\` IN (${restore.join(', ')});`);
// Server pri startu prepisuje nektera kouzla jeste tabulkou spell_effect_mod (SpellModMgr), az po nacteni
// spell_template. Docasna ocarovani zbrani Shamana (8017, 8024, 8232) tam maji zakladni hodnotu 299
// ("Temporary Enchant Duration"): Fiery Weapon pak daval 300 ohne misto 5, vir Windfury Weapon +300 misto +10
// a Earth Shield pohlcoval 300 misto 100 (changelog 123). Radky kouzel hrdinu se zalohuji a mazou jako
// u kouzel stavby (hero_defense_towers.sql). Vratit: INSERT INTO spell_effect_mod SELECT * FROM
// hd_spell_effect_mod_backup WHERE Id IN (...). Tabulka spell_mod (atributy, ikony) zustava.
sql.push('CREATE TABLE IF NOT EXISTS `hd_spell_effect_mod_backup` LIKE `spell_effect_mod`;');
sql.push(`INSERT IGNORE INTO \`hd_spell_effect_mod_backup\` SELECT * FROM \`spell_effect_mod\` WHERE \`Id\` IN (${ids.join(', ')});`);
sql.push(`DELETE FROM \`spell_effect_mod\` WHERE \`Id\` IN (${ids.join(', ')});`);
sql.push('');
// Energie classy: Warrior (class 1) ma rage (powerType 1), ostatni manu. Sloupec mana v spells.csv je
// cena v energii classy; rage je v jadru i v klientu v desetinach (cena 8 rage = 80), changelog 111.
const powerOf = r => (r.class === 1 ? 1 : 0);
const costOf = r => r.manaCost * (r.class === 1 ? 10 : 1);
sql.push('-- ---- kouzla ----');
for (const r of spells) {
    const set = [
        `\`powerType\` = ${powerOf(r)}`, '`manCostPerLevel` = 0', '`manaCostPercentage` = 0', '`stances` = 0', '`stancesNot` = 0',
        // spellLevel 20: sila kouzel (spell damage z predmetu) plati s plnym koeficientem jadra. Kouzlo
        // levelu pod 20 ma postih (SpellCaster::CalculateLevelPenalty, level 1 jen 29 %), sila kouzel by
        // casterum skoro nic nedala. Hodnoty efektu se s levelem nemeni (PerLevel = 0 nize).
        '`maxLevel` = 0', '`baseLevel` = 1', '`spellLevel` = 20',
        '`reagent1` = 0', '`reagentCount1` = 0', '`totem1` = 0', '`totem2` = 0',
        '`equippedItemClass` = -1', '`equippedItemSubClassMask` = 0', '`equippedItemInventoryTypeMask` = 0',
        `\`spellFamilyName\` = ${FAMILY[r.class]}`,
        `\`spellFamilyFlags\` = \`spellFamilyFlags\` | (1 << ${r.bit})`,
    ];
    for (let i = 1; i <= 3; ++i) set.push(`\`effectRealPointsPerLevel${i}\` = 0`, `\`effectDicePerLevel${i}\` = 0`);
    if (r.manaCost !== null) set.push(`\`manaCost\` = ${costOf(r)}`);
    // Okamzite a bez globalniho cooldownu.
    set.push(`\`castingTimeIndex\` = ${r.castIdx}`, '`startRecoveryCategory` = 0', '`startRecoveryTime` = 0');
    if (r.cd !== null) set.push(`\`recoveryTime\` = ${r.cd}`, '`categoryRecoveryTime` = 0', '`category` = 0');
    if (r.rangeIdx !== null) set.push(`\`rangeIndex\` = ${r.rangeIdx}`);
    // Efekty, polomer a trvani: kouzlo, ktere ucinek dela (LINKED), jinak samo.
    const linked = LINKED[r.spell];
    const fx = linked ? [
        `\`spellFamilyName\` = ${FAMILY[r.class]}`, `\`spellFamilyFlags\` = \`spellFamilyFlags\` | (1 << ${r.bit})`,
        ...[1, 2, 3].flatMap(i => [`\`effectRealPointsPerLevel${i}\` = 0`, `\`effectDicePerLevel${i}\` = 0`]),
    ] : set;
    if (r.durIdx !== null) fx.push(`\`durationIndex\` = ${r.durIdx}`);
    for (let i = 0; i < 3; ++i) {
        if (r.values[i]) fx.push(`\`effectBasePoints${i + 1}\` = ${r.values[i][0]}`, `\`effectDieSides${i + 1}\` = ${r.values[i][1]}`,
            `\`effectBaseDice${i + 1}\` = 1`);
        if (r.radiusIdx !== null)
            fx.push(`\`effectRadiusIndex${i + 1}\` = IF(\`effectRadiusIndex${i + 1}\` > 0, ${r.radiusIdx}, 0)`);
    }
    // PATCH prepisuje i obecna pole vyse (equippedItemClass Shamana): stejny sloupec jen jednou.
    for (const [k, v] of Object.entries(PATCH[r.spell] || {})) {
        const at = set.findIndex(x => x.startsWith(`\`${k}\` = `));
        if (at >= 0) set.splice(at, 1);
        set.push(`\`${k}\` = ${v}`);
    }
    sql.push(`-- ${r.name} (${r.cat})`);
    sql.push(`UPDATE \`spell_template\` SET ${set.join(', ')} WHERE \`entry\` = ${r.spell};`);
    if (linked) {
        for (const [k, v] of Object.entries(PATCH[linked] || {})) fx.push(`\`${k}\` = ${v}`);
        sql.push(`-- ${r.name}: ucinek (${linked})`);
        sql.push(`UPDATE \`spell_template\` SET ${fx.join(', ')} WHERE \`entry\` = ${linked};`);
    }
}
for (const id of Object.keys(PATCH).map(Number).filter(id => !spells.some(r => r.spell === id) && !Object.values(LINKED).includes(id))) {
    const set = Object.entries(PATCH[id]).map(([k, v]) => `\`${k}\` = ${v}`);
    sql.push(`UPDATE \`spell_template\` SET ${set.join(', ')} WHERE \`entry\` = ${id};`);
}
sql.push('');
sql.push(`-- ---- Spell master uz kouzla neuci (kouzla jsou z knizek, hero_defense_spellbooks.sql) ----
DELETE FROM \`npc_trainer_template\` WHERE \`entry\` = 900;`);
sql.push('');
// Seznam je i v tabulce hd_hero_create_spells: hero_defense_heroes.sql stavi tabulky startu postavy
// znovu ze zalohy WoW (soubory se nacitaji abecedne, heroes az po hero_spells) a pak podle ni uklidi
// stejnym blokem. Jinak by postava dostala kouzla class z WoW (Demon Skin, Frost Armor, Battle Stance,
// Raptor Strike) a Hunter by prisel o Arcane Shot.
const createRows = notStart.map(s => `(0, ${s}, 0, '')`)
    .concat(spells.filter(r => r.start).map(r => `(${r.class}, ${r.spell}, 1, '${r.name.replace(/'/g, "''")}')`));
sql.push(`-- ---- start postavy: startovni kouzlo class, ostatni kouzla class pryc ----
CREATE TABLE IF NOT EXISTS \`hd_hero_create_spells\` (\`class\` TINYINT UNSIGNED NOT NULL, \`spell\` INT UNSIGNED NOT NULL, \`start\` TINYINT NOT NULL, \`name\` VARCHAR(64) NOT NULL DEFAULT '', PRIMARY KEY (\`class\`, \`spell\`));
DELETE FROM \`hd_hero_create_spells\`;
INSERT IGNORE INTO \`hd_hero_create_spells\` (\`class\`, \`spell\`, \`start\`, \`name\`) VALUES ${createRows.join(', ')};
DELETE FROM \`playercreateinfo_spell\` WHERE \`class\` IN (${CLASS_LIST}) AND \`spell\` IN (SELECT \`spell\` FROM \`hd_hero_create_spells\` WHERE \`start\` = 0);
DELETE FROM \`playercreateinfo_action\` WHERE \`class\` IN (${CLASS_LIST}) AND \`type\` = 0 AND \`action\` IN (SELECT \`spell\` FROM \`hd_hero_create_spells\` WHERE \`start\` = 0);
INSERT IGNORE INTO \`playercreateinfo_spell\` (\`race\`, \`class\`, \`spell\`, \`note\`)
SELECT \`r\`.\`race\`, \`h\`.\`class\`, \`h\`.\`spell\`, CONCAT('Hero Defense: ', \`h\`.\`name\`)
FROM (SELECT DISTINCT \`race\`, \`class\` FROM \`playercreateinfo\` WHERE \`class\` IN (${CLASS_LIST})) \`r\`
JOIN \`hd_hero_create_spells\` \`h\` ON \`h\`.\`class\` = \`r\`.\`class\` AND \`h\`.\`start\` = 1;
INSERT IGNORE INTO \`playercreateinfo_action\` (\`race\`, \`class\`, \`button\`, \`action\`, \`type\`)
SELECT \`r\`.\`race\`, \`h\`.\`class\`, 0, \`h\`.\`spell\`, 0
FROM (SELECT DISTINCT \`race\`, \`class\` FROM \`playercreateinfo\` WHERE \`class\` IN (${CLASS_LIST})) \`r\`
JOIN \`hd_hero_create_spells\` \`h\` ON \`h\`.\`class\` = \`r\`.\`class\` AND \`h\`.\`start\` = 1
WHERE NOT EXISTS (SELECT 1 FROM \`playercreateinfo_action\` \`a\` WHERE \`a\`.\`race\` = \`r\`.\`race\` AND \`a\`.\`class\` = \`h\`.\`class\` AND \`a\`.\`button\` < 5 AND \`a\`.\`action\` = \`h\`.\`spell\`);`);
sql.push('');
sql.push(`-- ---- boss: imunni vuci omraceni a zmrazeni (jinak by ho hrdinove drzeli na miste) ----
UPDATE \`creature_template\` SET \`mechanic_immune_mask\` = \`mechanic_immune_mask\` | ${(1 << 11) | (1 << 6)} WHERE \`entry\` = 90003;

-- Kontrola: kouzla katalogu a jejich bity
SELECT \`entry\`, \`name\`, \`spellFamilyName\`, HEX(\`spellFamilyFlags\`) FROM \`spell_template\` WHERE \`entry\` IN (${spells.map(r => r.spell).join(', ')});
`);
fs.writeFileSync(path.join(MODULE, 'tools', 'data', 'kouzla_hrdinu_112.sql'), sql.join('\n'));

// ---- C++ hlavicka ------------------------------------------------------------------------------
const effects = [];
for (const r of spells) {
    for (const m of r.cust) {
        // Past: ucinek ma aura pasti (13810), ne kouzlo, ktere ji polozi.
        const id = m.kind === 'trap_slow' ? 13810 : r.spell;
        effects.push(`        { ${id}, ${KIND[m.kind]}, ${m.a}, ${m.b} },     // ${r.name}`);
    }
}
const book = spells.map(r => {
    const ops = r.ops.map(op => `HD_UP_${op.toUpperCase()}`).join(' | ') || '0';
    const lg = r.legendFx[0];
    return `        { ${r.spell}, ${CLASS_NAME[r.class]}, ${CATS[r.cat]}, ${r.start ? 'true' : 'false'}, ${r.bit}, ` +
        `${r.radius || 0}, ${r.dur_ms || 0}, ${r.base}, ${ops}, ${r.autoKind}, ${r.autoArg}, ` +
        `{ 0, ${lg ? KIND[lg.kind] : 'HD_HE_NONE'}, ${lg ? lg.a : 0}, ${lg ? lg.b : 0} }, ${JSON.stringify(r.name)} },`;
});
const opValues = OP_NAMES.map(op => `        { ${OPS[op].values.join(', ')} },   // ${op}`);
const opTexts = OP_NAMES.map(op => `        ${JSON.stringify(OPS[op].text)},`);
// DoTy a kletby DoT, ktere Epidemic siri (vsechny s trvanim aspon 10 s, ne kanal Drain Life), a kouzla,
// jejichz Legendary karta siri (spread): Rend a Serpent Sting v seznamu chybely a jejich karta proto
// nesirila nic (changelog 108). Hrdina ma jen kouzla sve classy, takze se seznamy class nepletou.
const spread = spells.filter(r => (r.class === 9 && r.durIdx !== null && Number(r.dur_ms) >= 10000 && r.spell !== 689)
    || ((r.legendFx || [])[0] || {}).kind === 'spread');
const hdr = `/*
 * Hero Defense - kouzla hrdinu z knizek (HERO_DEFENSE_SPELLBOOKS.md).
 * VYGENEROVANO z tools/data/spells.csv (node tools/data/gen_spells.js), rucne neupravovat.
 * Pouziva hd_spellbook.cpp (karty, vylepseni), hd_enemy_effects.cpp (SpellHit) a hd_game_autofight.cpp (Auto boj).
 */

#ifndef HERO_DEFENSE_HERO_SPELLS_H
#define HERO_DEFENSE_HERO_SPELLS_H

namespace HeroDefense
{
    enum HdHeroEffect : uint8
    {
        HD_HE_NONE = 0,
        HD_HE_SLOW,         // zpomali o a % na b ms (jako veze, rychlost z vlny zustane)
        HD_HE_VULN,         // dostava o a % vic poskozeni po b ms (Hunter's Mark)
        HD_HE_TRAP_SLOW,    // aura pasti: kdo ji ma, zpomali se o a %
        HD_HE_CASTLE,       // u hradu ubere o a % mene (Curse of Weakness, aura na nepriteli)
        HD_HE_KNOCK,        // odhodi o a yd zpet po ceste (ne boss)
        HD_HE_SPREAD,       // DoTy sesilatele z cile preskoci na b nepratel do a yd
        HD_HE_WEAKEN,       // nepritel dava o a % mene poskozeni po b ms
        HD_HE_ROOT,         // zmrazi na miste na a ms
        HD_HE_STUN,         // omraci na a ms
        HD_HE_BURN,         // DoT: a % zakladni hodnoty kouzla behem b ms
        HD_HE_TAUNT,        // nepratele do polomeru kouzla utoci a ms na hrdinu
        HD_HE_UNITS_DMG,    // jednotky hrace do polomeru: +a % poskozeni na b ms
        HD_HE_UNITS_ARMOR,  // jednotky hrace do polomeru: o a % mene poskozeni na b ms
        HD_HE_UNITS_HEAL,   // jednotky hrace do polomeru: vyleci a % max. zivota
        HD_HE_HEAL,         // hrdina: vyleci a % max. zivota
        HD_HE_ENVENOM,      // Jedova strela: spotrebuje Serpent Sting hrdiny na cili, poskozeni zbylych tiku + efekt 1
        HD_HE_RESET_CD,     // hrdina: obnovi cooldown vsech ostatnich kouzel sve class
        HD_HE_KEEP_STING,   // Jedova strela: Serpent Sting na cili zustane (Legendary)
        HD_HE_ATTACK_SLOW,  // nepritel utoci o a % pomaleji po b ms (Earth Shock)
        HD_HE_SHAMAN,       // Legendary karta kouzla Shamana, a = cislo ucinku (hd_shaman.h, HdShamanLegend)
    };

    struct HdHeroSpellEffect
    {
        uint32 spell;
        HdHeroEffect kind;
        uint32 a;
        uint32 b;
    };

    // Vlastni mechaniky kouzel (sloupec custom), jedno kouzlo muze mit vic radku.
    static HdHeroSpellEffect const HD_HERO_EFFECTS[] =
    {
${effects.join('\n')}
    };

    // Kouzla, ktera siri Epidemic a Legendary karty s ucinkem HD_HE_SPREAD (hd_enemyAI::SpreadDots).
    static uint32 const HD_HERO_SPREAD_SPELLS[] = { ${spread.map(r => r.spell).join(', ')} };

    // ---- knizky ---------------------------------------------------------------------------------
    enum HdBookCategory : uint8
    {
        HD_BOOK_SINGLE = 0,
        HD_BOOK_AOE,
        HD_BOOK_SUPPORT,
        HD_BOOK_DEFENSE,
        HD_BOOK_CATEGORIES
    };

    enum HdRarity : uint8
    {
        HD_RARITY_COMMON = 0,
        HD_RARITY_UNCOMMON,
        HD_RARITY_RARE,
        HD_RARITY_EPIC,
        HD_RARITY_LEGENDARY,
        HD_RARITIES
    };

    enum HdUpgradeOp : uint8
    {
${OP_NAMES.map((op, i) => `        HD_OP_${op.toUpperCase()} = ${i},`).join('\n')}
        HD_OPS
    };

    // Bitova maska povolenych vylepseni kouzla (sloupec ops).
    enum HdUpgradeMask : uint16
    {
${OP_NAMES.map((op, i) => `        HD_UP_${op.toUpperCase()} = 1 << ${i},`).join('\n')}
    };

    // Hodnota vylepseni podle rarity (Common .. Legendary), 0 = rarita ho nema.
    static uint32 const HD_OP_VALUES[HD_OPS][HD_RARITIES] =
    {
${opValues.join('\n')}
    };
    // Text na karte, %v = hodnota.
    static char const* const HD_OP_TEXTS[HD_OPS] =
    {
${opTexts.join('\n')}
    };

    // Kdy kouzlo sesila Auto boj (sloupec auto).
    enum HdAutoCond : uint8
    {
        HD_AC_NONE = 0,     // Auto boj ho nesesila
        HD_AC_ANY,          // kdykoli na cil
        HD_AC_NO_AURA,      // cil ho od hrdiny nema (DoTy)
        HD_AC_NO_AURA_ANY,  // cil ho nema od nikoho (znacka)
        HD_AC_NEAR,         // plosne kolem sebe: nepritel do arg yd od hrdiny
        HD_AC_EXECUTE,      // cil pod 20 % zivota
        HD_AC_NEXT_SWING,   // pristi uder zbrani: jen kdyz hrdina utoci nablizko
        HD_AC_MULTI,        // aspon 2 nepratele do 10 yd od cile, nebo jediny nepritel v dosahu Auto boje
        HD_AC_GROUND,       // na zem pod cil, aspon 2 nepratele do 8 yd od cile, nebo jediny nepritel v dosahu
        HD_AC_EPIDEMIC,     // cil ma DoT hrdiny a kolem jsou dalsi nepratele
        HD_AC_LOW,          // hrdina pod arg % zivota
        HD_AC_MANA,         // hrdina pod arg % many
        HD_AC_UNITS,        // vlastni jednotka do polomeru kouzla (podpora)
        HD_AC_SELF,         // kdykoli je pripravene, na sebe
        HD_AC_HAS_AURA,     // cil (nebo nejblizsi nepritel v dosahu) ma auru arg od hrdiny (Jedova strela: Serpent Sting)
        HD_AC_SHAMAN,       // podpora Shamana: kdy a na koho, rozhoduje HdShaman::AutoReady (cil vybira server)
    };

    struct HdBookSpell
    {
        uint32 spell;
        uint8 cls;
        HdBookCategory cat;
        bool start;             // hrdina ho ma od zacatku hry
        uint8 familyBit;        // vlastni bit spellFamilyFlags (vylepseni miri jen na nej)
        uint32 radius;          // yd, pro podporu jednotek a taunt
        uint32 durationMs;      // pro vlastni ucinky s trvanim z kouzla
        uint32 base;            // prumerna zakladni hodnota (pro burn)
        uint16 ops;             // HdUpgradeMask
        HdAutoCond autoCond;
        uint32 autoArg;
        HdHeroSpellEffect legend;   // Legendary ucinek (spell se nepouziva)
        char const* name;
    };

    // Katalog: poradi v class = priorita Auto boje v ramci kategorie.
    static HdBookSpell const HD_BOOK_SPELLS[] =
    {
${book.join('\n')}
    };

    inline HdBookSpell const* HdFindBookSpell(uint32 spell)
    {
        for (HdBookSpell const& s : HD_BOOK_SPELLS)
            if (s.spell == spell)
                return &s;
        return nullptr;
    }
}

#endif
`;
fs.writeFileSync(path.join(MODULE, 'src', 'hd_hero_spells.h'), hdr);

// ---- klient (Rust) -----------------------------------------------------------------------------
const q = s => JSON.stringify(s);
const rs = [];
rs.push(`//! Hero Defense: kouzla hrdinu z knizek (nazvy, popisy, cena, cas, dosah, hodnoty efektu, bit rodiny).
//!
//! VYGENEROVANO z \`tools/data/spells.csv\` modulu mod-hero-defense (\`node tools/data/gen_spells.js\` a pak
//! \`node tools/prevod/gen_hero_spells.js\`, ktery dosadi masku rodiny), rucne neupravovat.
//! Server ma stejna cisla v \`core/sql/hero_defense/hero_defense_hero_spells.sql\`.

use std::collections::HashMap;

use super::SpellDisplay;

fn set_effect(s: &mut SpellDisplay, i: usize, base_points: i32, die_sides: i32) {
    s.effect_base_points[i] = base_points;
    s.effect_die_sides[i] = die_sides;
    s.effect_base_dice[i] = 1;
}

fn set_radius(s: &mut SpellDisplay, radius_index: u32) {
    for r in s.effect_radius_index.iter_mut() {
        if *r > 0 {
            *r = radius_index;
        }
    }
}

pub(super) fn apply(spells: &mut HashMap<u32, SpellDisplay>) {`);
function clientPatch(id) {
    const out = [];
    for (const [k, v] of Object.entries(PATCH[id] || {})) {
        if (!(k in CLIENT_FIELDS)) throw new Error(`pole ${k} nema obdobu v klientu`);
        const f = CLIENT_FIELDS[k];
        if (!f) continue;
        out.push(f.length === 2 ? `        s.${f[0]}[${f[1]}] = ${v};` : `        s.${f[0]} = ${v};`);
    }
    return out;
}
for (const r of spells) {
    const b = [];
    b.push(`    // ${r.name} (${r.cat})`);
    b.push(`    if let Some(s) = spells.get_mut(&${r.spell}) {`);
    b.push(`        s.name = ${q(r.name)}.to_string();`);
    b.push('        s.rank = None;');
    b.push(`        s.description = Some(${q(r.description)}.to_string());`);
    b.push(`        s.aura_description = Some(${q(r.description)}.to_string());`);
    b.push(`        s.power_type = ${powerOf(r)};`);
    b.push('        s.stances = 0;');
    b.push('        s.stances_not = 0;');
    b.push('        s.base_level = 1;');
    b.push('        s.spell_level = 1;');
    b.push('        s.max_level = 0;');
    b.push('        s.effect_dice_per_level = [0; 3];');
    b.push('        s.reagents = [(0, 0); 8];');
    b.push('        s.totems = [0; 2];');
    // 3.3.5a: pozadavek totemu i jako kategorie (Earth Totem, Air Totem), klient ji kontroluje pred seslanim.
    b.push('        s.totem_categories = [0; 2];');
    b.push('        s.equipped_item_class = -1;');
    b.push('        s.equipped_item_subclass_mask = 0;');
    b.push('        s.equipped_item_inventory_type_mask = 0;');
    b.push(`        s.spell_family = ${FAMILY[r.class]};`);
    b.push(`        s.spell_family_flags |= 1u64 << ${r.bit};`);
    if (r.manaCost !== null) b.push(`        s.mana_cost = ${costOf(r)};`);
    b.push(`        s.casting_time_index = ${r.castIdx};`, '        s.start_recovery_category = 0;', '        s.start_recovery_ms = 0;');
    if (r.cd !== null) b.push(`        s.recovery_ms = ${r.cd};`, '        s.category_recovery_ms = 0;', '        s.category = 0;');
    if (r.rangeIdx !== null) b.push(`        s.range_index = ${r.rangeIdx};`);
    const linked = LINKED[r.spell];
    const fx = [];
    if (r.durIdx !== null) fx.push(`        s.duration_index = ${r.durIdx};`);
    if (r.radiusIdx !== null) fx.push(`        set_radius(s, ${r.radiusIdx});`);
    r.values.forEach((v, i) => { if (v) fx.push(`        set_effect(s, ${i}, ${v[0]}, ${v[1]});`); });
    if (!linked) b.push(...fx);
    b.push(...clientPatch(r.spell));
    b.push('    }');
    if (linked) {
        b.push(`    // ${r.name}: ucinek (${linked})`);
        b.push(`    if let Some(s) = spells.get_mut(&${linked}) {`);
        b.push(`        s.spell_family = ${FAMILY[r.class]};`);
        b.push(`        s.spell_family_flags |= 1u64 << ${r.bit};`);
        b.push('        s.effect_dice_per_level = [0; 3];');
        b.push(...fx);
        b.push(...clientPatch(linked));
        b.push('    }');
    }
    rs.push(b.join('\n'));
}
for (const id of EXTRA.filter(id => !Object.values(LINKED).includes(id))) {
    rs.push(`    if let Some(s) = spells.get_mut(&${id}) {\n${clientPatch(id).join('\n')}\n    }`);
}
rs.push('}');
rs.push('');
const rsPath = path.join(BENILLA, 'crates', 'benilla-formats', 'src', 'spells', 'hero_defense_heroes.rs');
fs.writeFileSync(rsPath, rs.join('\n'));

const count = c => spells.filter(r => r.class === c).length;
console.log(`kouzel: ${spells.length} (Melee ${count(1)}, Ranged ${count(3)}, Shaman ${count(7)}, Spell ${count(8)}, DoT ${count(9)}), mechanik: ${effects.length}`);
console.log(`mezikrok: tools/data/kouzla_hrdinu_112.sql (ted pustit node tools/prevod/gen_hero_spells.js)`);
console.log(`C++:    src/hd_hero_spells.h`);
console.log(`klient: ${rsPath}`);
