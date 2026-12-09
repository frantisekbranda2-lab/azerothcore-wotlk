-- Hero Defense: ke kazdemu hraci ve vysledku hry se zapise jeho ucet a uroven hrdiny na konci
-- hry (changelog 53). Cte to sprava uctu na strance hry: pocet her, prumerna dosazena uroven a
-- cas ve hre podle uctu. U starsich her zustava 0 (ucet se u nich dohleda pres hrdinu).
ALTER TABLE `hd_game_player`
    ADD COLUMN `account` INT UNSIGNED NOT NULL DEFAULT 0,
    ADD COLUMN `hero_level` TINYINT UNSIGNED NOT NULL DEFAULT 0,
    ADD KEY `account` (`account`);
