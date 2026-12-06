/*
 * Hero Defense - itemy (HERO_DEFENSE_ITEMS.md).
 *
 * Sablony itemu (91000+) a jejich druh, uroven a raritu dava tabulka hd_item, rozsahy modifikatoru
 * hd_affix (sql/hero_defense/hero_defense_items.sql, generator tools/items/gen_items.js). Modifikatory
 * jsou na konkretnim kusu: server je kusu hodi, jakmile se objevi v inventari hrdiny (Update), a ulozi
 * jako enchanty instance itemu (slot 2 uroven, sloty HD_AFFIX_SLOTS modifikatory; id HD_ENCHANT_*). Server
 * je ulozi s itemem a klient je dostane sam (popisek: benilla hero_defense/item_names.rs).
 *
 * Modifikatory podle classy hrdiny (changelog 120, HD_CLASS_AFFIXES): helma, hrudnik, nohy, boty a prsten
 * hazi jen z poolu classy, pro kterou kus vznikl. Zbran, luk a legendary trinket utocne (pool O), stit
 * obranne a stitove (D a S).
 *
 * Staty hrdiny z nasazenych kusu (Update, pri zmene vybaveni):
 *   zivoty, brneni, sila kouzel, sila utoku  aury WoW (neviditelne nosice, CastCustomSpell s hodnotou),
 *   sila utoku navic  % schopnostem Melee a Ranged bez poskozeni zbrane (HD_ATTACK_POWER_PER_DPS),
 *   kriticka sance, kriticke poskozeni, cooldown  modifikatory kouzel hrdiny (jako vylepseni z karet),
 *   uhyb, blok, sila bloku  rana nepritele (HdDealMelee, hd_damage.cpp),
 *   mana, maximalni rage  primo modifikator statu (HandleStatModifier, Apply a Unapply),
 *   regenerace  kazdou sekundu (Update),
 *   stesti  karty kouzel (HdSpellbook::Luck), drop a rarita (HdGame::RollLoot, Pick).
 * Trinkety a legendary: mechaniky podle hd_item (trinket, value, legendary).
 */

#ifndef HERO_DEFENSE_ITEMS_H
#define HERO_DEFENSE_ITEMS_H

#include "hd_defs.h"
#include "hd_hero_spells.h"
#include <string>
#include <utility>
#include <vector>

class Player;
class Item;
class Creature;
class Unit;
class SpellInfo;

namespace HeroDefense
{
    // Druh itemu (hd_item.kind).
    enum HdItemKind : uint8
    {
        HD_IK_HEAD = 0, HD_IK_CHEST, HD_IK_LEGS, HD_IK_FEET, HD_IK_RING,
        HD_IK_WEAPON,       // zbran do ruky (Melee mec a sekera, Spell a DoT hul)
        HD_IK_RANGED,       // luk a puska (jen Ranged)
        HD_IK_SHIELD,       // jen Melee
        HD_IK_TRINKET,
        HD_IK_COUNT
    };

    // Modifikator (hd_affix.affix, gen_items.js AFFIXES.id).
    enum HdAffix : uint8
    {
        HD_AF_NONE = 0,
        HD_AF_LUCK, HD_AF_HEALTH, HD_AF_ARMOR, HD_AF_REGEN, HD_AF_DODGE, HD_AF_BLOCK, HD_AF_BLOCK_VALUE,
        HD_AF_SPELL_POWER, HD_AF_ATTACK_POWER, HD_AF_CRIT, HD_AF_CRIT_DAMAGE, HD_AF_COOLDOWN,
        HD_AF_MANA, HD_AF_RAGE,     // jen z poolu classy (changelog 120)
        HD_AF_COUNT
    };

    // Trinket (hd_item.trinket, gen_items.js TRINKETS.id).
    enum HdTrinket : uint8
    {
        HD_TR_NONE = 0,
        HD_TR_ANKH, HD_TR_UTHER, HD_TR_MIDAS, HD_TR_FLAMES, HD_TR_ECHOES, HD_TR_KNOWLEDGE, HD_TR_CLOVER,
        HD_TR_HAMMER, HD_TR_FANG, HD_TR_BANNER, HD_TR_GUARDIAN, HD_TR_HOURGLASS, HD_TR_HORN, HD_TR_FROST,
        HD_TR_STORM, HD_TR_THORNS, HD_TR_POUCH,
        HD_TR_COUNT
    };

