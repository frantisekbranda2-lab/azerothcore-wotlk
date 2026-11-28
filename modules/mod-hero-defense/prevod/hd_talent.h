/*
 * Hero Defense - talenty ve hre (HERO_DEFENSE_HEROES.md, faze 4).
 *
 * Za kazdy level jeden bod, prvni uz na levelu 1. Talenty plati jen pro jednu hru: na zacatku
 * hry (HdGame::ResetHero) a na konci hry se smazou. 2 stromy na class. Data jsou v tabulkach hd_talent
 * a hd_talent_tree (sql/hero_defense/hero_defense_talents.sql).
 *
 * Strom (vsechny 4 classy, changelog 118): nahore koren = startovni kouzlo stromu, pod nim prvni talent,
 * dve vetve po trech talentech a dole vrchol.
 * Odemykani:
 *   - koren (HD_TE_START_SPELL): da hrdinovi startovni kouzlo. Vzit jde jen jeden koren za hru a je to
 *     prvni talent vubec (bez korene nejde ucit nic). Druhy strom je pristupny od sveho prvniho talentu.
 *   - talent s navaznosti (req1, req2): predchozi talent musi mit plny rank. S obema staci jeden z nich
 *     (vrchol stromu, do ktereho vedou obe vetve).
 *   - talent bez navaznosti (prvni talent stromu): staci mit koren.
 *
 * Hodnota talentu = base + value x rank (napr. 15 / 25 / 35 = base 5, value 10).
 *
 * Ucinky pocita nas kod, zadna kouzla v klientu:
 *   - poskozeni hrdiny a vezi: HdGame::DamageBonusPct (vola hd_enemyAI::DamageTaken),
 *   - goldy a XP za zabiti: HdGame::CreditKill,
 *   - zdravi, mana, brneni, kriticky zasah: modifikatory statu hrace (Apply/Remove zde),
 *   - talenty kouzel (HD_TE_SPELL_*): modifikatory kouzel spolu s kartami (HdSpellbook::Apply), klient je
 *     dostane stejne jako vylepseni z karet (dosah, cooldown),
 *   - ostatni (sance, pasti, znacka): HdSpellbook::OnCast, hd_enemyAI (hd_enemy_effects.cpp) a hooky zde.
 *
 * Okno talentu je v addonu (addon/HeroDefense/Talents.lua). Prikazy addonu:
 *   "talents"        server posle definice (TT, TD) a stav (TS)
 *   "talent;<id>"    nauci rank talentu, server posle stav (TS)
 * Zpravy serveru:
 *   TT;<strom>;<nazev>                                   nazev stromu (1, 2)
 *   TD;id;strom;uroven;sloupec;max;ikona;nazev;popis;hodnota;zaklad;req1;req2;koren   definice talentu class
 *                                                        hrace ("%d" v popisu = zaklad + hodnota x rank,
 *                                                        koren 1 = startovni kouzlo stromu)
 *   TS;volne body;level;id:rank,id:rank,...              stav hrace
 */

#ifndef HERO_DEFENSE_TALENT_H
#define HERO_DEFENSE_TALENT_H

#include "hd_defs.h"

namespace HeroDefense
{
    enum HdTalentEffect
    {
        HD_TE_HERO_DAMAGE  = 1,     // % poskozeni hrdiny (i mazlicka)
        HD_TE_TOWER_DAMAGE = 2,     // % poskozeni vezi (i jejich jednotek)
        HD_TE_HEALTH       = 3,     // % zdravi
        HD_TE_MANA         = 4,     // % many
        HD_TE_ARMOR        = 5,     // % brneni
        HD_TE_CRIT         = 6,     // % kriticky zasah (zbrane, i na dalku)
        HD_TE_GOLD         = 7,     // % goldu za zabiti
        HD_TE_XP           = 8,     // % XP za zabiti
        HD_TE_LUCK         = 9,     // stesti: lepsi rarity karet z knizek kouzel (hd_spellbook.h)

