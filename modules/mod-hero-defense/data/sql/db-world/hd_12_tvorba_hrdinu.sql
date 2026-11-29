-- Hero Defense: tvorba hrdinu podle verze 1.12 (hero_defense_heroes.sql), cast pro AzerothCore.
-- Jde spustit opakovane. Projevi se po restartu serveru, u startovniho kouzla a listy az u nove postavy.
--
-- Co uz je jinde:
--   - start pred hradem: hd_06_tvorba_postav.sql,
--   - jen 5 class hry: modul (HdAccountBridge, hd_core_bridge.cpp),
--   - zadna kouzla class z WoW a zadne schopnosti rasy: jadro (Player::learnSkillRewardedSpells)
--     a uklid starsich postav v modulu (HdEnsureClassSkills),
--   - vybava jen do slotu hry: jadro (Player::FindEquipSlot) a modul (HdTidyStartGear).
-- Co se od 1.12 lisi: rasa muze byt jen takova, kterou 3.3.5a pro danou class zna (menu losuje
-- z nich); ve verzi 1.12 mohla byt kazda rasa kazdou z 5 class.

-- ---- startovni kouzlo class --------------------------------------------------------------
-- Cleave, Arcane Shot, Healing Wave, Fireball, Shadow Bolt (hd_hero_create_spells, start = 1).
-- Je to "zaklad" hrdiny v lobby (HdBaseSpells, hd_game_hero.cpp); ve hre si startovni kouzlo
-- vybira z karet.
DELETE FROM `playercreateinfo_spell_custom` WHERE `Note` LIKE 'Hero Defense:%';
INSERT INTO `playercreateinfo_spell_custom` (`racemask`, `classmask`, `Spell`, `Note`)
SELECT 0, 1 << (`class` - 1), `spell`, CONCAT('Hero Defense: ', `name`)
FROM `hd_hero_create_spells` WHERE `start` = 1 AND `class` IN (1, 3, 7, 8, 9);

-- ---- akcni lista nove postavy ------------------------------------------------------------
-- Jen startovni kouzlo na prvnim tlacitku. Puvodni lista (Utok, kouzla class z WoW, schopnosti
-- rasy, jidlo, listy postoju Warriora) do hry nepatri.
DELETE FROM `playercreateinfo_action` WHERE `class` IN (1, 3, 7, 8, 9);
INSERT INTO `playercreateinfo_action` (`race`, `class`, `button`, `action`, `type`)
SELECT `p`.`race`, `p`.`class`, 0, `h`.`spell`, 0
FROM `playercreateinfo` `p`
JOIN `hd_hero_create_spells` `h` ON `h`.`class` = `p`.`class` AND `h`.`start` = 1
WHERE `p`.`class` IN (1, 3, 7, 8, 9);

-- ---- rasa je jen vzhled: stejne staty pro vsechny rasy ------------------------------------
-- AzerothCore sklada staty postavy ze statu class (player_class_stats) a opravy za rasu
-- (player_race_stats, napr. Orc +3 sila, -3 obratnost). Opravy na nulu: ve verzi 1.12 to byl prumer
-- ras dane class, coz vychazi skoro stejne (opravy ras se v prumeru vyrusi).
UPDATE `player_race_stats` SET `Strength` = 0, `Agility` = 0, `Stamina` = 0, `Intellect` = 0, `Spirit` = 0;
