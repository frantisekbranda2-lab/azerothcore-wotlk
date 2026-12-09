-- Hero Defense: tanky na zavodisti - kouzla v bezne liste a strelba (changelog 52).
--
-- Tank ma tri kouzla (lista akci vozidla):
--   1  62299 Speed Boost            zrychleni na 5 s
--   2  34154 Cannon                 strela na tank pred sebou, 4 s cooldown (kouzlo tonku z Darkmoon
--                                   Faire; ve svete ho zadny tvor nepouziva)
--   3  50630 Eject All Passengers   vystoupit
DELETE FROM `creature_template_spell` WHERE `CreatureID` IN (91000, 91001);
INSERT INTO `creature_template_spell` (`CreatureID`, `Index`, `Spell`) VALUES
    (91000, 0, 62299), (91000, 1, 34154), (91000, 2, 50630),
    (91001, 0, 62299), (91001, 1, 34154), (91001, 2, 50630);

-- Cannon miri kuzelem pred tank a zasahuje jen tvory podle podminek: jen tanky hry.
DELETE FROM `conditions` WHERE `SourceTypeOrReferenceId` = 13 AND `SourceEntry` = 34154;
INSERT INTO `conditions` (`SourceTypeOrReferenceId`, `SourceGroup`, `SourceEntry`, `SourceId`, `ElseGroup`,
    `ConditionTypeOrReference`, `ConditionTarget`, `ConditionValue1`, `ConditionValue2`, `ConditionValue3`,
    `NegativeCondition`, `ErrorType`, `ErrorTextId`, `ScriptName`, `Comment`) VALUES
    (13, 1, 34154, 0, 0, 31, 0, 3, 91000, 0, 0, 0, 0, '', 'Hero Defense: Cannon zasahuje tank gnomu'),
    (13, 1, 34154, 0, 1, 31, 0, 3, 91001, 0, 0, 0, 0, '', 'Hero Defense: Cannon zasahuje tank goblinu');

-- Zasah ubira pevny dil zivotu a znici tank (hd_raceway.cpp).
DELETE FROM `spell_script_names` WHERE `spell_id` = 34154;
INSERT INTO `spell_script_names` (`spell_id`, `ScriptName`) VALUES (34154, 'spell_hd_tank_cannon');

-- Zivoty se samy nedoplnuji: poskozeni vydrzi do zniceni nebo do navratu tanku na misto.
UPDATE `creature_template` SET `RegenHealth` = 0 WHERE `entry` IN (91000, 91001);
-- Tvor bez doplnovani zivotu se nacita se zivoty ze spawnu (vychozi 1): hodnota nad maximem
-- znamena plne zivoty.
UPDATE `creature` SET `curhealth` = 1000000 WHERE `guid` IN (9000010, 9000011);

-- Kuzel mireni 90 stupnu (vychozi 60): tank se otaci pomalu a miri celym trupem.
DELETE FROM `spell_cone` WHERE `ID` = 34154;
INSERT INTO `spell_cone` (`ID`, `ConeDegrees`) VALUES (34154, 90);
