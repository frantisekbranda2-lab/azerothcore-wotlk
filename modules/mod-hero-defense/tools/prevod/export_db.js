// Prevod dat Hero Defense z databaze vmangos (WoW 1.12, MariaDB) do SQL pro AzerothCore.
//
//   node export_db.js
//
// Cte jen (mysqldump) z databazi `mangos` a `characters` verze 1.12 a zapise soubory do
// ../../data/sql/db-world/ a ../../data/sql/db-characters/. Kazdy soubor jde spustit opakovane.
// Je to jednorazovy prevod stavu k changelogu 124; po nem jsou zdrojem pravdy uz tyto soubory.
const fs = require('fs');
const path = require('path');
const { execFileSync } = require('child_process');

const DUMP = 'C:/Program Files/MariaDB 12.3/bin/mysqldump.exe';
const OUT_WORLD = path.join(__dirname, '..', '..', 'data', 'sql', 'db-world');
const OUT_CHARS = path.join(__dirname, '..', '..', 'data', 'sql', 'db-characters');
fs.mkdirSync(OUT_WORLD, { recursive: true });
fs.mkdirSync(OUT_CHARS, { recursive: true });

function dump(db, args) {
    return execFileSync(DUMP, ['-umangos', '-pmangos', '--skip-comments', '--skip-add-locks', '--skip-lock-tables',
        '--skip-disable-keys', '--skip-set-charset', '--skip-tz-utc', '--default-character-set=utf8mb4', ...args, db],
        { maxBuffer: 512 * 1024 * 1024, encoding: 'utf8' });
}

