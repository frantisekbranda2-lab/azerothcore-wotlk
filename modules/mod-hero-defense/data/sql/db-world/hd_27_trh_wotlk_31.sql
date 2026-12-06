-- Hero Defense na WotLK: Cerny trh se sloty nabidky (changelog 31). Soubor jde spustit opakovane.
--
-- Obchodnik nabizi kazdou vlnu tolik kusu, kolik ma hrac slotu nabidky: na zacatku hry jeden, dalsi si
-- kupuje u obchodnika jako posledni polozku seznamu. Ta polozka je tento predmet. Do batohu nejde, koupe
-- jen zvetsi nabidku (HdGame::BuyMarketSlot); cenu posila server v seznamu obchodu (30g, kazdy dalsi slot
-- o 30g vic, hd_items.h HD_MARKET_SLOT_GOLD), BuyPrice se nepouziva.
--
-- Vzhled 35272 ma jen ikonu Spell_ChargePositive (symbol plus) a zadny model. Ikony rozhrani ma zmenseny
-- klient vsechny, takze se nemeni (tools/klient).

DELETE FROM `item_template` WHERE `entry` = 90203;
INSERT INTO `item_template`
    (`entry`, `class`, `subclass`, `name`, `displayid`, `Quality`, `BuyCount`, `ItemLevel`, `stackable`, `holy_res`,
     `fire_res`, `nature_res`, `frost_res`, `shadow_res`, `arcane_res`, `delay`, `description`, `Material`) VALUES
(90203, 15, 0, 'Zakoupit dalsi slot', 35272, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0,
    'Hero Defense: Cerny trh ti bude kazdou vlnu nabizet o jeden kus vic.', -1);
