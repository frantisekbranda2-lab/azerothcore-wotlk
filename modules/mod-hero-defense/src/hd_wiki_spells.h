/*
 * Hero Defense - popisy kouzel hrdinu pro encyklopedii (hd_wiki.cpp).
 * VYGENEROVANO z tools/data/spells.csv (node tools/data/gen_wiki_spells.js), rucne neupravovat.
 */

#ifndef HERO_DEFENSE_WIKI_SPELLS_H
#define HERO_DEFENSE_WIKI_SPELLS_H

namespace HeroDefense
{
    struct HdWikiSpellText
    {
        uint32 spell;
        char const* text;
    };

    static HdWikiSpellText const HD_WIKI_SPELL_TEXTS[] =
    {
        { 78, "Uder zbrani: poskozeni zbrane + 8 poskozeni." },     // Heroic Strike
        { 772, "Krvaceni: 4 poskozeni kazde 3 s po 15 s." },     // Rend
        { 12294, "Silny uder zbrani: poskozeni zbrane + 20 poskozeni." },     // Mortal Strike
        { 845, "Uder zasahne az 3 nepratele pred tebou, kazdemu poskozeni zbrane + 15 poskozeni." },     // Cleave
        { 1680, "Vir: zasahne vsechny nepratele do 8 yd, kazdemu poskozeni zbrane + 20 poskozeni." },     // Whirlwind
        { 6343, "Uder do zeme: 10 poskozeni vsem do 8 yd a zpomali je o 30 % na 4 s." },     // Thunder Clap
        { 6673, "Tve jednotky do 20 yd davaji o 15 % vic poskozeni po 20 s." },     // Battle Shout
        { 1160, "Nepratele do 10 yd davaji o 20 % mene poskozeni po 15 s." },     // Demoralizing Shout
        { 1161, "Nepratele do 10 yd utoci 6 s jen na tebe (chrani jednotky)." },     // Challenging Shout
        { 871, "Dostavas o 50 % mene poskozeni po 10 s." },     // Shield Wall
        { 12975, "Okamzite ti vrati 30 % maximalniho zivota." },     // Last Stand
        { 20230, "Po 10 s vracis uder kazdemu, kdo te zasahne nablizko." },     // Retaliation
        { 3044, "Rychla arkanni strela: poskozeni zbrane + 7 arkanniho poskozeni navic." },     // Arcane Shot
        { 1978, "Jed: 4 poskozeni kazde 3 s po 15 s. Sili s DPS zbrane." },     // Serpent Sting
        { 19434, "Mirena strela: poskozeni zbrane + 155 poskozeni navic." },     // Aimed Shot
        { 2643, "Strela zasahne 3 nepratele, kazdemu poskozeni zbrane + 25 poskozeni navic." },     // Multi-Shot
        { 1510, "Dest sipu na zem: 10 poskozeni kazdou sekundu vsem do 8 yd po 4 s. Sili s DPS zbrane. Hrdina muze dal bojovat." },     // Volley
        { 13813, "Vybusna past pod nejblizsiho nepritele do 30 yd: vybuch za 24 az 32 ohniveho poskozeni vsem do 6 yd a horici zem na 6 s, ktera kazdou sekundu pali za 6 (20 % vybuchu). Sili se silou utoku z predmetu, DPS zbrane ji nesili." },     // Explosive Trap
        { 13809, "Mraziva past pod nejblizsiho nepritele do 30 yd: zamrzla zem 10 yd na 30 s, kdo v ni je, zpomali se o 60 %." },     // Frost Trap
        { 1130, "Oznaceny nepritel dostava o 20 % vic poskozeni od vseho (hrdinove i jednotky) po 20 s." },     // Hunter's Mark
        { 19506, "Tve jednotky do 25 yd davaji o 10 % vic poskozeni po 30 s." },     // Trueshot Aura
        { 3045, "Na 5 s maji schopnosti, ktere v te dobe pouzijes, o 40 % kratsi cooldown (vylepseni Sila zkracuje vic, cooldown celkem nejvys o 80 %)." },     // Rychle utoky
        { 13165, "Aspekt orla: kriticky zasah vsech tvych schopnosti +10 %. Trva, dokud nepadnes." },     // Aspect of the Eagle
        { 3043, "Strela spotrebuje tvuj Serpent Sting na cili a hned da poskozeni vsech jeho zbylych tiku + 10 jedoveho poskozeni navic. Kdyz cil Serpent Sting nema, strela nic neudela." },     // Jedova strela
        { 133, "Ohniva koule za 10-14 poskozeni." },     // Fireball
        { 116, "Ledova strela za 8-11 poskozeni, zpomali nepritele o 40 % na 4 s." },     // Frostbolt
        { 11366, "Obri ohniva koule za 70-85 poskozeni." },     // Pyroblast
        { 1449, "Vybuch arkanni sily: 14-16 poskozeni vsem do 10 yd." },     // Arcane Explosion
        { 10, "Ledova boure na zem: 13-14 poskozeni kazdou sekundu vsem do 8 yd po 6 s. Hrdina muze dal bojovat." },     // Blizzard
        { 2120, "Ohen na zem: 15-20 poskozeni vsem do 8 yd a pak 3 za kazde 2 s po 8 s." },     // Flamestrike
        { 23028, "Tve jednotky do 20 yd davaji o 15 % vic poskozeni po 20 s." },     // Arcane Brilliance
        { 604, "Tve jednotky do 20 yd dostavaji o 20 % mene poskozeni po 20 s." },     // Dampen Magic
        { 12051, "Obnovi 15 % many kazde 2 s po 8 s. Okamzite, hrdina muze dal bojovat." },     // Evocation
        { 11426, "Ledovy stit pohlti 200 poskozeni. Vydrzi 30 s." },     // Ice Barrier
        { 1463, "Stit z many pohlti 150 poskozeni. Vydrzi 30 s." },     // Mana Shield
        { 122, "Zmrazi nepratele do 10 yd na miste na 4 s a da jim 8-10 poskozeni." },     // Frost Nova
        { 172, "Okamzite: 12 poskozeni kazde 3 s po 24 s (celkem 96), bez uvodniho zasahu." },     // Corruption
        { 686, "Stinova strela za 15-19 poskozeni." },     // Shadow Bolt
        { 348, "Ohen: 8-10 poskozeni a pak 3 kazde 3 s po 15 s." },     // Immolate
        { 5740, "Ohnivy dest na zem: 13 poskozeni kazde 2 s vsem do 8 yd po 6 s. Hrdina muze dal bojovat." },     // Rain of Fire
        { 6789, "15-20 poskozeni a tve DoTy a kletby z cile preskoci na az 6 nepratel do 10 yd." },     // Epidemic
        { 702, "Kletba: nepritel dava o 25 % mene poskozeni a u hradu ubere o 50 % mene. Trva 20 s." },     // Curse of Weakness
        { 1490, "Kletba: nepritel dostava o 15 % vic poskozeni od vseho po 20 s." },     // Curse of the Elements
        { 6307, "Tve jednotky do 20 yd dostavaji o 20 % mene poskozeni po 20 s." },     // Blood Pact
        { 687, "Brneni +40 a obnova 3 zivota kazde 5 s po 30 s." },     // Demon Skin
        { 6229, "Stit pohlti 200 poskozeni. Vydrzi 30 s." },     // Shadow Ward
        { 689, "Vysava 5 zivota kazdou sekundu po 5 s a leci te o ne. Hrdina muze dal bojovat." },     // Drain Life
        { 17364, "Dva udery sekerami: hlavni rukou do cile za poskozeni zbrane + 8 poskozeni a vedlejsi rukou do nejblizsiho dalsiho nepritele na dosah (50 % poskozeni te sekery + 8). Kdyz tam dalsi nepritel neni, jdou oba udery do cile. Kazdy uder spousti ocarovani seker. Cooldown zkracuje jen rychlost utoku (Flurry, Windfury Totem, Bloodlust). Jen se sekerou do jedne ruky v hlavni ruce." },     // Quick Strike
        { 8024, "Ocaruje obe tve sekery ohnem. Ocarovat jde jen sekery do jedne ruky, hul ne. Kazdy uder Quick Strike da 5 ohniveho poskozeni navic a zapali nepritele: 15 % zasahu behem 5 s. S Windfury Weapon se scita: sekery maji obe ocarovani naraz." },     // Fiery Weapon
        { 8232, "Ocaruje obe tve sekery vetrem. Ocarovat jde jen sekery do jedne ruky, hul ne. Kazdy uder Quick Strike ma 16 % sanci na vir: az 5 nepratel do 5 yd dostane poskozeni uderu + 10. S Fiery Weapon se scita: sekery maji obe ocarovani naraz." },     // Windfury Weapon
        { 8056, "Ledovy sok za 28-34 poskozeni, zpomali pohyb nepritele o 30 % na 3 s." },     // Ice Shock
        { 8042, "Zemni sok za 32-38 poskozeni, nepritel utoci o 30 % pomaleji 3 s." },     // Earth Shock
        { 331, "Vlna leceni vyleci 3 nejvic zranene jednotky nebo hrdiny do 30 yd, kazdemu 50 zivotu. Sili se silou kouzel a s levelem." },     // Healing Wave
        { 8075, "Totem vedle tebe stoji 30 s: tve jednotky a hrdinove do 20 yd davaji o 15 % vic poskozeni." },     // Totem of Power
        { 8512, "Totem vedle tebe stoji 30 s: tve jednotky a hrdinove do 20 yd utoci o 15 % rychleji a maji o 15 % kratsi cooldown schopnosti." },     // Windfury Totem
        { 324, "Stit z blesku na 15 s pro jednotku nebo hrdinu, na ktereho utoci nejvic nepratel (do 30 yd). Kdyz na nikoho nikdo neutoci, dostane ho tva jednotka s nejvic zivoty. V boss kole ho dostane spoluhrac s nejvic zivoty. Kazdy utok na nej vrati utocnikovi 25 poskozeni, nejvys jednou za sekundu. Sili se silou kouzel." },     // Lightning Shield
        { 8017, "Stit ze zeme na 15 s pro jednotku nebo hrdinu, na ktereho utoci nejvic nepratel (do 30 yd). Kdyz na nikoho nikdo neutoci, dostane ho tva jednotka s nejvic zivoty. V boss kole ho dostane spoluhrac s nejvic zivoty. Pohlti 100 poskozeni. Sili se silou kouzel a s levelem." },     // Earth Shield
        { 21049, "Na 10 s zrychli tvou nejsilnejsi jednotku do 30 yd (bez jednotek nejblizsiho spoluhrace, jinak tebe): utoci o 30 % rychleji a ma o 30 % kratsi cooldown schopnosti." },     // Bloodlust
    };
}

#endif