        // Talenty kouzel: plati pro kouzla ze sloupce spells (jen ta, ktera hrdina ma).
        HD_TE_SPELL_DMG     = 10,   // poskozeni +% (zasah i poskozeni v case)
        HD_TE_SPELL_DOT     = 11,   // jen poskozeni v case +%
        HD_TE_SPELL_RANGE   = 12,   // dosah + yd
        HD_TE_SPELL_TARGETS = 13,   // cile navic
        HD_TE_SPELL_CD      = 14,   // cooldown - s
        HD_TE_SPELL_POWER   = 15,   // podpora jednotek (HD_HE_UNITS_DMG, HD_HE_UNITS_ARMOR): + procentni body
        HD_TE_SPELL_POWER_PCT = 16, // sila kouzla +% (jako karta Sila: stit, brneni, kletby)
        HD_TE_SPELL_CRIT    = 17,   // kriticky zasah kouzla + procentni body (zasah i tiky)
        HD_TE_SPELL_DUR     = 18,   // trvani kouzla +%
        HD_TE_SPELL_RADIUS  = 19,   // plocha (dosah pokriku) +%
        HD_TE_START_SPELL   = 60,   // koren stromu: startovni kouzlo (prvni cislo ve spells)

        // Hunter, Marksman.
        HD_TE_ARCANE_POTENTIAL = 20,    // kriticky zasah Arcane Shot: pristi Arcane Shot ma cil navic
        HD_TE_RAPID_MANA       = 21,    // s aurou Rychle utoky: % sance pri seslani kouzla ze spells vratit manu
        HD_TE_STING_SPREAD     = 22,    // tik Serpent Sting: % sance rozsirit ho na nepratele okolo
        HD_TE_MULTI_DAZE       = 23,    // Multi-Shot: % sance zpomalit vsechny zasazene
        // Hunter, Trap master.
        HD_TE_MARK_JUMP        = 30,    // Hunter's Mark po smrti cile preskoci (zbytek trvani)
        HD_TE_TRAP_VULN        = 31,    // nepratele ve Frost Trap dostavaji o % vic poskozeni
        HD_TE_TRAP_ROOT        = 32,    // vstup do Frost Trap: % sance zmrznout na miste
        HD_TE_DOUBLE_TRAP      = 33,    // kazda past se polozi dvakrat
        // Warlock, Affliction.
        HD_TE_NIGHTFALL        = 40,    // tik Corruption: % sance, ze pristi Shadow Bolt da dvojnasobek
        HD_TE_PYROCLASM        = 41,    // tik Rain of Fire: % sance zapalit zasazeneho Immolate hrdiny
        HD_TE_MALEDICTION      = 42,    // Shadow Bolt +% za Corruption a +% za Immolate hrdiny na cili
        HD_TE_MANA_FEED        = 43,    // tik DoTu ze spells: % sance vratit manu
        HD_TE_DEATH_ECHO       = 44,    // smrt s Corruption: vybuch za % jejiho zbyleho poskozeni
        HD_TE_TERROR           = 45,    // tik Corruption: % sance, ze nepritel utece ve strachu
        // Warlock, Curse master.
        HD_TE_CURSE_SLOW       = 50,    // prokleti nepratele jsou o % pomalejsi
        HD_TE_SOUL_HARVEST     = 51,    // smrt prokleteho: jednotky hrdiny okolo vyleci o % zivotu
        HD_TE_CURSE_SHRED      = 52,    // prokleti nepratele maji o % nizsi brneni i magickou odolnost
        HD_TE_TWIN_CURSE       = 53,    // jedna kletba da cili obe
        // Mage, Fire (spells = ohniva kouzla, kterych se talent tyka).
        HD_TE_IGNITE           = 70,    // kriticky zasah: % zasahu jako horeni
        HD_TE_CLEARCAST        = 71,    // seslani: % sance, ze pristi kouzlo nestoji manu
        HD_TE_HOT_STREAK       = 72,    // kriticky Fireball: % sance obnovit cooldown Pyroblastu
        HD_TE_IMPACT           = 73,    // Flamestrike pri dopadu: % sance omracit zasazene
        HD_TE_COMBUSTION       = 74,    // zasah bez kritu: + % sance na krit (scita se, HD_TALENT_COMBUSTION_MS od posledniho), krit ji vynuluje
        // Mage, Frost.
        HD_TE_SHATTER          = 75,    // zmrazeny nebo omraceny cil: primy zasah kouzlem +%
        HD_TE_WINTERS_CHILL    = 76,    // tik Blizzardu: % sance zmrazit
        HD_TE_ICE_AGE          = 77,    // konec Blizzardu zmrazi vsechny v jeho plose
        // Warrior, Fury.
        HD_TE_IMPALE           = 80,    // kouzla ze spells +% do cile s Rend hrdiny
        HD_TE_BLOOD_CRAZE      = 81,    // zabiti hrdinou: + rage
        HD_TE_SUDDEN_DEATH     = 82,    // schopnosti hrdiny +% do cile pod HD_TALENT_EXECUTE_HEALTH_PCT % zivotu
        HD_TE_RAMPAGE          = 83,    // zabiti hrdinou: + % poskozeni hrdiny na cas (scita se)
        // Warrior, Tank.
        HD_TE_BLOODRAGE        = 85,    // zacatek vlny: + rage
        HD_TE_LAST_BASTION     = 86,    // smrtelna rana jednou za vlnu misto smrti vyleci
        // Shaman (hd_shaman.h), Enhancement.
        HD_TE_OFFHAND          = 90,    // vedlejsi ruka: + procentni body poskozeni (zaklad 50 %), modifikator statu
        HD_TE_FLURRY           = 91,    // kriticky zasah zbrani: + % rychlosti utoku na HD_TALENT_FLURRY_MS
        HD_TE_SHOCK_MASTERY    = 92,    // soky ze spells: + % poskozeni a zpomaleni o hodnota / 20 s delsi
        HD_TE_MAELSTROM        = 93,    // vir Windfury obnovi cooldown soku, pristi sok ma cile navic
        // Shaman, Restoration.
        HD_TE_REINCARNATION    = 95,    // prvni jednotka, ktera v kole padne u totemu, vstane
    };

