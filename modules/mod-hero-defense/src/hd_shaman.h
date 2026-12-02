/*
 * Hero Defense - Shaman, pata classa hrdiny (HERO_DEFENSE_HEROES.md, changelog 123).
 *
 * Dva stromy: Enhancement (dve sekery, vlastni poskozeni) a Restoration (hul, zadne vlastni poskozeni:
 * leci a posiluje jednotky a hrdiny). Kouzla jsou v tools/heroes/spells.csv, talenty v hero_defense_talents.sql.
 *
 * Co dela tento modul (ostatni kouzla Shamana jsou bezna kouzla katalogu):
 *   Quick Strike      uder hlavni rukou dela jadro (poskozeni zbrane), vedlejsi ruku pricita ModifyHit.
 *                     Po uderu ocarovani obou rukou (udalost WeaponHitProcs).
 *   Fiery Weapon      aura na hrdinovi. Zasah ocarovanou sekerou (utok zbrani i Quick Strike): ohnive
 *                     poskozeni navic a zapaleni za % zasahu (DoT nepritele, scita se se zbytkem).
 *   Windfury Weapon   aura na hrdinovi. Zasah ocarovanou sekerou ma sanci na vir: nepratele kolem hrdiny
 *                     dostanou poskozeni uderu + bonus.
 *                     S jednim ocarovanim je na hlavni ruce, s obema Windfury na hlavni a Fiery na vedlejsi.
 *                     Quick Strike a ocarovani jen se sekerou do jedne ruky (spell_template i HasAxe).
 *   Healing Wave      vyleci nejvic zranene jednotky hrace a hrdiny v dosahu.
 *   Totem of Power    totem na miste: jednotky hrace a hrdinove v dosahu + % poskozeni.
 *   Windfury Totem    totem na miste: + % rychlosti utoku a kratsi cooldown schopnosti.
 *   Lightning Shield  na jednotku nebo hrdinu, na ktereho utoci nejvic nepratel: utocnik dostane
 *                     poskozeni, nejvys jednou za HD_SHAMAN_LIGHTNING_ICD_MS. Kdyz na nikoho nikdo
 *                     neutoci, na jednotku hrace s nejvic zivoty v dosahu (bez jednotek na hrdinu).
 *                     V boss kole vzdy na spoluhrace s nejvic zivoty, Shaman sam az kdyz zadny neni.
 *   Earth Shield      totez, pohlti poskozeni.
 *   Bloodlust         nejsilnejsi bojujici jednotka (bez jednotek hrdina): rychlost utoku a cooldown.
 * Stejne buffy z vice zdroju se nescitaji (poskozeni jednotek: plati nejsilnejsi, HdUnitHeroBuff;
 * rychlost: Windfury Totem a Bloodlust Shamana se scitaji, s Bloodlustem jednotky plati vyssi).
 * Restoration neni pro solo hru: v boss kole bojuji jen hrdinove a on sam poskozeni nedava.
 */

#ifndef HERO_DEFENSE_SHAMAN_H
#define HERO_DEFENSE_SHAMAN_H

#include "hd_defs.h"
#include "hd_hero_spells.h"

namespace HeroDefense
{
    class HdGame;

    static uint32 const HD_SPELL_QUICK_STRIKE     = 17364;
    static uint32 const HD_SPELL_FIERY_WEAPON     = 8024;
    static uint32 const HD_SPELL_WINDFURY_WEAPON  = 8232;
    static uint32 const HD_SPELL_ICE_SHOCK        = 8056;
    static uint32 const HD_SPELL_EARTH_SHOCK      = 8042;
    static uint32 const HD_SPELL_HEALING_WAVE     = 331;
    static uint32 const HD_SPELL_TOTEM_POWER      = 8075;
    static uint32 const HD_SPELL_TOTEM_WINDFURY   = 8512;
    static uint32 const HD_SPELL_LIGHTNING_SHIELD = 324;
    static uint32 const HD_SPELL_EARTH_SHIELD     = 8017;
    static uint32 const HD_SPELL_BLOODLUST        = 21049;
    // Vizual stitu na cili (aury bez ucinku, gen_spells.js PATCH).
    static uint32 const HD_VISUAL_LIGHTNING_SHIELD = 325;
    // Healing Wave: paprsek leceni, ktery preskakuje z cile na cil (vizual Chain Heal z 3.3.5a).
    static uint32 const HD_VISUAL_CHAIN_HEAL       = 1064;
    // Earth Shield z 3.3.5a (kameny krouzici kolem cile; driv bublina Power Word: Shield 17). Neskodnou
    // auru z nej dela HD_VISUAL_AURAS v hd_spells.cpp.
    static uint32 const HD_VISUAL_EARTH_SHIELD     = 974;
    // Totemy (hero_defense_shaman.sql): jen model na miste, ucinek pocita server.
    static uint32 const NPC_HD_TOTEM_POWER    = 90080;
    static uint32 const NPC_HD_TOTEM_WINDFURY = 90081;
    // Startovni zbrane podle stromu (hero_defense_shaman.sql, vanilla Bent Staff).
    static uint32 const ITEM_HD_START_AXE   = 90202;
    static uint32 const ITEM_HD_START_STAFF = 35;

