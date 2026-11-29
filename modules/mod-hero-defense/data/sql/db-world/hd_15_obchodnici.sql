-- Hero Defense: nabidka zkusebnich obchodniku (podle hero_defense_test_vendors.sql verze 1.12).
-- Jde spustit opakovane. Projevi se po restartu serveru nebo po prikazu ".reload npc_vendor".
--
-- Sablony obchodniku (90070 az 90079, skript hd_test_vendor) uz v databazi jsou (hd_02_npc.sql),
-- chybela jim nabidka. Kazdy prodava cely pool predmetu sveho druhu (hd_item.kind 0 az 8: helmy,
-- hrudniky, nohy, boty, prsteny, zbrane, luky a pusky, stity, trinkety), posledni legendarni kusy.
-- Vyvolava je vyvojar prikazem DEV;vendor;<druh> a obchodovat s nimi smi jen on (HdVendorAllowed).
-- Predmety jsou zdarma (item_template.BuyPrice je u poolu 0 uz z exportu).
--
-- Cerny trh (90009) tabulku nepouziva: nabidku s modifikatory a cenami posila skript
-- (HeroDefense_VendorList). Tester (90006) a Knihovnik (90007) neprodavaji nic.
DELETE FROM `npc_vendor` WHERE `entry` BETWEEN 90070 AND 90079;
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`)
SELECT 90070 + `kind`, `item` - 91000, `item`, 0, 0, 0 FROM `hd_item` WHERE `rarity` < 5 AND `kind` <= 8;
INSERT INTO `npc_vendor` (`entry`, `slot`, `item`, `maxcount`, `incrtime`, `ExtendedCost`)
SELECT 90079, `item` - 91000, `item`, 0, 0, 0 FROM `hd_item` WHERE `rarity` = 5;
DELETE FROM `npc_vendor` WHERE `entry` IN (90006, 90007, 90009);
