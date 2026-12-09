/*
 * Hero Defense - knizky kouzel (HERO_DEFENSE_SPELLBOOKS.md).
 *
 * Hrdina zacne hru bez kouzla a prvni si vybere: startovni kouzlo jednoho ze dvou stromu talentu (karty
 * hned po vyberu rasy, OfferStart; nebo koren stromu v okne talentu). Dalsi kouzla a jejich vylepseni dostava za level (kazdy
 * novy level = vyber ze 3 karet ze vsech kategorii, Update), knizka (Tester) da vyber navic. Karta ma
 * vlastni raritu (stesti posouva sance nahoru). Vylepseni cisel jsou modifikatory kouzel WoW (SpellModifier,
 * vlastni bit spellFamilyFlags kazdeho kouzla), cile navic a vlastni ucinky dela server.
 * Stav plati jen po dobu jedne hry (Reset na zacatku a konci hry).
 *
 * Zpravy addonu (server -> klient, "HD<TAB>zprava"):
 *   K;pocet;kategorie                                         zacatek nabidky (0 jeden cil .. 3 obrana, 4 za level
 *                                                             a vyber startovniho kouzla, 5 vyber rasy stavby:
 *                                                             karta = rasa, OfferRace)
 *   KC;index;kouzlo;rarita;nove;rank;maxrank;jmeno;stitek;text   jedna karta (rarita 0 Common .. 4 Legendary,
 *                                                             nove 1 = nove kouzlo, radky textu oddeluje ^)
 *   KS                                                        nabidka je cela, ukazat
 *   KX                                                        nabidka zavrena (vybrano, zruseno)
 *   KP;pocet                                                  kolik vyberu zbyva (tlacitko "Nove kouzlo")
 *   KR;pocet;jde                                              prehozeni karet: kolik nabiti hrdina ma a zda
 *                                                             jde prehodit nabidku, ktera prave prisla (1 karty
 *                                                             kouzel, 0 vyber rasy nebo startovniho kouzla)
 * Klient -> server: "P;index" vyber karty, "K" poslat otevrenou nabidku znovu (reload UI), "R" prehodit
 * otevrenou nabidku karet kouzel (stoji nabiti).
 *
 * Prehozeni karet (changelog 120): hrdina zacina hru s HD_CARD_REROLLS_START nabitimi. Dalsi da zeton
 * prehozeni (ITEM_HD_REROLL_TOKEN, hero_defense_loot.sql): na Cernem trhu se koupi rovnou jako nabiti
 * (HdGame::MarketBuy), z nepritele padne jako item a v batohu se zmeni v nabiti (HdItems::Update).
 */

#ifndef HERO_DEFENSE_SPELLBOOK_H
#define HERO_DEFENSE_SPELLBOOK_H

#include "hd_defs.h"
#include "hd_hero_spells.h"

