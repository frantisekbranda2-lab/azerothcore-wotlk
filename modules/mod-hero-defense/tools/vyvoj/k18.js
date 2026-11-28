// Davka 18: nosice kouzel, ktere ve verzi 3.3.5a nejsou, dostanou nahradu. Cisla musi sedet na
// serveru (src/hd_defs.h) i v klientu (benilla-formats spells/hero_defense.rs).
//   stavba:  20734 -> 42585 (Necromancer), 26620 -> 42605 (Banshee), 16771 -> 48764 (Abomination),
//            28218 -> 45277 (Jedovatec), 28535 -> 42321 (Harpunar)
//   aury:    6388 -> 3600 (zpomaleni), 28356 -> 12627 (nemoc), 24152 -> 11922 (korinky),
//            2189 -> 22805 (posileni od hrdiny), 2194 -> 26563 (ochrana od hrdiny)
const fs = require('fs');
function pk(file, pairs) {
    const raw = fs.readFileSync(file, 'utf8');
    const crlf = raw.includes('\r\n');
    let s = raw.replace(/\r\n/g, '\n');
    for (const [a, b] of pairs) {
        const n = s.split(a).length - 1;
        if (n === 0 && s.includes(b)) continue;   // uz provedeno
        if (n !== 1) throw new Error(`${file}: ${n}x: ${a.slice(0, 90)}`);
        s = s.split(a).join(b);
    }
    fs.writeFileSync(file, crlf ? s.replace(/\n/g, '\r\n') : s);
    console.log(`${file}: ${pairs.length} uprav`);
}

pk('E:/Git_projects/HeroDefenseWotlk/azerothcore/modules/mod-hero-defense/src/hd_defs.h', [
[`        { 20734, "Necromancer" },       //        Black Arrow`,
 `        { 42585, "Necromancer" },       //        Dark Iron Start Attack (1.12: 20734, v 3.3.5a neni)`],
[`        { 26620, "Banshee" },           //        zzOLDSpawn Vekniss Hatchlings`,
 `        { 42605, "Banshee" },           //        Dark Iron Stop Attack (1.12: 26620, v 3.3.5a neni)`],
[`        { 16771, "Abomination" },       //        Warosh Tickle`,
 `        { 48764, "Abomination" },       //        Burning Oil (1.12: 16771, v 3.3.5a neni)`],
[`        { 28218, "Jedovatec" },         //        Summon Fallout Slime`,
 `        { 45277, "Jedovatec" },         //        Torch Lands (1.12: 28218, v 3.3.5a neni)`],
[`        { 28535, "Harpunar" },          //        Summon Ice Block`,
 `        { 42321, "Harpunar" },          //        Toss Bucket (1.12: 28535, v 3.3.5a neni)`],
[`        HD_VISUAL_SLOW      = 6388,  // zzOLDEarthbind: zpomaleni`,
 `        HD_VISUAL_SLOW      = 3600,  // Earthbind: zpomaleni (1.12: 6388, v 3.3.5a neni)`],
[`        HD_VISUAL_DISEASE   = 28356, // Copy of Disease Cloud: nemoc (zranitelnost)`,
 `        HD_VISUAL_DISEASE   = 12627, // Disease Cloud: nemoc, zranitelnost (1.12: 28356, v 3.3.5a neni)`],
[`        HD_VISUAL_ROOT      = 24152, // Whipweed Roots: korinky`,
 `        HD_VISUAL_ROOT      = 11922, // Entangling Roots (NPC): korinky (1.12: 24152, v 3.3.5a neni)`],
[`        HD_VISUAL_HERO_DAMAGE = 2189,  // zzOLDNature Damage Bonus: buff od hrdiny, jednotka dava vic (Trueshot, Battle Shout)`,
 `        HD_VISUAL_HERO_DAMAGE = 22805, // r-h (aura bez ucinku): buff od hrdiny, jednotka dava vic (1.12: 2189, v 3.3.5a neni)`],
[`        HD_VISUAL_HERO_ARMOR  = 2194,  // zzOLDShadow Damage Bonus: buff od hrdiny, jednotka dostava mene`,
 `        HD_VISUAL_HERO_ARMOR  = 26563, // Jade Owl Summoned (aura bez ucinku): jednotka dostava mene (1.12: 2194, v 3.3.5a neni)`],
]);

pk('E:/Git_projects/HeroDefenseWotlk/benilla-wotlk/crates/benilla-formats/src/spells/hero_defense.rs', [
[`    (20734, "Necromancer", "Undead", "Spell_Shadow_AnimateDead"),`, `    (42585, "Necromancer", "Undead", "Spell_Shadow_AnimateDead"),`],
[`    (26620, "Banshee", "Undead", "Spell_Shadow_DeathScream"),`, `    (42605, "Banshee", "Undead", "Spell_Shadow_DeathScream"),`],
[`    (16771, "Abomination", "Undead", "Spell_Shadow_AbominationExplosion"),`, `    (48764, "Abomination", "Undead", "Spell_Shadow_AbominationExplosion"),`],
[`    (28218, "Jedovatec", "Murlok", "Ability_Poisons"),`, `    (45277, "Jedovatec", "Murlok", "Ability_Poisons"),`],
[`    (28535, "Harpunar", "Murlok", "INV_Spear_05"),`, `    (42321, "Harpunar", "Murlok", "INV_Spear_05"),`],
[`    (6388, "Zpomaleni", "Spell_Nature_StrengthOfEarthTotem02", "Zpomaleny."),`, `    (3600, "Zpomaleni", "Spell_Nature_StrengthOfEarthTotem02", "Zpomaleny."),`],
[`    (28356, "Nemoc", "Spell_Shadow_CallofBone", "Dostava vic poskozeni."),`, `    (12627, "Nemoc", "Spell_Shadow_CallofBone", "Dostava vic poskozeni."),`],
[`    (24152, "Korinky", "Spell_Nature_StrangleVines", "Nemuze se hnout."),`, `    (11922, "Korinky", "Spell_Nature_StrangleVines", "Nemuze se hnout."),`],
[`    (2189, "Posileni od hrdiny", "Ability_TrueShot", "Hrdina posiluje: jednotka dava vic poskozeni."),`,
 `    (22805, "Posileni od hrdiny", "Ability_TrueShot", "Hrdina posiluje: jednotka dava vic poskozeni."),`],
[`    (2194, "Ochrana od hrdiny", "Spell_Holy_DevotionAura", "Hrdina chrani: jednotka dostava mene poskozeni."),`,
 `    (26563, "Ochrana od hrdiny", "Spell_Holy_DevotionAura", "Hrdina chrani: jednotka dostava mene poskozeni."),`],
[`//! Cisla kouzel musi sedet s \`HD_LINES\` v serveru (\`src/scripts/custom/hd_defs.h\`): 5 ras po`,
 `//! Verze 3.3.5a: server kouzla prepisuje v pameti (\`mod-hero-defense\` \`src/hd_spells.cpp\`); nosice,
//! ktere v 3.3.5a nejsou (5 stavebnich, 5 aur), maji jina cisla nez ve verzi 1.12.
//! Cisla kouzel musi sedet s \`HD_LINES\` v serveru (\`src/scripts/custom/hd_defs.h\`): 5 ras po`],
]);
