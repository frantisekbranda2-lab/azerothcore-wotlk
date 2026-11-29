-- Hero Defense: itemy (HERO_DEFENSE_ITEMS.md verze 1.12). VYGENEROVANO: node tools/data/gen_items.js, needitovat rucne.
-- Svetova databaze AzerothCore; server soubor nahraje sam pri startu. Jde spustit opakovane.
--
-- Sablony 91000 az 91399: kusy podle slotu, urovne (tier 1 az 3) a rarity (Uncommon, Rare, Epic),
-- trinkety (Opotrebovany / Zarivy / Prastary), legendary (3 urovne). Bez vazby (jdou tradnout), bez
-- pozadavku na level, bez statu a kouzel ze zdroje: modifikatory dava server kazdemu kusu zvlast
-- (enchanty instance itemu, hd_items.cpp). Brneni Cloth (nosi vsechny classy), stit jen Melee.
--
-- hd_item: co ktera sablona je (server losuje drop podle slotu, urovne a rarity).
-- hd_affix: rozsahy modifikatoru pro tier 1 (tier 2 a 3 nasobi server).

DELETE FROM `item_template` WHERE `entry` BETWEEN 91000 AND 91399;
DROP TEMPORARY TABLE IF EXISTS `hd_tmp_item`;
CREATE TEMPORARY TABLE `hd_tmp_item` LIKE `item_template`;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2275;
UPDATE `hd_tmp_item` SET `entry` = 91000, `name` = 'Kozena kapuce', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `subclass` = 1, `armor` = 30 WHERE `entry` = 2275;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2275;
UPDATE `hd_tmp_item` SET `entry` = 91001, `name` = 'Kozena kapuce', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 35 WHERE `entry` = 2275;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2275;
UPDATE `hd_tmp_item` SET `entry` = 91002, `name` = 'Kozena kapuce', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 39 WHERE `entry` = 2275;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 9394;
UPDATE `hd_tmp_item` SET `entry` = 91003, `name` = 'Krouzkova prilba', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `subclass` = 1, `armor` = 70 WHERE `entry` = 9394;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 9394;
UPDATE `hd_tmp_item` SET `entry` = 91004, `name` = 'Krouzkova prilba', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 81 WHERE `entry` = 9394;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 9394;
UPDATE `hd_tmp_item` SET `entry` = 91005, `name` = 'Krouzkova prilba', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 91 WHERE `entry` = 9394;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11729;
UPDATE `hd_tmp_item` SET `entry` = 91006, `name` = 'Platova helma', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 110 WHERE `entry` = 11729;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11729;
UPDATE `hd_tmp_item` SET `entry` = 91007, `name` = 'Platova helma', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 126 WHERE `entry` = 11729;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11729;
UPDATE `hd_tmp_item` SET `entry` = 91008, `name` = 'Platova helma', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `subclass` = 1, `armor` = 143 WHERE `entry` = 11729;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2041;
UPDATE `hd_tmp_item` SET `entry` = 91009, `name` = 'Kozena vesta', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `subclass` = 1, `armor` = 45 WHERE `entry` = 2041;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2041;
UPDATE `hd_tmp_item` SET `entry` = 91010, `name` = 'Kozena vesta', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 52 WHERE `entry` = 2041;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2041;
UPDATE `hd_tmp_item` SET `entry` = 91011, `name` = 'Kozena vesta', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 59 WHERE `entry` = 2041;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 3844;
UPDATE `hd_tmp_item` SET `entry` = 91012, `name` = 'Krouzkova kosile', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `subclass` = 1, `armor` = 100 WHERE `entry` = 3844;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 3844;
UPDATE `hd_tmp_item` SET `entry` = 91013, `name` = 'Krouzkova kosile', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 115 WHERE `entry` = 3844;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 3844;
UPDATE `hd_tmp_item` SET `entry` = 91014, `name` = 'Krouzkova kosile', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 130 WHERE `entry` = 3844;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11604;
UPDATE `hd_tmp_item` SET `entry` = 91015, `name` = 'Platovy kyrys', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 160 WHERE `entry` = 11604;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11604;
UPDATE `hd_tmp_item` SET `entry` = 91016, `name` = 'Platovy kyrys', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 184 WHERE `entry` = 11604;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11604;
UPDATE `hd_tmp_item` SET `entry` = 91017, `name` = 'Platovy kyrys', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `subclass` = 1, `armor` = 208 WHERE `entry` = 11604;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6087;
UPDATE `hd_tmp_item` SET `entry` = 91018, `name` = 'Kozene kalhoty', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `subclass` = 1, `armor` = 40 WHERE `entry` = 6087;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6087;
UPDATE `hd_tmp_item` SET `entry` = 91019, `name` = 'Kozene kalhoty', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 46 WHERE `entry` = 6087;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6087;
UPDATE `hd_tmp_item` SET `entry` = 91020, `name` = 'Kozene kalhoty', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 52 WHERE `entry` = 6087;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7760;
UPDATE `hd_tmp_item` SET `entry` = 91021, `name` = 'Krouzkove nohavice', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `subclass` = 1, `armor` = 90 WHERE `entry` = 7760;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7760;
UPDATE `hd_tmp_item` SET `entry` = 91022, `name` = 'Krouzkove nohavice', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 103 WHERE `entry` = 7760;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7760;
UPDATE `hd_tmp_item` SET `entry` = 91023, `name` = 'Krouzkove nohavice', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 117 WHERE `entry` = 7760;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11927;
UPDATE `hd_tmp_item` SET `entry` = 91024, `name` = 'Platove nohavice', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 140 WHERE `entry` = 11927;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11927;
UPDATE `hd_tmp_item` SET `entry` = 91025, `name` = 'Platove nohavice', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 161 WHERE `entry` = 11927;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11927;
UPDATE `hd_tmp_item` SET `entry` = 91026, `name` = 'Platove nohavice', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `subclass` = 1, `armor` = 182 WHERE `entry` = 11927;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1121;
UPDATE `hd_tmp_item` SET `entry` = 91027, `name` = 'Kozene boty', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `subclass` = 1, `armor` = 25 WHERE `entry` = 1121;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1121;
UPDATE `hd_tmp_item` SET `entry` = 91028, `name` = 'Kozene boty', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 29 WHERE `entry` = 1121;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1121;
UPDATE `hd_tmp_item` SET `entry` = 91029, `name` = 'Kozene boty', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 33 WHERE `entry` = 1121;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2276;
UPDATE `hd_tmp_item` SET `entry` = 91030, `name` = 'Krouzkove boty', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `subclass` = 1, `armor` = 60 WHERE `entry` = 2276;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2276;
UPDATE `hd_tmp_item` SET `entry` = 91031, `name` = 'Krouzkove boty', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `subclass` = 1, `armor` = 69 WHERE `entry` = 2276;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2276;
UPDATE `hd_tmp_item` SET `entry` = 91032, `name` = 'Krouzkove boty', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 78 WHERE `entry` = 2276;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12555;
UPDATE `hd_tmp_item` SET `entry` = 91033, `name` = 'Platove boty', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `subclass` = 1, `armor` = 100 WHERE `entry` = 12555;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12555;
UPDATE `hd_tmp_item` SET `entry` = 91034, `name` = 'Platove boty', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `subclass` = 1, `armor` = 115 WHERE `entry` = 12555;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12555;
UPDATE `hd_tmp_item` SET `entry` = 91035, `name` = 'Platove boty', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `subclass` = 1, `armor` = 130 WHERE `entry` = 12555;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12997;
UPDATE `hd_tmp_item` SET `entry` = 91036, `name` = 'Dreveny stit', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `armor` = 120, `block` = 8 WHERE `entry` = 12997;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12997;
UPDATE `hd_tmp_item` SET `entry` = 91037, `name` = 'Dreveny stit', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `armor` = 138, `block` = 9 WHERE `entry` = 12997;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12997;
UPDATE `hd_tmp_item` SET `entry` = 91038, `name` = 'Dreveny stit', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `armor` = 156, `block` = 10 WHERE `entry` = 12997;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7726;
UPDATE `hd_tmp_item` SET `entry` = 91039, `name` = 'Zelezny stit', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `armor` = 250, `block` = 16 WHERE `entry` = 7726;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7726;
UPDATE `hd_tmp_item` SET `entry` = 91040, `name` = 'Zelezny stit', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `armor` = 288, `block` = 18 WHERE `entry` = 7726;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7726;
UPDATE `hd_tmp_item` SET `entry` = 91041, `name` = 'Zelezny stit', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `armor` = 325, `block` = 21 WHERE `entry` = 7726;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12602;
UPDATE `hd_tmp_item` SET `entry` = 91042, `name` = 'Mithrilovy stit', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `armor` = 400, `block` = 28 WHERE `entry` = 12602;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12602;
UPDATE `hd_tmp_item` SET `entry` = 91043, `name` = 'Mithrilovy stit', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `armor` = 460, `block` = 32 WHERE `entry` = 12602;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12602;
UPDATE `hd_tmp_item` SET `entry` = 91044, `name` = 'Mithrilovy stit', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `armor` = 520, `block` = 36 WHERE `entry` = 12602;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1491;
UPDATE `hd_tmp_item` SET `entry` = 91045, `name` = 'Medeny prsten', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000 WHERE `entry` = 1491;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1491;
UPDATE `hd_tmp_item` SET `entry` = 91046, `name` = 'Medeny prsten', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000 WHERE `entry` = 1491;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1491;
UPDATE `hd_tmp_item` SET `entry` = 91047, `name` = 'Medeny prsten', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000 WHERE `entry` = 1491;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2951;
UPDATE `hd_tmp_item` SET `entry` = 91048, `name` = 'Stribrny prsten', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000 WHERE `entry` = 2951;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2951;
UPDATE `hd_tmp_item` SET `entry` = 91049, `name` = 'Stribrny prsten', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000 WHERE `entry` = 2951;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2951;
UPDATE `hd_tmp_item` SET `entry` = 91050, `name` = 'Stribrny prsten', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000 WHERE `entry` = 2951;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11934;
UPDATE `hd_tmp_item` SET `entry` = 91051, `name` = 'Zlaty prsten', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000 WHERE `entry` = 11934;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11934;
UPDATE `hd_tmp_item` SET `entry` = 91052, `name` = 'Zlaty prsten', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000 WHERE `entry` = 11934;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11934;
UPDATE `hd_tmp_item` SET `entry` = 91053, `name` = 'Zlaty prsten', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000 WHERE `entry` = 11934;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1482;
UPDATE `hd_tmp_item` SET `entry` = 91054, `name` = 'Kratky mec', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `InventoryType` = 21, `delay` = 2400, `dmg_min1` = 12, `dmg_max1` = 17 WHERE `entry` = 1482;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1482;
UPDATE `hd_tmp_item` SET `entry` = 91055, `name` = 'Kratky mec', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `InventoryType` = 21, `delay` = 2400, `dmg_min1` = 13, `dmg_max1` = 20 WHERE `entry` = 1482;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1482;
UPDATE `hd_tmp_item` SET `entry` = 91056, `name` = 'Kratky mec', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `InventoryType` = 21, `delay` = 2400, `dmg_min1` = 15, `dmg_max1` = 22 WHERE `entry` = 1482;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6802;
UPDATE `hd_tmp_item` SET `entry` = 91057, `name` = 'Dlouhy mec', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `delay` = 2400, `dmg_min1` = 19, `dmg_max1` = 29 WHERE `entry` = 6802;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6802;
UPDATE `hd_tmp_item` SET `entry` = 91058, `name` = 'Dlouhy mec', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `delay` = 2400, `dmg_min1` = 22, `dmg_max1` = 33 WHERE `entry` = 6802;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6802;
UPDATE `hd_tmp_item` SET `entry` = 91059, `name` = 'Dlouhy mec', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `delay` = 2400, `dmg_min1` = 25, `dmg_max1` = 37 WHERE `entry` = 6802;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12777;
UPDATE `hd_tmp_item` SET `entry` = 91060, `name` = 'Runovy mec', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `delay` = 2400, `dmg_min1` = 29, `dmg_max1` = 43 WHERE `entry` = 12777;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12777;
UPDATE `hd_tmp_item` SET `entry` = 91061, `name` = 'Runovy mec', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `delay` = 2400, `dmg_min1` = 33, `dmg_max1` = 50 WHERE `entry` = 12777;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12777;
UPDATE `hd_tmp_item` SET `entry` = 91062, `name` = 'Runovy mec', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `delay` = 2400, `dmg_min1` = 37, `dmg_max1` = 56 WHERE `entry` = 12777;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1481;
UPDATE `hd_tmp_item` SET `entry` = 91063, `name` = 'Sekyrka', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 12, `dmg_max1` = 19 WHERE `entry` = 1481;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1481;
UPDATE `hd_tmp_item` SET `entry` = 91064, `name` = 'Sekyrka', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 14, `dmg_max1` = 22 WHERE `entry` = 1481;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 1481;
UPDATE `hd_tmp_item` SET `entry` = 91065, `name` = 'Sekyrka', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 16, `dmg_max1` = 24 WHERE `entry` = 1481;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6692;
UPDATE `hd_tmp_item` SET `entry` = 91066, `name` = 'Valecna sekera', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 21, `dmg_max1` = 31 WHERE `entry` = 6692;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6692;
UPDATE `hd_tmp_item` SET `entry` = 91067, `name` = 'Valecna sekera', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 24, `dmg_max1` = 36 WHERE `entry` = 6692;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 6692;
UPDATE `hd_tmp_item` SET `entry` = 91068, `name` = 'Valecna sekera', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 27, `dmg_max1` = 41 WHERE `entry` = 6692;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12774;
UPDATE `hd_tmp_item` SET `entry` = 91069, `name` = 'Runova sekera', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 31, `dmg_max1` = 47 WHERE `entry` = 12774;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12774;
UPDATE `hd_tmp_item` SET `entry` = 91070, `name` = 'Runova sekera', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 36, `dmg_max1` = 54 WHERE `entry` = 12774;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 12774;
UPDATE `hd_tmp_item` SET `entry` = 91071, `name` = 'Runova sekera', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 41, `dmg_max1` = 61 WHERE `entry` = 12774;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2042;
UPDATE `hd_tmp_item` SET `entry` = 91072, `name` = 'Jasanova hul', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `delay` = 3000, `dmg_min1` = 29, `dmg_max1` = 43 WHERE `entry` = 2042;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2042;
UPDATE `hd_tmp_item` SET `entry` = 91073, `name` = 'Jasanova hul', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `delay` = 3000, `dmg_min1` = 33, `dmg_max1` = 50 WHERE `entry` = 2042;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 2042;
UPDATE `hd_tmp_item` SET `entry` = 91074, `name` = 'Jasanova hul', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `delay` = 3000, `dmg_min1` = 37, `dmg_max1` = 56 WHERE `entry` = 2042;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7757;
UPDATE `hd_tmp_item` SET `entry` = 91075, `name` = 'Carodejna hul', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `delay` = 3000, `dmg_min1` = 48, `dmg_max1` = 72 WHERE `entry` = 7757;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7757;
UPDATE `hd_tmp_item` SET `entry` = 91076, `name` = 'Carodejna hul', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `delay` = 3000, `dmg_min1` = 55, `dmg_max1` = 83 WHERE `entry` = 7757;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 7757;
UPDATE `hd_tmp_item` SET `entry` = 91077, `name` = 'Carodejna hul', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `delay` = 3000, `dmg_min1` = 62, `dmg_max1` = 94 WHERE `entry` = 7757;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13000;
UPDATE `hd_tmp_item` SET `entry` = 91078, `name` = 'Runova hul', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `delay` = 3000, `dmg_min1` = 72, `dmg_max1` = 108 WHERE `entry` = 13000;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13000;
UPDATE `hd_tmp_item` SET `entry` = 91079, `name` = 'Runova hul', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `delay` = 3000, `dmg_min1` = 83, `dmg_max1` = 124 WHERE `entry` = 13000;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13000;
UPDATE `hd_tmp_item` SET `entry` = 91080, `name` = 'Runova hul', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `delay` = 3000, `dmg_min1` = 94, `dmg_max1` = 140 WHERE `entry` = 13000;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 3021;
UPDATE `hd_tmp_item` SET `entry` = 91081, `name` = 'Lovecky luk', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `delay` = 2800, `dmg_min1` = 13, `dmg_max1` = 20 WHERE `entry` = 3021;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 3021;
UPDATE `hd_tmp_item` SET `entry` = 91082, `name` = 'Lovecky luk', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `delay` = 2800, `dmg_min1` = 15, `dmg_max1` = 23 WHERE `entry` = 3021;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 3021;
UPDATE `hd_tmp_item` SET `entry` = 91083, `name` = 'Lovecky luk', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `delay` = 2800, `dmg_min1` = 17, `dmg_max1` = 26 WHERE `entry` = 3021;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13020;
UPDATE `hd_tmp_item` SET `entry` = 91084, `name` = 'Dlouhy luk', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `delay` = 2800, `dmg_min1` = 22, `dmg_max1` = 34 WHERE `entry` = 13020;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13020;
UPDATE `hd_tmp_item` SET `entry` = 91085, `name` = 'Dlouhy luk', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `delay` = 2800, `dmg_min1` = 26, `dmg_max1` = 39 WHERE `entry` = 13020;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13020;
UPDATE `hd_tmp_item` SET `entry` = 91086, `name` = 'Dlouhy luk', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `delay` = 2800, `dmg_min1` = 29, `dmg_max1` = 44 WHERE `entry` = 13020;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13022;
UPDATE `hd_tmp_item` SET `entry` = 91087, `name` = 'Runovy luk', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `delay` = 2800, `dmg_min1` = 34, `dmg_max1` = 50 WHERE `entry` = 13022;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13022;
UPDATE `hd_tmp_item` SET `entry` = 91088, `name` = 'Runovy luk', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `delay` = 2800, `dmg_min1` = 39, `dmg_max1` = 58 WHERE `entry` = 13022;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13022;
UPDATE `hd_tmp_item` SET `entry` = 91089, `name` = 'Runovy luk', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `delay` = 2800, `dmg_min1` = 44, `dmg_max1` = 66 WHERE `entry` = 13022;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13136;
UPDATE `hd_tmp_item` SET `entry` = 91090, `name` = 'Puska', `Quality` = 2, `ItemLevel` = 20, `description` = '', `SellPrice` = 10000, `delay` = 2700, `dmg_min1` = 13, `dmg_max1` = 19 WHERE `entry` = 13136;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13136;
UPDATE `hd_tmp_item` SET `entry` = 91091, `name` = 'Puska', `Quality` = 3, `ItemLevel` = 20, `description` = '', `SellPrice` = 30000, `delay` = 2700, `dmg_min1` = 15, `dmg_max1` = 22 WHERE `entry` = 13136;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13136;
UPDATE `hd_tmp_item` SET `entry` = 91092, `name` = 'Puska', `Quality` = 4, `ItemLevel` = 20, `description` = '', `SellPrice` = 50000, `delay` = 2700, `dmg_min1` = 17, `dmg_max1` = 25 WHERE `entry` = 13136;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13138;
UPDATE `hd_tmp_item` SET `entry` = 91093, `name` = 'Musketa', `Quality` = 2, `ItemLevel` = 40, `description` = '', `SellPrice` = 20000, `delay` = 2700, `dmg_min1` = 22, `dmg_max1` = 32 WHERE `entry` = 13138;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13138;
UPDATE `hd_tmp_item` SET `entry` = 91094, `name` = 'Musketa', `Quality` = 3, `ItemLevel` = 40, `description` = '', `SellPrice` = 50000, `delay` = 2700, `dmg_min1` = 25, `dmg_max1` = 37 WHERE `entry` = 13138;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 13138;
UPDATE `hd_tmp_item` SET `entry` = 91095, `name` = 'Musketa', `Quality` = 4, `ItemLevel` = 40, `description` = '', `SellPrice` = 70000, `delay` = 2700, `dmg_min1` = 28, `dmg_max1` = 42 WHERE `entry` = 13138;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 16004;
UPDATE `hd_tmp_item` SET `entry` = 91096, `name` = 'Runova puska', `Quality` = 2, `ItemLevel` = 60, `description` = '', `SellPrice` = 30000, `delay` = 2700, `dmg_min1` = 32, `dmg_max1` = 49 WHERE `entry` = 16004;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 16004;
UPDATE `hd_tmp_item` SET `entry` = 91097, `name` = 'Runova puska', `Quality` = 3, `ItemLevel` = 60, `description` = '', `SellPrice` = 70000, `delay` = 2700, `dmg_min1` = 37, `dmg_max1` = 56 WHERE `entry` = 16004;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 16004;
UPDATE `hd_tmp_item` SET `entry` = 91098, `name` = 'Runova puska', `Quality` = 4, `ItemLevel` = 60, `description` = '', `SellPrice` = 100000, `delay` = 2700, `dmg_min1` = 42, `dmg_max1` = 63 WHERE `entry` = 16004;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91200, `name` = 'Zarivy Ankh vzkriseni', `Quality` = 3, `ItemLevel` = 40, `description` = 'Kdyz padnes, za 5 s te na miste ozivi. Cooldown 5 min.', `SellPrice` = 30000, `displayid` = 23949 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91201, `name` = 'Opotrebovany Utheruv stit', `Quality` = 2, `ItemLevel` = 20, `description` = 'Pri poklesu na 10 % zivotu Divine Shield na 3 s (zadne poskozeni). Cooldown 5 min.', `SellPrice` = 10000, `displayid` = 18454 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91202, `name` = 'Zarivy Utheruv stit', `Quality` = 3, `ItemLevel` = 40, `description` = 'Pri poklesu na 10 % zivotu Divine Shield na 5 s (zadne poskozeni). Cooldown 5 min.', `SellPrice` = 30000, `displayid` = 18454 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91203, `name` = 'Prastary Utheruv stit', `Quality` = 4, `ItemLevel` = 60, `description` = 'Pri poklesu na 10 % zivotu Divine Shield na 8 s (zadne poskozeni). Cooldown 5 min.', `SellPrice` = 50000, `displayid` = 18454 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91204, `name` = 'Opotrebovany Hand of Midas', `Quality` = 2, `ItemLevel` = 20, `description` = '1 % sance, ze zabiti da 10x goldy a XP (i zabiti tvou jednotkou).', `SellPrice` = 10000, `displayid` = 6337 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91205, `name` = 'Zarivy Hand of Midas', `Quality` = 3, `ItemLevel` = 40, `description` = '2 % sance, ze zabiti da 10x goldy a XP (i zabiti tvou jednotkou).', `SellPrice` = 30000, `displayid` = 6337 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91206, `name` = 'Prastary Hand of Midas', `Quality` = 4, `ItemLevel` = 60, `description` = '3 % sance, ze zabiti da 10x goldy a XP (i zabiti tvou jednotkou).', `SellPrice` = 50000, `displayid` = 6337 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91207, `name` = 'Opotrebovany Cloak of Flames', `Quality` = 2, `ItemLevel` = 20, `description` = 'Ohen kolem tebe: 15 poskozeni za sekundu nepratelum do 8 yd (roste s urovni predmetu).', `SellPrice` = 10000, `displayid` = 29722 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91208, `name` = 'Zarivy Cloak of Flames', `Quality` = 3, `ItemLevel` = 40, `description` = 'Ohen kolem tebe: 30 poskozeni za sekundu nepratelum do 8 yd (roste s urovni predmetu).', `SellPrice` = 30000, `displayid` = 29722 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91209, `name` = 'Prastary Cloak of Flames', `Quality` = 4, `ItemLevel` = 60, `description` = 'Ohen kolem tebe: 45 poskozeni za sekundu nepratelum do 8 yd (roste s urovni predmetu).', `SellPrice` = 50000, `displayid` = 29722 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91210, `name` = 'Opotrebovany Gem of Echoes', `Quality` = 2, `ItemLevel` = 20, `description` = '5 % sance, ze se kouzlo nebo utok provede znovu.', `SellPrice` = 10000, `displayid` = 6506 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91211, `name` = 'Zarivy Gem of Echoes', `Quality` = 3, `ItemLevel` = 40, `description` = '10 % sance, ze se kouzlo nebo utok provede znovu.', `SellPrice` = 30000, `displayid` = 6506 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91212, `name` = 'Prastary Gem of Echoes', `Quality` = 4, `ItemLevel` = 60, `description` = '15 % sance, ze se kouzlo nebo utok provede znovu.', `SellPrice` = 50000, `displayid` = 6506 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91213, `name` = 'Opotrebovana Book of Knowledge', `Quality` = 2, `ItemLevel` = 20, `description` = '+10 % zkusenosti.', `SellPrice` = 10000, `displayid` = 7139 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91214, `name` = 'Zariva Book of Knowledge', `Quality` = 3, `ItemLevel` = 40, `description` = '+15 % zkusenosti.', `SellPrice` = 30000, `displayid` = 7139 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91215, `name` = 'Prastara Book of Knowledge', `Quality` = 4, `ItemLevel` = 60, `description` = '+20 % zkusenosti.', `SellPrice` = 50000, `displayid` = 7139 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91216, `name` = 'Opotrebovany Four-leaf Clover', `Quality` = 2, `ItemLevel` = 20, `description` = '+30 stesti (lepsi karty kouzel, vic itemu a lepsi rarita).', `SellPrice` = 10000, `displayid` = 30650 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91217, `name` = 'Zarivy Four-leaf Clover', `Quality` = 3, `ItemLevel` = 40, `description` = '+50 stesti (lepsi karty kouzel, vic itemu a lepsi rarita).', `SellPrice` = 30000, `displayid` = 30650 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91218, `name` = 'Prastary Four-leaf Clover', `Quality` = 4, `ItemLevel` = 60, `description` = '+70 stesti (lepsi karty kouzel, vic itemu a lepsi rarita).', `SellPrice` = 50000, `displayid` = 30650 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91219, `name` = 'Opotrebovany Building Hammer', `Quality` = 2, `ItemLevel` = 20, `description` = '5 % sance, ze postavena jednotka vrati svou cenu.', `SellPrice` = 10000, `displayid` = 8583 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91220, `name` = 'Zarivy Building Hammer', `Quality` = 3, `ItemLevel` = 40, `description` = '10 % sance, ze postavena jednotka vrati svou cenu.', `SellPrice` = 30000, `displayid` = 8583 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91221, `name` = 'Prastary Building Hammer', `Quality` = 4, `ItemLevel` = 60, `description` = '15 % sance, ze postavena jednotka vrati svou cenu.', `SellPrice` = 50000, `displayid` = 8583 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91222, `name` = 'Opotrebovany Upiri tesak', `Quality` = 2, `ItemLevel` = 20, `description` = 'Tvoje poskozeni te leci o 3 %.', `SellPrice` = 10000, `displayid` = 959 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91223, `name` = 'Zarivy Upiri tesak', `Quality` = 3, `ItemLevel` = 40, `description` = 'Tvoje poskozeni te leci o 5 %.', `SellPrice` = 30000, `displayid` = 959 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91224, `name` = 'Prastary Upiri tesak', `Quality` = 4, `ItemLevel` = 60, `description` = 'Tvoje poskozeni te leci o 8 %.', `SellPrice` = 50000, `displayid` = 959 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91225, `name` = 'Opotrebovany Prapor velitele', `Quality` = 2, `ItemLevel` = 20, `description` = 'Tve jednotky do 15 yd od tebe davaji o 5 % vic poskozeni.', `SellPrice` = 10000, `displayid` = 23520 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91226, `name` = 'Zarivy Prapor velitele', `Quality` = 3, `ItemLevel` = 40, `description` = 'Tve jednotky do 15 yd od tebe davaji o 10 % vic poskozeni.', `SellPrice` = 30000, `displayid` = 23520 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91227, `name` = 'Prastary Prapor velitele', `Quality` = 4, `ItemLevel` = 60, `description` = 'Tve jednotky do 15 yd od tebe davaji o 15 % vic poskozeni.', `SellPrice` = 50000, `displayid` = 23520 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91228, `name` = 'Opotrebovany Kamen strazce', `Quality` = 2, `ItemLevel` = 20, `description` = 'Tve jednotky do 15 yd od tebe dostavaji o 10 % mene poskozeni.', `SellPrice` = 10000, `displayid` = 7261 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91229, `name` = 'Zarivy Kamen strazce', `Quality` = 3, `ItemLevel` = 40, `description` = 'Tve jednotky do 15 yd od tebe dostavaji o 15 % mene poskozeni.', `SellPrice` = 30000, `displayid` = 7261 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91230, `name` = 'Prastary Kamen strazce', `Quality` = 4, `ItemLevel` = 60, `description` = 'Tve jednotky do 15 yd od tebe dostavaji o 20 % mene poskozeni.', `SellPrice` = 50000, `displayid` = 7261 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91231, `name` = 'Opotrebovane Presypaci hodiny', `Quality` = 2, `ItemLevel` = 20, `description` = '2 % sance, ze zabiti obnovi vsechny tve cooldowny.', `SellPrice` = 10000, `displayid` = 2596 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91232, `name` = 'Zarive Presypaci hodiny', `Quality` = 3, `ItemLevel` = 40, `description` = '3 % sance, ze zabiti obnovi vsechny tve cooldowny.', `SellPrice` = 30000, `displayid` = 2596 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91233, `name` = 'Prastare Presypaci hodiny', `Quality` = 4, `ItemLevel` = 60, `description` = '4 % sance, ze zabiti obnovi vsechny tve cooldowny.', `SellPrice` = 50000, `displayid` = 2596 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91234, `name` = 'Opotrebovany Roh zurivosti', `Quality` = 2, `ItemLevel` = 20, `description` = 'Po schopnosti s cooldownem aspon 20 s davas 6 s o 10 % vic poskozeni.', `SellPrice` = 10000, `displayid` = 6338 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91235, `name` = 'Zarivy Roh zurivosti', `Quality` = 3, `ItemLevel` = 40, `description` = 'Po schopnosti s cooldownem aspon 20 s davas 6 s o 20 % vic poskozeni.', `SellPrice` = 30000, `displayid` = 6338 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91236, `name` = 'Prastary Roh zurivosti', `Quality` = 4, `ItemLevel` = 60, `description` = 'Po schopnosti s cooldownem aspon 20 s davas 6 s o 30 % vic poskozeni.', `SellPrice` = 50000, `displayid` = 6338 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91237, `name` = 'Opotrebovany Mrazivy krystal', `Quality` = 2, `ItemLevel` = 20, `description` = '10 % sance, ze tvuj zasah zpomali cil o 30 % na 3 s.', `SellPrice` = 10000, `displayid` = 6546 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91238, `name` = 'Zarivy Mrazivy krystal', `Quality` = 3, `ItemLevel` = 40, `description` = '15 % sance, ze tvuj zasah zpomali cil o 30 % na 3 s.', `SellPrice` = 30000, `displayid` = 6546 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91239, `name` = 'Prastary Mrazivy krystal', `Quality` = 4, `ItemLevel` = 60, `description` = '20 % sance, ze tvuj zasah zpomali cil o 30 % na 3 s.', `SellPrice` = 50000, `displayid` = 6546 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91240, `name` = 'Opotrebovany Amulet boure', `Quality` = 2, `ItemLevel` = 20, `description` = '8 % sance pri primem zasahu tve schopnosti (ne tik DoT): blesk na 3 dalsi nepratele do 10 yd, kazdemu 50 % poskozeni toho zasahu (s bonusy hrdiny).', `SellPrice` = 10000, `displayid` = 6522 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91241, `name` = 'Zarivy Amulet boure', `Quality` = 3, `ItemLevel` = 40, `description` = '12 % sance pri primem zasahu tve schopnosti (ne tik DoT): blesk na 3 dalsi nepratele do 10 yd, kazdemu 75 % poskozeni toho zasahu (s bonusy hrdiny).', `SellPrice` = 30000, `displayid` = 6522 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91242, `name` = 'Prastary Amulet boure', `Quality` = 4, `ItemLevel` = 60, `description` = '16 % sance pri primem zasahu tve schopnosti (ne tik DoT): blesk na 3 dalsi nepratele do 10 yd, kazdemu 100 % poskozeni toho zasahu (s bonusy hrdiny).', `SellPrice` = 50000, `displayid` = 6522 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91243, `name` = 'Opotrebovany Trnity idol', `Quality` = 2, `ItemLevel` = 20, `description` = 'Odrazi 20 % poskozeni z ran nepratel zpet na utocnika.', `SellPrice` = 10000, `displayid` = 2551 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91244, `name` = 'Zarivy Trnity idol', `Quality` = 3, `ItemLevel` = 40, `description` = 'Odrazi 35 % poskozeni z ran nepratel zpet na utocnika.', `SellPrice` = 30000, `displayid` = 2551 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91245, `name` = 'Prastary Trnity idol', `Quality` = 4, `ItemLevel` = 60, `description` = 'Odrazi 50 % poskozeni z ran nepratel zpet na utocnika.', `SellPrice` = 50000, `displayid` = 2551 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91246, `name` = 'Opotrebovany Zloduv mesec', `Quality` = 2, `ItemLevel` = 20, `description` = '+10 % goldu za zabiti (i tvou jednotkou).', `SellPrice` = 10000, `displayid` = 2588 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91247, `name` = 'Zarivy Zloduv mesec', `Quality` = 3, `ItemLevel` = 40, `description` = '+20 % goldu za zabiti (i tvou jednotkou).', `SellPrice` = 30000, `displayid` = 2588 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91248, `name` = 'Prastary Zloduv mesec', `Quality` = 4, `ItemLevel` = 60, `description` = '+30 % goldu za zabiti (i tvou jednotkou).', `SellPrice` = 50000, `displayid` = 2588 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 811;
UPDATE `hd_tmp_item` SET `entry` = 91300, `name` = 'Vichrova sekera', `Quality` = 5, `ItemLevel` = 25, `description` = 'Whirlwind: Whirlwind se po 1 s zatoci podruhe. Kazdy zasazeny nepritel zkrati jeho cooldown o 0,5 s (nejvic 4 s).', `SellPrice` = 90000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 19, `dmg_max1` = 28 WHERE `entry` = 811;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 811;
UPDATE `hd_tmp_item` SET `entry` = 91301, `name` = 'Vichrova sekera', `Quality` = 5, `ItemLevel` = 45, `description` = 'Whirlwind: Whirlwind se po 1 s zatoci podruhe. Kazdy zasazeny nepritel zkrati jeho cooldown o 0,5 s (nejvic 4 s).', `SellPrice` = 130000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 31, `dmg_max1` = 47 WHERE `entry` = 811;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 811;
UPDATE `hd_tmp_item` SET `entry` = 91302, `name` = 'Vichrova sekera', `Quality` = 5, `ItemLevel` = 65, `description` = 'Whirlwind: Whirlwind se po 1 s zatoci podruhe. Kazdy zasazeny nepritel zkrati jeho cooldown o 0,5 s (nejvic 4 s).', `SellPrice` = 180000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 47, `dmg_max1` = 70 WHERE `entry` = 811;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18403;
UPDATE `hd_tmp_item` SET `entry` = 91303, `name` = 'Hromova pecet', `Quality` = 5, `ItemLevel` = 25, `description` = 'Thunder Clap: Thunder Clap omraci zasazene na 1,5 s (bosse ne) a dava o 50 % vic poskozeni.', `SellPrice` = 90000 WHERE `entry` = 18403;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18403;
UPDATE `hd_tmp_item` SET `entry` = 91304, `name` = 'Hromova pecet', `Quality` = 5, `ItemLevel` = 45, `description` = 'Thunder Clap: Thunder Clap omraci zasazene na 1,5 s (bosse ne) a dava o 50 % vic poskozeni.', `SellPrice` = 130000 WHERE `entry` = 18403;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18403;
UPDATE `hd_tmp_item` SET `entry` = 91305, `name` = 'Hromova pecet', `Quality` = 5, `ItemLevel` = 65, `description` = 'Thunder Clap: Thunder Clap omraci zasazene na 1,5 s (bosse ne) a dava o 50 % vic poskozeni.', `SellPrice` = 180000 WHERE `entry` = 18403;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18713;
UPDATE `hd_tmp_item` SET `entry` = 91306, `name` = 'Struna tisice sipu', `Quality` = 5, `ItemLevel` = 25, `description` = 'Multi-Shot: Multi-Shot zasahne o 3 cile vic. Kazdy zasah zkrati cooldown Aimed Shot o 0,5 s.', `SellPrice` = 90000, `delay` = 2800, `dmg_min1` = 20, `dmg_max1` = 30 WHERE `entry` = 18713;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18713;
UPDATE `hd_tmp_item` SET `entry` = 91307, `name` = 'Struna tisice sipu', `Quality` = 5, `ItemLevel` = 45, `description` = 'Multi-Shot: Multi-Shot zasahne o 3 cile vic. Kazdy zasah zkrati cooldown Aimed Shot o 0,5 s.', `SellPrice` = 130000, `delay` = 2800, `dmg_min1` = 34, `dmg_max1` = 50 WHERE `entry` = 18713;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18713;
UPDATE `hd_tmp_item` SET `entry` = 91308, `name` = 'Struna tisice sipu', `Quality` = 5, `ItemLevel` = 65, `description` = 'Multi-Shot: Multi-Shot zasahne o 3 cile vic. Kazdy zasah zkrati cooldown Aimed Shot o 0,5 s.', `SellPrice` = 180000, `delay` = 2800, `dmg_min1` = 50, `dmg_max1` = 76 WHERE `entry` = 18713;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91309, `name` = 'Lovcova trofej', `Quality` = 5, `ItemLevel` = 25, `description` = 'Hunter\'s Mark: Kdyz oznaceny nepritel zemre, Hunter\'s Mark preskoci na nejblizsiho do 20 yd. Oznaceni dostavaji o 10 % vic.', `SellPrice` = 90000, `displayid` = 26374 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91310, `name` = 'Lovcova trofej', `Quality` = 5, `ItemLevel` = 45, `description` = 'Hunter\'s Mark: Kdyz oznaceny nepritel zemre, Hunter\'s Mark preskoci na nejblizsiho do 20 yd. Oznaceni dostavaji o 10 % vic.', `SellPrice` = 130000, `displayid` = 26374 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91311, `name` = 'Lovcova trofej', `Quality` = 5, `ItemLevel` = 65, `description` = 'Hunter\'s Mark: Kdyz oznaceny nepritel zemre, Hunter\'s Mark preskoci na nejblizsiho do 20 yd. Oznaceni dostavaji o 10 % vic.', `SellPrice` = 180000, `displayid` = 26374 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 944;
UPDATE `hd_tmp_item` SET `entry` = 91312, `name` = 'Hul plamenneho srdce', `Quality` = 5, `ItemLevel` = 25, `description` = 'Pyroblast: Kriticky Pyroblast vybuchne kolem cile (8 yd, 60 % poskozeni). Kazdy Pyroblast zkrati svuj cooldown o 4 s.', `SellPrice` = 90000, `delay` = 3000, `dmg_min1` = 43, `dmg_max1` = 65 WHERE `entry` = 944;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 944;
UPDATE `hd_tmp_item` SET `entry` = 91313, `name` = 'Hul plamenneho srdce', `Quality` = 5, `ItemLevel` = 45, `description` = 'Pyroblast: Kriticky Pyroblast vybuchne kolem cile (8 yd, 60 % poskozeni). Kazdy Pyroblast zkrati svuj cooldown o 4 s.', `SellPrice` = 130000, `delay` = 3000, `dmg_min1` = 72, `dmg_max1` = 108 WHERE `entry` = 944;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 944;
UPDATE `hd_tmp_item` SET `entry` = 91314, `name` = 'Hul plamenneho srdce', `Quality` = 5, `ItemLevel` = 65, `description` = 'Pyroblast: Kriticky Pyroblast vybuchne kolem cile (8 yd, 60 % poskozeni). Kazdy Pyroblast zkrati svuj cooldown o 4 s.', `SellPrice` = 180000, `delay` = 3000, `dmg_min1` = 108, `dmg_max1` = 162 WHERE `entry` = 944;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 17110;
UPDATE `hd_tmp_item` SET `entry` = 91315, `name` = 'Prsten vecne zimy', `Quality` = 5, `ItemLevel` = 25, `description` = 'Frost Nova: Nepratele zmrazeni Frost Novou dostavaji o 30 % vic poskozeni. Cooldown Frost Novy o 5 s kratsi.', `SellPrice` = 90000 WHERE `entry` = 17110;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 17110;
UPDATE `hd_tmp_item` SET `entry` = 91316, `name` = 'Prsten vecne zimy', `Quality` = 5, `ItemLevel` = 45, `description` = 'Frost Nova: Nepratele zmrazeni Frost Novou dostavaji o 30 % vic poskozeni. Cooldown Frost Novy o 5 s kratsi.', `SellPrice` = 130000 WHERE `entry` = 17110;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 17110;
UPDATE `hd_tmp_item` SET `entry` = 91317, `name` = 'Prsten vecne zimy', `Quality` = 5, `ItemLevel` = 65, `description` = 'Frost Nova: Nepratele zmrazeni Frost Novou dostavaji o 30 % vic poskozeni. Cooldown Frost Novy o 5 s kratsi.', `SellPrice` = 180000 WHERE `entry` = 17110;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18609;
UPDATE `hd_tmp_item` SET `entry` = 91318, `name` = 'Hul morove duse', `Quality` = 5, `ItemLevel` = 25, `description` = 'Corruption: Corruption tika o 30 % rychleji a po smrti cile preskoci na 2 nejblizsi nepratele bez Corruption.', `SellPrice` = 90000, `delay` = 3000, `dmg_min1` = 43, `dmg_max1` = 65 WHERE `entry` = 18609;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18609;
UPDATE `hd_tmp_item` SET `entry` = 91319, `name` = 'Hul morove duse', `Quality` = 5, `ItemLevel` = 45, `description` = 'Corruption: Corruption tika o 30 % rychleji a po smrti cile preskoci na 2 nejblizsi nepratele bez Corruption.', `SellPrice` = 130000, `delay` = 3000, `dmg_min1` = 72, `dmg_max1` = 108 WHERE `entry` = 18609;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18609;
UPDATE `hd_tmp_item` SET `entry` = 91320, `name` = 'Hul morove duse', `Quality` = 5, `ItemLevel` = 65, `description` = 'Corruption: Corruption tika o 30 % rychleji a po smrti cile preskoci na 2 nejblizsi nepratele bez Corruption.', `SellPrice` = 180000, `delay` = 3000, `dmg_min1` = 108, `dmg_max1` = 162 WHERE `entry` = 18609;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91321, `name` = 'Lebka zatracence', `Quality` = 5, `ItemLevel` = 25, `description` = 'Shadow Bolt: Shadow Bolt se odrazi na 2 dalsi nepratele do 10 yd (50 % poskozeni).', `SellPrice` = 90000, `displayid` = 6496 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91322, `name` = 'Lebka zatracence', `Quality` = 5, `ItemLevel` = 45, `description` = 'Shadow Bolt: Shadow Bolt se odrazi na 2 dalsi nepratele do 10 yd (50 % poskozeni).', `SellPrice` = 130000, `displayid` = 6496 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 11815;
UPDATE `hd_tmp_item` SET `entry` = 91323, `name` = 'Lebka zatracence', `Quality` = 5, `ItemLevel` = 65, `description` = 'Shadow Bolt: Shadow Bolt se odrazi na 2 dalsi nepratele do 10 yd (50 % poskozeni).', `SellPrice` = 180000, `displayid` = 6496 WHERE `entry` = 11815;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 811;
UPDATE `hd_tmp_item` SET `entry` = 91324, `name` = 'Sekera bouri', `Quality` = 5, `ItemLevel` = 25, `description` = 'Windfury Weapon: Vir Windfury Weapon zasahne o 3 nepratele vic do 8 yd a zkrati cooldown soku o 1 s.', `SellPrice` = 90000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 19, `dmg_max1` = 28 WHERE `entry` = 811;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 811;
UPDATE `hd_tmp_item` SET `entry` = 91325, `name` = 'Sekera bouri', `Quality` = 5, `ItemLevel` = 45, `description` = 'Windfury Weapon: Vir Windfury Weapon zasahne o 3 nepratele vic do 8 yd a zkrati cooldown soku o 1 s.', `SellPrice` = 130000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 31, `dmg_max1` = 47 WHERE `entry` = 811;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 811;
UPDATE `hd_tmp_item` SET `entry` = 91326, `name` = 'Sekera bouri', `Quality` = 5, `ItemLevel` = 65, `description` = 'Windfury Weapon: Vir Windfury Weapon zasahne o 3 nepratele vic do 8 yd a zkrati cooldown soku o 1 s.', `SellPrice` = 180000, `InventoryType` = 13, `delay` = 2600, `dmg_min1` = 47, `dmg_max1` = 70 WHERE `entry` = 811;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18403;
UPDATE `hd_tmp_item` SET `entry` = 91327, `name` = 'Prsten zhaveho jadra', `Quality` = 5, `ItemLevel` = 25, `description` = 'Fiery Weapon: Zapaleni z Fiery Weapon hori o 25 % vic a po smrti cile preskoci se zbytkem poskozeni na 2 nejblizsi nepratele.', `SellPrice` = 90000 WHERE `entry` = 18403;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18403;
UPDATE `hd_tmp_item` SET `entry` = 91328, `name` = 'Prsten zhaveho jadra', `Quality` = 5, `ItemLevel` = 45, `description` = 'Fiery Weapon: Zapaleni z Fiery Weapon hori o 25 % vic a po smrti cile preskoci se zbytkem poskozeni na 2 nejblizsi nepratele.', `SellPrice` = 130000 WHERE `entry` = 18403;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 18403;
UPDATE `hd_tmp_item` SET `entry` = 91329, `name` = 'Prsten zhaveho jadra', `Quality` = 5, `ItemLevel` = 65, `description` = 'Fiery Weapon: Zapaleni z Fiery Weapon hori o 25 % vic a po smrti cile preskoci se zbytkem poskozeni na 2 nejblizsi nepratele.', `SellPrice` = 180000 WHERE `entry` = 18403;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 944;
UPDATE `hd_tmp_item` SET `entry` = 91330, `name` = 'Hul prilivu', `Quality` = 5, `ItemLevel` = 25, `description` = 'Healing Wave: Healing Wave leci o 2 cile vic. Preleceni zustane 8 s jako stit (nejvys polovina leceni).', `SellPrice` = 90000, `delay` = 3000, `dmg_min1` = 43, `dmg_max1` = 65 WHERE `entry` = 944;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 944;
UPDATE `hd_tmp_item` SET `entry` = 91331, `name` = 'Hul prilivu', `Quality` = 5, `ItemLevel` = 45, `description` = 'Healing Wave: Healing Wave leci o 2 cile vic. Preleceni zustane 8 s jako stit (nejvys polovina leceni).', `SellPrice` = 130000, `delay` = 3000, `dmg_min1` = 72, `dmg_max1` = 108 WHERE `entry` = 944;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 944;
UPDATE `hd_tmp_item` SET `entry` = 91332, `name` = 'Hul prilivu', `Quality` = 5, `ItemLevel` = 65, `description` = 'Healing Wave: Healing Wave leci o 2 cile vic. Preleceni zustane 8 s jako stit (nejvys polovina leceni).', `SellPrice` = 180000, `delay` = 3000, `dmg_min1` = 108, `dmg_max1` = 162 WHERE `entry` = 944;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 17110;
UPDATE `hd_tmp_item` SET `entry` = 91333, `name` = 'Pecet predku', `Quality` = 5, `ItemLevel` = 25, `description` = 'Bloodlust: Bloodlust dostanou i 2 nejblizsi jednotky u cile a trva o 3 s dele.', `SellPrice` = 90000 WHERE `entry` = 17110;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 17110;
UPDATE `hd_tmp_item` SET `entry` = 91334, `name` = 'Pecet predku', `Quality` = 5, `ItemLevel` = 45, `description` = 'Bloodlust: Bloodlust dostanou i 2 nejblizsi jednotky u cile a trva o 3 s dele.', `SellPrice` = 130000 WHERE `entry` = 17110;
INSERT INTO `hd_tmp_item` SELECT * FROM `item_template` WHERE `entry` = 17110;
UPDATE `hd_tmp_item` SET `entry` = 91335, `name` = 'Pecet predku', `Quality` = 5, `ItemLevel` = 65, `description` = 'Bloodlust: Bloodlust dostanou i 2 nejblizsi jednotky u cile a trva o 3 s dele.', `SellPrice` = 180000 WHERE `entry` = 17110;