namespace HeroDefense
{
    // Knizky: 90210 + HdBookCategory (hero_defense_spellbooks.sql).
    static uint32 const ITEM_HD_BOOK_FIRST = 90210;
    // Zeton prehozeni karet (hero_defense_loot.sql): v batohu nezustava, da nabiti prehozeni.
    static uint32 const ITEM_HD_REROLL_TOKEN = 90201;
    // Prehozeni karet na zacatku hry.
    static uint32 const HD_CARD_REROLLS_START = 1;
    // Zeton na Cernem trhu: sance, ze ho obchodnik na vlnu nabidne (kus navic ke slotum nabidky), a cena
    // v goldech (nahodna, s vlnou neroste a stesti ji nesnizuje).
    static uint32 const HD_REROLL_MARKET_CHANCE_PCT = 25;
    static uint32 const HD_REROLL_MARKET_PRICE_GOLD[2] = { 10, 100 };
    // Zeton z nepritele: vaha mezi sloty dropu (HD_ITEM_KIND_WEIGHTS, bezny slot 10) = pada stejne casto
    // jako jeden druh itemu.
    static uint32 const HD_REROLL_DROP_WEIGHT = 10;
    // Karet v nabidce.
    static uint32 const HD_BOOK_CARDS = 3;
    // Kategorie nabidky "vyber rasy stavby" (po 0 az 3 knizky a 4 za level): karta na kazdou rasu.
    static uint32 const HD_CARDS_RACE = 5;
    // Nejvys kouzel (5 slotu listy kouzel), vcetne startovniho.
    static uint32 const HD_MAX_HERO_SPELLS = 5;
    // Nejvyssi rank kouzla (rank 1 = nove kouzlo, kazde vylepseni +1).
    static uint32 const HD_MAX_SPELL_RANK = 8;
    // Snizeni cooldownu, many a casu sesilani nejvys o tolik %.
    static uint32 const HD_MAX_REDUCTION_PCT = 75;
    // Cooldown ze vsech zdroju dohromady (karty, itemy, aura Rychle utoky) nejvys o tolik % (strop v jadru,
    // Player::ApplySpellMod, a v klientu benilla spell/mods.rs).
    static uint32 const HD_MAX_TOTAL_CD_REDUCTION_PCT = 80;
    // Sila kouzel (changelog 79): bod sily kouzel = +2,5 % (do 20. 11. 2026 3,5 %) zakladniho poskozeni kouzla Mage a Warlocka (zasah
    // i tik), at je casteri s holi jako Melee se zbrani (+8 % za bod DPS). Drive koeficient WoW podle doby
    // seslani s postihem ranku 1 (Shadow Bolt 0,14).
    static float const HD_SPELL_POWER_PCT_OF_BASE = 2.5f;   // 20. 11. 2026 z 3,5 (test: Warlock s holi a prstenem delal pulku vseho poskozeni)
    // Strop vylepseni Sila u kouzel, kde by vic nedavalo smysl (HdSpellbook::PowerCap):
    // Shield Wall -50 % poskozeni, se Silou +50 % nejvys -75 %; Rychle utoky -40 % cooldownu, se Silou
    // +100 % -80 % (vic strop cooldownu HD_MAX_TOTAL_CD_REDUCTION_PCT stejne nepusti).
    static uint32 const HD_SPELL_SHIELD_WALL = 871;
    static uint32 const HD_SHIELD_WALL_MAX_POWER_PCT = 50;
    static uint32 const HD_SPELL_QUICK_ATTACKS = 3045;
    static uint32 const HD_QUICK_ATTACKS_MAX_POWER_PCT = 100;
    // Zakladni vahy rarit (Common .. Legendary), stesti je posouva: vaha x (1 + stesti / 100) ^ stupen.
    static uint32 const HD_RARITY_WEIGHTS[HD_RARITIES] = { 50, 30, 14, 5, 1 };
    // Vaha karty: vylepseni kouzla, ktere hrdina ma, a nove kouzlo (x 10).
    static uint32 const HD_CARD_WEIGHT_UPGRADE = 12;
    static uint32 const HD_CARD_WEIGHT_NEW = 10;
    // Cile navic (kouzla na jeden cil): vzacne a silne vylepseni. Kazda karta (Uncommon az Legendary)
    // da jen +1, nejvys HD_MAX_EXTRA_TARGETS na kouzlo; pri losovani vylepseni karty ma vahu
    // HD_TARGETS_WEIGHT proti HD_OP_WEIGHT ostatnich (1,5x vetsi sance).
    static uint32 const HD_MAX_EXTRA_TARGETS = 3;
    static uint32 const HD_OP_WEIGHT = 2;
    static uint32 const HD_TARGETS_WEIGHT = 3;
    // Cile navic: nejdriv nepratele aspon tolik yd od uz zasazenych (shluk u cile vypadal jako dve
    // strely do jednoho), pak i blizsi.
    static float const HD_EXTRA_TARGET_SPREAD = 4.0f;

