-- Hero Defense na WotLK: mene dropu z beznych nepratel a elita na zavolani (changelog 30). Soubor jde spustit
-- opakovane.
--
-- Drop: bezny nepritel dropuje jen s loot_normal_pct % dosavadni sance, miniboss vlny (vlastnost elite) s celou.
--
-- Elita na zavolani: hrac si ve stavebni fazi u Vyvolavace elit ve sve arene zavola do pristi vlny elitu.
-- Jeden nahodny nepritel jeho areny (i miniboss, boss ne) pak ma champion_health_pct zivotu
-- a champion_damage_pct rany, da champion_reward_pct goldu a XP a po smrti v arene vzdy kus vybavy
-- (hd_game_champion.cpp). Zavolat jde nejdriv do vlny champion_from_wave: 11, tedy az po prvnim bossovi,
-- drive by byla skoro bez rizika. V kodu a v nastaveni se ji rika "champion", "elite" uz znamena
-- minibosse vlny.
--
-- Vzhled Vyvolavace elit uz hra pouziva (eredar, stitonos vlny 15): zmenseny klient (tools/klient) se nemeni.

DELETE FROM `hd_config` WHERE `name` IN
    ('loot_normal_pct', 'champion_health_pct', 'champion_damage_pct', 'champion_reward_pct', 'champion_from_wave');
INSERT INTO `hd_config` (`name`, `value`, `comment`) VALUES
('loot_normal_pct', 50, 'drop gearu: bezny nepritel jen s tolika % sance z loot_xp, miniboss vlny s celou'),
('champion_health_pct', 200, 'elita na zavolani (Vyvolavac elit): zivoty v % bezneho nepritele vlny'),
('champion_damage_pct', 200, 'elita na zavolani: rana (i vybuch minibosse a strela) v % bezneho nepritele vlny'),
('champion_reward_pct', 200, 'elita na zavolani: goldy a XP za zabiti v % bezneho nepritele vlny'),
('champion_from_wave', 11, 'elita na zavolani: nejdriv do vlny s timto cislem (11 = az po prvnim bossovi)');

-- Vyvolavac elit: stoji v arene kazdeho hrace vedle Cerneho trhu (HdGame::SpawnMerchants), jen rozhovor.
-- Radek je kopie sablony 90009 (Cerny trh) s rozhovorem misto obchodu.
DELETE FROM `creature_template` WHERE `entry` = 90010;
INSERT INTO `creature_template`
    (`entry`, `name`, `subname`, `gossip_menu_id`, `minlevel`, `maxlevel`, `exp`, `faction`, `npcflag`, `speed_walk`,
     `speed_run`, `detection_range`, `rank`, `dmgschool`, `DamageModifier`, `BaseAttackTime`, `RangeAttackTime`,
     `unit_class`, `unit_flags`, `family`, `type`, `lootid`, `pickpocketloot`, `skinloot`, `mingold`, `maxgold`,
     `AIName`, `MovementType`, `HealthModifier`, `ManaModifier`, `ArmorModifier`, `ExperienceModifier`,
     `RegenHealth`, `flags_extra`, `ScriptName`) VALUES
(90010, 'Vyvolavac elit', 'Elita do pristi vlny', 0, 60, 60, 0, 35, 1, 1, 1.14286, 18, 0, 0, 1, 2000, 2000, 1, 0, 0,
    7, 0, 0, 0, 0, 0, '', 0, 1.1, 1, 1, 1, 0, 2, 'hd_champion_caller');
DELETE FROM `creature_template_model` WHERE `CreatureID` = 90010;
INSERT INTO `creature_template_model` (`CreatureID`, `Idx`, `CreatureDisplayID`, `DisplayScale`, `Probability`) VALUES
(90010, 0, 19359, 1.346, 1);
DELETE FROM `creature_template_addon` WHERE `entry` = 90010;
INSERT INTO `creature_template_addon` (`entry`, `visibilityDistanceType`) VALUES
(90010, 4);