    // Pevne hodnoty talentu Huntera (zbytek je v tabulce hd_talent).
    static uint32 const HD_TALENT_RAPID_MANA      = 15;      // Rapid mana: kolik many vrati
    static float const  HD_TALENT_STING_SPREAD_YD = 3.0f;    // Dangerous poison: do kolika yd
    static uint32 const HD_TALENT_DAZE_PCT        = 50;      // Dazing Multishot: zpomaleni
    static uint32 const HD_TALENT_DAZE_MS         = 4000;
    static uint32 const HD_TALENT_DAZE_WINDOW_MS  = 3000;    // jak dlouho po seslani plati vysledek hodu (let strel)
    static float const  HD_TALENT_MARK_JUMP_YD    = 10.0f;   // Inherited mark: do kolika yd
    static uint32 const HD_TALENT_MARK_MIN_MS     = 1000;    // kratsi zbytek znacky uz nepreskoci
    static uint32 const HD_TALENT_TRAP_ROOT_MS    = 2000;    // Entrapment: zmrazeni
    static uint32 const HD_SPELL_ARCANE_SHOT      = 3044;
    static uint32 const HD_SPELL_MULTI_SHOT       = 2643;
    static uint32 const HD_SPELL_HUNTERS_MARK     = 1130;

    // Pevne hodnoty talentu Warlocka.
    static uint32 const HD_TALENT_MANA_FEED       = 5;       // Mana feed: kolik many vrati
    static float const  HD_TALENT_ECHO_YD         = 5.0f;    // Death's echo: polomer vybuchu
    static uint32 const HD_TALENT_ECHO_MAX_CHAIN  = 6;       // kolik vybuchu smi vyvolat jeden druhy v rade
    static uint32 const HD_TALENT_TERROR_MS       = 4000;    // Terror: jak dlouho nepritel utika
    static float const  HD_TALENT_HARVEST_YD      = 10.0f;   // Soul harvest: do kolika yd leci jednotky
    static uint32 const HD_TALENT_SPELL_CORRUPTION = 172;
    static uint32 const HD_TALENT_SPELL_IMMOLATE   = 348;
    static uint32 const HD_TALENT_SPELL_SHADOW_BOLT = 686;
    static uint32 const HD_TALENT_SPELL_RAIN_OF_FIRE = 5740;
    static uint32 const HD_TALENT_SPELL_CURSE_WEAKNESS = 702;
    static uint32 const HD_TALENT_SPELL_CURSE_ELEMENTS = 1490;

