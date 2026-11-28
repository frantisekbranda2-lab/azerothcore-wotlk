/*
 * Hero Defense - kouzla hrdinu z knizek (HERO_DEFENSE_SPELLBOOKS.md).
 * VYGENEROVANO z tools/heroes/spells.csv (node tools/heroes/gen_spells.js), rucne neupravovat.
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
        { 6343, HD_HE_SLOW, 30, 4000 },     // Thunder Clap
        { 6673, HD_HE_UNITS_DMG, 15, 20000 },     // Battle Shout
        { 1160, HD_HE_WEAKEN, 20, 15000 },     // Demoralizing Shout
        { 1161, HD_HE_TAUNT, 6000, 0 },     // Challenging Shout
        { 12975, HD_HE_HEAL, 30, 0 },     // Last Stand
        { 13810, HD_HE_TRAP_SLOW, 60, 0 },     // Frost Trap
        { 1130, HD_HE_VULN, 20, 20000 },     // Hunter's Mark
        { 19506, HD_HE_UNITS_DMG, 10, 30000 },     // Trueshot Aura
        { 3043, HD_HE_ENVENOM, 0, 0 },     // Jedova strela
        { 116, HD_HE_SLOW, 40, 4000 },     // Frostbolt
        { 23028, HD_HE_UNITS_DMG, 15, 20000 },     // Arcane Brilliance
        { 604, HD_HE_UNITS_ARMOR, 20, 20000 },     // Dampen Magic
        { 6789, HD_HE_SPREAD, 10, 6 },     // Epidemic
        { 702, HD_HE_WEAKEN, 25, 20000 },     // Curse of Weakness
        { 702, HD_HE_CASTLE, 50, 0 },     // Curse of Weakness
        { 1490, HD_HE_VULN, 15, 20000 },     // Curse of the Elements
        { 6307, HD_HE_UNITS_ARMOR, 20, 20000 },     // Blood Pact
        { 8056, HD_HE_SLOW, 30, 3000 },     // Ice Shock
        { 8042, HD_HE_ATTACK_SLOW, 30, 3000 },     // Earth Shock
    };

    // Kouzla, ktera siri Epidemic a Legendary karty s ucinkem HD_HE_SPREAD (hd_enemyAI::SpreadDots).
    static uint32 const HD_HERO_SPREAD_SPELLS[] = { 772, 1978, 172, 348, 702, 1490, 6307, 687, 6229 };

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
        HD_OP_DMG = 0,
        HD_OP_POWER = 1,
        HD_OP_CD = 2,
        HD_OP_COST = 3,
        HD_OP_CAST = 4,
        HD_OP_DUR = 5,
        HD_OP_RADIUS = 6,
        HD_OP_CRIT = 7,
        HD_OP_TARGETS = 8,
        HD_OP_CRITDMG = 9,
        HD_OPS
    };

    // Bitova maska povolenych vylepseni kouzla (sloupec ops).
    enum HdUpgradeMask : uint16
    {
        HD_UP_DMG = 1 << 0,
        HD_UP_POWER = 1 << 1,
        HD_UP_CD = 1 << 2,
        HD_UP_COST = 1 << 3,
        HD_UP_CAST = 1 << 4,
        HD_UP_DUR = 1 << 5,
        HD_UP_RADIUS = 1 << 6,
        HD_UP_CRIT = 1 << 7,
        HD_UP_TARGETS = 1 << 8,
        HD_UP_CRITDMG = 1 << 9,
    };

    // Hodnota vylepseni podle rarity (Common .. Legendary), 0 = rarita ho nema.
    static uint32 const HD_OP_VALUES[HD_OPS][HD_RARITIES] =
    {
        { 10, 15, 25, 40, 60 },   // dmg
        { 10, 15, 25, 40, 60 },   // power
        { 5, 8, 12, 18, 25 },   // cd
        { 10, 15, 25, 35, 50 },   // cost
        { 5, 10, 15, 25, 40 },   // cast
        { 10, 20, 30, 50, 75 },   // dur
        { 10, 15, 25, 35, 50 },   // radius
        { 3, 5, 8, 12, 20 },   // crit
        { 0, 1, 1, 1, 1 },   // targets
        { 15, 25, 40, 60, 100 },   // critdmg
    };
    // Text na karte, %v = hodnota.
    static char const* const HD_OP_TEXTS[HD_OPS] =
    {
        "Poskozeni +%v %",
        "Sila +%v %",
        "Cooldown -%v %",
        "Cena -%v %",
        "Sesilani -%v %",
        "Trvani +%v %",
        "Plocha +%v %",
        "Kriticky zasah +%v %",
        "Cile +%v",
        "Kriticke poskozeni +%v %",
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
        { 78, CLASS_WARRIOR, HD_BOOK_SINGLE, false, 32, 0, 0, 8, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT, HD_AC_ANY, 0, { 0, HD_HE_STUN, 1000, 0 }, "Heroic Strike" },
        { 772, CLASS_WARRIOR, HD_BOOK_SINGLE, false, 33, 0, 15000, 4, HD_UP_DMG | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA, 0, { 0, HD_HE_SPREAD, 8, 3 }, "Rend" },
        { 12294, CLASS_WARRIOR, HD_BOOK_SINGLE, false, 34, 0, 0, 20, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_STUN, 1500, 0 }, "Mortal Strike" },
        { 845, CLASS_WARRIOR, HD_BOOK_AOE, true, 35, 0, 0, 15, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT, HD_AC_MULTI, 0, { 0, HD_HE_SLOW, 40, 3000 }, "Cleave" },
        { 1680, CLASS_WARRIOR, HD_BOOK_AOE, false, 36, 8, 0, 20, HD_UP_DMG | HD_UP_CD | HD_UP_RADIUS | HD_UP_COST, HD_AC_NEAR, 8, { 0, HD_HE_SLOW, 50, 3000 }, "Whirlwind" },
        { 6343, CLASS_WARRIOR, HD_BOOK_AOE, false, 37, 8, 4000, 10, HD_UP_DMG | HD_UP_CD | HD_UP_RADIUS | HD_UP_DUR, HD_AC_NEAR, 8, { 0, HD_HE_STUN, 1500, 0 }, "Thunder Clap" },
        { 6673, CLASS_WARRIOR, HD_BOOK_SUPPORT, false, 38, 20, 20000, 0, HD_UP_POWER | HD_UP_RADIUS | HD_UP_CD | HD_UP_COST, HD_AC_UNITS, 0, { 0, HD_HE_UNITS_ARMOR, 20, 20000 }, "Battle Shout" },
        { 1160, CLASS_WARRIOR, HD_BOOK_SUPPORT, false, 39, 10, 15000, 0, HD_UP_POWER | HD_UP_RADIUS | HD_UP_CD | HD_UP_COST, HD_AC_NEAR, 10, { 0, HD_HE_STUN, 1000, 0 }, "Demoralizing Shout" },
        { 1161, CLASS_WARRIOR, HD_BOOK_SUPPORT, false, 40, 10, 6000, 0, HD_UP_DUR | HD_UP_RADIUS | HD_UP_CD, HD_AC_NEAR, 10, { 0, HD_HE_UNITS_ARMOR, 30, 6000 }, "Challenging Shout" },
        { 871, CLASS_WARRIOR, HD_BOOK_DEFENSE, false, 41, 0, 10000, 0, HD_UP_POWER | HD_UP_DUR | HD_UP_CD, HD_AC_LOW, 50, { 0, HD_HE_NONE, 0, 0 }, "Shield Wall" },
        { 12975, CLASS_WARRIOR, HD_BOOK_DEFENSE, false, 42, 0, 0, 0, HD_UP_POWER | HD_UP_CD, HD_AC_LOW, 35, { 0, HD_HE_NONE, 0, 0 }, "Last Stand" },
        { 20230, CLASS_WARRIOR, HD_BOOK_DEFENSE, false, 43, 0, 10000, 0, HD_UP_DUR | HD_UP_CD, HD_AC_LOW, 60, { 0, HD_HE_NONE, 0, 0 }, "Retaliation" },
        { 3044, CLASS_HUNTER, HD_BOOK_SINGLE, true, 32, 0, 0, 7, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_VULN, 15, 5000 }, "Arcane Shot" },
        { 1978, CLASS_HUNTER, HD_BOOK_SINGLE, false, 33, 0, 15000, 4, HD_UP_DMG | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA, 0, { 0, HD_HE_SPREAD, 10, 3 }, "Serpent Sting" },
        { 19434, CLASS_HUNTER, HD_BOOK_SINGLE, false, 34, 0, 0, 155, HD_UP_DMG | HD_UP_CD | HD_UP_CRIT | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_STUN, 2000, 0 }, "Aimed Shot" },
        { 2643, CLASS_HUNTER, HD_BOOK_AOE, false, 35, 0, 0, 25, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT, HD_AC_MULTI, 0, { 0, HD_HE_SLOW, 40, 3000 }, "Multi-Shot" },
        { 1510, CLASS_HUNTER, HD_BOOK_AOE, false, 36, 8, 4000, 10, HD_UP_DMG | HD_UP_RADIUS | HD_UP_DUR | HD_UP_CD, HD_AC_GROUND, 0, { 0, HD_HE_SLOW, 30, 2000 }, "Volley" },
        { 13813, CLASS_HUNTER, HD_BOOK_AOE, false, 37, 6, 6000, 28, HD_UP_DMG | HD_UP_CD | HD_UP_RADIUS | HD_UP_DUR | HD_UP_COST | HD_UP_CRIT, HD_AC_NEAR, 30, { 0, HD_HE_NONE, 0, 0 }, "Explosive Trap" },
        { 13809, CLASS_HUNTER, HD_BOOK_AOE, false, 38, 10, 30000, 0, HD_UP_CD | HD_UP_COST | HD_UP_RADIUS | HD_UP_DUR, HD_AC_NEAR, 30, { 0, HD_HE_NONE, 0, 0 }, "Frost Trap" },
        { 1130, CLASS_HUNTER, HD_BOOK_SUPPORT, false, 39, 0, 20000, 0, HD_UP_POWER | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA_ANY, 0, { 0, HD_HE_NONE, 0, 0 }, "Hunter's Mark" },
        { 19506, CLASS_HUNTER, HD_BOOK_SUPPORT, false, 40, 25, 30000, 0, HD_UP_POWER | HD_UP_RADIUS | HD_UP_CD | HD_UP_COST, HD_AC_UNITS, 0, { 0, HD_HE_UNITS_ARMOR, 15, 30000 }, "Trueshot Aura" },
        { 3045, CLASS_HUNTER, HD_BOOK_SUPPORT, false, 41, 0, 5000, 0, HD_UP_POWER | HD_UP_DUR | HD_UP_CD | HD_UP_COST, HD_AC_SELF, 0, { 0, HD_HE_RESET_CD, 0, 0 }, "Rychle utoky" },
        { 13165, CLASS_HUNTER, HD_BOOK_SUPPORT, false, 42, 0, 0, 10, HD_UP_POWER | HD_UP_CRITDMG, HD_AC_SELF, 0, { 0, HD_HE_NONE, 0, 0 }, "Aspect of the Eagle" },
        { 3043, CLASS_HUNTER, HD_BOOK_SINGLE, false, 43, 0, 0, 10, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT, HD_AC_HAS_AURA, 1978, { 0, HD_HE_KEEP_STING, 0, 0 }, "Jedova strela" },
        { 133, CLASS_MAGE, HD_BOOK_SINGLE, true, 32, 0, 0, 12, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_BURN, 50, 6000 }, "Fireball" },
        { 116, CLASS_MAGE, HD_BOOK_SINGLE, false, 33, 0, 0, 10, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_DUR | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_ROOT, 2000, 0 }, "Frostbolt" },
        { 11366, CLASS_MAGE, HD_BOOK_SINGLE, false, 34, 0, 0, 78, HD_UP_DMG | HD_UP_CD | HD_UP_CRIT | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_STUN, 2000, 0 }, "Pyroblast" },
        { 1449, CLASS_MAGE, HD_BOOK_AOE, false, 35, 10, 0, 15, HD_UP_DMG | HD_UP_RADIUS | HD_UP_COST | HD_UP_CD, HD_AC_NEAR, 10, { 0, HD_HE_VULN, 20, 4000 }, "Arcane Explosion" },
        { 10, CLASS_MAGE, HD_BOOK_AOE, false, 36, 8, 6000, 14, HD_UP_DMG | HD_UP_RADIUS | HD_UP_DUR | HD_UP_CD, HD_AC_GROUND, 0, { 0, HD_HE_SLOW, 50, 2000 }, "Blizzard" },
        { 2120, CLASS_MAGE, HD_BOOK_AOE, false, 37, 8, 8000, 18, HD_UP_DMG | HD_UP_RADIUS | HD_UP_CD | HD_UP_DUR, HD_AC_GROUND, 0, { 0, HD_HE_BURN, 50, 6000 }, "Flamestrike" },
        { 23028, CLASS_MAGE, HD_BOOK_SUPPORT, false, 38, 20, 20000, 0, HD_UP_POWER | HD_UP_RADIUS | HD_UP_CD | HD_UP_COST, HD_AC_UNITS, 0, { 0, HD_HE_UNITS_ARMOR, 15, 20000 }, "Arcane Brilliance" },
        { 604, CLASS_MAGE, HD_BOOK_SUPPORT, false, 39, 20, 20000, 0, HD_UP_POWER | HD_UP_RADIUS | HD_UP_CD | HD_UP_COST, HD_AC_UNITS, 0, { 0, HD_HE_UNITS_HEAL, 20, 0 }, "Dampen Magic" },
        { 12051, CLASS_MAGE, HD_BOOK_SUPPORT, false, 40, 0, 8000, 0, HD_UP_POWER | HD_UP_DUR | HD_UP_CD, HD_AC_MANA, 30, { 0, HD_HE_NONE, 0, 0 }, "Evocation" },
        { 11426, CLASS_MAGE, HD_BOOK_DEFENSE, false, 41, 0, 30000, 200, HD_UP_POWER | HD_UP_CD | HD_UP_COST, HD_AC_LOW, 70, { 0, HD_HE_NONE, 0, 0 }, "Ice Barrier" },
        { 1463, CLASS_MAGE, HD_BOOK_DEFENSE, false, 42, 0, 30000, 150, HD_UP_POWER | HD_UP_CD | HD_UP_COST, HD_AC_LOW, 60, { 0, HD_HE_NONE, 0, 0 }, "Mana Shield" },
        { 122, CLASS_MAGE, HD_BOOK_DEFENSE, false, 43, 10, 4000, 9, HD_UP_DMG | HD_UP_DUR | HD_UP_RADIUS | HD_UP_CD, HD_AC_NEAR, 10, { 0, HD_HE_STUN, 2000, 0 }, "Frost Nova" },
        { 172, CLASS_WARLOCK, HD_BOOK_SINGLE, false, 32, 0, 24000, 12, HD_UP_DMG | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA, 0, { 0, HD_HE_SPREAD, 10, 3 }, "Corruption" },
        { 686, CLASS_WARLOCK, HD_BOOK_SINGLE, true, 33, 0, 0, 17, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_CRIT | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_VULN, 20, 5000 }, "Shadow Bolt" },
        { 348, CLASS_WARLOCK, HD_BOOK_SINGLE, false, 34, 0, 15000, 3, HD_UP_DMG | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA, 0, { 0, HD_HE_SPREAD, 10, 3 }, "Immolate" },
        { 5740, CLASS_WARLOCK, HD_BOOK_AOE, false, 35, 8, 6000, 13, HD_UP_DMG | HD_UP_RADIUS | HD_UP_DUR | HD_UP_CD, HD_AC_GROUND, 0, { 0, HD_HE_BURN, 30, 6000 }, "Rain of Fire" },
        { 6789, CLASS_WARLOCK, HD_BOOK_AOE, false, 36, 0, 0, 18, HD_UP_DMG | HD_UP_CD | HD_UP_RADIUS | HD_UP_COST, HD_AC_EPIDEMIC, 0, { 0, HD_HE_VULN, 15, 5000 }, "Epidemic" },
        { 702, CLASS_WARLOCK, HD_BOOK_SUPPORT, false, 37, 0, 20000, 0, HD_UP_POWER | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA_ANY, 0, { 0, HD_HE_NONE, 0, 0 }, "Curse of Weakness" },
        { 1490, CLASS_WARLOCK, HD_BOOK_SUPPORT, false, 38, 0, 20000, 0, HD_UP_POWER | HD_UP_CD | HD_UP_DUR | HD_UP_COST | HD_UP_TARGETS, HD_AC_NO_AURA_ANY, 0, { 0, HD_HE_NONE, 0, 0 }, "Curse of the Elements" },
        { 6307, CLASS_WARLOCK, HD_BOOK_SUPPORT, false, 39, 20, 20000, 0, HD_UP_POWER | HD_UP_RADIUS | HD_UP_CD | HD_UP_COST, HD_AC_UNITS, 0, { 0, HD_HE_UNITS_HEAL, 20, 0 }, "Blood Pact" },
        { 687, CLASS_WARLOCK, HD_BOOK_DEFENSE, false, 40, 0, 30000, 40, HD_UP_POWER | HD_UP_DUR | HD_UP_COST, HD_AC_LOW, 80, { 0, HD_HE_NONE, 0, 0 }, "Demon Skin" },
        { 6229, CLASS_WARLOCK, HD_BOOK_DEFENSE, false, 41, 0, 30000, 200, HD_UP_POWER | HD_UP_CD | HD_UP_COST, HD_AC_LOW, 60, { 0, HD_HE_NONE, 0, 0 }, "Shadow Ward" },
        { 689, CLASS_WARLOCK, HD_BOOK_DEFENSE, false, 42, 0, 5000, 5, HD_UP_DMG | HD_UP_CD | HD_UP_DUR | HD_UP_COST, HD_AC_NO_AURA, 0, { 0, HD_HE_NONE, 0, 0 }, "Drain Life" },
        { 17364, CLASS_SHAMAN, HD_BOOK_SINGLE, false, 32, 0, 0, 8, HD_UP_DMG | HD_UP_COST | HD_UP_CRIT, HD_AC_ANY, 0, { 0, HD_HE_SHAMAN, 1, 0 }, "Quick Strike" },
        { 8024, CLASS_SHAMAN, HD_BOOK_SUPPORT, false, 33, 0, 300000, 5, HD_UP_DMG | HD_UP_POWER | HD_UP_COST, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 2, 0 }, "Fiery Weapon" },
        { 8232, CLASS_SHAMAN, HD_BOOK_AOE, false, 34, 5, 300000, 10, HD_UP_DMG | HD_UP_RADIUS | HD_UP_POWER, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 3, 0 }, "Windfury Weapon" },
        { 8056, CLASS_SHAMAN, HD_BOOK_SINGLE, false, 35, 0, 3000, 31, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_DUR | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_ROOT, 2000, 0 }, "Ice Shock" },
        { 8042, CLASS_SHAMAN, HD_BOOK_SINGLE, false, 36, 0, 3000, 35, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_DUR | HD_UP_TARGETS, HD_AC_ANY, 0, { 0, HD_HE_STUN, 1500, 0 }, "Earth Shock" },
        { 331, CLASS_SHAMAN, HD_BOOK_SUPPORT, true, 37, 30, 0, 50, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_TARGETS, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 4, 0 }, "Healing Wave" },
        { 8075, CLASS_SHAMAN, HD_BOOK_SUPPORT, false, 38, 20, 30000, 15, HD_UP_POWER | HD_UP_RADIUS | HD_UP_COST, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 5, 0 }, "Totem of Power" },
        { 8512, CLASS_SHAMAN, HD_BOOK_SUPPORT, false, 39, 20, 30000, 15, HD_UP_POWER | HD_UP_RADIUS | HD_UP_COST, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 6, 0 }, "Windfury Totem" },
        { 324, CLASS_SHAMAN, HD_BOOK_DEFENSE, false, 40, 30, 15000, 25, HD_UP_DMG | HD_UP_CD | HD_UP_COST | HD_UP_TARGETS, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 7, 0 }, "Lightning Shield" },
        { 8017, CLASS_SHAMAN, HD_BOOK_DEFENSE, false, 41, 30, 15000, 100, HD_UP_POWER | HD_UP_CD | HD_UP_COST | HD_UP_TARGETS, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 8, 0 }, "Earth Shield" },
        { 21049, CLASS_SHAMAN, HD_BOOK_SUPPORT, false, 42, 30, 10000, 30, HD_UP_POWER | HD_UP_DUR | HD_UP_CD | HD_UP_COST, HD_AC_SHAMAN, 0, { 0, HD_HE_SHAMAN, 9, 0 }, "Bloodlust" },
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
