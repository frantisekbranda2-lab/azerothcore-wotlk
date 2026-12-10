-- Hero Defense: stav herniho serveru pro stranku spravy (changelog 60). Herni server sem kazdych
-- 10 s prepise jediny radek (hd_status.cpp); stranka spravy z nej cte, jestli server bezi (radek
-- je cerstvy), kolik je pripojenych uctu, hracu ve svete, lobby a rozehranych her.
CREATE TABLE IF NOT EXISTS `hd_server_status` (
    `id` TINYINT UNSIGNED NOT NULL,
    `updated` DATETIME NOT NULL,
    `uptime` INT UNSIGNED NOT NULL DEFAULT 0,
    `sessions` INT UNSIGNED NOT NULL DEFAULT 0,
    `players` INT UNSIGNED NOT NULL DEFAULT 0,
    `lobbies` INT UNSIGNED NOT NULL DEFAULT 0,
    `games` INT UNSIGNED NOT NULL DEFAULT 0,
    PRIMARY KEY (`id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