    // Legendary karty (sloupec legend "shaman:N" v spells.csv).
    enum HdShamanLegend : uint32
    {
        HD_SL_QUICK_STRIKE = 1,     // sance uderit hned znovu
        HD_SL_FIERY,                // ohen popali i nepratele vedle cile
        HD_SL_WINDFURY,             // vir zpomali zasazene
        HD_SL_HEALING_WAVE,         // leci navic % zivotu
        HD_SL_TOTEM_POWER,          // jednotky u totemu dostavaji mene
        HD_SL_TOTEM_WINDFURY,       // nepratele u totemu pomalejsi
        HD_SL_LIGHTNING_SHIELD,     // vyboj preskoci na dalsi
        HD_SL_EARTH_SHIELD,         // po skonceni vyleci
        HD_SL_BLOODLUST,            // + % poskozeni
    };

    // ---- cisla (zadani Adam 22. 11. 2026) ---------------------------------------------------------
    static uint32 const HD_SHAMAN_OFFHAND_PCT        = 50;      // Quick Strike: vedlejsi ruka (talent Dual wield vic)
    // Quick Strike od changelogu 126 (zadani Adam 24. 11. 2026): dva udery, hlavni rukou do cile a vedlejsi
    // do nejblizsiho dalsiho nepritele na dosah zbrane (kdyz tam neni, taky do cile). Kazdy uder spousti
    // obe ocarovani. Normalni utok zbrani hrdina nema, proto cooldown 1 s a rychlost utoku (Flurry, Windfury
    // Totem, Bloodlust) ho zkracuje: cooldown / (1 + rychlost), nejvys o HD_SHAMAN_QUICK_HASTE_CD_MAX_PCT %.
    // Dosah uderu (changelog 127): dosah zbrane + HD_SHAMAN_QUICK_REACH_YD yd, zhruba 8 yd misto 5. Nepratele
    // jdou po ceste kolem hrdiny, s dosahem zbrane musel stat tesne u nich. Je to modifikator dosahu kouzla
    // (HdSpellbook Apply), takze ho zna i klient (stisk tlacitka, barva tlacitka mimo dosah).
    static uint32 const HD_SHAMAN_QUICK_REACH_YD     = 3;
    static float const  HD_SHAMAN_QUICK_SECOND_YD    = 15.0f;   // okruh hledani druheho cile (pak dosah uderu)
    static uint32 const HD_SHAMAN_QUICK_HASTE_CD_MAX_PCT = 33;  // 1 s -> nejmene 0,67 s
    // Zapaleni a sance viru: do changelogu 125 40 % a 30 % (strop 45), kdy Windfury spoustela jen hlavni
    // a Fiery jen vedlejsi ruka. Ted obe ocarovani spousti oba udery (Fiery tak i plny zasah hlavni ruky),
    // proto mensi cisla: soucet ocarovani v pozdni hre vychazi podobne jako driv, na zacatku taky (tam
    // rozhoduji pevne casti +5 a +10).
    static uint32 const HD_SHAMAN_FIERY_IGNITE_PCT   = 15;      // zapaleni: % zasahu
    static uint32 const HD_SHAMAN_FIERY_IGNITE_MS    = 5000;
    static uint32 const HD_SHAMAN_WINDFURY_CHANCE    = 16;      // % sance na vir (kazdy uder zvlast)
    static uint32 const HD_SHAMAN_WINDFURY_CHANCE_MAX = 24;     // strop s kartami Sila
    static uint32 const HD_SHAMAN_WINDFURY_TARGETS   = 5;
    static uint32 const HD_SHAMAN_HEAL_TARGETS       = 3;
    static uint32 const HD_SHAMAN_HEAL_MIN_MISSING_PCT = 10;    // Auto boj leci, az nekomu chybi tolik % zivotu
    static uint32 const HD_SHAMAN_LIGHTNING_ICD_MS   = 1000;    // vyboj nejvys jednou za tuto dobu (na stit)
    static float const  HD_SHAMAN_ATTACKED_YD        = 6.0f;    // "utoci na nej": nepritel do tolika yd
    static uint32 const HD_SHAMAN_TOTEM_MAX_CARD_PCT = 10;      // totemy: karty Sila nejvys +10 % (15 -> 16,5)
    static uint32 const HD_SHAMAN_BLOODLUST_MAX_CARD_PCT = 50;  // Bloodlust: karty Sila nejvys +50 % (30 -> 45)
    static uint32 const HD_SHAMAN_BUFF_MS            = 1600;    // buff totemu se obnovuje kazdou sekundu
    static uint32 const HD_SHAMAN_HERO_CD_MAX_PCT    = 50;      // hrdina: totem + Bloodlust zkrati cooldown nejvys o
    // Bonus hrdiny za zbran (HdGame::HeroWeaponBonusPct): Shaman se sekerou % za bod DPS hlavni ruky.
    // Warrior ma 8 (HD_MELEE_WEAPON_PCT_PER_DPS). Shaman bije dvema sekerami a ze zasahu pocita i ocarovani,
    // takze s 8 ho legendary sekera vynesla daleko nad ostatni classy (test 23. 11. 2026, changelog 125).
    static float const  HD_SHAMAN_WEAPON_PCT_PER_DPS = 5.0f;
    // Legendary karty.
    static uint32 const HD_SL_QUICK_AGAIN_PCT        = 25;
    static uint32 const HD_SL_FIERY_SPLASH_PCT       = 50;
    static uint32 const HD_SL_FIERY_SPLASH_TARGETS   = 2;
    static float const  HD_SL_FIERY_SPLASH_YD        = 4.0f;
    static uint32 const HD_SL_WINDFURY_SLOW_PCT      = 40;
    static uint32 const HD_SL_WINDFURY_SLOW_MS       = 3000;
    static uint32 const HD_SL_HEAL_MAX_HEALTH_PCT    = 5;
    static uint32 const HD_SL_TOTEM_ARMOR_PCT        = 15;
    static uint32 const HD_SL_TOTEM_SLOW_PCT         = 20;
    static uint32 const HD_SL_LIGHTNING_JUMPS        = 2;
    static uint32 const HD_SL_LIGHTNING_JUMP_PCT     = 50;
    static float const  HD_SL_LIGHTNING_JUMP_YD      = 8.0f;
    static uint32 const HD_SL_EARTH_HEAL_PCT         = 20;
    static uint32 const HD_SL_BLOODLUST_DAMAGE_PCT   = 20;
    // Legendary itemy (hd_items.h HD_LG_*).
    static uint32 const HD_LG_STORM_TARGETS          = 3;       // Sekera bouri: vir +3 cile
    static float const  HD_LG_STORM_RADIUS           = 8.0f;    //   do 8 yd
    static uint32 const HD_LG_STORM_SHOCK_CUT_MS     = 1000;    //   a zkrati cooldown soku
    static uint32 const HD_LG_CORE_JUMPS             = 2;       // Prsten zhaveho jadra: zapaleni preskoci na 2
    static float const  HD_LG_CORE_JUMP_YD           = 10.0f;
    static uint32 const HD_LG_CORE_IGNITE_PCT        = 25;      //   a hori o 25 % vic
    static uint32 const HD_LG_TIDE_TARGETS           = 2;       // Hul prilivu: Healing Wave +2 cile
    static uint32 const HD_LG_TIDE_SHIELD_PCT        = 50;      //   preleceni jako stit do 50 % leceni
    static uint32 const HD_LG_TIDE_SHIELD_MS         = 8000;
    static uint32 const HD_LG_ANCESTOR_TARGETS       = 2;       // Pecet predku: Bloodlust +2 jednotky u cile
    static float const  HD_LG_ANCESTOR_YD            = 10.0f;
    static uint32 const HD_LG_ANCESTOR_MS            = 3000;    //   a trva dele
    // Talenty (pevne hodnoty, zbytek v hd_talent).
    static uint32 const HD_TALENT_FLURRY_MS          = 5000;
    static uint32 const HD_TALENT_MAELSTROM_MS       = 5000;
    static uint32 const HD_TALENT_MAELSTROM_TARGETS  = 2;
    static uint32 const HD_TALENT_REINCARNATION_PCT  = 50;

