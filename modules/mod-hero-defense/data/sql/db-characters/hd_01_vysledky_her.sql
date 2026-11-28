-- Hero Defense: vysledky her a zebricek (databaze postav). Jen struktura, vysledky z verze 1.12 se neprenaseji.

CREATE TABLE IF NOT EXISTS `hd_game` (
  `id` int(10) unsigned NOT NULL,
  `started_at` datetime NOT NULL,
  `ended_at` datetime NOT NULL,
  `players` tinyint(3) unsigned NOT NULL,
  `waves` int(10) unsigned NOT NULL,
  `result` varchar(16) NOT NULL,
  PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb3 COLLATE=utf8mb3_general_ci;
CREATE TABLE IF NOT EXISTS `hd_game_player` (
  `game_id` int(10) unsigned NOT NULL,
  `player_guid` int(10) unsigned NOT NULL,
  `player_name` varchar(12) NOT NULL,
  `arena` tinyint(3) unsigned NOT NULL,
  `kills` int(10) unsigned NOT NULL,
  `leaks` int(10) unsigned NOT NULL,
  `hero_damage` int(10) unsigned NOT NULL DEFAULT 0,
  `tower_damage` int(10) unsigned NOT NULL DEFAULT 0,
  `gold_earned` int(10) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`game_id`,`player_guid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb3 COLLATE=utf8mb3_general_ci;
CREATE TABLE IF NOT EXISTS `hd_balance_wave` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT,
  `game_started` datetime NOT NULL,
  `wave` smallint(5) unsigned NOT NULL,
  `wave_name` varchar(64) NOT NULL,
  `wave_seconds` int(10) unsigned NOT NULL,
  `enemy_health` int(10) unsigned NOT NULL,
  `armor_pct` tinyint(3) unsigned NOT NULL,
  `resist_pct` tinyint(3) unsigned NOT NULL,
  `players` tinyint(3) unsigned NOT NULL,
  `player_guid` int(10) unsigned NOT NULL,
  `player_name` varchar(12) NOT NULL,
  `class` tinyint(3) unsigned NOT NULL,
  `level` tinyint(3) unsigned NOT NULL,
  `hero_damage` int(10) unsigned NOT NULL,
  `unit_damage` int(10) unsigned NOT NULL,
  `kills` int(10) unsigned NOT NULL,
  `leaks` int(10) unsigned NOT NULL,
  `gold` int(10) unsigned NOT NULL,
  `gold_spent` int(10) unsigned NOT NULL,
  `units` smallint(5) unsigned NOT NULL,
  `unit_tiers` smallint(5) unsigned NOT NULL,
  `income` smallint(5) unsigned NOT NULL DEFAULT 0,
  `income_level` tinyint(3) unsigned NOT NULL DEFAULT 0,
  PRIMARY KEY (`id`),
  KEY `game_wave` (`game_started`,`wave`)
) ENGINE=InnoDB AUTO_INCREMENT=191 DEFAULT CHARSET=utf8mb3 COLLATE=utf8mb3_general_ci;