    // Legendary (hd_item.legendary, gen_items.js LEGENDARY.id): unikatni modifikator schopnosti.
    enum HdLegendary : uint8
    {
        HD_LG_NONE = 0,
        HD_LG_WHIRLWIND,    // Vichrova sekera (Melee)
        HD_LG_THUNDER,      // Hromova pecet (Melee)
        HD_LG_MULTISHOT,    // Struna tisice sipu (Ranged)
        HD_LG_MARK,         // Lovcova trofej (Ranged)
        HD_LG_PYROBLAST,    // Hul plamenneho srdce (Spell)
        HD_LG_FROSTNOVA,    // Prsten vecne zimy (Spell)
        HD_LG_CORRUPTION,   // Hul morove duse (DoT)
        HD_LG_SHADOWBOLT,   // Lebka zatracence (DoT)
        HD_LG_STORM,        // Sekera bouri (Shaman, Windfury Weapon; ucinek hd_shaman.cpp)
        HD_LG_CORE,         // Prsten zhaveho jadra (Shaman, Fiery Weapon)
        HD_LG_TIDE,         // Hul prilivu (Shaman, Healing Wave)
        HD_LG_ANCESTOR,     // Pecet predku (Shaman, Bloodlust)
        HD_LG_COUNT
    };

    // Id enchantu na itemu (gen_items.js, klient item_names.rs).
    static uint32 const HD_ENCHANT_AFFIX = 40000;   // + typ x 1000 + hodnota
    static uint32 const HD_ENCHANT_TIER  = 39000;   // + uroven 1 az 3
    static uint8 const  HD_ENCHANT_SLOT_TIER = 2;   // slot enchantu instance itemu s urovni
    // Sloty modifikatoru v poradi hodu (changelog 120, driv jen 3 az 5). Slot 6 jadro mazalo zbrani pri
    // sundani z ruky (Player.cpp, ted jen kdyz v nem neni enchant Hero Defense). Paty modifikator
    // (jen Legendary) je ve slotu 0 trvaleho enchantu: enchantovani ve hre neni a popisek ho ukaze prvni.
    static uint32 const HD_MAX_AFFIXES = 5;
    static uint8 const  HD_AFFIX_SLOTS[HD_MAX_AFFIXES] = { 3, 4, 5, 6, 0 };
    static uint8 const  HD_ENCHANT_SLOTS = 7;       // MAX_ENCHANTMENT_SLOT
    // Pocet modifikatoru podle rarity (Uncommon, Rare, Epic, Legendary): nejmene a nejvice, hazi se
    // rovnomerne (changelog 120; driv pevne 1 / 2 / 3 / 3). Vic nez je v poolu kus nedostane.
    static uint32 const HD_AFFIX_COUNT[4][2] = { { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 5 } };
    // Pooly classy pro helmu, hrudnik, nohy, boty a prsten (changelog 120, Adam). Stesti maji vsichni.
    static uint8 const HD_CLASS_AFFIXES_CASTER[] = { HD_AF_MANA, HD_AF_CRIT, HD_AF_COOLDOWN, HD_AF_CRIT_DAMAGE,
        HD_AF_SPELL_POWER, HD_AF_LUCK };
    static uint8 const HD_CLASS_AFFIXES_HUNTER[] = { HD_AF_HEALTH, HD_AF_MANA, HD_AF_CRIT, HD_AF_CRIT_DAMAGE,
        HD_AF_COOLDOWN, HD_AF_ATTACK_POWER, HD_AF_LUCK };
    // Shaman (changelog 123): jako caster a navic sila utoku, oboji muze byt na jednom kusu.
    static uint8 const HD_CLASS_AFFIXES_SHAMAN[] = { HD_AF_MANA, HD_AF_CRIT, HD_AF_COOLDOWN, HD_AF_CRIT_DAMAGE,
        HD_AF_SPELL_POWER, HD_AF_ATTACK_POWER, HD_AF_LUCK };
    static uint8 const HD_CLASS_AFFIXES_WARRIOR[] = { HD_AF_ARMOR, HD_AF_HEALTH, HD_AF_RAGE, HD_AF_CRIT,
        HD_AF_CRIT_DAMAGE, HD_AF_COOLDOWN, HD_AF_ATTACK_POWER, HD_AF_LUCK };

