-- Hero Defense: startovni vybava hrdinu jako ve verzi 1.12. GENEROVANO: tools/prevod/gen_start_gear.js,
-- neupravovat rucne. Jde spustit opakovane. Projevi se po restartu serveru.
--
-- AzerothCore ma puvodni startovni vybavu v CharStartOutfit.dbc; tabulka playercreateinfo_item ji
-- doplnuje: mnozstvi -1 predmet z vybavy v DBC vyradi, kladne mnozstvi predmet prida. Modul bere
-- startovni vybavu hrdiny z teto tabulky (HdResetGear na zacatku hry, HdTidyStartGear).
--
-- 1) Puvodni vybava 5 class hry pryc (kosile, jidlo, Hearthstone, munice, zbrane mimo sloty hry
--    a vybava, ktera se lisi podle rasy).
-- 2) Vybava hry, stejna pro vsechny rasy: nohy, boty, u casteru roba, a zbran (Ranged puska, Melee
--    mec, casteri hul). Shaman zacina bez zbrane, stit Warriora dava modul (HdEnsureClassBonus).
DELETE FROM `playercreateinfo_item` WHERE `class` IN (1, 3, 7, 8, 9);

INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(1, 1, 38, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 1, 39, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 1, 40, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 1, 49778, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(2, 1, 139, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 1, 140, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 1, 6125, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 1, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(3, 1, 38, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 1, 39, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 1, 40, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 1, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(4, 1, 6120, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 1, 6121, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 1, 6122, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 1, 49778, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(5, 1, 139, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 1, 140, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 1, 6125, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 1, 49778, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(6, 1, 139, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 1, 2361, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 1, 6125, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(7, 1, 38, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 1, 39, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 1, 40, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 1, 49778, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(8, 1, 139, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 1, 6125, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 1, 25861, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 1, 49778, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(11, 1, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 1, 23346, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 1, 23473, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 1, 23474, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 1, 23475, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(2, 3, 127, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 2101, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 2504, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 2512, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 6126, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 6127, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(3, 3, 129, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 147, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 148, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 2102, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 2508, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 2516, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(4, 3, 129, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 147, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 148, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 2101, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 2504, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 2512, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(4, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(6, 3, 127, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 3, 2102, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 3, 2508, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 3, 2516, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 3, 6126, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(8, 3, 127, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 3, 2101, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 3, 2504, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 3, 2512, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 3, 6126, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(10, 3, 2101, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 2512, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 20899, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 20900, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 20901, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 3, 20980, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(11, 3, 2101, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 2512, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 12282, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 23344, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 23345, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 23347, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 3, 23348, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(2, 7, 36, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 7, 153, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 7, 154, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 7, 2362, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 7, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(6, 7, 36, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 7, 153, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 7, 154, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 7, 2362, -1, 'Hero Defense: puvodni vybava pryc'),
(6, 7, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(8, 7, 36, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 7, 2362, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 7, 6134, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 7, 6135, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 7, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(11, 7, 36, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 7, 2362, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 7, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 7, 23344, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 7, 23345, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 7, 23348, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(1, 8, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 8, 55, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 8, 56, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 8, 1395, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 8, 6096, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(3, 8, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 55, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 159, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 1395, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 4540, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 6096, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 6116, -1, 'Hero Defense: puvodni vybava pryc'),
(3, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(5, 8, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 8, 55, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 8, 1395, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 8, 6096, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 8, 6140, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(7, 8, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 8, 55, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 8, 56, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 8, 1395, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 8, 6096, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(8, 8, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 8, 55, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 8, 1395, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 8, 6096, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 8, 6140, -1, 'Hero Defense: puvodni vybava pryc'),
(8, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(10, 8, 6096, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 8, 20893, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 8, 20894, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 8, 20895, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 8, 20978, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(11, 8, 3661, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 8, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 8, 23473, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 8, 23478, -1, 'Hero Defense: puvodni vybava pryc'),
(11, 8, 23479, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(1, 9, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 9, 57, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 9, 59, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 9, 1396, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 9, 6097, -1, 'Hero Defense: puvodni vybava pryc'),
(1, 9, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(2, 9, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 9, 59, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 9, 1396, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 9, 6129, -1, 'Hero Defense: puvodni vybava pryc'),
(2, 9, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(5, 9, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 9, 59, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 9, 1396, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 9, 6129, -1, 'Hero Defense: puvodni vybava pryc'),
(5, 9, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(7, 9, 35, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 9, 57, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 9, 59, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 9, 1396, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 9, 6097, -1, 'Hero Defense: puvodni vybava pryc'),
(7, 9, 6948, -1, 'Hero Defense: puvodni vybava pryc');
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(10, 9, 59, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 9, 1396, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 9, 6097, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 9, 6948, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 9, 20892, -1, 'Hero Defense: puvodni vybava pryc'),
(10, 9, 20978, -1, 'Hero Defense: puvodni vybava pryc');

-- Melee (Warrior)
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(0, 1, 39, 1, 'Hero Defense: Recruit''s Pants'),
(0, 1, 40, 1, 'Hero Defense: Recruit''s Boots'),
(0, 1, 25, 1, 'Hero Defense: Worn Shortsword');
-- Ranged (Hunter)
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(0, 3, 147, 1, 'Hero Defense: Rugged Trapper''s Pants'),
(0, 3, 129, 1, 'Hero Defense: Rugged Trapper''s Boots'),
(0, 3, 2508, 1, 'Hero Defense: Old Blunderbuss');
-- Shaman
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(0, 7, 153, 1, 'Hero Defense: Primitive Kilt');
-- Spell (Mage)
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(0, 8, 56, 1, 'Hero Defense: Apprentice''s Robe'),
(0, 8, 1395, 1, 'Hero Defense: Apprentice''s Pants'),
(0, 8, 55, 1, 'Hero Defense: Apprentice''s Boots'),
(0, 8, 35, 1, 'Hero Defense: Bent Staff');
-- DoT (Warlock)
INSERT INTO `playercreateinfo_item` (`race`, `class`, `itemid`, `amount`, `Note`) VALUES
(0, 9, 57, 1, 'Hero Defense: Acolyte''s Robe'),
(0, 9, 1396, 1, 'Hero Defense: Acolyte''s Pants'),
(0, 9, 59, 1, 'Hero Defense: Acolyte''s Shoes'),
(0, 9, 35, 1, 'Hero Defense: Bent Staff');
