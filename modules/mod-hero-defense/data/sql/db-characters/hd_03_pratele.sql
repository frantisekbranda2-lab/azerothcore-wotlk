-- Hero Defense: pratele hrace (changelog 47). Pratelstvi je mezi ucty a jednostranne: radek
-- rika, ze ucet `account` ma v pratelich ucet `friend`. Jmeno se uklada, aby slo pratele
-- vypsat i odpojene bez dotazu do databaze uctu (hd_lobby.cpp).
CREATE TABLE IF NOT EXISTS `hd_friends` (
    `account` INT UNSIGNED NOT NULL,
    `friend` INT UNSIGNED NOT NULL,
    `friend_name` VARCHAR(32) NOT NULL,
    PRIMARY KEY (`account`, `friend`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;