    // Rarita itemu = kvalita (karty kouzel maji vlastni HdRarity).
    static uint8 const HD_QUALITY_UNCOMMON = 2, HD_QUALITY_RARE = 3, HD_QUALITY_EPIC = 4, HD_QUALITY_LEGENDARY = 5;
    // Vahy rarity bezneho dropu (Uncommon, Rare, Epic, Legendary) a bosse; stesti je posouva jako u karet:
    // vaha x (1 + stesti / 100) ^ stupen. Vlna pridava stesti (HD_ITEM_LUCK_PER_WAVE za kazdou).
    // 20. 11. 2026 (Adam, test): Epic a Legendary padaly moc casto. Driv 70 / 22 / 7 / 1 a stesti / 100,
    // boss 0 / 50 / 40 / 10. Ted 80 / 17 / 2,5 / 0,5 % a stesti posouva raritu polovicne.
    static uint32 const HD_ITEM_RARITY_WEIGHTS[4] = { 160, 34, 5, 1 };
    static uint32 const HD_BOSS_RARITY_WEIGHTS[4] = { 0, 65, 30, 5 };
    // Elita na zavolani (changelog 30): o neco lepsi rarita nez bezny drop, 65 / 28 / 6 / 1 %.
    static uint32 const HD_CHAMPION_RARITY_WEIGHTS[4] = { 130, 56, 12, 2 };
    // Odkud kus pada (HdItems::Pick): urcuje vahy rarity.
    enum HdDropSource : uint8 { HD_DROP_ENEMY, HD_DROP_CHAMPION, HD_DROP_BOSS };
    static uint32 const HD_ITEM_RARITY_LUCK_DIV = 200;
    static uint32 const HD_ITEM_LUCK_PER_WAVE = 1;
    // Uroven itemu podle vlny a stesti: s = vlna + stesti / 5; vahy tier 1 = max(1, 20 - s),
    // tier 2 = 0..16 (s - 4), tier 3 = max(0, s - 14).
    static uint32 const HD_ITEM_TIER_LUCK_DIV = 5;
    // Nasobek rozsahu modifikatoru podle urovne (tier 1, 2, 3): hodnoty a procenta.
    static float const HD_AFFIX_TIER_FLAT[3] = { 1.0f, 1.5f, 2.0f };
    // Hul (Spell a DoT): sila kouzel vzdy a s nasobkem rozsahu (Uncommon 4-12, Rare 10-24, Epic 20-40
    // na urovni 1), changelog 79 (Adam: caster nema byt slabsi nez Melee a Ranged se zbrani).
    static uint32 const HD_STAFF_SPELL_POWER_MULT = 2;
    static float const HD_AFFIX_TIER_PCT[3]  = { 1.0f, 1.25f, 1.5f };
    // Vahy slotu dropu (helma, hrudnik, nohy, boty, prsten, zbran, luk, stit, trinket) v desetinach.
    static uint32 const HD_ITEM_KIND_WEIGHTS[HD_IK_COUNT] = { 10, 10, 10, 10, 10, 10, 10, 10, 7 };
    // Stropy soucetu z itemu.
    static int32 const HD_CAP_DODGE = 30, HD_CAP_BLOCK = 50, HD_CAP_CRIT = 50, HD_CAP_COOLDOWN = 30;
    // Stesti z dropu: sance na drop x (1 + stesti / HD_LUCK_DROP_DIV).
    static uint32 const HD_LUCK_DROP_DIV = 100;   // stesti 30 = o 30 % vic dropu (changelog 76, driv 200)

