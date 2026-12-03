-- Hero Defense na WotLK: strelci, oslabovaci a schopnosti minibossu (changelog 25, backlog 75). Soubor jde
-- spustit opakovane.
--
-- Nove vlastnosti nepratel (hd_defs.h, HdEnemyTrait):
--   ranged  strelec: strili na 18 yd, k cili bliz nejde (ikona luku)
--   weaken  oslabovac: jednotky hracu do 30 yd davaji o 30 % mene poskozeni (ikona Cripple)
--   stun    plosne omraceni kolem sebe: varovny kruh, pak 1 s omraceni jednotek a hrdiny v nem, jednou za 10 s
--   blast   plosny vybuch kolem sebe: varovny kruh, pak 60 % rany kazdemu v nem, jednou za 8 s
--
-- Vzhledy novych nepratel uz hra pouziva (gnoll, sukuba, mrazivy prizrak) a luk nosi Sentinel hracu:
-- zmenseny klient (tools/klient) se kvuli nim nemeni.

ALTER TABLE `hd_wave` MODIFY `trait`
    set('assassin','healer','shield','split','regen','enrage','elite','ranged','weaken','stun','blast')
    NOT NULL DEFAULT '';
ALTER TABLE `hd_wave_group` MODIFY `trait`
    set('assassin','healer','shield','split','regen','enrage','elite','ranged','weaken','stun','blast')
    NOT NULL DEFAULT '';