// Radky tabulky jako pole objektu { sloupec: hodnota } (hodnota: cislo jako text, text, nebo null).
function tableRows(db, table, where) {
    const out = execFileSync(DUMP, ['-umangos', '-pmangos', '--skip-comments', '--skip-add-locks', '--skip-lock-tables',
        '--skip-disable-keys', '--skip-set-charset', '--skip-tz-utc', '--default-character-set=utf8mb4',
        '--no-create-info', '--complete-insert', '--skip-extended-insert', '--where=' + where, db, table],
        { maxBuffer: 512 * 1024 * 1024, encoding: 'utf8' });
    return parseInserts(out);
}
function parseInserts(sql) {
    const result = [];
    const re = /INSERT INTO `\w+` \(([^)]*)\) VALUES \(/g;
    let m;
    while ((m = re.exec(sql))) {
        const cols = m[1].split(',').map(c => c.trim().replace(/`/g, ''));
        const vals = [];
        let i = re.lastIndex;
        for (;;) {
            let v;
            if (sql[i] === "'") {
                let s = '';
                i++;
                for (;;) {
                    const c = sql[i];
                    if (c === '\\') { const n = sql[i + 1]; s += n === 'n' ? '\n' : n === 'r' ? '\r' : n === 't' ? '\t' : n === '0' ? '\0' : n; i += 2; }
                    else if (c === "'" && sql[i + 1] === "'") { s += "'"; i += 2; }
                    else if (c === "'") { i++; break; }
                    else { s += c; i++; }
                }
                v = { text: s };
            } else {
                let j = i;
                while (sql[j] !== ',' && sql[j] !== ')') j++;
                const raw = sql.slice(i, j);
                v = raw === 'NULL' ? null : raw;
                i = j;
            }
            vals.push(v);
            if (sql[i] === ',') { i++; continue; }
            break;                                      // ')'
        }
        const row = {};
        cols.forEach((c, k) => { row[c] = vals[k] === null ? null : (typeof vals[k] === 'object' ? vals[k].text : vals[k]); });
        row.__text = new Set(cols.filter((c, k) => vals[k] !== null && typeof vals[k] === 'object'));
        result.push(row);
        re.lastIndex = i;
    }
    return result;
}
const num = (v) => (v === null || v === undefined || v === '') ? 0 : Number(v);
const q = (s) => "'" + String(s === null || s === undefined ? '' : s).replace(/\\/g, '\\\\').replace(/'/g, "\\'") + "'";
function insert(table, obj) {
    const cols = Object.keys(obj);
    return `INSERT INTO \`${table}\` (${cols.map(c => '`' + c + '`').join(', ')}) VALUES (${cols.map(c => obj[c]).join(', ')});`;
}
function write(dir, name, header, lines) {
    const text = header.map(h => '-- ' + h).join('\n') + '\n\n' + lines.join('\n') + '\n';
    fs.writeFileSync(path.join(dir, name), text);
    console.log(`${name}: ${lines.length} radku`);
}

// ---- 1. tabulky hry hd_* (beze zmeny) ------------------------------------------------------
{
    const tables = ['hd_affix', 'hd_boss_ability', 'hd_config', 'hd_hero_create_spells', 'hd_income', 'hd_item', 'hd_talent',
        'hd_talent_tree', 'hd_tower', 'hd_tower_ability', 'hd_unit_role', 'hd_unit_stats', 'hd_wave', 'hd_wave_group'];
    const sql = execFileSync(DUMP, ['-umangos', '-pmangos', '--skip-comments', '--skip-add-locks', '--skip-lock-tables', '--skip-disable-keys',
        '--skip-set-charset', '--skip-tz-utc', '--default-character-set=utf8mb4', '--add-drop-table', '--skip-extended-insert',
        '--complete-insert', 'mangos', ...tables], { maxBuffer: 512 * 1024 * 1024, encoding: 'utf8' });
    const lines = sql.split(/\r?\n/).filter(l => l.trim() && !/^\/\*M?!/.test(l) && !/^SET /.test(l));
    write(OUT_WORLD, 'hd_01_tabulky_hry.sql', [
        'Hero Defense: tabulky hry (vlny, nastaveni, jednotky, talenty, itemy), prevzate beze zmeny z verze 1.12.',
        'Vznik: tools/prevod/export_db.js ze stavu k changelogu 124; zmeny 125 az 127 jsou v hd_09_zmeny_125_127.sql.'], lines);
}
{
    const sql = execFileSync(DUMP, ['-umangos', '-pmangos', '--skip-comments', '--skip-add-locks', '--skip-lock-tables', '--skip-disable-keys',
        '--skip-set-charset', '--skip-tz-utc', '--default-character-set=utf8mb4', '--no-data', 'characters',
        'hd_game', 'hd_game_player', 'hd_balance_wave'], { maxBuffer: 64 * 1024 * 1024, encoding: 'utf8' });
    const lines = sql.replace(/DROP TABLE IF EXISTS `(\w+)`;\s*/g, '').replace(/CREATE TABLE `/g, 'CREATE TABLE IF NOT EXISTS `')
        .split(/\r?\n/).filter(l => l.trim() && !/^\/\*M?!/.test(l) && !/^SET /.test(l));
    write(OUT_CHARS, 'hd_01_vysledky_her.sql', [
        'Hero Defense: vysledky her a zebricek (databaze postav). Jen struktura, vysledky z verze 1.12 se neprenaseji.'], lines);
}

// ---- 2. NPC ------------------------------------------------------------------------------
{
    const tpl = tableRows('mangos', 'creature_template', 'entry BETWEEN 90000 AND 90999 ORDER BY entry, patch DESC');
    const equip = new Map(tableRows('mangos', 'creature_equip_template', 'entry BETWEEN 90000 AND 99999').map(r => [num(r.entry), r]));
    const seen = new Set();
    const out = [];
    out.push('DELETE FROM `creature_template` WHERE `entry` BETWEEN 90000 AND 90999;');
    out.push('DELETE FROM `creature_template_model` WHERE `CreatureID` BETWEEN 90000 AND 90999;');
    out.push('DELETE FROM `creature_template_addon` WHERE `entry` BETWEEN 90000 AND 90999;');
    out.push('DELETE FROM `creature_equip_template` WHERE `CreatureID` BETWEEN 90000 AND 90999;');
    // npc_flags 1.12 -> 3.3.5a
    const NPC_FLAGS = [[1, 0x1], [2, 0x2], [4, 0x80], [8, 0x2000], [16, 0x10], [32, 0x4000], [64, 0x8000], [128, 0x10000],
        [256, 0x20000], [512, 0x40000], [1024, 0x80000], [2048, 0x100000], [4096, 0x200000], [8192, 0x400000], [16384, 0x1000]];
    let immune = 0, inhabit = 0;
    for (const r of tpl) {
        const entry = num(r.entry);
        if (seen.has(entry)) continue;          // jen nejnovejsi patch
        seen.add(entry);
        const st1 = num(r.static_flags1);
        const fx = num(r.flags_extra);
        let flagsExtra = (fx & 0x2) | (fx & 0x80);              // nikoho nenapada, neviditelny spoustec
        if (st1 & 0x2) flagsExtra |= 0x40;                      // zadne XP z jadra (XP dava hra)
        let unitFlags = 0;
        if (st1 & 0x200) unitFlags |= 0x02000000;               // neda se oznacit
        let npcflag = 0;
        for (const [from, to] of NPC_FLAGS) if (num(r.npc_flags) & from) npcflag |= to;
        if (num(r.mechanic_immune_mask)) immune++;
        if (num(r.inhabit_type) !== 3) inhabit++;
        const ai = r.ai_name === 'NullAI' ? 'NullCreatureAI' : (r.ai_name === 'EventAI' ? '' : r.ai_name);
        out.push(insert('creature_template', {
            entry, name: q(r.name), subname: q(r.subname), gossip_menu_id: num(r.gossip_menu_id),
            minlevel: num(r.level_min), maxlevel: num(r.level_max), exp: 0, faction: num(r.faction), npcflag,
            speed_walk: num(r.speed_walk), speed_run: num(r.speed_run), detection_range: num(r.detection_range) || 20,
            rank: num(r.rank), dmgschool: num(r.damage_school), DamageModifier: num(r.damage_multiplier) || 1,
            BaseAttackTime: num(r.base_attack_time) || 2000, RangeAttackTime: num(r.ranged_attack_time) || 2000,
            unit_class: num(r.unit_class) || 1, unit_flags: unitFlags, family: num(r.pet_family), type: num(r.type),
            lootid: 0, pickpocketloot: 0, skinloot: 0, mingold: 0, maxgold: 0, AIName: q(ai),
            MovementType: num(r.movement_type), HealthModifier: num(r.health_multiplier) || 1,
            ManaModifier: num(r.mana_multiplier) || 1, ArmorModifier: num(r.armor_multiplier) || 1,
            ExperienceModifier: num(r.xp_multiplier) || 1, RegenHealth: (st1 & 0x400) ? 0 : 1,
            flags_extra: flagsExtra, ScriptName: q(r.script_name),
        }));
        let idx = 0;
        for (let i = 1; i <= 4; i++) {
            const display = num(r['display_id' + i]);
            if (!display) continue;
            out.push(insert('creature_template_model', {
                CreatureID: entry, Idx: idx++, CreatureDisplayID: display,
                DisplayScale: num(r['display_scale' + i]) || 1, Probability: num(r['display_probability' + i]) || 1,
            }));
        }
        // 1.12 "je videt na velkou dalku" (400 yd) -> visibilityDistanceType 4 (Gigantic)
        if (fx & 0x100)
            out.push(insert('creature_template_addon', { entry, visibilityDistanceType: 4 }));
        const eq = equip.get(num(r.equipment_id));
        if (num(r.equipment_id) && eq)
            out.push(insert('creature_equip_template', { CreatureID: entry, ID: 1, ItemID1: num(eq.item1), ItemID2: num(eq.item2), ItemID3: num(eq.item3) }));
    }
    write(OUT_WORLD, 'hd_02_npc.sql', [
        'Hero Defense: sablony NPC 90000 az 90999 (hrad, nepratele, jednotky hracu, pomocna NPC), jejich modely a zbrane.',
        'Vznik: tools/prevod/export_db.js z creature_template verze 1.12 (changelog 124).',
        'Rozdily proti 1.12: modely jsou v creature_template_model, zbrane v creature_equip_template podle cisla NPC,',
        '"je videt na velkou dalku" je visibilityDistanceType 4, "bez regenerace" RegenHealth 0, "bez XP" flags_extra 64.',
        `Neprevedeno: imunity vuci mechanikam (${immune} sablon), zpusob pohybu inhabit_type (${inhabit} sablon).`], out);
    console.log(`  sablon NPC: ${seen.size}`);
}

// ---- 3. predmety ---------------------------------------------------------------------------
{
    const items = tableRows('mangos', 'item_template', 'entry BETWEEN 90000 AND 99999 ORDER BY entry, patch DESC');
    const seen = new Set();
    const out = ['DELETE FROM `item_template` WHERE `entry` BETWEEN 90000 AND 99999;'];
    for (const r of items) {
        const entry = num(r.entry);
        if (seen.has(entry)) continue;
        seen.add(entry);
        const o = {
            entry, class: num(r.class), subclass: num(r.subclass), name: q(r.name), displayid: num(r.display_id),
            Quality: num(r.quality), Flags: num(r.flags), BuyCount: num(r.buy_count) || 1, BuyPrice: num(r.buy_price),
            SellPrice: num(r.sell_price), InventoryType: num(r.inventory_type),
            AllowableClass: num(r.allowable_class), AllowableRace: num(r.allowable_race), ItemLevel: num(r.item_level),
            RequiredLevel: num(r.required_level), RequiredSkill: num(r.required_skill), RequiredSkillRank: num(r.required_skill_rank),
            maxcount: num(r.max_count), stackable: num(r.stackable) || 1, ContainerSlots: num(r.container_slots),
        };
        for (let i = 1; i <= 10; i++) {
            o['stat_type' + i] = num(r['stat_type' + i]);
            o['stat_value' + i] = num(r['stat_value' + i]);
        }
        for (let i = 1; i <= 2; i++) {
            o['dmg_min' + i] = num(r['dmg_min' + i]);
            o['dmg_max' + i] = num(r['dmg_max' + i]);
            o['dmg_type' + i] = num(r['dmg_type' + i]);
        }
        Object.assign(o, {
            armor: num(r.armor), holy_res: num(r.holy_res), fire_res: num(r.fire_res), nature_res: num(r.nature_res),
            frost_res: num(r.frost_res), shadow_res: num(r.shadow_res), arcane_res: num(r.arcane_res),
            delay: num(r.delay), ammo_type: num(r.ammo_type), RangedModRange: num(r.range_mod),
        });
        for (let i = 1; i <= 5; i++) {
            o['spellid_' + i] = num(r['spellid_' + i]);
            o['spelltrigger_' + i] = num(r['spelltrigger_' + i]);
            o['spellcharges_' + i] = num(r['spellcharges_' + i]);
            o['spellppmRate_' + i] = num(r['spellppmrate_' + i]);
            o['spellcooldown_' + i] = num(r['spellcooldown_' + i]);
            o['spellcategory_' + i] = num(r['spellcategory_' + i]);
            o['spellcategorycooldown_' + i] = num(r['spellcategorycooldown_' + i]);
        }
        Object.assign(o, {
            bonding: num(r.bonding), description: q(r.description), PageText: num(r.page_text), LanguageID: num(r.page_language),
            PageMaterial: num(r.page_material), startquest: num(r.start_quest), lockid: num(r.lock_id), Material: num(r.material),
            sheath: num(r.sheath), RandomProperty: num(r.random_property), block: num(r.block), itemset: num(r.set_id),
            MaxDurability: num(r.max_durability), area: num(r.area_bound), Map: num(r.map_bound), BagFamily: 0,
            DisenchantID: num(r.disenchant_id), FoodType: num(r.food_type), minMoneyLoot: num(r.min_money_loot),
            maxMoneyLoot: num(r.max_money_loot), duration: num(r.duration),
        });
        out.push(insert('item_template', o));
    }
    write(OUT_WORLD, 'hd_03_predmety.sql', [
        'Hero Defense: sablony predmetu 90000 az 99999 (vybava hrdinu, knizky, zetony, startovni zbrane).',
        'Vznik: tools/prevod/export_db.js z item_template verze 1.12 (changelog 124).',
        'Rozdily proti 1.12: poskozeni jen 2 druhy (3.3.5a vic nema).'], out);
    console.log(`  predmetu: ${seen.size}`);
}

// ---- 4. objekty --------------------------------------------------------------------------
{
    const gos = tableRows('mangos', 'gameobject_template', 'entry BETWEEN 90000 AND 90999 ORDER BY entry, patch DESC');
    const seen = new Set();
    const out = ['DELETE FROM `gameobject_template` WHERE `entry` BETWEEN 90000 AND 90999;',
        'DELETE FROM `gameobject_template_addon` WHERE `entry` BETWEEN 90000 AND 90999;'];
    for (const r of gos) {
        const entry = num(r.entry);
        if (seen.has(entry)) continue;
        seen.add(entry);
        const o = { entry, type: num(r.type), displayId: num(r.displayId), name: q(r.name), size: num(r.size) || 1 };
        for (let i = 0; i <= 23; i++) o['Data' + i] = num(r['data' + i]);
        o.ScriptName = q(r.script_name);
        out.push(insert('gameobject_template', o));
        out.push(insert('gameobject_template_addon', { entry, faction: num(r.faction), flags: num(r.flags), mingold: num(r.mingold), maxgold: num(r.maxgold) }));
    }
    const loot = tableRows('mangos', 'gameobject_loot_template', 'entry BETWEEN 90000 AND 90999');
    out.push('DELETE FROM `gameobject_loot_template` WHERE `Entry` BETWEEN 90000 AND 90999;');
    for (const r of loot)
        out.push(insert('gameobject_loot_template', {
            Entry: num(r.entry), Item: num(r.item), Reference: 0, Chance: Math.abs(num(r.ChanceOrQuestChance)),
            QuestRequired: num(r.ChanceOrQuestChance) < 0 ? 1 : 0, LootMode: 1, GroupId: num(r.groupid),
            MinCount: Math.abs(num(r.mincountOrRef)) || 1, MaxCount: num(r.maxcount) || 1, Comment: q('Hero Defense'),
        }));
    write(OUT_WORLD, 'hd_04_objekty.sql', [
        'Hero Defense: sablony objektu 90000 az 90999 (truhla po vlne a dalsi) a jejich korist.',
        'Vznik: tools/prevod/export_db.js z gameobject_template verze 1.12 (changelog 124).'], out);
    console.log(`  objektu: ${seen.size}, radku koristi: ${loot.length}`);
}

// ---- 5. hrad ve svete --------------------------------------------------------------------
{
    const out = [
        '-- Hrad stoji na miste, pro ktere je postaveny teren v klientu (hd_defs.h: HD_CASTLE_*).',
        'DELETE FROM `creature` WHERE `id` = 90000;',
        "INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `Comment`) VALUES (9000000, 90000, 1, 1, 1, -6180, -3710, -58.75, 4.7124, 30, 0, 0, 'Hero Defense: hrad');",
    ];
    write(OUT_WORLD, 'hd_05_hrad.sql', ['Hero Defense: hrad ve svete (mapa 1, Shimmering Flats).'], out);
}
