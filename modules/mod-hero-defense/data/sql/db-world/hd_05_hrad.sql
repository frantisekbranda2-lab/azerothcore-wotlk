-- Hero Defense: hrad ve svete (mapa 1, Shimmering Flats).

-- Hrad stoji na miste, pro ktere je postaveny teren v klientu (hd_defs.h: HD_CASTLE_*).
DELETE FROM `creature` WHERE `id` = 90000;
INSERT INTO `creature` (`guid`, `id`, `map`, `spawnMask`, `phaseMask`, `position_x`, `position_y`, `position_z`, `orientation`, `spawntimesecs`, `wander_distance`, `MovementType`, `Comment`) VALUES (9000000, 90000, 1, 1, 1, -6180, -3710, -58.75, 4.7124, 30, 0, 0, 'Hero Defense: hrad');