    namespace HdSpellbook
    {
        // Hook pouziti predmetu: knizka da jeden vyber navic. true = byla to knizka (vyrizeno).
        bool UseBook(Player* pPlayer, Item* pItem);
        // Kazdou sekundu ve hre (HdGame::SendHud): vylepseni na hraci, novy level = vyber karty ze
        // vsech kategorii. Nabidku sam ukaze jen mimo boj (fighting = vlna nebo boss).
        void Update(Player* pPlayer, bool fighting);
        // Vyber karty z otevrene nabidky (addon "P;index").
        void Pick(Player* pPlayer, uint32 index);
        // Otevrenou nabidku poslat znovu (addon "K": tlacitko "Nove kouzlo", reload UI).
        void Resend(Player* pPlayer);
        // Prehodit otevrenou nabidku karet kouzel (addon "R"): nove karty za jedno nabiti. Vyber rasy
        // a startovniho kouzla prehodit nejde.
        void Reroll(Player* pPlayer);
        // Nabiti prehozeni navic (zeton prehozeni) a kolik jich hrdina ma.
        void AddRerolls(Player* pPlayer, uint32 count);
        uint32 Rerolls(Player* pPlayer);
        // Vyber rasy stavby na kartach (zacatek hry, po portu do areny): karta na kazdou rasu se stylem
        // a stromem v bodech (HD_RACE_CARDS). Klik rasu nastavi (SetBuildRace) a jeji jednotky jsou hned
        // v liste jednotek. Bez "Vybrat pozdeji"; dokud hrac nevybere, plati dosavadni rasa a nabidky
        // kouzel cekaji. Zmenit rasu jde dal u Game mastera.
        void OfferRace(Player* pPlayer);
        // Vyber startovniho kouzla na kartach (zacatek hry, po vyberu rasy): karta na kazdy strom talentu
        // s jeho startovnim kouzlem. Klik nauci koren toho stromu (HdTalents::Learn) a ten da kouzlo
        // (GrantStart). "Vybrat pozdeji" nabidku jen zavre, vraci ji tlacitko "Nove kouzlo".
        void OfferStart(Player* pPlayer);
        // Startovni kouzlo z korene stromu talentu: hrdina ho dostane a ma ho na liste.
        void GrantStart(Player* pPlayer, uint32 spellId);
        // Hook seslani kouzla hracem (ne triggered): cile navic, podpora jednotek, leceni.
        void OnCast(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget);
        // Zacatek a konec hry: kouzla z knizek, vylepseni, nabidka i stesti z cheatu pryc.
        void Reset(Player* pPlayer);
        // Po prihlaseni je hrac novy objekt bez modifikatoru kouzel: znovu je nastavi (HdGame::Update).
        void EnsureApplied(Player* pPlayer);
        // Talenty kouzel se zmenily (HdTalents::Learn, Reset): modifikatory kouzel znovu.
        void Refresh(Player* pPlayer);
        // Dosah kouzla hrdiny v yd vcetne talentu (Sniper); 0 = kouzlo dosah nema.
        float SpellRange(Player* pPlayer, SpellInfo const* pSpell);
        // Je cil v dosahu kouzla hrdiny? Kouzlo zblizka (dosah zbrane) pocita jako jadro pri seslani
        // (Spell::CheckRange), vcetne modifikatoru dosahu (Quick Strike). Auto boj a druhy uder Quick Strike.
        bool InRange(Player* pPlayer, SpellInfo const* pSpell, Unit const* pTarget);

        // Stesti hrace (talenty + cheat Testera).
        uint32 Luck(Player* pPlayer);
        void CheatLuck(Player* pPlayer, uint32 add);

        // Vylepseni kouzla hrdiny v % (pro vlastni ucinky, ktere modifikatory kouzel neznaji).
        uint32 DamagePct(Player* pPlayer, uint32 spellId);
        uint32 PowerPct(Player* pPlayer, uint32 spellId);
        uint32 DurationPct(Player* pPlayer, uint32 spellId);
        uint32 RadiusPct(Player* pPlayer, uint32 spellId);
        // Soucet vylepseni kouzla z karet (HdUpgradeOp, Sila se stropem PowerCap), 0 = zadne (popisek kouzla).
        uint32 OpSum(Player* pPlayer, uint32 spellId, uint8 op);
        // Encyklopedie (hd_wiki.cpp): text Legendary karty kouzla ("" = kouzlo vlastni ucinek nema) a typ
        // poskozeni kouzla ("Fyzicke", "Magicke", "" = kouzlo nezranuje).
        std::string WikiLegend(HdBookSpell const& book);
        std::string WikiDamageType(uint32 spellId);
        // Legendary ucinek kouzla, ktery hrdina ma (jinak nullptr).
        HdHeroSpellEffect const* Legend(Player* pPlayer, uint32 spellId);
        // Hook jadra HeroDefense_HeroSpellCrit: kouzlo hrdiny (bit katalogu v rodine jeho class, i ucinek
        // LINKED jako Explosive Trap Effect) = zakladni sance HD_HERO_BASE_CRIT_PCT + Aspect of the Eagle.
        bool HeroSpellCrit(Unit const* pCaster, SpellInfo const* pSpell, float& chance);
        // Hook jadra HeroDefense_HeroCritBonusPct: s aurou Aspect of the Eagle silnejsi kriticky zasah
        // vsech schopnosti hrdiny o soucet karet Kriticke poskozeni toho kouzla (jinak 0).
        uint32 HeroCritBonusPct(Unit const* pCaster);
        // Hook jadra HeroDefense_SpellCoeff (Unit::SpellBonusWithCoeffs): poskozeni kouzel Mage
        // a Warlocka (primo i tik) sili kazdy bod sily kouzel o HD_SPELL_POWER_PCT_OF_BASE % zakladu efektu.
        bool SpellCoeff(SpellInfo const* pSpell, uint8 effIndex, uint8 damageType, float& coeff);
    }
}

#endif