-- Strela strelce: kouzlo, ze ktereho klient bere jen vizual (bez radku SpellMissile, jako strely
-- jednotek v hd_20_jednotky.sql). Strelec bez radku strili sip (HD_SPELL_ENEMY_SHOT).
CREATE TABLE IF NOT EXISTS `hd_enemy_shot` (
  `creature_entry` int(10) unsigned NOT NULL,
  `spell` int(10) unsigned NOT NULL,
  PRIMARY KEY (`creature_entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb3 COLLATE=utf8mb3_general_ci;
DELETE FROM `hd_enemy_shot` WHERE `creature_entry` IN (90038, 90050);
INSERT INTO `hd_enemy_shot` (`creature_entry`, `spell`) VALUES
(90038, 3110),   -- Imp: Firebolt
(90050, 31664);  -- Gargoyle: Gargoyle Strike

-- ---- nove sablony ---------------------------------------------------------------------------------
-- 90067 strelec vlny 6, 90068 oslabovacka vln demonu (12, 19), 90069 oslabovac vln nemrtvych (23, 25).
-- Radky jsou kopie sablon 90024, 90039 a 90047.
DELETE FROM `creature_template` WHERE `entry` IN (90067, 90068, 90069);
INSERT INTO `creature_template`
    (`entry`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`,
     `speed_run`, `detection_range`, `rank`, `dmgschool`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`,
     `unit_class`, `unit_flags`, `family`, `type`, `lootid`, `pickpocketloot`, `skinloot`, `mingold`, `maxgold`,
     `AIName`, `MovementType`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`,
     `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(90067, 'Gnoll Hunter', 'Hero Defense', 0, 1, 1, 0, 14, 0, 1.2, 1, 18, 0, 0, 1, 2000, 2000, 1, 0, 0, 7, 0, 0, 0, 0, 0,
    '', 0, 1, 1, 1, 1, 0, 66, 'hd_enemy'),
(90068, 'Succubus Temptress', 'Hero Defense', 0, 1, 1, 0, 14, 0, 1, 1, 18, 0, 0, 1, 2000, 2000, 1, 0, 0, 3, 0, 0,
    0, 0, 0, '', 0, 1, 1, 1, 1, 0, 66, 'hd_enemy'),
(90069, 'Wailing Wraith', 'Hero Defense', 0, 1, 1, 0, 14, 0, 1, 1, 18, 0, 2, 1, 2000, 2000, 1, 0, 0, 6, 0, 0, 0, 0,
    0, '', 0, 1.15, 1, 1, 1, 0, 66, 'hd_enemy');
-- Prizrak oslabovac je mensi nez miniboss vlny 24 se stejnym modelem (vyska asi 2,3 yd misto 3,3).
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (90067, 90068, 90069);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(90067, 0, 175, 0.95, 1),
(90068, 0, 4162, 1.166, 1),
(90069, 0, 26919, 0.615, 1);
DELETE FROM `creature_template_addon` WHERE `entry` IN (90067, 90068, 90069);
INSERT INTO `creature_template_addon` (`entry`, `visibilityDistanceType`) VALUES
(90067, 4),
(90068, 4),
(90069, 4);
-- Luk v ruce ("Monster - Bow, Short").
DELETE FROM `creature_equip_template` WHERE `CreatureID` = 90067;
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`) VALUES
(90067, 1, 2550, 0, 0);

-- ---- vlny -----------------------------------------------------------------------------------------
-- Strelci: lovci u gnollu (vlna 6), cele vlny impu (16) a gargoyl (27). Strelci bijou vsichni naraz, ne
-- jen ti, kteri se k jednotce vejdou: hejna proto davaji ranou o ctvrtinu mene (15 -> 11, 33 -> 25).
-- Assassini u gargoyl maji ranu jako driv (150 % z 33 = 200 % z 25).
UPDATE `hd_wave` SET `name` = 'Gnollove + lovci a assassini' WHERE `wave` = 6;
UPDATE `hd_wave` SET `name` = 'Impove (hejno, strili)', `trait` = 'ranged', `damage` = 11 WHERE `wave` = 16;
UPDATE `hd_wave` SET `name` = 'Gargoyly (hejno, strili) + assassini', `trait` = 'ranged', `damage` = 25
WHERE `wave` = 27;
UPDATE `hd_wave_group` SET `damage_pct` = 200 WHERE `wave` = 27 AND `creature_entry` = 90065;

-- Oslabovaci: po dvou ve vlnach 12, 19, 23 a 25.
UPDATE `hd_wave` SET `name` = 'Pekelni psi (rychli) + oslabovacky' WHERE `wave` = 12;
UPDATE `hd_wave` SET `name` = 'Felguardi (zurivost) + oslabovacky' WHERE `wave` = 19;
UPDATE `hd_wave` SET `name` = 'Kosteni pavouci (rozpad) + oslabovaci' WHERE `wave` = 23;
UPDATE `hd_wave` SET `name` = 'Kryptovi lordi (brneni, pomali) + oslabovaci' WHERE `wave` = 25;

DELETE FROM `hd_wave_group` WHERE `creature_entry` IN (90067, 90068, 90069);
INSERT INTO `hd_wave_group` (`wave`, `creature_entry`, `count`, `trait`, `health_pct`, `damage_pct`, `speed_pct`) VALUES
(6, 90067, 4, 'ranged', 80, 100, 100),
(12, 90068, 2, 'weaken', 120, 50, 100),
(19, 90068, 2, 'weaken', 120, 50, 100),
(23, 90069, 2, 'weaken', 120, 50, 100),
(25, 90069, 2, 'weaken', 120, 50, 100);

-- Minibossove: Doomguardi a San'layn omracuji, Abyssalove a Mrazivi prizraci vybuchuji, kolos vlny 29
-- umi oboji. Mensi kusy po rozpadu (vlny 18 a 24) uz ne.
UPDATE `hd_wave` SET `name` = 'Doomguardi (minibossove, odolni magii, omracuji)', `trait` = 'elite,stun'
WHERE `wave` = 14;
UPDATE `hd_wave` SET `name` = 'Abyssalove (minibossove, rozpad, vybuchy)', `trait` = 'split,elite,blast'
WHERE `wave` = 18;
UPDATE `hd_wave` SET `name` = 'Mrazivi prizraci (minibossove, rozpad, vybuchy)', `trait` = 'split,elite,blast'
WHERE `wave` = 24;
UPDATE `hd_wave` SET `name` = 'San''layn (minibossove, brneni, omracuji)', `trait` = 'elite,stun' WHERE `wave` = 28;
UPDATE `hd_wave_group` SET `trait` = 'elite,stun,blast' WHERE `wave` = 29 AND `creature_entry` = 90052;