    namespace HdShaman
    {
        // Zacatek a konec hry: totemy, stity a buffy pryc.
        void Reset(HdGame* pGame);
        // Hrdina na zacatku hry (HdGame::ResetHero): dve zbrane povoleny, buffy pryc.
        void ResetHero(Player* pPlayer);
        // Dovednosti a dve zbrane (i v lobby; HdEnsureClassSkills).
        void EnsureSkills(Player* pPlayer);
        // Koren stromu vybran (HdTalents::Learn): startovni zbrane podle stromu, u Restoration upozorneni.
        void OnRoot(Player* pPlayer, uint32 spellId);
        // Poznamka na kartu startovniho kouzla ("" = zadna): Restoration neni pro solo hru.
        char const* RootNote(uint32 spellId);

        // Sekera do jedne ruky v ruce (hlavni nebo vedlejsi).
        bool HasAxe(Player* pPlayer, bool offhand = false);
        // Auto boj: kouzlo jde seslat (sekery) a ma smysl (cil pro podporu, chybejici ocarovani...).
        bool CanCast(Player* pPlayer, uint32 spellId);
        bool AutoReady(HdGame* pGame, Player* pPlayer, HdBookSpell const& spell);
        // Seslani kouzla Shamana (HdSpellbook::OnCast).
        void OnCast(HdGame* pGame, Player* pPlayer, SpellInfo const* pSpell);
        // Hook jadra pred zasahem kouzla (HdTalents::ModifyHit): Quick Strike pricte vedlejsi ruku.
        void ModifyHit(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32& damage, bool crit);
        // Talent Maelstrom: cile navic pro prave seslany sok (pripraveny bonus spotrebuje).
        uint32 TakeMaelstrom(Player* pPlayer, uint32 spellId);
        // Kouzla class s pevnym cooldownem jako bity rodiny (Shaman: Quick Strike): modifikatory cooldownu
        // pro celou classu (predmety, Windfury Totem, Bloodlust) je vynechaji. Karty Cooldown takove kouzlo
        // nema (spells.csv). Bez toho sel Quick Strike az na 0,3 s a kazdy spousti ocarovani obou seker.
        // Quick Strike zkracuje jen rychlost utoku (vlastni modifikator v hd_shaman.cpp, RefreshHero).
        uint64 FixedCooldownMask(uint8 cls);
        // Strop karet Sila kouzla Shamana (HdSpellbook::PowerCap), 0 = bez stropu.
        uint32 PowerCap(uint32 spellId);
        // Text Legendary karty (HdSpellbook::EffectText).
        std::string LegendText(uint32 legend);

        // Rana nepritele do jednotky nebo hrdiny (HdDealMelee): Earth Shield (a preleceni Hole prilivu)
        // pohlti, vraci poskozeni po stitu. Po rane Lightning Shield vrati vyboj utocnikovi.
        uint32 OnAllyHit(Unit* pAttacker, Unit* pVictim, uint32 damage);
        void AfterAllyHit(Unit* pAttacker, Unit* pVictim);
        // Totem of Power: o kolik % vic poskozeni dava hrdina (HdGame::HeroBonusParts, plati nejsilnejsi aura).
        uint32 HeroDamagePct(Player* pPlayer);
        // Bloodlust s Legendary kartou na hrdinovi: + % poskozeni navic (pricita se k aure).
        uint32 HeroLustDamagePct(Player* pPlayer);
        // Kazdou sekundu (HdGame::Update): totemy, stity, buffy hrdinu, Reincarnation.
        void Update(HdGame* pGame);
    }
}

#endif