-- Spolecne: bez vazby, bez levelu, bez nakupni ceny (cenu urcuje Cerny trh, vykupni je u kazdeho kusu
-- vys), bez statu, kouzel, odolnosti a opotrebeni ze zdroje.
UPDATE `hd_tmp_item` SET `bonding` = 0, `RequiredLevel` = 0, `RequiredSkill` = 0,
    `RequiredSkillRank` = 0, `BuyPrice` = 0, `AllowableClass` = -1, `AllowableRace` = -1,
    `maxcount` = 0, `stackable` = 1, `RandomProperty` = 0, `RandomSuffix` = 0, `itemset` = 0, `MaxDurability` = 0,
    `startquest` = 0, `PageText` = 0, `duration` = 0, `DisenchantID` = 0, `Flags` = 0, `FlagsExtra` = 0,
    `ScalingStatDistribution` = 0, `ScalingStatValue` = 0,
    `socketColor_1` = 0, `socketContent_1` = 0, `socketColor_2` = 0, `socketContent_2` = 0,
    `socketColor_3` = 0, `socketContent_3` = 0, `socketBonus` = 0, `GemProperties` = 0,
    `ItemLimitCategory` = 0, `VerifiedBuild` = NULL,
    `RequiredDisenchantSkill` = -1, `ArmorDamageModifier` = 0, `Material` = GREATEST(`Material`, 0),
    `requiredspell` = 0, `requiredhonorrank` = 0, `RequiredCityRank` = 0,
    `RequiredReputationFaction` = 0, `RequiredReputationRank` = 0, `lockid` = 0,
    `spelltrigger_1` = 0, `spellcharges_1` = 0, `spellppmRate_1` = 0, `spellcooldown_1` = -1, `spellcategory_1` = 0, `spellcategorycooldown_1` = -1,
    `spelltrigger_2` = 0, `spellcharges_2` = 0, `spellppmRate_2` = 0, `spellcooldown_2` = -1, `spellcategory_2` = 0, `spellcategorycooldown_2` = -1,
    `spelltrigger_3` = 0, `spellcharges_3` = 0, `spellppmRate_3` = 0, `spellcooldown_3` = -1, `spellcategory_3` = 0, `spellcategorycooldown_3` = -1,
    `spelltrigger_4` = 0, `spellcharges_4` = 0, `spellppmRate_4` = 0, `spellcooldown_4` = -1, `spellcategory_4` = 0, `spellcategorycooldown_4` = -1,
    `spelltrigger_5` = 0, `spellcharges_5` = 0, `spellppmRate_5` = 0, `spellcooldown_5` = -1, `spellcategory_5` = 0, `spellcategorycooldown_5` = -1,
    `dmg_min2` = 0, `dmg_max2` = 0, `holy_res` = 0, `fire_res` = 0, `nature_res` = 0, `frost_res` = 0,
    `shadow_res` = 0, `arcane_res` = 0,
    `stat_type1` = 0, `stat_value1` = 0, `stat_type2` = 0, `stat_value2` = 0, `stat_type3` = 0, `stat_value3` = 0,
    `stat_type4` = 0, `stat_value4` = 0, `stat_type5` = 0, `stat_value5` = 0, `stat_type6` = 0, `stat_value6` = 0,
    `stat_type7` = 0, `stat_value7` = 0, `stat_type8` = 0, `stat_value8` = 0, `stat_type9` = 0, `stat_value9` = 0,
    `stat_type10` = 0, `stat_value10` = 0,
    `spellid_1` = 0, `spellid_2` = 0, `spellid_3` = 0, `spellid_4` = 0, `spellid_5` = 0;
