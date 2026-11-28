-- Hero Defense: zmeny dat z changelogu 125 az 127 verze 1.12, ktere v prevedenem stavu (changelog 124)
-- jeste nejsou. Uprava kouzla hrdiny ze stejnych zmen (spell_template) prijde s prevodem kouzel.

-- Vlna 17 (Trollove) slabsi: zivoty 3500 -> 3000, rana 65 -> 58 (changelog 125).
UPDATE `hd_wave` SET `health` = 3000, `damage` = 58 WHERE `wave` = 17;

-- Shaman, talent Searing flames: 10 -> 4 % za bod, zaklad 15 % (changelog 126).
UPDATE `hd_talent` SET `value` = 4,
    `descr` = 'Fiery Weapon zapali nepritele za dalsich %d % zasahu (zaklad 15 %).'
    WHERE `id` = 705;

-- Shaman, talent Flurry: zrychluje Quick Strike (changelog 126).
UPDATE `hd_talent` SET
    `descr` = 'Kriticky zasah sekerou ti na 5 s zrychli Quick Strike o %d % (kratsi cooldown).'
    WHERE `id` = 706;