    // Cerny trh (obchodnik v kazde arene, HdGame::RefreshMarket, changelog 77): kazdou vlnu tolik
    // nahodnych kusu z poolu (co hrdina unese), kolik ma hrac slotu nabidky, uroven podle vlny. Rarita
    // podle vah (Uncommon, Rare, Epic, Legendary) x (1 + stesti / HD_MARKET_LUCK_DIV) ^ stupen, cena nahodne
    // v rozsahu rarity (goldy na vlne 1, kazda dalsi vlna rozsah zvetsi o HD_MARKET_PRICE_WAVE_PCT %,
    // changelog 78), stesti ji snizi o stesti / HD_MARKET_DISCOUNT_DIV %, nejvys o HD_MARKET_MAX_DISCOUNT_PCT %.
    //
    // Sloty nabidky (changelog 31, driv vzdy 3 kusy): hrac zacina hru s HD_MARKET_SLOTS_START a dalsi si
    // kupuje u obchodnika jako polozku "Zakoupit dalsi slot" (ITEM_HD_MARKET_SLOT, do batohu nejde). Prvni
    // stoji HD_MARKET_SLOT_GOLD a kazdy dalsi o tolik vic (30, 60, 90...), stesti cenu nesnizuje. Koupeny
    // slot plati do konce hry a hned prida kus do nabidky. Strop HD_MARKET_SLOTS_MAX: nabidka s zetonem
    // a s polozkou slotu se jeste vejde na jednu stranku okna obchodu (10 radku).
    static uint32 const HD_MARKET_SLOTS_START = 1;
    static uint32 const HD_MARKET_SLOTS_MAX = 8;
    static uint32 const HD_MARKET_SLOT_GOLD = 30;
    static uint32 const ITEM_HD_MARKET_SLOT = 90203;    // hd_27_trh_wotlk_31.sql
    static uint32 const HD_MARKET_RARITY_WEIGHTS[4] = { 160, 32, 6, 2 };   // 80 / 16 / 3 / 1 % (do 20. 11. 2026 75 / 15 / 7 / 3)
    static uint32 const HD_MARKET_LUCK_DIV = 400;                           // do 20. 11. 2026 200
    static uint32 const HD_MARKET_PRICE_GOLD[4][2] = { { 5, 30 }, { 10, 40 }, { 15, 50 }, { 25, 75 } };
    static uint32 const HD_MARKET_PRICE_WAVE_PCT = 15;
    static uint32 const HD_MARKET_DISCOUNT_DIV = 2;
    static uint32 const HD_MARKET_MAX_DISCOUNT_PCT = 25;
    // Nova nabidka na pozadani (tlacitko v okne obchodu, changelog 120): pevna cena v goldech, s vlnou
    // neroste a stesti ji nesnizuje. Jde opakovat, kolikrat hrac zaplati.
    static uint32 const HD_MARKET_REFRESH_GOLD = 30;
    static float const  HD_MARKET_REFRESH_RANGE = 15.0f;    // jak daleko od obchodnika ji jde objednat

    // Kus na Cernem trhu: sablona, cena (copper) a modifikatory hozene uz v nabidce (id enchantu jako
    // HdItems::PreRoll), koupeny kus je dostane presne.
    struct HdMarketOffer
    {
        uint32 item = 0;
        uint32 price = 0;
        std::vector<uint32> ids;
        bool sold = false;
    };

    // Neviditelne nosice statu (aury WoW, hodnota z CastCustomSpell): pasivni, trvale, bez ikony.
    static uint32 const HD_SPELL_ITEM_HEALTH = 4247;   // Physical Prowess: max. zivoty (aura 34)
    static uint32 const HD_SPELL_ITEM_ARMOR  = 9760;   // Increased Armor 10: brneni (aura 22)
    static uint32 const HD_SPELL_ITEM_SPELL  = 9342;   // Increase Spell Dam 13: sila kouzel (aura 13 + 135)
    static uint32 const HD_SPELL_ITEM_ATTACK = 9136;   // Attack Power 02: sila utoku (aura 99 + 124)

    struct HdItemDef
    {
        uint32 item = 0;
        uint8 kind = 0;         // HdItemKind
        uint8 tier = 0;         // 1 az 3 (trinket 0: uroven pri dropu)
        uint8 rarity = 0;       // HD_QUALITY_*
        uint32 classMask = 0;   // 0 = vsichni
        uint8 trinket = 0;      // HdTrinket
        uint32 value = 0;       // hodnota trinketu
        uint32 cooldownMs = 0;  // cooldown trinketu
        uint8 legendary = 0;    // HdLegendary
    };

    // Soucet nasazenych kusu hrdiny.
    struct HdHeroItems
    {
        int32 affix[HD_AF_COUNT] = {};
        uint8 trinket = 0;          // HdTrinket nasazeneho trinketu
        uint32 trinketValue = 0;
        uint32 trinketCooldownMs = 0;
        uint8 trinketTier = 1;      // uroven trinketu (Cloak of Flames)
        uint32 legendaryMask = 0;   // bit 1 << HdLegendary
        bool shield = false;        // stit v leve ruce (blok)
    };

    namespace HdItems
    {
        // Tabulky hd_item a hd_affix (pri spusteni hry, HdGame).
        void Load();
        HdItemDef const* Find(uint32 entry);

        // Sablona dropu pro hrdinu: slot podle classy, uroven podle vlny a stesti, rarita podle stesti,
        // vlny a zdroje (boss: aspon Rare, elita na zavolani: o neco lepsi nez bezny drop). 0 = nic
        // (tabulka chybi).
        uint32 Pick(Player* pPlayer, uint32 wave, HdDropSource source);

