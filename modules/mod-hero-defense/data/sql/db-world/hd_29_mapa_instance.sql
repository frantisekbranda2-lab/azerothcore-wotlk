-- Hero Defense: mapa instance (changelog 45). Kazda hra bezi ve vlastni instanci mapy 900: je to
-- vyrez Kalimdoru kolem hradu (stejny teren, klient ji kresli jako Kalimdor), ale typu dungeon,
-- takze jadro pro kazde lobby vytvori samostatnou kopii. Soubory terenu pro mapu 900 vyrabi
-- tools/data/mapa_instance.sh (kopie dlazdic mapy 1 kolem hradu).

-- Radek mapy (prepis Map.dbc z databaze). Hodnoty jako Kalimdor (nacitaci obrazovka 3), jen typ 1
-- (dungeon) a bez vchodu ve svete (CorpseMapID -1).
DELETE FROM `map_dbc` WHERE `ID` = 900;
INSERT INTO `map_dbc` (`ID`, `Directory`, `InstanceType`, `Flags`, `PVP`, `MapName_Lang_enUS`, `MapName_Lang_Mask`,
    `AreaTableID`, `LoadingScreenID`, `MinimapIconScale`, `CorpseMapID`, `CorpseX`, `CorpseY`, `TimeOfDayOverride`,
    `ExpansionID`, `RaidOffset`, `MaxPlayers`)
VALUES (900, 'Kalimdor', 1, 0, 0, 'Hero Defense', 16712190, 0, 3, 1, -1, 0, 0, -1, 0, 0, 250);

-- Obtiznost 0 (normal): bez resetu. Lobby neni kapacitne omezene (hraje nejvys 8, ostatni se
-- divaji), strop 250 hracu v instanci je jen pojistka.
DELETE FROM `mapdifficulty_dbc` WHERE `MapID` = 900;
INSERT INTO `mapdifficulty_dbc` (`ID`, `MapID`, `Difficulty`, `Message_Lang_Mask`, `RaidDuration`, `MaxPlayers`, `Difficultystring`)
VALUES (9000, 900, 0, 16712190, 0, 250, '');

DELETE FROM `instance_template` WHERE `map` = 900;
INSERT INTO `instance_template` (`map`, `parent`, `script`, `allowMount`) VALUES (900, 1, '', 1);

-- Hrad (jediny spawn hry v databazi, pomocniky si vyvola sam) se stehuje ze spolecneho sveta do
-- mapy instance: kazda instance tak ma vlastni hrad a vlastni hru. Spolecny svet u hradu zanika.
DELETE FROM `creature` WHERE `guid` = 9000001;
UPDATE `creature` SET `map` = 900 WHERE `guid` = 9000000;

-- Vchod do mapy instance: misto pred hradem (jako hd_06_tvorba_postav.sql). Jadro sem postavi
-- hrdinu, ktery vstupuje do jine instance, nez ve ktere byl ulozen (nove lobby), a bez vchodu by
-- ho poslalo domu na mapu 1. Spoustec sam lezi mimo oblast hry a nikdo do nej nevstoupi.
DELETE FROM `areatrigger` WHERE `entry` = 90000;
INSERT INTO `areatrigger` (`entry`, `map`, `x`, `y`, `z`, `radius`, `length`, `width`, `height`, `orientation`)
VALUES (90000, 1, 0, 0, -5000, 1, 0, 0, 0, 0);
DELETE FROM `areatrigger_teleport` WHERE `ID` = 90000;
INSERT INTO `areatrigger_teleport` (`ID`, `Name`, `target_map`, `target_position_x`, `target_position_y`, `target_position_z`, `target_orientation`)
VALUES (90000, 'Hero Defense: vchod do instance hry', 900, -6180, -3728, -58.75, 1.5708);

-- Nove postavy se zakladaji na mape 1 (misto tvorby postavy jadro na mape instance nedovoli) a na
-- mapu instance je server prepise pred vstupem do sveta (hd_lobby.cpp, BeforeEnterWorld).
UPDATE `playercreateinfo` SET `map` = 1;
