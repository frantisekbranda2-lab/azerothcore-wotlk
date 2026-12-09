-- Hero Defense: feedback hracu z beta testovani (changelog 58). Hrac ho pise v okne Feedback ve
-- hre nebo v hlavnim menu (addon Feedback.lua, menu HdFeedback.lua), server ho ulozi sem
-- (hd_feedback.cpp) a spravci ho ctou a hodnoti na strance spravy (sprava.html a server stranky
-- v repozitari klienta). Sloupce `state`, `note`, `decided` a `decided_by` meni jen sprava.
--   kind:  chyba, napad, balanc, jine
--   place: hra (rozehrana hra, `wave` je cislo vlny), lobby (ve svete mimo hru), menu
--   state: novy, precteny, backlog, vyrizeno, zamitnuto
CREATE TABLE IF NOT EXISTS `hd_feedback` (
    `id` INT UNSIGNED NOT NULL AUTO_INCREMENT,
    `created` DATETIME NOT NULL,
    `account` INT UNSIGNED NOT NULL,
    `account_name` VARCHAR(32) NOT NULL DEFAULT '',
    `hero` VARCHAR(16) NOT NULL DEFAULT '',
    `hero_class` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `hero_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    `kind` VARCHAR(8) NOT NULL DEFAULT 'jine',
    `place` VARCHAR(8) NOT NULL DEFAULT '',
    `wave` SMALLINT UNSIGNED NOT NULL DEFAULT 0,
    `client` VARCHAR(80) NOT NULL DEFAULT '',
    `text` TEXT NOT NULL,
    `state` VARCHAR(12) NOT NULL DEFAULT 'novy',
    `note` VARCHAR(300) NOT NULL DEFAULT '',
    `decided` DATETIME DEFAULT NULL,
    `decided_by` VARCHAR(32) NOT NULL DEFAULT '',
    PRIMARY KEY (`id`),
    KEY `state` (`state`),
    KEY `account` (`account`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