        // Modifikatory kusu hodit uz pri vzniku koristi (mrtvola, truhla, boss), aby je popisek ukazal
        // pred vylootovanim: kus je dostane pri prvnim objeveni v inventari (pOwner, nullptr = kdokoli,
        // hod skupiny). Vrati id enchantu ([0] uroven, dal modifikatory); pFor = stesti.
        std::vector<uint32> PreRoll(Player* pFor, uint32 entry, uint32 wave, Player* pOwner);
        // Cerny trh: nabidka pro hrdinu na vlnu, count kusu (ruzne sablony, hd_items.h HD_MARKET_*). Navic
        // muze nabidnout zeton prehozeni karet (hd_spellbook.h HD_REROLL_MARKET_*, bez modifikatoru).
        std::vector<HdMarketOffer> RollMarket(Player* pPlayer, uint32 wave, uint32 count);
        // Jeden kus navic do hotove nabidky (koupeny slot): jina sablona nez vsechny v ni, pred zeton.
        bool AddMarketOffer(Player* pPlayer, uint32 wave, std::vector<HdMarketOffer>& offers);
        // Drop z nepritele: misto kusu vybavy padne zeton prehozeni karet (vaha HD_REROLL_DROP_WEIGHT
        // mezi sloty, ktere classa nosi)?
        bool DropsToken(Player* pPlayer);
        // Kus s hotovymi modifikatory do inventare (bag/slot jako CMSG_BUY_ITEM_IN_SLOT, NULL_BAG = kamkoli).
        // false = nevejde se (hrac dostal chybu).
        bool GiveRolled(Player* pPlayer, uint32 entry, std::vector<uint32> const& ids, uint8 bag, uint8 slot);
        // Kus bez modifikatoru (startovni stit Warriora): dostane jen uroven, Update mu pak zadne nehodi.
        void MarkPlain(Player* pPlayer, Item* pItem, uint8 tier = 1);
        // Hraci do addonu (Loot.lua): LR;nazev itemu;id,id... (popisek v okne lootu a hodu).
        void SendLootAffixes(Player* pTo, uint32 entry, std::vector<uint32> const& ids);
        // Modifikatory kusu, jak je bere GiveRolled: [0] uroven, dal modifikatory v poradi hodu. Prazdny
        // seznam = kus je jeste nema (Update mu je hodi) nebo to neni kus hry.
        std::vector<uint32> IdsOf(Item const* pItem);
        // Popis kusu pro addon (Links.lua): "entry:s0:s2:s3:s4;id,id...". Pred strednikem zacatek odkazu
        // predmetu (enchanty slotu 0 a 2 az 4; treti a ctvrty modifikator ve slotech 5 a 6 odkaz nenese),
        // za nim vsechny modifikatory v poradi popisku.
        std::string LinkInfo(uint32 entry, std::vector<uint32> const& ids);
        // Odkaz na kus do chatu (text s barvou rarity), s enchanty, ktere odkaz unese.
        std::string ChatLink(uint32 entry, std::vector<uint32> const& ids);
        // Zprava chatu s odkazem na kus z inventare pisatele: vsem hracum na mape cely seznam jeho
        // modifikatoru (IL;LinkInfo), at je popisek z odkazu ukaze vsechny (backlog 77).
        void ShareLinks(Player* pPlayer, std::string const& text);
        // Kazdou sekundu ve hre (HdGame): novym kusum v inventari modifikatory, staty z nasazenych
        // kusu (pri zmene vybaveni), regenerace.
        void Update(Player* pPlayer, uint32 wave, HdGame* pGame);
        // Zacatek a konec hry: staty z itemu pryc.
        void Reset(Player* pPlayer);

        // Soucet nasazenych kusu (prazdny, kdyz hrdina zadne nema).
        HdHeroItems const& Get(Player* pPlayer);
        // Modifikator se stropem (HD_CAP_*).
        int32 Affix(Player* pPlayer, HdAffix affix);
        // Stesti z itemu (modifikatory a Four-leaf Clover).
        uint32 Luck(Player* pPlayer);
        // Ma hrdina nasazeny legendary?
        bool HasLegendary(Player* pPlayer, HdLegendary legendary);

        // Rana nepritele do hrdiny (HdDealMelee): uhyb (true = minula, damage 0) a blok stitem
        // (blocked = o kolik mene).
        bool Dodge(Player* pVictim);
        uint32 Block(Player* pVictim, uint32 damage);

