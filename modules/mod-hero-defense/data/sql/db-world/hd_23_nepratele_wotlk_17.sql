-- Hero Defense na WotLK: nepratele podle datadisku (changelog 17, backlog 21). Soubor jde spustit opakovane.
--
-- Vlny 1 az 10 zustavaji (Azeroth), vlny 11 az 19 jsou demoni z Outlandu a boss vlny 20 Fel Reaver, vlny 21 az 29
-- nemrtvi z Northrendu a boss vlny 30 Sindragosa. Meni se jen vzhled a jmena: zivoty, poskozeni, pocty, rychlosti
-- a vlastnosti vln (hd_wave, hd_wave_group) i mechaniky bossu (hd_boss_ability) maji stejna cisla jako driv.
--
-- Vzhledy jsou z CreatureDisplayInfo.dbc 3.3.5a a zadny z jejich modelu nepouziva jednotka hrace
-- (hd_20_jednotky.sql). DisplayScale je dopocitane z rozmeru modelu (CreatureModelData.dbc) na vysku v yardech
-- uvedenou v komentari (u pavouka a bosse vlny 30 na sirku). Kazdy vzhled ma radek v creature_model_info.

-- ---- nove sablony ---------------------------------------------------------------------------------
-- 90053 hlavni nepritel vln 26 a 29 (driv kentaur z vlny 11 a ogre z vlny 9), 90066 mladata bosse vlny 30
-- (driv draceta z vlny 27). Radky jsou kopie sablon 90046 a 90065 z hd_02_npc.sql.
DELETE FROM `creature_template` WHERE `entry` IN (90053, 90066);
INSERT INTO `creature_template`
    (`entry`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`,
     `speed_run`, `detection_range`, `rank`, `dmgschool`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`,
     `unit_class`, `unit_flags`, `family`, `type`, `lootid`, `pickpocketloot`, `skinloot`, `mingold`, `maxgold`,
     `AIName`, `MovementType`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`,
     `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(90053, 'Scourge Ghoul', 'Hero Defense', 0, 1, 1, 0, 14, 0, 1, 1, 18, 0, 0, 1, 2000, 2000, 1, 0, 0, 6, 0, 0, 0, 0, 0,
    '', 0, 1, 1, 1, 1, 0, 66, 'hd_enemy'),
(90066, 'Frostbrood Spawn', 'Hero Defense', 0, 1, 1, 0, 14, 0, 1.11111, 1, 18, 0, 0, 0.9, 2000, 2000, 8, 0, 0, 6,
    0, 0, 0, 0, 0, '', 0, 1, 1, 1, 1, 0, 66, 'hd_enemy');
DELETE FROM `creature_template_model` WHERE `CreatureID` IN (90053, 90066);
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(90053, 0, 24992, 1, 1),
(90066, 0, 27710, 1, 1);
DELETE FROM `creature_template_addon` WHERE `entry` IN (90053, 90066);
INSERT INTO `creature_template_addon` (`entry`, `visibilityDistanceType`) VALUES
(90053, 4),
(90066, 4);

-- ---- jmena, typ tvora a vzhled ------------------------------------------------------------------
-- typ: 3 demon, 6 nemrtvy, 9 stroj. family 0: zadny z novych tvoru neni zvire.
DROP TEMPORARY TABLE IF EXISTS `hd_tmp_enemy_look`;
CREATE TEMPORARY TABLE `hd_tmp_enemy_look` (`entry` INT UNSIGNED PRIMARY KEY, `name` VARCHAR(100),
    `type` TINYINT UNSIGNED, `display` INT UNSIGNED, `scale` FLOAT);
INSERT INTO `hd_tmp_enemy_look` VALUES
    (90031, 'Gan''arg', 3, 17457, 1.277),  -- vlna 11, vyska 2 yd
    (90032, 'Gan''arg Tinkerer', 3, 19189, 0.936),  -- vlna 11: lecitel, vyska 2.2 yd
    (90033, 'Felhound', 3, 20521, 0.289),  -- vlna 12, vyska 1.9 yd
    (90034, 'Voidwalker', 3, 17081, 0.921),  -- vlna 13, vyska 3 yd
    (90061, 'Voidwalker Assassin', 3, 18953, 0.553),  -- vlna 13: assassin, vyska 2.7 yd
    (90035, 'Doomguard', 3, 18169, 0.539),  -- vlna 14: miniboss, vyska 5 yd
    (90036, 'Wrathguard', 3, 18448, 0.398),  -- vlna 15, vyska 3.3 yd
    (90037, 'Eredar Warder', 3, 19359, 1.346),  -- vlna 15: stitonos, vyska 3.4 yd
    (90038, 'Imp', 3, 16888, 0.759),  -- vlna 16, vyska 1.5 yd
    (90039, 'Succubus', 3, 4162, 1.166),  -- vlna 17, vyska 2.4 yd
    (90062, 'Succubus Assassin', 3, 2737, 1.044),  -- vlna 17: assassin, vyska 2.15 yd
    (90040, 'Abyssal', 3, 22810, 0.504),  -- vlna 18: miniboss, vyska 4.4 yd
    (90041, 'Felguard', 3, 5048, 0.903),  -- vlna 19, vyska 3.3 yd
    (90042, 'Vargul', 6, 25240, 0.9),  -- vlna 21, vyska 3.7 yd
    (90043, 'Val''kyr', 6, 26725, 0.529),  -- vlny 21, 26, 29: lecitelka, vyska 3.4 yd
    (90044, 'Vargul Runecaster', 6, 25244, 0.899),  -- vlny 21, 29: stitonos, vyska 3.7 yd
    (90045, 'Geist', 6, 24590, 1.813),  -- vlny 22, 29, vyska 1.7 yd
    (90063, 'Geist Assassin', 6, 25287, 1.102),  -- vlny 22, 29: assassin, vyska 1.55 yd
    (90046, 'Bone Spider', 6, 26774, 0.501),  -- vlny 23, 29, sirka 3 yd
    (90047, 'Cold Wraith', 6, 26919, 0.879),  -- vlna 24: miniboss, vyska 4.2 yd
    (90048, 'Crypt Lord', 6, 23880, 0.901),  -- vlna 25, vyska 4.5 yd
    (90053, 'Scourge Ghoul', 6, 24992, 0.914),  -- vlny 26, 29 (nova sablona), vyska 2.1 yd
    (90049, 'Vargul Deathwaker', 6, 25245, 0.899),  -- vlna 26: stitonos, vyska 3.7 yd
    (90064, 'Geist Stalker', 6, 25285, 1.653),  -- vlna 26: assassin, vyska 1.55 yd
    (90050, 'Gargoyle', 6, 7854, 0.714),  -- vlna 27, vyska 2.3 yd
    (90065, 'Gargoyle Assassin', 6, 7534, 0.652),  -- vlna 27: assassin, vyska 2.1 yd
    (90051, 'San''layn Prince', 6, 25338, 1.297),  -- vlna 28: miniboss, vyska 4.6 yd
    (90052, 'Plague Colossus', 6, 31006, 0.474),  -- vlna 29: kolos, vyska 6.5 yd
    (90066, 'Frostbrood Spawn', 6, 27710, 0.373),  -- boss vlny 30: mladata (nova sablona), vyska 1.9 yd
    (90011, 'Fel Reaver', 9, 18671, 0.303),  -- boss vlny 20, vyska 13 yd
    (90012, 'Sindragosa', 6, 30362, 0.287);  -- boss vlny 30, sirka 24 yd
UPDATE `creature_template` `c` JOIN `hd_tmp_enemy_look` `l` ON `l`.`entry` = `c`.`entry`
SET `c`.`name` = `l`.`name`, `c`.`type` = `l`.`type`, `c`.`family` = 0;
-- Kazda z techto sablon ma jediny vzhled (radek Idx 0).
UPDATE `creature_template_model` `m` JOIN `hd_tmp_enemy_look` `l` ON `l`.`entry` = `m`.`CreatureID`
SET `m`.`CreatureDisplayID` = `l`.`display`, `m`.`DisplayScale` = `l`.`scale`, `m`.`Probability` = 1
WHERE `m`.`Idx` = 0;
DROP TEMPORARY TABLE IF EXISTS `hd_tmp_enemy_look`;

-- ---- zbrane v rukou ------------------------------------------------------------------------------
-- Modely, ktere zbran nemaji v sobe: predmety, ktere nosi stejna NPC v datech AzerothCore.
DELETE FROM `creature_equip_template`
WHERE `CreatureID` IN (90031, 90032, 90036, 90037, 90041, 90042, 90043, 90044, 90049, 90051);
INSERT INTO `creature_equip_template` (`CreatureID`, `ID`, `ItemID1`, `ItemID2`, `ItemID3`) VALUES
(90031, 1, 1903, 0, 0),  -- Gan'arg
(90032, 1, 13894, 0, 0),  -- Gan'arg Tinkerer
(90036, 1, 10613, 10613, 0),  -- Wrathguard
(90037, 1, 29362, 0, 0),  -- Eredar Warder
(90041, 1, 22199, 0, 0),  -- Felguard
(90042, 1, 3361, 0, 0),  -- Vargul
(90043, 1, 36505, 0, 0),  -- Val'kyr
(90044, 1, 40606, 0, 0),  -- Vargul Runecaster
(90049, 1, 40605, 0, 0),  -- Vargul Deathwaker
(90051, 1, 42161, 0, 0);  -- San'layn Prince

-- ---- vlny ----------------------------------------------------------------------------------------
UPDATE `hd_wave` SET `name` = 'Gan''argove + lecitele' WHERE `wave` = 11;
UPDATE `hd_wave` SET `name` = 'Pekelni psi (rychli)' WHERE `wave` = 12;
UPDATE `hd_wave` SET `name` = 'Voidwalkeri + assassini' WHERE `wave` = 13;
UPDATE `hd_wave` SET `name` = 'Doomguardi (minibossove, odolni magii)' WHERE `wave` = 14;
UPDATE `hd_wave` SET `name` = 'Wrathguardi + stitonosi' WHERE `wave` = 15;
UPDATE `hd_wave` SET `name` = 'Impove (hejno)' WHERE `wave` = 16;
UPDATE `hd_wave` SET `name` = 'Sukuby (regenerace) + assassini' WHERE `wave` = 17;
UPDATE `hd_wave` SET `name` = 'Abyssalove (minibossove, rozpad)' WHERE `wave` = 18;
UPDATE `hd_wave` SET `name` = 'Felguardi (zurivost)' WHERE `wave` = 19;
UPDATE `hd_wave` SET `name` = 'BOSS: Fel Reaver' WHERE `wave` = 20;
UPDATE `hd_wave` SET `name` = 'Vargulove + lecitelky + stitonosi' WHERE `wave` = 21;
UPDATE `hd_wave` SET `name` = 'Geistove (zurivost, rychli) + assassini' WHERE `wave` = 22;
UPDATE `hd_wave` SET `name` = 'Kosteni pavouci (rozpad)' WHERE `wave` = 23;
UPDATE `hd_wave` SET `name` = 'Mrazivi prizraci (minibossove, rozpad)' WHERE `wave` = 24;
UPDATE `hd_wave` SET `name` = 'Kryptovi lordi (brneni, pomali)' WHERE `wave` = 25;
UPDATE `hd_wave` SET `name` = 'Pohroma: kontrolni mix' WHERE `wave` = 26;
UPDATE `hd_wave` SET `name` = 'Gargoyly (hejno, rychle) + assassini' WHERE `wave` = 27;
UPDATE `hd_wave` SET `name` = 'San''layn (minibossove, brneni i odolnost)' WHERE `wave` = 28;
UPDATE `hd_wave` SET `name` = 'Vyber ze vseho + kolos' WHERE `wave` = 29;
UPDATE `hd_wave` SET `name` = 'BOSS: Sindragosa' WHERE `wave` = 30;
-- Vlny 26 a 29 braly hlavniho nepritele a cast skupin z vln 9 az 19: ted jsou cele z nemrtvych.
UPDATE `hd_wave` SET `creature_entry` = 90053 WHERE `wave` IN (26, 29);
DELETE FROM `hd_wave_group` WHERE `wave` IN (26, 29);
INSERT INTO `hd_wave_group` (`wave`, `creature_entry`, `count`, `trait`, `health_pct`, `damage_pct`, `speed_pct`) VALUES
(26, 90043, 2, 'healer', 100, 50, 100),
(26, 90049, 2, 'shield', 120, 80, 100),
(26, 90064, 2, 'assassin', 120, 150, 110),
(29, 90043, 2, 'healer', 100, 50, 100),
(29, 90044, 2, 'shield', 120, 80, 100),
(29, 90045, 3, 'enrage', 100, 100, 100),
(29, 90046, 3, 'split', 100, 100, 100),
(29, 90052, 1, 'elite', 400, 250, 80),
(29, 90063, 2, 'assassin,regen', 120, 150, 110);

-- ---- mechaniky bossu: jmena a mladata -------------------------------------------------------------
UPDATE `hd_boss_ability` SET `name` = 'Pekelna salva' WHERE `boss` = 90011 AND `ability` = 4;
UPDATE `hd_boss_ability` SET `name` = 'Pekelny plamen' WHERE `boss` = 90011 AND `ability` = 5;
UPDATE `hd_boss_ability` SET `name` = 'Pekelne miny' WHERE `boss` = 90011 AND `ability` = 6;
UPDATE `hd_boss_ability` SET `name` = 'Mrazivy dech' WHERE `boss` = 90012 AND `ability` = 8;
UPDATE `hd_boss_ability` SET `name` = 'Mladata' WHERE `boss` = 90012 AND `ability` = 10;
UPDATE `hd_boss_ability` SET `entry` = 90066 WHERE `boss` = 90012 AND `ability` = 10;