INSERT INTO `item_template` SELECT * FROM `hd_tmp_item`;
DROP TEMPORARY TABLE IF EXISTS `hd_tmp_item`;

-- ---- hd_item -----------------------------------------------------------------------------------
DROP TABLE IF EXISTS `hd_item`;  -- data jsou v tomto souboru
CREATE TABLE `hd_item` (
    `item`        INT UNSIGNED NOT NULL PRIMARY KEY,   -- item_template
    `kind`        TINYINT UNSIGNED NOT NULL,           -- 0 helma, 1 hrudnik, 2 nohy, 3 boty, 4 prsten, 5 zbran, 6 luk/puska, 7 stit, 8 trinket
    `tier`        TINYINT UNSIGNED NOT NULL,           -- uroven 1 az 3 (trinket 0: uroven dostane kus pri dropu)
    `rarity`      TINYINT UNSIGNED NOT NULL,           -- kvalita: 2 Uncommon, 3 Rare, 4 Epic, 5 Legendary
    `class_mask`  INT UNSIGNED NOT NULL DEFAULT 0,     -- kdo ho muze dostat: 1 Melee, 4 Ranged, 128 Spell, 256 DoT, 0 vsichni
    `trinket`     TINYINT UNSIGNED NOT NULL DEFAULT 0, -- HdTrinket (hd_items.h)
    `value`       INT UNSIGNED NOT NULL DEFAULT 0,     -- hodnota trinketu (%, s, poskozeni...)
    `cooldown_ms` INT UNSIGNED NOT NULL DEFAULT 0,     -- cooldown trinketu
    `legendary`   TINYINT UNSIGNED NOT NULL DEFAULT 0, -- HdLegendary (hd_items.h)
    `comment`     VARCHAR(64) NOT NULL DEFAULT ''
);
INSERT INTO `hd_item` (`item`, `kind`, `tier`, `rarity`, `class_mask`, `trinket`, `value`, `cooldown_ms`, `legendary`, `comment`) VALUES
    (91000, 0, 1, 2, 0, 0, 0, 0, 0, 'Kozena kapuce (helma T1 U)'),
    (91001, 0, 1, 3, 0, 0, 0, 0, 0, 'Kozena kapuce (helma T1 R)'),
    (91002, 0, 1, 4, 0, 0, 0, 0, 0, 'Kozena kapuce (helma T1 E)'),
    (91003, 0, 2, 2, 0, 0, 0, 0, 0, 'Krouzkova prilba (helma T2 U)'),
    (91004, 0, 2, 3, 0, 0, 0, 0, 0, 'Krouzkova prilba (helma T2 R)'),
    (91005, 0, 2, 4, 0, 0, 0, 0, 0, 'Krouzkova prilba (helma T2 E)'),
    (91006, 0, 3, 2, 0, 0, 0, 0, 0, 'Platova helma (helma T3 U)'),
    (91007, 0, 3, 3, 0, 0, 0, 0, 0, 'Platova helma (helma T3 R)'),
    (91008, 0, 3, 4, 0, 0, 0, 0, 0, 'Platova helma (helma T3 E)'),
    (91009, 1, 1, 2, 0, 0, 0, 0, 0, 'Kozena vesta (hrudnik T1 U)'),
    (91010, 1, 1, 3, 0, 0, 0, 0, 0, 'Kozena vesta (hrudnik T1 R)'),
    (91011, 1, 1, 4, 0, 0, 0, 0, 0, 'Kozena vesta (hrudnik T1 E)'),
    (91012, 1, 2, 2, 0, 0, 0, 0, 0, 'Krouzkova kosile (hrudnik T2 U)'),
    (91013, 1, 2, 3, 0, 0, 0, 0, 0, 'Krouzkova kosile (hrudnik T2 R)'),
    (91014, 1, 2, 4, 0, 0, 0, 0, 0, 'Krouzkova kosile (hrudnik T2 E)'),
    (91015, 1, 3, 2, 0, 0, 0, 0, 0, 'Platovy kyrys (hrudnik T3 U)'),
    (91016, 1, 3, 3, 0, 0, 0, 0, 0, 'Platovy kyrys (hrudnik T3 R)'),
    (91017, 1, 3, 4, 0, 0, 0, 0, 0, 'Platovy kyrys (hrudnik T3 E)'),
    (91018, 2, 1, 2, 0, 0, 0, 0, 0, 'Kozene kalhoty (nohy T1 U)'),
    (91019, 2, 1, 3, 0, 0, 0, 0, 0, 'Kozene kalhoty (nohy T1 R)'),
    (91020, 2, 1, 4, 0, 0, 0, 0, 0, 'Kozene kalhoty (nohy T1 E)'),
    (91021, 2, 2, 2, 0, 0, 0, 0, 0, 'Krouzkove nohavice (nohy T2 U)'),
    (91022, 2, 2, 3, 0, 0, 0, 0, 0, 'Krouzkove nohavice (nohy T2 R)'),
    (91023, 2, 2, 4, 0, 0, 0, 0, 0, 'Krouzkove nohavice (nohy T2 E)'),
    (91024, 2, 3, 2, 0, 0, 0, 0, 0, 'Platove nohavice (nohy T3 U)'),
    (91025, 2, 3, 3, 0, 0, 0, 0, 0, 'Platove nohavice (nohy T3 R)'),
    (91026, 2, 3, 4, 0, 0, 0, 0, 0, 'Platove nohavice (nohy T3 E)'),
    (91027, 3, 1, 2, 0, 0, 0, 0, 0, 'Kozene boty (boty T1 U)'),
    (91028, 3, 1, 3, 0, 0, 0, 0, 0, 'Kozene boty (boty T1 R)'),
    (91029, 3, 1, 4, 0, 0, 0, 0, 0, 'Kozene boty (boty T1 E)'),
    (91030, 3, 2, 2, 0, 0, 0, 0, 0, 'Krouzkove boty (boty T2 U)'),
    (91031, 3, 2, 3, 0, 0, 0, 0, 0, 'Krouzkove boty (boty T2 R)'),
    (91032, 3, 2, 4, 0, 0, 0, 0, 0, 'Krouzkove boty (boty T2 E)'),
    (91033, 3, 3, 2, 0, 0, 0, 0, 0, 'Platove boty (boty T3 U)'),
    (91034, 3, 3, 3, 0, 0, 0, 0, 0, 'Platove boty (boty T3 R)'),
    (91035, 3, 3, 4, 0, 0, 0, 0, 0, 'Platove boty (boty T3 E)'),
    (91036, 7, 1, 2, 1, 0, 0, 0, 0, 'Dreveny stit (stit T1 U)'),
    (91037, 7, 1, 3, 1, 0, 0, 0, 0, 'Dreveny stit (stit T1 R)'),
    (91038, 7, 1, 4, 1, 0, 0, 0, 0, 'Dreveny stit (stit T1 E)'),
    (91039, 7, 2, 2, 1, 0, 0, 0, 0, 'Zelezny stit (stit T2 U)'),
    (91040, 7, 2, 3, 1, 0, 0, 0, 0, 'Zelezny stit (stit T2 R)'),
    (91041, 7, 2, 4, 1, 0, 0, 0, 0, 'Zelezny stit (stit T2 E)'),
    (91042, 7, 3, 2, 1, 0, 0, 0, 0, 'Mithrilovy stit (stit T3 U)'),
    (91043, 7, 3, 3, 1, 0, 0, 0, 0, 'Mithrilovy stit (stit T3 R)'),
    (91044, 7, 3, 4, 1, 0, 0, 0, 0, 'Mithrilovy stit (stit T3 E)'),
    (91045, 4, 1, 2, 0, 0, 0, 0, 0, 'Medeny prsten (prsten T1 U)'),
    (91046, 4, 1, 3, 0, 0, 0, 0, 0, 'Medeny prsten (prsten T1 R)'),
    (91047, 4, 1, 4, 0, 0, 0, 0, 0, 'Medeny prsten (prsten T1 E)'),
    (91048, 4, 2, 2, 0, 0, 0, 0, 0, 'Stribrny prsten (prsten T2 U)'),
    (91049, 4, 2, 3, 0, 0, 0, 0, 0, 'Stribrny prsten (prsten T2 R)'),
    (91050, 4, 2, 4, 0, 0, 0, 0, 0, 'Stribrny prsten (prsten T2 E)'),
    (91051, 4, 3, 2, 0, 0, 0, 0, 0, 'Zlaty prsten (prsten T3 U)'),
    (91052, 4, 3, 3, 0, 0, 0, 0, 0, 'Zlaty prsten (prsten T3 R)'),
    (91053, 4, 3, 4, 0, 0, 0, 0, 0, 'Zlaty prsten (prsten T3 E)'),
    (91054, 5, 1, 2, 1, 0, 0, 0, 0, 'Kratky mec (mec T1 U)'),
    (91055, 5, 1, 3, 1, 0, 0, 0, 0, 'Kratky mec (mec T1 R)'),
    (91056, 5, 1, 4, 1, 0, 0, 0, 0, 'Kratky mec (mec T1 E)'),
    (91057, 5, 2, 2, 1, 0, 0, 0, 0, 'Dlouhy mec (mec T2 U)'),
    (91058, 5, 2, 3, 1, 0, 0, 0, 0, 'Dlouhy mec (mec T2 R)'),
    (91059, 5, 2, 4, 1, 0, 0, 0, 0, 'Dlouhy mec (mec T2 E)'),
    (91060, 5, 3, 2, 1, 0, 0, 0, 0, 'Runovy mec (mec T3 U)'),
    (91061, 5, 3, 3, 1, 0, 0, 0, 0, 'Runovy mec (mec T3 R)'),
    (91062, 5, 3, 4, 1, 0, 0, 0, 0, 'Runovy mec (mec T3 E)'),
    (91063, 5, 1, 2, 65, 0, 0, 0, 0, 'Sekyrka (sekera T1 U)'),
    (91064, 5, 1, 3, 65, 0, 0, 0, 0, 'Sekyrka (sekera T1 R)'),
    (91065, 5, 1, 4, 65, 0, 0, 0, 0, 'Sekyrka (sekera T1 E)'),
    (91066, 5, 2, 2, 65, 0, 0, 0, 0, 'Valecna sekera (sekera T2 U)'),
    (91067, 5, 2, 3, 65, 0, 0, 0, 0, 'Valecna sekera (sekera T2 R)'),
    (91068, 5, 2, 4, 65, 0, 0, 0, 0, 'Valecna sekera (sekera T2 E)'),
    (91069, 5, 3, 2, 65, 0, 0, 0, 0, 'Runova sekera (sekera T3 U)'),
    (91070, 5, 3, 3, 65, 0, 0, 0, 0, 'Runova sekera (sekera T3 R)'),
    (91071, 5, 3, 4, 65, 0, 0, 0, 0, 'Runova sekera (sekera T3 E)'),
    (91072, 5, 1, 2, 448, 0, 0, 0, 0, 'Jasanova hul (hul T1 U)'),
    (91073, 5, 1, 3, 448, 0, 0, 0, 0, 'Jasanova hul (hul T1 R)'),
    (91074, 5, 1, 4, 448, 0, 0, 0, 0, 'Jasanova hul (hul T1 E)'),
    (91075, 5, 2, 2, 448, 0, 0, 0, 0, 'Carodejna hul (hul T2 U)'),
    (91076, 5, 2, 3, 448, 0, 0, 0, 0, 'Carodejna hul (hul T2 R)'),
    (91077, 5, 2, 4, 448, 0, 0, 0, 0, 'Carodejna hul (hul T2 E)'),
    (91078, 5, 3, 2, 448, 0, 0, 0, 0, 'Runova hul (hul T3 U)'),
    (91079, 5, 3, 3, 448, 0, 0, 0, 0, 'Runova hul (hul T3 R)'),
    (91080, 5, 3, 4, 448, 0, 0, 0, 0, 'Runova hul (hul T3 E)'),
    (91081, 6, 1, 2, 4, 0, 0, 0, 0, 'Lovecky luk (luk T1 U)'),
    (91082, 6, 1, 3, 4, 0, 0, 0, 0, 'Lovecky luk (luk T1 R)'),
    (91083, 6, 1, 4, 4, 0, 0, 0, 0, 'Lovecky luk (luk T1 E)'),
    (91084, 6, 2, 2, 4, 0, 0, 0, 0, 'Dlouhy luk (luk T2 U)'),
    (91085, 6, 2, 3, 4, 0, 0, 0, 0, 'Dlouhy luk (luk T2 R)'),
    (91086, 6, 2, 4, 4, 0, 0, 0, 0, 'Dlouhy luk (luk T2 E)'),
    (91087, 6, 3, 2, 4, 0, 0, 0, 0, 'Runovy luk (luk T3 U)'),
    (91088, 6, 3, 3, 4, 0, 0, 0, 0, 'Runovy luk (luk T3 R)'),
    (91089, 6, 3, 4, 4, 0, 0, 0, 0, 'Runovy luk (luk T3 E)'),
    (91090, 6, 1, 2, 4, 0, 0, 0, 0, 'Puska (puska T1 U)'),
    (91091, 6, 1, 3, 4, 0, 0, 0, 0, 'Puska (puska T1 R)'),
    (91092, 6, 1, 4, 4, 0, 0, 0, 0, 'Puska (puska T1 E)'),
    (91093, 6, 2, 2, 4, 0, 0, 0, 0, 'Musketa (puska T2 U)'),
    (91094, 6, 2, 3, 4, 0, 0, 0, 0, 'Musketa (puska T2 R)'),
    (91095, 6, 2, 4, 4, 0, 0, 0, 0, 'Musketa (puska T2 E)'),
    (91096, 6, 3, 2, 4, 0, 0, 0, 0, 'Runova puska (puska T3 U)'),
    (91097, 6, 3, 3, 4, 0, 0, 0, 0, 'Runova puska (puska T3 R)'),
    (91098, 6, 3, 4, 4, 0, 0, 0, 0, 'Runova puska (puska T3 E)'),
    (91200, 8, 0, 3, 0, 1, 5, 300000, 0, 'Zarivy Ankh vzkriseni (trinket 1 R)'),
    (91201, 8, 0, 2, 0, 2, 3, 300000, 0, 'Opotrebovany Utheruv stit (trinket 2 U)'),
    (91202, 8, 0, 3, 0, 2, 5, 300000, 0, 'Zarivy Utheruv stit (trinket 2 R)'),
    (91203, 8, 0, 4, 0, 2, 8, 300000, 0, 'Prastary Utheruv stit (trinket 2 E)'),
    (91204, 8, 0, 2, 0, 3, 1, 0, 0, 'Opotrebovany Hand of Midas (trinket 3 U)'),
    (91205, 8, 0, 3, 0, 3, 2, 0, 0, 'Zarivy Hand of Midas (trinket 3 R)'),
    (91206, 8, 0, 4, 0, 3, 3, 0, 0, 'Prastary Hand of Midas (trinket 3 E)'),
    (91207, 8, 0, 2, 0, 4, 15, 0, 0, 'Opotrebovany Cloak of Flames (trinket 4 U)'),
    (91208, 8, 0, 3, 0, 4, 30, 0, 0, 'Zarivy Cloak of Flames (trinket 4 R)'),
    (91209, 8, 0, 4, 0, 4, 45, 0, 0, 'Prastary Cloak of Flames (trinket 4 E)'),
    (91210, 8, 0, 2, 0, 5, 5, 0, 0, 'Opotrebovany Gem of Echoes (trinket 5 U)'),
    (91211, 8, 0, 3, 0, 5, 10, 0, 0, 'Zarivy Gem of Echoes (trinket 5 R)'),
    (91212, 8, 0, 4, 0, 5, 15, 0, 0, 'Prastary Gem of Echoes (trinket 5 E)'),
    (91213, 8, 0, 2, 0, 6, 10, 0, 0, 'Opotrebovana Book of Knowledge (trinket 6 U)'),
    (91214, 8, 0, 3, 0, 6, 15, 0, 0, 'Zariva Book of Knowledge (trinket 6 R)'),
    (91215, 8, 0, 4, 0, 6, 20, 0, 0, 'Prastara Book of Knowledge (trinket 6 E)'),
    (91216, 8, 0, 2, 0, 7, 30, 0, 0, 'Opotrebovany Four-leaf Clover (trinket 7 U)'),
    (91217, 8, 0, 3, 0, 7, 50, 0, 0, 'Zarivy Four-leaf Clover (trinket 7 R)'),
    (91218, 8, 0, 4, 0, 7, 70, 0, 0, 'Prastary Four-leaf Clover (trinket 7 E)'),
    (91219, 8, 0, 2, 0, 8, 5, 0, 0, 'Opotrebovany Building Hammer (trinket 8 U)'),
    (91220, 8, 0, 3, 0, 8, 10, 0, 0, 'Zarivy Building Hammer (trinket 8 R)'),
    (91221, 8, 0, 4, 0, 8, 15, 0, 0, 'Prastary Building Hammer (trinket 8 E)'),
    (91222, 8, 0, 2, 0, 9, 3, 0, 0, 'Opotrebovany Upiri tesak (trinket 9 U)'),
    (91223, 8, 0, 3, 0, 9, 5, 0, 0, 'Zarivy Upiri tesak (trinket 9 R)'),
    (91224, 8, 0, 4, 0, 9, 8, 0, 0, 'Prastary Upiri tesak (trinket 9 E)'),
    (91225, 8, 0, 2, 0, 10, 5, 0, 0, 'Opotrebovany Prapor velitele (trinket 10 U)'),
    (91226, 8, 0, 3, 0, 10, 10, 0, 0, 'Zarivy Prapor velitele (trinket 10 R)'),
    (91227, 8, 0, 4, 0, 10, 15, 0, 0, 'Prastary Prapor velitele (trinket 10 E)'),
    (91228, 8, 0, 2, 0, 11, 10, 0, 0, 'Opotrebovany Kamen strazce (trinket 11 U)'),
    (91229, 8, 0, 3, 0, 11, 15, 0, 0, 'Zarivy Kamen strazce (trinket 11 R)'),
    (91230, 8, 0, 4, 0, 11, 20, 0, 0, 'Prastary Kamen strazce (trinket 11 E)'),
    (91231, 8, 0, 2, 0, 12, 2, 0, 0, 'Opotrebovane Presypaci hodiny (trinket 12 U)'),
    (91232, 8, 0, 3, 0, 12, 3, 0, 0, 'Zarive Presypaci hodiny (trinket 12 R)'),
    (91233, 8, 0, 4, 0, 12, 4, 0, 0, 'Prastare Presypaci hodiny (trinket 12 E)'),
    (91234, 8, 0, 2, 0, 13, 10, 0, 0, 'Opotrebovany Roh zurivosti (trinket 13 U)'),
    (91235, 8, 0, 3, 0, 13, 20, 0, 0, 'Zarivy Roh zurivosti (trinket 13 R)'),
    (91236, 8, 0, 4, 0, 13, 30, 0, 0, 'Prastary Roh zurivosti (trinket 13 E)'),
    (91237, 8, 0, 2, 0, 14, 10, 0, 0, 'Opotrebovany Mrazivy krystal (trinket 14 U)'),
    (91238, 8, 0, 3, 0, 14, 15, 0, 0, 'Zarivy Mrazivy krystal (trinket 14 R)'),
    (91239, 8, 0, 4, 0, 14, 20, 0, 0, 'Prastary Mrazivy krystal (trinket 14 E)'),
    (91240, 8, 0, 2, 0, 15, 8, 0, 0, 'Opotrebovany Amulet boure (trinket 15 U)'),
    (91241, 8, 0, 3, 0, 15, 12, 0, 0, 'Zarivy Amulet boure (trinket 15 R)'),
    (91242, 8, 0, 4, 0, 15, 16, 0, 0, 'Prastary Amulet boure (trinket 15 E)'),
    (91243, 8, 0, 2, 0, 16, 20, 0, 0, 'Opotrebovany Trnity idol (trinket 16 U)'),
    (91244, 8, 0, 3, 0, 16, 35, 0, 0, 'Zarivy Trnity idol (trinket 16 R)'),
    (91245, 8, 0, 4, 0, 16, 50, 0, 0, 'Prastary Trnity idol (trinket 16 E)'),
    (91246, 8, 0, 2, 0, 17, 10, 0, 0, 'Opotrebovany Zloduv mesec (trinket 17 U)'),
    (91247, 8, 0, 3, 0, 17, 20, 0, 0, 'Zarivy Zloduv mesec (trinket 17 R)'),
    (91248, 8, 0, 4, 0, 17, 30, 0, 0, 'Prastary Zloduv mesec (trinket 17 E)'),
    (91300, 5, 1, 5, 1, 0, 0, 0, 1, 'Vichrova sekera (legendary 1 T1)'),
    (91301, 5, 2, 5, 1, 0, 0, 0, 1, 'Vichrova sekera (legendary 1 T2)'),
    (91302, 5, 3, 5, 1, 0, 0, 0, 1, 'Vichrova sekera (legendary 1 T3)'),
    (91303, 4, 1, 5, 1, 0, 0, 0, 2, 'Hromova pecet (legendary 2 T1)'),
    (91304, 4, 2, 5, 1, 0, 0, 0, 2, 'Hromova pecet (legendary 2 T2)'),
    (91305, 4, 3, 5, 1, 0, 0, 0, 2, 'Hromova pecet (legendary 2 T3)'),
    (91306, 6, 1, 5, 4, 0, 0, 0, 3, 'Struna tisice sipu (legendary 3 T1)'),
    (91307, 6, 2, 5, 4, 0, 0, 0, 3, 'Struna tisice sipu (legendary 3 T2)'),
    (91308, 6, 3, 5, 4, 0, 0, 0, 3, 'Struna tisice sipu (legendary 3 T3)'),
    (91309, 8, 1, 5, 4, 0, 0, 0, 4, 'Lovcova trofej (legendary 4 T1)'),
    (91310, 8, 2, 5, 4, 0, 0, 0, 4, 'Lovcova trofej (legendary 4 T2)'),
    (91311, 8, 3, 5, 4, 0, 0, 0, 4, 'Lovcova trofej (legendary 4 T3)'),
    (91312, 5, 1, 5, 128, 0, 0, 0, 5, 'Hul plamenneho srdce (legendary 5 T1)'),
    (91313, 5, 2, 5, 128, 0, 0, 0, 5, 'Hul plamenneho srdce (legendary 5 T2)'),
    (91314, 5, 3, 5, 128, 0, 0, 0, 5, 'Hul plamenneho srdce (legendary 5 T3)'),
    (91315, 4, 1, 5, 128, 0, 0, 0, 6, 'Prsten vecne zimy (legendary 6 T1)'),
    (91316, 4, 2, 5, 128, 0, 0, 0, 6, 'Prsten vecne zimy (legendary 6 T2)'),
    (91317, 4, 3, 5, 128, 0, 0, 0, 6, 'Prsten vecne zimy (legendary 6 T3)'),
    (91318, 5, 1, 5, 256, 0, 0, 0, 7, 'Hul morove duse (legendary 7 T1)'),
    (91319, 5, 2, 5, 256, 0, 0, 0, 7, 'Hul morove duse (legendary 7 T2)'),
    (91320, 5, 3, 5, 256, 0, 0, 0, 7, 'Hul morove duse (legendary 7 T3)'),
    (91321, 8, 1, 5, 256, 0, 0, 0, 8, 'Lebka zatracence (legendary 8 T1)'),
    (91322, 8, 2, 5, 256, 0, 0, 0, 8, 'Lebka zatracence (legendary 8 T2)'),
    (91323, 8, 3, 5, 256, 0, 0, 0, 8, 'Lebka zatracence (legendary 8 T3)'),
    (91324, 5, 1, 5, 64, 0, 0, 0, 9, 'Sekera bouri (legendary 9 T1)'),
    (91325, 5, 2, 5, 64, 0, 0, 0, 9, 'Sekera bouri (legendary 9 T2)'),
    (91326, 5, 3, 5, 64, 0, 0, 0, 9, 'Sekera bouri (legendary 9 T3)'),
    (91327, 4, 1, 5, 64, 0, 0, 0, 10, 'Prsten zhaveho jadra (legendary 10 T1)'),
    (91328, 4, 2, 5, 64, 0, 0, 0, 10, 'Prsten zhaveho jadra (legendary 10 T2)'),
    (91329, 4, 3, 5, 64, 0, 0, 0, 10, 'Prsten zhaveho jadra (legendary 10 T3)'),
    (91330, 5, 1, 5, 64, 0, 0, 0, 11, 'Hul prilivu (legendary 11 T1)'),
    (91331, 5, 2, 5, 64, 0, 0, 0, 11, 'Hul prilivu (legendary 11 T2)'),
    (91332, 5, 3, 5, 64, 0, 0, 0, 11, 'Hul prilivu (legendary 11 T3)'),
    (91333, 4, 1, 5, 64, 0, 0, 0, 12, 'Pecet predku (legendary 12 T1)'),
    (91334, 4, 2, 5, 64, 0, 0, 0, 12, 'Pecet predku (legendary 12 T2)'),
    (91335, 4, 3, 5, 64, 0, 0, 0, 12, 'Pecet predku (legendary 12 T3)');