        // ---- trinkety (HERO_DEFENSE_ITEMS.md, cast 6) ----------------------------------------
        // Hodnota nasazeneho trinketu (0 = hrdina ho nema).
        uint32 Trinket(Player* pPlayer, HdTrinket trinket);
        // Plovouci ikona spustene schopnosti itemu vedle hrdiny (addon Procs.lua, PX;I;sablona itemu;text):
        // at hrac vidi, ze se trinket nebo legendary opravdu spustil. Stejny item nejvys jednou za
        // HD_PROC_SHOW_GAP_MS. legendary: id je HdLegendary, jinak HdTrinket.
        void ShowProc(Player* pPlayer, bool legendary, uint8 id, char const* text);
        // Hook seslani (HeroDefense_SpellCastAt): Gem of Echoes (kouzlo znovu, nova instance), Roh
        // zurivosti (po schopnosti s cooldownem aspon 20 s).
        void OnCast(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget, bool hasDest, float x, float y, float z);
        // Roh zurivosti: % poskozeni navic, dokud trva (HdGame::DamageBonusPct).
        uint32 HornPct(Player* pPlayer);
        // Hunter: % poskozeni schopnosti bez poskozeni zbrane za DPS zbrane na dalku (rozpis v popisu
        // kouzla, HdGame::SendSpellDamage).
        int32 RangedWeaponBonusPct(Player* pPlayer);
        // Melee a Ranged: % poskozeni schopnosti bez poskozeni zbrane za silu utoku z predmetu (rozpis
        // v popisu kouzla, HdGame::SendSpellDamage). Spell a DoT 0, sila utoku jim nepomaha.
        int32 AttackPowerBonusPct(Player* pPlayer);
        // Hrdina zasahl nepritele (hd_enemyAI::DamageTaken, po vsech upravach): Upiri tesak, Mrazivy
        // krystal, Amulet boure.
        void OnHeroHit(Player* pHero, Creature* pVictim, uint32 damage, HdGame* pGame);
        // Rana nepritele do hrdiny (HdDealMelee, mechaniky bosse) pred udelenim: Utheruv stit (vrati
        // nove poskozeni, 0 = stit). Po udeleni: Trnity idol (OnHeroDamaged).
        uint32 BeforeHeroDamage(Player* pHero, uint32 damage);
        void OnHeroDamaged(Player* pHero, Unit* pSource, uint32 damage);
        // Ankh vzkriseni: padly hrdina s pripravenym ankhem, ktery lezi aspon hodnotu trinketu (s).
        // true = ozivit hned na miste (cooldown bezi).
        bool UseAnkh(Player* pHero, uint32 deadMs);
        // Kazdou sekundu (Update): Cloak of Flames.
        void UpdateTrinket(Player* pHero, HdGame* pGame);
        // Vnitrni poskozeni z trinketu (odraz, blesk, ohen): bez dalsich ucinku trinketu.
        bool InProc();

        // ---- legendary (HERO_DEFENSE_ITEMS.md, cast 7) ---------------------------------------
        // Modifikatory schopnosti (poskozeni Thunder Clapu, cile Multi-Shotu, cooldown Pyroblastu a
        // Frost Novy, tikani Corruption) nastavuje Update se staty. Druha otocka Whirlwindu je v OnCast.
        // Hook HeroDefense_SpellDamage (prima skoda kouzlem): zkraceni cooldownu Whirlwindu a Aimed
        // Shot, vybuch kritickeho Pyroblastu, odraz Shadow Boltu.
        void OnSpellDamage(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit);
        // Ucinek pri zasahu nepritele kouzlem (hd_enemyAI::SpellHit): omraceni Thunder Clapem.
        HdHeroSpellEffect const* LegendaryHitEffect(Player* pPlayer, uint32 spellId);
        // % poskozeni navic pro nepritele (hd_enemyAI::DamageTaken): Hunter's Mark, Frost Nova.
        uint32 VulnPct(Creature* pEnemy);
        // Nepritel dostane smrtelnou ranu (auru jeste ma): kdo a co preskoci po smrti (Hunter's Mark,
        // Corruption). Carry po smrti (hd_enemyAI::JustDied) na nepratele kolem.
        void DeathCarry(Creature* pEnemy, std::vector<std::pair<ObjectGuid, uint32>>& out);
        void Carry(Creature* pDead, std::vector<std::pair<ObjectGuid, uint32>> const& carry, std::vector<Creature*> nearby);
    }
}

#endif
