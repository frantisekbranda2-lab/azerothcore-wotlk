-- Hero Defense na WotLK: dosah rany bosse od jeho stredu (changelog 32). Soubor jde spustit opakovane.
--
-- Boss bez radku bije, kdyz je cil do 7 yd mezi okraji (HD_BOSS_REACH): jadro odecita combat reach obou
-- a ten je u velkeho modelu par yardu. Fel Reaver (vzhled 18671: 20 yd x meritko 0,303 = 6,1 yd) tak
-- zasahl hrdinu az 14,6 yd od sveho stredu, daleko od tela.
--
-- Boss s radkem tady ma dosah merny od sveho stredu ke stredu cile (hd_enemyAI::FightDist). Cte se pri
-- kazdem bossovi (HdLoadBossReach), zmena plati od pristiho bosse bez restartu serveru.

CREATE TABLE IF NOT EXISTS `hd_boss` (
  `entry` int(10) unsigned NOT NULL COMMENT 'creature_template.entry bosse (hd_wave.creature_entry)',
  `reach` float NOT NULL DEFAULT 0 COMMENT 'dosah rany v yd od stredu bosse ke stredu cile, 0 = po staru',
  `comment` varchar(255) NOT NULL DEFAULT '',
  PRIMARY KEY (`entry`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb3 COLLATE=utf8mb3_general_ci;

-- Fel Reaver (vlna 20): ruce modelu sahaji asi 4,7 yd od stredu. 9 yd je stejne daleko, odkud na nej
-- dosahne hrdina zblizka (combat reach bosse 6,1 + hrdiny 1,5 + 1,3 yd).
DELETE FROM `hd_boss` WHERE `entry` = 90011;
INSERT INTO `hd_boss` (`entry`, `reach`, `comment`) VALUES
(90011, 9, 'Fel Reaver: driv zasahl hrdinu az 14,6 yd od stredu');