-- ---- hd_affix ----------------------------------------------------------------------------------
-- pool: D obranne (stit), S jen stit, O utocne (zbran, luk, legendary trinket), C jen nabidka podle classy.
-- Helma, hrudnik, nohy, boty a prsten hazi z nabidky classy hrdiny (hd_items.h HD_CLASS_AFFIXES_*), ne podle pool.
-- Rozsah pro tier 1; tier 2 a 3: hodnoty x1,5 a x2, procenta (pct) x1,25 a x1,5. Legendary: horni polovina Epic.
DROP TABLE IF EXISTS `hd_affix`;
CREATE TABLE `hd_affix` (
    `affix`   TINYINT UNSIGNED NOT NULL,   -- HdAffix (hd_items.h)
    `rarity`  TINYINT UNSIGNED NOT NULL,   -- 2 Uncommon, 3 Rare, 4 Epic
    `pool`    CHAR(1) NOT NULL,
    `pct`     TINYINT UNSIGNED NOT NULL,   -- 1 = procenta (mensi nasobek urovne)
    `min`     INT UNSIGNED NOT NULL,
    `max`     INT UNSIGNED NOT NULL,
    `name`    VARCHAR(32) NOT NULL,
    PRIMARY KEY (`affix`, `rarity`)
);
INSERT INTO `hd_affix` (`affix`, `rarity`, `pool`, `pct`, `min`, `max`, `name`) VALUES
    (1, 2, 'D', 0, 4, 8, 'luck'),
    (1, 3, 'D', 0, 8, 14, 'luck'),
    (1, 4, 'D', 0, 14, 22, 'luck'),
    (2, 2, 'D', 0, 15, 30, 'health'),
    (2, 3, 'D', 0, 30, 60, 'health'),
    (2, 4, 'D', 0, 60, 100, 'health'),
    (3, 2, 'D', 0, 20, 50, 'armor'),
    (3, 3, 'D', 0, 50, 100, 'armor'),
    (3, 4, 'D', 0, 100, 180, 'armor'),
    (4, 2, 'D', 0, 2, 5, 'regen'),
    (4, 3, 'D', 0, 5, 10, 'regen'),
    (4, 4, 'D', 0, 10, 18, 'regen'),
    (5, 2, 'D', 1, 1, 2, 'dodge'),
    (5, 3, 'D', 1, 2, 4, 'dodge'),
    (5, 4, 'D', 1, 4, 6, 'dodge'),
    (6, 2, 'S', 1, 3, 6, 'block'),
    (6, 3, 'S', 1, 6, 10, 'block'),
    (6, 4, 'S', 1, 10, 15, 'block'),
    (7, 2, 'S', 0, 5, 10, 'block_value'),
    (7, 3, 'S', 0, 10, 20, 'block_value'),
    (7, 4, 'S', 0, 20, 35, 'block_value'),
    (8, 2, 'O', 0, 2, 6, 'spell_power'),
    (8, 3, 'O', 0, 5, 12, 'spell_power'),
    (8, 4, 'O', 0, 10, 20, 'spell_power'),
    (9, 2, 'O', 0, 5, 12, 'attack_power'),
    (9, 3, 'O', 0, 10, 25, 'attack_power'),
    (9, 4, 'O', 0, 20, 40, 'attack_power'),
    (10, 2, 'O', 1, 1, 2, 'crit'),
    (10, 3, 'O', 1, 2, 4, 'crit'),
    (10, 4, 'O', 1, 4, 6, 'crit'),
    (11, 2, 'O', 1, 5, 10, 'crit_damage'),
    (11, 3, 'O', 1, 10, 20, 'crit_damage'),
    (11, 4, 'O', 1, 20, 30, 'crit_damage'),
    (12, 2, 'O', 1, 2, 4, 'cooldown'),
    (12, 3, 'O', 1, 4, 7, 'cooldown'),
    (12, 4, 'O', 1, 7, 10, 'cooldown'),
    (13, 2, 'C', 0, 10, 20, 'mana'),
    (13, 3, 'C', 0, 20, 40, 'mana'),
    (13, 4, 'C', 0, 40, 70, 'mana'),
    (14, 2, 'C', 0, 5, 10, 'rage'),
    (14, 3, 'C', 0, 10, 18, 'rage'),
    (14, 4, 'C', 0, 18, 30, 'rage');