    // Pevne hodnoty talentu Mage.
    static uint32 const HD_TALENT_IGNITE_MS       = 4000;    // Ignite: za jak dlouho dohori
    static uint32 const HD_TALENT_COMBUSTION_MS   = 10000;   // Combustion: jak dlouho bonus vydrzi od posledniho zasahu bez kritu
    static uint32 const HD_TALENT_IMPACT_MS       = 1500;    // Impact: omraceni
    static uint32 const HD_TALENT_CHILL_MS        = 2000;    // Winter's chill: zmrazeni
    static uint32 const HD_TALENT_ICE_AGE_MS      = 3000;    // Ice age: zmrazeni po skonceni Blizzardu
    static uint32 const HD_TALENT_SPELL_FIREBALL  = 133;
    static uint32 const HD_TALENT_SPELL_PYROBLAST = 11366;
    static uint32 const HD_TALENT_SPELL_FLAMESTRIKE = 2120;
    static uint32 const HD_TALENT_SPELL_BLIZZARD  = 10;
    static uint32 const HD_TALENT_SPELL_IGNITE    = 12654;   // Ignite (WoW): horeni z talentu, jen cislo v logu a skola
    // Pevne hodnoty talentu Warriora.
    static uint32 const HD_TALENT_EXECUTE_HEALTH_PCT = 25;   // Sudden death: pod kolik % zivotu cile
    static uint32 const HD_TALENT_RAMPAGE_MS      = 10000;   // Rampage: jak dlouho bonus drzi (zabiti ho obnovi)
    static uint32 const HD_TALENT_RAMPAGE_MAX_PCT = 20;      // a jeho strop
    static uint32 const HD_TALENT_SPELL_REND      = 772;
    static uint32 const HD_TALENT_SPELL_LAST_STAND = 12975;
    // Karty: kouzlo, na ktere ma hrdina nauceny talent, ma v nabidce tolikrat vetsi vahu.
    static uint32 const HD_TALENT_CARD_WEIGHT_MULT = 3;

    namespace HdTalents
    {
        // Nacte hd_talent a hd_talent_tree (pri prvnim pouziti).
        void Load();
        // Soucet hodnot (base + value x rank) naucenych talentu daneho typu u hrace; 0 bez talentu.
        uint32 Pct(ObjectGuid player, HdTalentEffect effect);
        // Totez jen z talentu, ktere maji kouzlo ve sloupci spells.
        uint32 SpellValue(ObjectGuid player, HdTalentEffect effect, uint32 spellId);
        // Zrusi vsechny talenty hrace a jejich ucinky (zacatek a konec hry).
        void Reset(Player* pPlayer);
        // Nauci jeden rank talentu. nullptr pri uspechu, jinak duvod pro hrace.
        char const* Learn(Player* pPlayer, uint32 id);
        // Zpravy addonu: definice talentu class hrace a jeho stav.
        void SendDefinitions(Player* pPlayer);
        void SendState(Player* pPlayer);

