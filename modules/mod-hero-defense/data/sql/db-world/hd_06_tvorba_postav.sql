-- Hero Defense: nove postavy zacinaji pred hradem (stejne misto jako ve verzi 1.12,
-- hero_defense_heroes.sql). Plati pro vsechny rasy a classy vcetne rytire smrti, ktery by jinak
-- zacinal v Acherusu a bez GM rezimu se odtamtud nedostal.
--
-- Zbytek tvorby hrdinu z verze 1.12 (povolene kombinace rasy a classy, startovni kouzla, vybava
-- a statistiky) jeste prevedeny neni.
UPDATE `playercreateinfo` SET
    `map` = 1, `zone` = 400,
    `position_x` = -6180, `position_y` = -3728, `position_z` = -58.75, `orientation` = 1.5708;
