-- Hero Defense: kouzla hrdinu Ranged a Melee nemaji bonus z attack power. Verze 1.12 ho nemela, sila
-- schopnosti jde z bonusu hry (karty, itemy). Tabulka spell_bonus_data ho v 3.3.5a temto kouzlum dava:
--   Serpent Sting (1978), Multi-Shot (2643), Arcane Shot (3044), Thunder Clap (6343),
--   Explosive Trap - vybuch (13812).
-- Kouzla hrdinu Spell, DoT a Shaman tabulku pro poskozeni nepouzivaji: maji vlastni koeficient sily
-- kouzel (hacek HeroDefense_SpellCoeff, HdSpellbook::SpellCoeff).
-- Jde spustit opakovane.
UPDATE `spell_bonus_data` SET `ap_bonus` = 0, `ap_dot_bonus` = 0 WHERE `entry` IN (1978, 2643, 3044, 6343, 13812);
