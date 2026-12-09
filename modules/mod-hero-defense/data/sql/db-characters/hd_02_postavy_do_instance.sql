-- Hero Defense: postavy ze spolecneho sveta u hradu do mapy instance (changelog 45). Souradnice
-- jsou na mape 900 stejne jako na mape 1; do ktere instance postava vstoupi, urci jeji lobby
-- (hd_lobby.cpp); postavy odjinud server prepise pred vstupem do sveta sam.
UPDATE `characters` SET `map` = 900, `instance_id` = 0 WHERE `map` = 1;