        // ---- talenty Huntera ---------------------------------------------------------------------
        // Seslani kouzla hrdinou (HdSpellbook::OnCast): Rapid mana a hod Dazing Multishot.
        void OnCast(Player* pPlayer, SpellEntry const* pSpell);
        // Arcane potential: cile navic pro prave seslany Arcane Shot (pripraveny bonus spotrebuje).
        uint32 TakeArcaneBonus(Player* pPlayer);
        // Hook jadra HeroDefense_SpellDamage (primy zasah kouzlem): kriticky Arcane Shot pripravi bonus.
        void OnSpellDamage(Player* pPlayer, Unit* pVictim, SpellEntry const* pSpell, uint32 damage, bool crit);
        // Dazing Multishot: posledni seslany Multi-Shot hrace zpomaluje (hd_enemyAI::SpellHit).
        bool DazeActive(Player* pPlayer);

        // ---- talenty Warlocka --------------------------------------------------------------------
        // Nightfall: tik Corruption pripravil dvojnasobny Shadow Bolt (ikona hraci, addon Procs.lua).
        void ArmNightfall(Player* pPlayer);
        // Hook jadra HeroDefense_SpellHitDamage (primy zasah kouzlem pred pohlcenim a upravami): talenty, ktere
        // zasah meni podle cile nebo na nej reaguji (Nightfall, Malediction, Shatter, Impale, Sudden death,
        // Ignite, Hot streak, Combustion).
        void ModifyHit(Player* pPlayer, Unit* pVictim, SpellEntry const* pSpell, uint32& damage, bool crit);

        // ---- koreny stromu (startovni kouzlo) ----------------------------------------------------
        // Koreny class hrace (id talentu, kouzlo, strom 1 nebo 2), v poradi stromu.
        struct Root { uint32 id; uint32 spell; uint8 tree; std::string treeName; };
        std::vector<Root> Roots(Player* pPlayer);
        // Ma hrac nauceny koren (startovni kouzlo vybrane)?
        bool HasRoot(Player* pPlayer);
        // Ma hrdina nauceny talent, ktery se tyka tohoto kouzla (karty ho nabizeji casteji)?
        bool Wants(ObjectGuid player, uint32 spellId);

        // ---- talenty Mage a Warriora -------------------------------------------------------------
        // Hook seslani s cilem na zemi (HeroDefense_SpellCastAt): Ice age si pamatuje, kde a kdy Blizzard skonci.
        void OnCastAt(Player* pPlayer, SpellEntry const* pSpell, bool hasDest, float x, float y, float z);
        // Kazdou sekundu ve hre (HdSpellbook::Update): Ice age po skonceni Blizzardu.
        void Update(Player* pPlayer);
        // O kolik procentnich bodu ma kouzlo hrdiny vetsi sanci na kriticky zasah (Combustion).
        float CritBonus(Player const* pPlayer, SpellEntry const* pSpell);
        // Impact: posledni seslany Flamestrike hrace omracuje (hd_enemyAI::SpellHit).
        bool ImpactActive(Player* pPlayer);
        // Hrdina sam zabil nepritele (hd_enemyAI::JustDied): Blood craze, Rampage.
        void OnHeroKill(Player* pPlayer);
        // Rampage: o kolik % ma hrdina prave vyssi poskozeni (HdGame::DamageBonusPct).
        uint32 RampagePct(ObjectGuid player);
        // Zacatek vlny (HdGame::StartWaveAt): Bloodrage, Last bastion znovu k dispozici.
        void OnWaveStart(Player* pPlayer);
        // Last bastion: rana, ktera by hrdinu zabila (damage >= zivoty). true = talent ji odvratil (hrdina je
        // vyleceny, ranu nedavat).
        bool CheatDeath(Player* pPlayer, uint32 damage);
    }
}

#endif
