-- Hero Defense: kouzla hrdinu (src/hd_hero_spell_patches.cpp) maji vlastni hodnoty a stavbu efektu.
-- Skripty jadra, ktere s nimi uz nesedi, se od kouzel odpoji:
--   Rend (772): spell_warr_rend pocita krvaceni z poskozeni zbrane; nase Rend ma pevnou hodnotu z knizky.
--   Power Word: Shield (17) a Lightning Shield (324): u nas jen vizual nebo kouzlo bez aury, skript ceka
--   puvodni auru a pri kazdem seslani by psal chybu do logu.
-- Jde spustit opakovane.
DELETE FROM `spell_script_names` WHERE `spell_id` = -772 AND `ScriptName` = 'spell_warr_rend';
DELETE FROM `spell_script_names` WHERE `spell_id` = -17 AND `ScriptName` = 'spell_pri_power_word_shield';
DELETE FROM `spell_script_names` WHERE `spell_id` = -324 AND `ScriptName` = 'spell_sha_lightning_shield';
-- Lightning Shield uz nema auru, ktera neco spousti: radek v spell_proc k ni nepatri a server na nej
-- pri kazdem startu upozornoval v Errors.log.
DELETE FROM `spell_proc` WHERE `SpellId` = -324;
