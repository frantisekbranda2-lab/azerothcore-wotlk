-- Hero Defense: oblast hry (Shimmering Flats na mape 1) bez cizich NPC a objektu, podle
-- hero_defense_region.sql verze 1.12. Jde spustit opakovane. Projevi se po restartu serveru.
--
-- Spawny se nemazou, jen vypnou: spawnMask = 0 znamena "v zadne obtiznosti mapy", server radek nacte,
-- ale nikam ho nepostavi (ObjectMgr::AddCreatureToGrid, AddGameobjectToGrid). Puvodni hodnoty jsou
-- v hd_region_disabled a kazdy beh je nejdriv vrati.
--  - NPC: vsechny cizi staticke spawny v oblasti hry (skorpioni, bazilisci, goblini ze zavodiste...).
--    Nase NPC (90000 az 90999) stavi skript, staticky je jen hrad.
--  - Objekty (byliny, rudy, bedny): do 270 yd od hradu, kde klient srovnava teren a nekresli objekty
--    mapy; visely by ve vzduchu.
-- Co se do zony presto dostane (putujici NPC), posle hrad domu (hd_castleAI::ClearZone).
--
-- Rozdil proti 1.12: tam se vypinala cizi NPC v celem svete a objekty vsude mimo oblast, protoze
-- server mel data map jen pro oblast hry. Tady ma server cely svet a hraci se mimo oblast nedostanou
-- (HeroDefense_TeleportAllowed), zbytek sveta se proto nechava byt.
--
-- Vratit vse:
--   UPDATE `creature` `c` JOIN `hd_region_disabled` `b` ON `b`.`kind` = 'c' AND `b`.`guid` = `c`.`guid` SET `c`.`spawnMask` = `b`.`spawnMask`;
--   UPDATE `gameobject` `g` JOIN `hd_region_disabled` `b` ON `b`.`kind` = 'g' AND `b`.`guid` = `g`.`guid` SET `g`.`spawnMask` = `b`.`spawnMask`;
--   DELETE FROM `hd_region_disabled`;

SET @map = 1, @minx = -7000, @maxx = -5200, @miny = -4700, @maxy = -3050;
SET @cx = -6180, @cy = -3710, @go_hide = 270;

CREATE TABLE IF NOT EXISTS `hd_region_disabled` (
    `kind`      CHAR(1) NOT NULL,           -- c = creature, g = gameobject
    `guid`      INT UNSIGNED NOT NULL,
    `spawnMask` TINYINT UNSIGNED NOT NULL,
    PRIMARY KEY (`kind`, `guid`)
);

-- Nejdriv vratit predchozi beh.
UPDATE `creature` `c` JOIN `hd_region_disabled` `b` ON `b`.`kind` = 'c' AND `b`.`guid` = `c`.`guid` SET `c`.`spawnMask` = `b`.`spawnMask`;
UPDATE `gameobject` `g` JOIN `hd_region_disabled` `b` ON `b`.`kind` = 'g' AND `b`.`guid` = `g`.`guid` SET `g`.`spawnMask` = `b`.`spawnMask`;
DELETE FROM `hd_region_disabled`;

-- ---- NPC ----------------------------------------------------------------------------------
INSERT INTO `hd_region_disabled` (`kind`, `guid`, `spawnMask`)
SELECT 'c', `guid`, `spawnMask` FROM `creature`
WHERE `map` = @map AND `position_x` BETWEEN @minx AND @maxx AND `position_y` BETWEEN @miny AND @maxy
  AND `id` NOT BETWEEN 90000 AND 90999 AND `spawnMask` <> 0;
UPDATE `creature` `c` JOIN `hd_region_disabled` `b` ON `b`.`kind` = 'c' AND `b`.`guid` = `c`.`guid`
SET `c`.`spawnMask` = 0;

-- ---- objekty ------------------------------------------------------------------------------
INSERT INTO `hd_region_disabled` (`kind`, `guid`, `spawnMask`)
SELECT 'g', `guid`, `spawnMask` FROM `gameobject`
WHERE `map` = @map AND POW(`position_x` - @cx, 2) + POW(`position_y` - @cy, 2) < @go_hide * @go_hide
  AND `id` NOT BETWEEN 90000 AND 90999 AND `spawnMask` <> 0;
UPDATE `gameobject` `g` JOIN `hd_region_disabled` `b` ON `b`.`kind` = 'g' AND `b`.`guid` = `g`.`guid`
SET `g`.`spawnMask` = 0;
