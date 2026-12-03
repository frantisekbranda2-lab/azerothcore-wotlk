-- Hero Defense na WotLK: schopnostem bossu se hur vyhyba (changelog 20, backlog 74). Soubor jde spustit
-- opakovane (hodnoty jsou cele, ne nasobky).
--
-- Plochy o 20 % vetsi v kazdem rozmeru, kteremu se hrdina vyhyba: polomer kruhu, dosah a uhel vysece,
-- sirka pruhu. Delka pruhu zustava (je to draha, kterou boss probehne nebo preleti). Velky Slam Velkeho
-- koda ma plochu jako driv. Schopnosti prichazeji o 20 % casteji (cooldown / 1,2); Prehrati Fel Reavera
-- ne, to bossovi skodi. Fel Reaver poklada dvakrat vic min.
--
-- Driv (hd_01_tabulky_hry.sql): Charge sirka 7, Boulder Shower polomer 5, salva polomer 6, plamen 25 yd
-- a 60 st., miny 7 kusu s vybuchem 5 yd a spoustou 2,5 yd, dech 30 yd a 60 st., zmrzla zem 4 yd,
-- Hluboky dech sirka 16; cooldowny 16, 20, 24 s (kodo), 18, 22, 26 s (Fel Reaver), 14, 40, 50 s
-- (Sindragosa).

-- Velky kodo (vlna 10): Charge, Slam, Boulder Shower
UPDATE `hd_boss_ability` SET `width` = 8.4, `cooldown_ms` = 13300 WHERE `boss` = 90003 AND `ability` = 1;
UPDATE `hd_boss_ability` SET `cooldown_ms` = 16700 WHERE `boss` = 90003 AND `ability` = 2;
UPDATE `hd_boss_ability` SET `radius` = 6, `cooldown_ms` = 20000 WHERE `boss` = 90003 AND `ability` = 3;

-- Fel Reaver (vlna 20): Pekelna salva, Pekelny plamen, Pekelne miny
UPDATE `hd_boss_ability` SET `radius` = 7.2, `cooldown_ms` = 15000 WHERE `boss` = 90011 AND `ability` = 4;
UPDATE `hd_boss_ability` SET `radius` = 30, `arc` = 72, `cooldown_ms` = 18300 WHERE `boss` = 90011 AND `ability` = 5;
UPDATE `hd_boss_ability` SET `count` = 14, `radius` = 6, `zone_radius` = 3, `cooldown_ms` = 21700
WHERE `boss` = 90011 AND `ability` = 6;

-- Sindragosa (vlna 30): Mrazivy dech, Hluboky dech, Mladata
UPDATE `hd_boss_ability` SET `radius` = 36, `arc` = 72, `zone_radius` = 4.8, `cooldown_ms` = 11700
WHERE `boss` = 90012 AND `ability` = 8;
UPDATE `hd_boss_ability` SET `width` = 19.2, `zone_radius` = 4.8, `cooldown_ms` = 33300
WHERE `boss` = 90012 AND `ability` = 9;
UPDATE `hd_boss_ability` SET `cooldown_ms` = 41700 WHERE `boss` = 90012 AND `ability` = 10;
