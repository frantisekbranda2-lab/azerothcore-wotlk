/*
 * Hero Defense - knizky kouzel. Popis v hd_spellbook.h a HERO_DEFENSE_SPELLBOOKS.md.
 */

#include "hd_compat.h"
#include "Chat.h"
#include "hd_spellbook.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_talent.h"
#include "hd_items.h"
#include "hd_shaman.h"

// hd_gossip.cpp: rasa stavby hrace (kouzla stavby jeho rasy).
uint8 GetBuildRace(Player* pPlayer);
void SetBuildRace(Player* pPlayer, uint8 race);

using namespace HeroDefense;

namespace
{
    // Kouzlo, ktere hrdina ma (startovni nebo z knizky), a soucet jeho vylepseni.
    struct Owned
    {
        uint32 spell = 0;
        uint8 rank = 1;
        uint32 sum[HD_OPS] = {};
        bool legend = false;
    };

    struct Card
    {
        uint32 spell = 0;
        bool isNew = false;
        HdRarity rarity = HD_RARITY_COMMON;
        uint8 op = HD_OPS;      // HD_OPS = Legendary ucinek misto vylepseni
        uint32 value = 0;
    };

    struct Hero
    {
        uint8 cls = 0;
        std::vector<Owned> spells;
        std::vector<Card> offer;
        uint8 offerCat = 0;
        // Vybery za level (HERO_DEFENSE_SPELLBOOKS.md): kolik karet hrdina jeste vybere (vcetne otevrene
        // nabidky), posledni videny level a zda uz server otevrenou nabidku sam ukazal.
        uint32 pending = 0;
        uint32 levelSeen = 0;
        bool shown = false;
        // Otevreny vyber rasy stavby (OfferRace): "P;index" je rasa, nabidky kouzel zatim cekaji.
        bool raceOffer = false;
        // Hrdina jeste nevybral startovni kouzlo (OfferStart): "P;index" je strom, nabidky za level cekaji.
        bool startOffer = false;
        // Nabiti prehozeni karet (Reroll): jedno na zacatku hry, dalsi ze zetonu prehozeni.
        uint32 rerolls = HD_CARD_REROLLS_START;
        uint32 cheatLuck = 0;
        // Modifikatory kouzel na objektu hrace appliedTo (po prihlaseni je hrac novy objekt).
        Player const* appliedTo = nullptr;
        std::vector<SpellModifier*> mods;
    };

    std::map<ObjectGuid, Hero> s_heroes;

    char const* const CATEGORY_NAMES[HD_BOOK_CATEGORIES] = { "utoku", "zkazy", "podpory", "obrany" };

    // Zprava addonu (hd_game_client.cpp, HdSendAddonTo).
    void Send(Player* pPlayer, std::string const& message)
    {
        HdSendAddonTo(pPlayer, message);
    }

    HdGame* GameOf(Player* pPlayer)
    {
        return HdGameNear(pPlayer);
    }

    HdBookSpell const* StartSpell(uint8 cls)
    {
        for (HdBookSpell const& s : HD_BOOK_SPELLS)
            if (s.cls == cls && s.start)
                return &s;
        return nullptr;
    }

    // Stav hrdiny; novy (nebo po zmene class) s kouzlem class z tvorby postavy, pokud ho hrac ma. Ve hre
    // ho nema (HdGame::ResetHero ho odebere): startovni kouzlo si vybira (OfferStart, GrantStart).
    Hero& HeroOf(Player* pPlayer)
    {
        Hero& hero = s_heroes[pPlayer->GetGUID()];
        if (hero.cls != pPlayer->getClass())
        {
            hero.cls = pPlayer->getClass();
            hero.spells.clear();
            hero.offer.clear();
            HdBookSpell const* start = StartSpell(hero.cls);
            if (start && pPlayer->HasSpell(start->spell))
            {
                Owned owned;
                owned.spell = start->spell;
                hero.spells.push_back(owned);
            }
        }
        return hero;
    }

    Hero* FindHero(Player* pPlayer)
    {
        auto itr = s_heroes.find(pPlayer->GetGUID());
        return itr != s_heroes.end() && itr->second.cls == pPlayer->getClass() ? &itr->second : nullptr;
    }

    Owned* FindOwned(Hero& hero, uint32 spell)
    {
        for (Owned& o : hero.spells)
            if (o.spell == spell)
                return &o;
        return nullptr;
    }

    std::string Seconds(uint32 ms)
    {
        char buf[16];
        if (ms % 1000)
            snprintf(buf, sizeof(buf), "%.1f s", ms / 1000.0f);
        else
            snprintf(buf, sizeof(buf), "%u s", ms / 1000);
        return buf;
    }

    // Popis vlastniho ucinku (Legendary karta).
    std::string EffectText(HdHeroSpellEffect const& e)
    {
        std::string const a = std::to_string(e.a), b = std::to_string(e.b);
        switch (e.kind)
        {
            case HD_HE_SLOW:        return "Zpomali cil o " + a + " % na " + Seconds(e.b);
            case HD_HE_VULN:        return "Cil dostava o " + a + " % vic poskozeni " + Seconds(e.b);
            case HD_HE_WEAKEN:      return "Cil dava o " + a + " % mene poskozeni " + Seconds(e.b);
            case HD_HE_ROOT:        return "Zmrazi cil na " + Seconds(e.a);
            case HD_HE_STUN:        return "Omraci cil na " + Seconds(e.a);
            case HD_HE_BURN:        return "Zapali cil: " + a + " % poskozeni za " + Seconds(e.b);
            case HD_HE_SPREAD:      return "Tve DoTy preskoci na " + b + " nepratele do " + a + " yd";
            case HD_HE_KNOCK:       return "Odhodi cil o " + a + " yd";
            case HD_HE_TAUNT:       return "Nepratele utoci na tebe " + Seconds(e.a);
            case HD_HE_UNITS_DMG:   return "Jednotky davaji o " + a + " % vic poskozeni " + Seconds(e.b);
            case HD_HE_UNITS_ARMOR: return "Jednotky dostavaji o " + a + " % mene poskozeni " + Seconds(e.b);
            case HD_HE_UNITS_HEAL:  return "Vyleci jednotky o " + a + " % zivota";
            case HD_HE_HEAL:        return "Vyleci te o " + a + " % zivota";
            case HD_HE_RESET_CD:    return "Obnovi cooldown vsech tvych ostatnich schopnosti";
            case HD_HE_KEEP_STING:  return "Serpent Sting na cili zustane (jed pusobi dal)";
            case HD_HE_ATTACK_SLOW: return "Cil utoci o " + a + " % pomaleji " + Seconds(e.b);
            case HD_HE_SHAMAN:      return HdShaman::LegendText(e.a);
            default:                return "";
        }
    }

    std::string OpText(uint8 op, uint32 value)
    {
        std::string text = HD_OP_TEXTS[op];
        size_t const at = text.find("%v");
        if (at != std::string::npos)
            text.replace(at, 2, std::to_string(value));
        return text;
    }

    // Rarita podle vah a stesti: vaha x (1 + stesti / 100) ^ stupen.
    HdRarity RollRarity(uint32 luck)
    {
        double weights[HD_RARITIES];
        double total = 0.0;
        for (uint32 r = 0; r < HD_RARITIES; ++r)
        {
            weights[r] = HD_RARITY_WEIGHTS[r] * std::pow(1.0 + luck / 100.0, double(r));
            total += weights[r];
        }
        double pick = rand_norm() * total;
        for (uint32 r = 0; r < HD_RARITIES; ++r)
        {
            if (pick < weights[r])
                return HdRarity(r);
            pick -= weights[r];
        }
        return HD_RARITY_COMMON;
    }

    // Strop vylepseni Sila kouzla (HD_SHIELD_WALL_MAX_POWER_PCT, HD_QUICK_ATTACKS_MAX_POWER_PCT), jinak bez.
    uint32 PowerCap(uint32 spellId)
    {
        switch (spellId)
        {
            case HD_SPELL_SHIELD_WALL:   return HD_SHIELD_WALL_MAX_POWER_PCT;
            case HD_SPELL_QUICK_ATTACKS: return HD_QUICK_ATTACKS_MAX_POWER_PCT;
            default:
                // Shaman: totemy, Bloodlust a sance Windfury Weapon (hd_shaman.h).
                if (uint32 const cap = HdShaman::PowerCap(spellId))
                    return cap;
                return std::numeric_limits<uint32>::max();
        }
    }

    bool OpCapped(Owned const* owned, uint8 op)
    {
        if (!owned)
            return false;
        switch (op)
        {
            case HD_OP_POWER:
                return owned->sum[op] >= PowerCap(owned->spell);
            case HD_OP_CD:
            case HD_OP_COST:
            case HD_OP_CAST:
                return owned->sum[op] >= HD_MAX_REDUCTION_PCT;
            case HD_OP_TARGETS:
                return owned->sum[op] >= HD_MAX_EXTRA_TARGETS;
            default:
                return false;
        }
    }

    // Vylepseni karty: Legendary ucinek, jinak nahodne vylepseni s hodnotou pro raritu (kdyz zadne,
    // rarita o stupen niz).
    bool RollUpgrade(HdBookSpell const& book, Owned const* owned, Card& card)
    {
        if (card.rarity == HD_RARITY_LEGENDARY && book.legend.kind != HD_HE_NONE && !(owned && owned->legend))
        {
            card.op = HD_OPS;
            return true;
        }
        for (int r = card.rarity; r >= 0; --r)
        {
            // Vazene: cile navic maji vetsi vahu (HD_TARGETS_WEIGHT).
            std::vector<uint8> ops;
            uint32 total = 0;
            for (uint8 op = 0; op < HD_OPS; ++op)
                if ((book.ops & (1 << op)) && HD_OP_VALUES[op][r] && !OpCapped(owned, op))
                {
                    ops.push_back(op);
                    total += op == HD_OP_TARGETS ? HD_TARGETS_WEIGHT : HD_OP_WEIGHT;
                }
            if (ops.empty())
                continue;
            card.rarity = HdRarity(r);
            uint32 pick = urand(0, total - 1);
            card.op = ops.back();
            for (uint8 op : ops)
            {
                uint32 const weight = op == HD_OP_TARGETS ? HD_TARGETS_WEIGHT : HD_OP_WEIGHT;
                if (pick < weight)
                {
                    card.op = op;
                    break;
                }
                pick -= weight;
            }
            card.value = HD_OP_VALUES[card.op][r];
            return true;
        }
        return false;
    }

    // Nabidka za level: vsechny kategorie dohromady (cat = HD_BOOK_CATEGORIES).
    std::vector<Card> RollOffer(Player* pPlayer, Hero& hero, uint8 cat)
    {
        bool const allCategories = cat >= HD_BOOK_CATEGORIES;
        struct Candidate { HdBookSpell const* book; Owned* owned; uint32 weight; };
        auto collect = [&](bool anyCategory)
        {
            std::vector<Candidate> list;
            for (HdBookSpell const& book : HD_BOOK_SPELLS)
            {
                if (book.cls != hero.cls || (!anyCategory && !allCategories && book.cat != cat))
                    continue;
                Owned* owned = FindOwned(hero, book.spell);
                // Kouzlo, na ktere ma hrdina nauceny talent, nabizeji karty casteji (nove i vylepseni).
                uint32 const talent = HdTalents::Wants(pPlayer->GetGUID(), book.spell) ? HD_TALENT_CARD_WEIGHT_MULT : 1;
                if (owned)
                {
                    if (owned->rank < HD_MAX_SPELL_RANK)
                        list.push_back({ &book, owned, HD_CARD_WEIGHT_UPGRADE * talent });
                }
                else if ((!anyCategory || allCategories) && hero.spells.size() < HD_MAX_HERO_SPELLS)
                    list.push_back({ &book, nullptr, HD_CARD_WEIGHT_NEW * talent });
            }
            return list;
        };
        std::vector<Candidate> pool = collect(false);
        // Z kategorie knizky neni co nabidnout: vylepseni kouzel z ostatnich kategorii.
        if (pool.empty())
            pool = collect(true);

        uint32 const luck = HdSpellbook::Luck(pPlayer);
        std::vector<Card> cards;
        while (cards.size() < HD_BOOK_CARDS && !pool.empty())
        {
            uint32 total = 0;
            for (Candidate const& c : pool)
                total += c.weight;
            uint32 pick = urand(0, total - 1);
            size_t index = pool.size() - 1;
            for (size_t i = 0; i < pool.size(); ++i)
            {
                if (pick < pool[i].weight)
                {
                    index = i;
                    break;
                }
                pick -= pool[i].weight;
            }
            Candidate const chosen = pool[index];
            pool.erase(pool.begin() + index);

            Card card;
            card.spell = chosen.book->spell;
            card.isNew = !chosen.owned;
            card.rarity = RollRarity(luck);
            if (RollUpgrade(*chosen.book, chosen.owned, card))
                cards.push_back(card);
        }
        return cards;
    }

    // Typ poskozeni kouzla pro kartu noveho kouzla (HERO_DEFENSE_BALANCE.md): "^Magicke poskozeni",
    // "^Fyzicke poskozeni", "" kdyz kouzlo nezranuje (stit, buff, leceni).
    std::string DamageTypeLine(uint32 spellId)
    {
        SpellInfo const* spell = sSpellMgr->GetSpellInfo(spellId);
        if (!spell)
            return "";
        bool damages = false;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
        {
            uint32 const effect = spell->Effects[i].Effect;
            uint32 const aura = spell->Effects[i].ApplyAuraName;
            if (effect == SPELL_EFFECT_SCHOOL_DAMAGE || effect == SPELL_EFFECT_WEAPON_DAMAGE
                || effect == SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL || effect == SPELL_EFFECT_NORMALIZED_WEAPON_DMG
                || effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE || effect == SPELL_EFFECT_HEALTH_LEECH
                || ((effect == SPELL_EFFECT_APPLY_AURA || effect == SPELL_EFFECT_PERSISTENT_AREA_AURA)
                    && (aura == SPELL_AURA_PERIODIC_DAMAGE || aura == SPELL_AURA_PERIODIC_LEECH)))
                damages = true;
        }
        if (!damages)
            return "";
        return (spell->GetSchoolMask() & SPELL_SCHOOL_MASK_NORMAL) ? "^Fyzicke poskozeni" : "^Magicke poskozeni";
    }

    // Text karty (">>" klient kresli jako sipku). Vylepseni ukazuje soucet pred a po.
    std::string CardText(HdBookSpell const& book, Owned const* owned, Card const& card)
    {
        if (card.op == HD_OPS)
            return "Legendarni: " + EffectText(book.legend);
        // Cile navic: vzacne vylepseni, radek s "!" klient kresli oranzovo-zlate (cards.rs).
        if (card.isNew)
            return (card.op == HD_OP_TARGETS ? "!Bonus: " : "Bonus: ") + OpText(card.op, card.value) + DamageTypeLine(book.spell);
        uint32 const before = owned ? owned->sum[card.op] : 0;
        if (card.op == HD_OP_TARGETS)
            return "!Cile " + std::to_string(1 + before) + " >> " + std::to_string(1 + before + card.value);
        if (!before)
            return OpText(card.op, card.value);
        // "Poskozeni +15 % >> +40 %": text vylepseni je "Nazev +%v %", nazev jen jednou.
        std::string const full = OpText(card.op, before + card.value);
        std::string const head = OpText(card.op, before);
        size_t const space = std::string(HD_OP_TEXTS[card.op]).rfind(' ', std::string(HD_OP_TEXTS[card.op]).find("%v"));
        return head + " >> " + full.substr(space + 1);
    }

    // Kolik vyberu hrdinovi zbyva (addon: tlacitko "Nove kouzlo", KP;pocet). Nevybrane startovni kouzlo
    // se pocita taky, at tlacitko sviti.
    void SendPending(Player* pPlayer, Hero const& hero)
    {
        Send(pPlayer, "KP;" + std::to_string(hero.pending + (hero.startOffer ? 1 : 0)));
    }

    // Prehozeni karet (addon: tlacitko pod kartami, KR;pocet;jde). can = nabidku, ktera prave prisla nebo
    // je otevrena, jde prehodit (karty kouzel, ne vyber rasy a startovniho kouzla).
    void SendRerolls(Player* pPlayer, bool can)
    {
        Hero const* hero = FindHero(pPlayer);
        Send(pPlayer, "KR;" + std::to_string(hero ? hero->rerolls : 0) + ";" + (can ? "1" : "0"));
    }

    // Vyber startovniho kouzla: karta na kazdy strom talentu (koren stromu, HdTalents::Roots). Kategorie 4
    // (jako nabidka za level): klient ukaze i "Vybrat pozdeji".
    void SendStartOffer(Player* pPlayer)
    {
        std::vector<HdTalents::Root> const roots = HdTalents::Roots(pPlayer);
        Send(pPlayer, "K;" + std::to_string(roots.size()) + ";" + std::to_string(uint32(HD_BOOK_CATEGORIES)));
        for (size_t i = 0; i < roots.size(); ++i)
        {
            HdBookSpell const* book = HdFindBookSpell(roots[i].spell);
            Send(pPlayer, "KC;" + std::to_string(i) + ";" + std::to_string(roots[i].spell) + ";"
                + std::to_string(uint32(HD_RARITY_COMMON)) + ";1;0;" + std::to_string(HD_MAX_SPELL_RANK) + ";"
                + (book ? book->name : "?") + ";Strom " + roots[i].treeName
                + ";Startovni kouzlo^Talenty stromu " + roots[i].treeName + " na nem stavi"
                // Shaman, Restoration: upozorneni, ze strom neni pro solo hru.
                + (*HdShaman::RootNote(roots[i].spell) ? std::string("^!") + HdShaman::RootNote(roots[i].spell) : std::string()));
        }
        SendRerolls(pPlayer, false);
        Send(pPlayer, "KS");
    }

    void SendOffer(Player* pPlayer, Hero& hero)
    {
        hero.shown = true;
        Send(pPlayer, "K;" + std::to_string(hero.offer.size()) + ";" + std::to_string(hero.offerCat));
        for (size_t i = 0; i < hero.offer.size(); ++i)
        {
            Card const& card = hero.offer[i];
            HdBookSpell const* book = HdFindBookSpell(card.spell);
            if (!book)
                continue;
            Owned const* owned = FindOwned(hero, card.spell);
            uint32 const rank = owned ? owned->rank : 0;
            std::string const tag = card.isNew ? "Nove kouzlo"
                : "Rank " + std::to_string(rank) + " >> " + std::to_string(rank + 1);
            Send(pPlayer, "KC;" + std::to_string(i) + ";" + std::to_string(card.spell) + ";" + std::to_string(card.rarity) + ";" +
                (card.isNew ? "1" : "0") + ";" + std::to_string(rank) + ";" + std::to_string(HD_MAX_SPELL_RANK) + ";" +
                book->name + ";" + tag + ";" + CardText(*book, owned, card));
        }
        Send(pPlayer, "KR;" + std::to_string(hero.rerolls) + ";1");
        Send(pPlayer, "KS");
    }

    // Vyber rasy stavby: karta na kazdou rasu. Kouzlo karty je kouzlo stavby jedne linie rasy (klient
    // z nej vezme obrazek), stitek styl rasy a text strom v bodech (HD_RACE_CARDS).
    void SendRaceOffer(Player* pPlayer)
    {
        uint8 const current = GetBuildRace(pPlayer);
        Send(pPlayer, "K;" + std::to_string(uint32(HD_RACE_COUNT)) + ";" + std::to_string(HD_CARDS_RACE));
        for (uint8 race = 0; race < HD_RACE_COUNT; ++race)
        {
            HdRaceCard const& card = HD_RACE_CARDS[race];
            uint32 const spell = HD_LINES[race * HD_LINES_PER_RACE + card.iconLine].spell;
            std::string const tag = std::string(card.tag) + (race == current ? " (tvoje rasa)" : "");
            Send(pPlayer, "KC;" + std::to_string(uint32(race)) + ";" + std::to_string(spell) + ";"
                + std::to_string(uint32(card.rarity)) + ";0;0;0;" + HD_RACE_NAMES[race] + ";" + tag + ";" + card.text);
        }
        SendRerolls(pPlayer, false);
        Send(pPlayer, "KS");
    }

    // Kouzlo, ktere samo zasahuje vic cilu retezem (Multi-Shot): cile navic mu pridava jadro
    // (SPELLMOD_JUMP_TARGETS), ne dalsi seslani v OnCast.
    bool IsChainSpell(uint32 spellId)
    {
        SpellInfo const* entry = sSpellMgr->GetSpellInfo(spellId);
        if (!entry)
            return false;
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            if (entry->Effects[i].Effect && entry->Effects[i].ChainTarget > 1)
                return true;
        return false;
    }

    // Modifikator, ktery je opravdu v seznamu hrace (po prihlaseni ma hrac novy objekt bez nich). Hleda se
    // presne tento ukazatel: Player::GetSpellMod vraci prvni modifikator se stejnym op a kouzlem, a to muze
    // byt modifikator aury tehoz kouzla (Rychle utoky 3045 maji auru se SPELLMOD_COOLDOWN). Zamena hlasila
    // "chybi" a EnsureApplied pak kazdou sekundu pridal celou sadu znovu (changelog 86).
    bool ModIsOn(Player* pPlayer, SpellModifier* mod)
    {
        return HdHasSpellMod(pPlayer, mod);
    }

    void Unapply(Player* pPlayer, Hero& hero)
    {
        if (hero.appliedTo == pPlayer)
            for (SpellModifier* mod : hero.mods)
                if (ModIsOn(pPlayer, mod))
                    pPlayer->AddSpellMod(mod, false);   // smaze ho
        hero.mods.clear();
        hero.appliedTo = nullptr;
    }

    // Vylepseni kouzel jako modifikatory kouzel WoW: kazde kouzlo ma vlastni bit spellFamilyFlags.
    void Apply(Player* pPlayer, Hero& hero)
    {
        Unapply(pPlayer, hero);
        // Vsechna kouzla class, i ta, ktera hrdina nema: talent plati i pro kouzlo, ktere za hrdinu sesle
        // jiny talent (Pyroclasm: Immolate). Kouzlo bez karet a talentu zadny modifikator nedostane.
        static Owned const none;
        for (HdBookSpell const& entry : HD_BOOK_SPELLS)
        {
            if (entry.cls != hero.cls)
                continue;
            HdBookSpell const* book = &entry;
            Owned const* found = FindOwned(hero, entry.spell);
            Owned const& owned = found ? *found : none;
            uint32 const spell = entry.spell;
            uint64 const mask = uint64(1) << book->familyBit;
            auto add = [&](SpellModOp op, SpellModType type, int32 value)
            {
                if (!value)
                    return;
                SpellModifier* mod = HdNewSpellMod(op, type, value, spell, mask);
                pPlayer->AddSpellMod(mod, true);
                hero.mods.push_back(mod);
            };
            auto reduction = [&](uint8 op) { return -int32(std::min(owned.sum[op], HD_MAX_REDUCTION_PCT)); };
            // Talenty kouzel (hd_talent.h, HD_TE_SPELL_*) jdou stejnou cestou jako karty: poskozeni se scita
            // s kartami, dosah a cooldown v sekundach jsou pevne hodnoty (FLAT), cile navic retezoveho
            // kouzla (Multi-Shot) pridava jadro (SPELLMOD_JUMP_TARGETS), ostatnim je sesle OnCast.
            ObjectGuid const guid = pPlayer->GetGUID();
            // + talent Elemental fury Shamana (soky: poskozeni a delsi zpomaleni, HD_TE_SHOCK_MASTERY).
            uint32 const shock = HdTalents::SpellValue(guid, HD_TE_SHOCK_MASTERY, spell);
            uint32 const talentDmg = HdTalents::SpellValue(guid, HD_TE_SPELL_DMG, spell) + shock;
            add(SPELLMOD_DAMAGE, SPELLMOD_PCT, int32(owned.sum[HD_OP_DMG] + talentDmg));
            add(SPELLMOD_DOT, SPELLMOD_PCT, int32(owned.sum[HD_OP_DMG] + talentDmg
                + HdTalents::SpellValue(guid, HD_TE_SPELL_DOT, spell)));
            // Dosah: talent (Sniper) a delsi dosah uderu Quick Strike (u kouzla zblizka se pricita k dosahu
            // zbrane, v jadre i v klientovi).
            add(SPELLMOD_RANGE, SPELLMOD_FLAT, int32(HdTalents::SpellValue(guid, HD_TE_SPELL_RANGE, spell))
                + (spell == HD_SPELL_QUICK_STRIKE ? int32(HD_SHAMAN_QUICK_REACH_YD) : 0));
            add(SPELLMOD_COOLDOWN, SPELLMOD_FLAT, -int32(HdTalents::SpellValue(guid, HD_TE_SPELL_CD, spell) * IN_MILLISECONDS));
            if (IsChainSpell(spell))
                add(SPELLMOD_JUMP_TARGETS, SPELLMOD_FLAT, int32(HdTalents::SpellValue(guid, HD_TE_SPELL_TARGETS, spell)));
            // Sila: karty + talenty (Fel armor, Amplify curse), se stropem jako u karet.
            add(SPELLMOD_ALL_EFFECTS, SPELLMOD_PCT, int32(std::min(owned.sum[HD_OP_POWER]
                + HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_POWER_PCT, spell), PowerCap(spell))));
            add(SPELLMOD_COOLDOWN, SPELLMOD_PCT, reduction(HD_OP_CD));
            add(SPELLMOD_COST, SPELLMOD_PCT, reduction(HD_OP_COST));
            add(SPELLMOD_CASTING_TIME, SPELLMOD_PCT, reduction(HD_OP_CAST));
            add(SPELLMOD_DURATION, SPELLMOD_PCT, int32(owned.sum[HD_OP_DUR]
                + HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_DUR, spell) + (shock * 5 + 2) / 3));
            add(SPELLMOD_RADIUS, SPELLMOD_PCT, int32(owned.sum[HD_OP_RADIUS]
                + HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_RADIUS, spell)));
            add(SPELLMOD_CRITICAL_CHANCE, SPELLMOD_FLAT, int32(owned.sum[HD_OP_CRIT]
                + HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_CRIT, spell)));
            // Kriticke poskozeni (Aspect of the Eagle) neni modifikator kouzla: plati pro vsechny schopnosti,
            // dokud aura trva (HeroCritBonusPct).
        }
        hero.appliedTo = pPlayer;
    }

    // Nove kouzlo na prvni volne tlacitko hlavni listy. Klient bere tlacitka ze serveru
    // (SMSG_ACTION_BUTTONS) jen pri vstupu do sveta, proto ho tam da addon (KB;cislo, Spellbook.lua:
    // PickupSpell a PlaceAction, server tlacitko ulozi z CMSG_SET_ACTION_BUTTON). Cislo, ne jmeno:
    // jmeno ze Spell.dbc 3.3.5a je jmeno nosice (Epidemic je Death Coil), kniha v klientu ukazuje
    // jmeno hry a addon kouzlo podle jmena nenasel (backlog 16).
    void PutOnActionBar(Player* pPlayer, uint32 spellId)
    {
        Player* pMaster = pPlayer->GetSession()->GetPlayer();
        if (pMaster)
            for (auto const& b : HdActionButtons(pMaster))
                if (b.second.uState != ACTIONBUTTON_DELETED && b.second.GetType() == ACTION_BUTTON_SPELL && b.second.GetAction() == spellId)
                    return;
        if (sSpellMgr->GetSpellInfo(spellId))
            Send(pPlayer, "KB;" + std::to_string(spellId));
    }

    void ApplyCard(Player* pPlayer, Hero& hero, Card const& card)
    {
        Owned* owned = FindOwned(hero, card.spell);
        if (!owned)
        {
            Owned fresh;
            fresh.spell = card.spell;
            hero.spells.push_back(fresh);
            owned = &hero.spells.back();
            if (!pPlayer->HasSpell(card.spell))
                pPlayer->learnSpell(card.spell);
            PutOnActionBar(pPlayer, card.spell);
        }
        else
            ++owned->rank;
        if (card.op == HD_OPS)
            owned->legend = true;
        else
            owned->sum[card.op] += card.value;
        Apply(pPlayer, hero);
    }

    // Soucet vylepseni kouzla z karet a z talentu kouzel (poskozeni, cile navic, sila, krit, trvani, plocha).
    uint32 Sum(Player* pPlayer, uint32 spellId, uint8 op)
    {
        Hero* hero = FindHero(pPlayer);
        Owned* owned = hero ? FindOwned(*hero, spellId) : nullptr;
        // Talenty plati i pro kouzlo, ktere hrdina nema (Twin curse: druha kletba, Pyroclasm: Immolate).
        uint32 sum = owned ? owned->sum[op] : 0;
        // + Elemental fury (Shaman, HD_TE_SHOCK_MASTERY): soky + hodnota % poskozeni a zpomaleni o hodnota / 20 s
        // delsi (zaklad 3 s: 10 / 20 / 30 = +0,5 / 1 / 1,5 s, tedy hodnota x 5 / 3 % trvani).
        if (op == HD_OP_DMG)
            sum += HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_DMG, spellId)
                + HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SHOCK_MASTERY, spellId);
        else if (op == HD_OP_TARGETS)
            sum += HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_TARGETS, spellId);
        else if (op == HD_OP_POWER)
            sum += HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_POWER_PCT, spellId);
        else if (op == HD_OP_CRIT)
            sum += HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_CRIT, spellId);
        else if (op == HD_OP_DUR)
            sum += HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_DUR, spellId)
                + (HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SHOCK_MASTERY, spellId) * 5 + 2) / 3;
        else if (op == HD_OP_RADIUS)
            sum += HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_RADIUS, spellId);
        return sum;
    }
}

bool HdSpellbook::UseBook(Player* pPlayer, Item* pItem)
{
    uint32 const entry = pItem->GetEntry();
    if (entry < ITEM_HD_BOOK_FIRST || entry >= ITEM_HD_BOOK_FIRST + HD_BOOK_CATEGORIES)
        return false;

    HdGame* pGame = GameOf(pPlayer);
    if (!pGame || !pGame->IsRunning() || !pGame->IsJoined(pPlayer->GetGUID()))
    {
        HdNotice(pPlayer, "Knizku pouzij ve hre.", 'X');
        return true;
    }
    // Kouzla jsou za level, knizka (Tester, starsi zasoby) da jeden vyber navic ze vsech kategorii.
    Hero& hero = HeroOf(pPlayer);
    uint32 count = 1;
    pPlayer->DestroyItemCount(pItem, count, true);
    ++hero.pending;
    SendPending(pPlayer, hero);
    Update(pPlayer, false);
    return true;
}

void HdSpellbook::Update(Player* pPlayer, bool fighting)
{
    Hero& hero = HeroOf(pPlayer);
    EnsureApplied(pPlayer);
    HdTalents::Update(pPlayer);     // talenty s casem (Ice age)
    // Novy level = jeden vyber (i vic levelu najednou, cheat Testera).
    uint32 const level = pPlayer->GetLevel();
    if (!hero.levelSeen || level < hero.levelSeen)
        hero.levelSeen = level;
    if (level > hero.levelSeen)
    {
        hero.pending += level - hero.levelSeen;
        hero.levelSeen = level;
        SendPending(pPlayer, hero);
    }
    if (hero.pending && hero.offer.empty())
    {
        hero.offer = RollOffer(pPlayer, hero, HD_BOOK_CATEGORIES);
        hero.offerCat = HD_BOOK_CATEGORIES;
        hero.shown = false;
        if (hero.offer.empty())
        {
            // Vsechno je na maximu: vybery propadnou.
            hero.pending = 0;
            SendPending(pPlayer, hero);
            return;
        }
    }
    // Sama se nabidka ukaze jen mimo boj (vlna, boss): okno uprostred obrazovky by prekazelo.
    // Behem boje sviti tlacitko "Nove kouzlo" a nabidka se ukaze po vlne nebo na kliknuti.
    // Dokud je otevreny vyber rasy, nabidka kouzel ceka (jedno okno karet).
    if (!hero.offer.empty() && !hero.shown && !fighting && !hero.raceOffer && !hero.startOffer)
        SendOffer(pPlayer, hero);
}

void HdSpellbook::Pick(Player* pPlayer, uint32 index)
{
    Hero* hero = FindHero(pPlayer);
    // Vyber rasy stavby (OfferRace): index karty = rasa. Potom pripadna cekajici nabidka kouzel.
    if (hero && hero->raceOffer)
    {
        hero->raceOffer = false;
        Send(pPlayer, "KX");
        if (index < HD_RACE_COUNT)
            SetBuildRace(pPlayer, uint8(index));
        if (hero->startOffer)
            SendStartOffer(pPlayer);
        else if (!hero->offer.empty())
            SendOffer(pPlayer, *hero);
        return;
    }
    // Vyber startovniho kouzla (OfferStart): index karty = strom. Koren stromu ho da (GrantStart, ten
    // nabidku ukonci); kdyz to nejde (uz ma koren), nabidka konci taky.
    if (hero && hero->startOffer)
    {
        std::vector<HdTalents::Root> const roots = HdTalents::Roots(pPlayer);
        Send(pPlayer, "KX");
        if (index < roots.size())
            if (char const* error = HdTalents::Learn(pPlayer, roots[index].id))
                HdNotice(pPlayer, error, 'X');
        HdTalents::SendState(pPlayer);
        // HdTalents::Learn mohl stav hrdiny zmenit (GrantStart): znovu ho najit.
        hero = FindHero(pPlayer);
        if (hero)
        {
            hero->startOffer = !HdTalents::HasRoot(pPlayer);
            SendPending(pPlayer, *hero);
            if (!hero->startOffer && !hero->offer.empty())
                SendOffer(pPlayer, *hero);
        }
        return;
    }
    if (!hero || index >= hero->offer.size())
    {
        Send(pPlayer, "KX");
        return;
    }
    Card const card = hero->offer[index];
    hero->offer.clear();
    if (hero->pending)
        --hero->pending;

    ApplyCard(pPlayer, *hero, card);
    Send(pPlayer, "KX");
    SendPending(pPlayer, *hero);

    static char const* const RARITY_NAMES[HD_RARITIES] = { "Common", "Uncommon", "Rare", "Epic", "Legendary" };
    if (HdBookSpell const* book = HdFindBookSpell(card.spell))
    {
        Owned const* owned = FindOwned(*hero, card.spell);
        std::string text = std::string(card.isNew ? "Nove kouzlo: " : "Vylepseni: ") + book->name + " (" + RARITY_NAMES[card.rarity] + ")";
        text += card.op == HD_OPS ? ", " + EffectText(book->legend) : ", " + OpText(card.op, card.value);
        if (owned && !card.isNew)
            text += ", rank " + std::to_string(owned->rank);
        HdSysText(pPlayer, text.c_str());
    }
    // Dalsi vyber (vic levelu najednou) hned, i v boji: hrac prave vybira.
    if (hero->pending)
    {
        Update(pPlayer, false);
        if (!hero->offer.empty() && !hero->shown)
            SendOffer(pPlayer, *hero);
    }
}

void HdSpellbook::Resend(Player* pPlayer)
{
    Hero* hero = FindHero(pPlayer);
    if (!hero)
        return;
    SendPending(pPlayer, *hero);
    if (hero->raceOffer)
        SendRaceOffer(pPlayer);
    else if (hero->startOffer)
        SendStartOffer(pPlayer);
    else if (!hero->offer.empty())
        SendOffer(pPlayer, *hero);
}

void HdSpellbook::Reroll(Player* pPlayer)
{
    Hero* hero = FindHero(pPlayer);
    // Kdyz prehodit nejde, klient dostane otevrenou nabidku znovu (po kliknuti na ni ceka) nebo zavreni.
    auto refuse = [&](char const* text)
    {
        HdNotice(pPlayer, text, 'X');
        if (hero && (hero->raceOffer || hero->startOffer || !hero->offer.empty()))
            Resend(pPlayer);
        else
            Send(pPlayer, "KX");
    };
    if (!hero || hero->raceOffer || hero->startOffer || hero->offer.empty())
        return refuse("Prehodit jde jen otevrenou nabidku karet kouzel.");
    if (!hero->rerolls)
        return refuse("Nemas zadne prehozeni karet. Zeton prehozeni koupis na Cernem trhu nebo padne z nepratel.");
    // Nove karty, jine nez ty na stole (par pokusu: nahoda muze vratit totez).
    auto same = [](std::vector<Card> const& a, std::vector<Card> const& b)
    {
        if (a.size() != b.size())
            return false;
        for (size_t i = 0; i < a.size(); ++i)
            if (a[i].spell != b[i].spell || a[i].op != b[i].op || a[i].value != b[i].value || a[i].rarity != b[i].rarity)
                return false;
        return true;
    };
    std::vector<Card> fresh;
    for (uint32 attempt = 0; attempt < 8; ++attempt)
    {
        fresh = RollOffer(pPlayer, *hero, hero->offerCat);
        if (!fresh.empty() && !same(fresh, hero->offer))
            break;
        fresh.clear();
    }
    if (fresh.empty())
    {
        // Jine karty uz nejsou (vsechno ostatni je na maximu): nabiti zustava.
        return refuse("Jine karty uz v nabidce byt nemuzou.");
    }
    --hero->rerolls;
    hero->offer = fresh;
    HdSysMsg(pPlayer, "Karty prehozeny. Zbyva prehozeni: %u.", hero->rerolls);
    SendOffer(pPlayer, *hero);
}

void HdSpellbook::AddRerolls(Player* pPlayer, uint32 count)
{
    if (!pPlayer || !count)
        return;
    Hero& hero = HeroOf(pPlayer);
    hero.rerolls += count;
    HdSysMsg(pPlayer, "|cffff2020Zeton prehozeni:|r +%u prehozeni karet pri vyberu kouzla (mas %u).", count, hero.rerolls);
    // Otevrene karty kouzel: addon tlacitko prekresli s novym poctem.
    SendRerolls(pPlayer, !hero.raceOffer && !hero.startOffer && !hero.offer.empty());
}

uint32 HdSpellbook::Rerolls(Player* pPlayer)
{
    Hero const* hero = pPlayer ? FindHero(pPlayer) : nullptr;
    return hero ? hero->rerolls : 0;
}

void HdSpellbook::OfferRace(Player* pPlayer)
{
    Hero& hero = HeroOf(pPlayer);
    hero.raceOffer = true;
    SendRaceOffer(pPlayer);
}

void HdSpellbook::OfferStart(Player* pPlayer)
{
    Hero& hero = HeroOf(pPlayer);
    if (HdTalents::HasRoot(pPlayer) || HdTalents::Roots(pPlayer).empty())
        return;
    hero.startOffer = true;
    SendPending(pPlayer, hero);
    // Dokud je otevreny vyber rasy, ceka (jedno okno karet): ukaze se po nem (Pick).
    if (!hero.raceOffer)
        SendStartOffer(pPlayer);
}

void HdSpellbook::GrantStart(Player* pPlayer, uint32 spellId)
{
    HdBookSpell const* book = HdFindBookSpell(spellId);
    if (!book || book->cls != pPlayer->getClass())
        return;
    Hero& hero = HeroOf(pPlayer);
    if (!FindOwned(hero, spellId))
    {
        Owned fresh;
        fresh.spell = spellId;
        hero.spells.push_back(fresh);
    }
    if (!pPlayer->HasSpell(spellId))
        pPlayer->learnSpell(spellId);
    PutOnActionBar(pPlayer, spellId);
    // Koren vybrany v okne talentu: otevrena nabidka startovniho kouzla uz neni potreba.
    if (hero.startOffer)
    {
        hero.startOffer = false;
        Send(pPlayer, "KX");
        SendPending(pPlayer, hero);
    }
    Apply(pPlayer, hero);
}

void HdSpellbook::Reset(Player* pPlayer)
{
    auto itr = s_heroes.find(pPlayer->GetGUID());
    if (itr != s_heroes.end())
    {
        Unapply(pPlayer, itr->second);
        s_heroes.erase(itr);
    }
    Send(pPlayer, "KX");
}

void HdSpellbook::EnsureApplied(Player* pPlayer)
{
    Hero* hero = FindHero(pPlayer);
    if (!hero)
        return;
    bool ok = hero->appliedTo == pPlayer;
    if (ok)
        for (SpellModifier* mod : hero->mods)
            if (!ModIsOn(pPlayer, mod))
                ok = false;
    // Apply nejdriv odebere modifikatory, ktere na tomto objektu hrace opravdu jsou (Unapply); ukazatele
    // z drivejsiho objektu hrace (pred odhlasenim) jen zahodi. Nikdy nepridavat bez odebrani.
    if (!ok)
        Apply(pPlayer, *hero);
}

void HdSpellbook::Refresh(Player* pPlayer)
{
    if (Hero* hero = FindHero(pPlayer))
        Apply(pPlayer, *hero);
}

float HdSpellbook::SpellRange(Player* pPlayer, SpellInfo const* pSpell)
{
    if (!pSpell || !pSpell->RangeEntry)
        return 0.0f;
    float const maxRange = pSpell->GetMaxRange(false);
    // Talent dosahu jen kouzlum na dalku (zblizka ridi dosah zbrane).
    if (maxRange <= 5.0f)
        return maxRange;
    return maxRange + float(HdTalents::SpellValue(pPlayer->GetGUID(), HD_TE_SPELL_RANGE, pSpell->Id));
}

bool HdSpellbook::InRange(Player* pPlayer, SpellInfo const* pSpell, Unit const* pTarget)
{
    if (!pSpell || !pTarget)
        return false;
    float const maxRange = SpellRange(pPlayer, pSpell);
    if (maxRange > 5.0f)
        return pPlayer->GetDistance(pTarget) <= maxRange;
    // Kouzlo zblizka, jako Spell::CheckRange: dosah zbrane + 1 yd schopnosti + modifikator dosahu kouzla.
    // AzerothCore: ApplySpellMod hodnotu upravi na miste a nic nevraci.
    float range = ATTACK_DISTANCE;
    pPlayer->ApplySpellMod(pSpell->Id, SPELLMOD_RANGE, range);
    return pPlayer->IsWithinMeleeRange(pTarget, 1.0f + (range - ATTACK_DISTANCE));
}

bool HdSpellbook::HeroSpellCrit(Unit const* pCaster, SpellInfo const* pSpell, float& chance)
{
    Player const* pPlayer = pCaster ? pCaster->ToPlayer() : nullptr;
    if (!pPlayer || !pSpell)
        return false;
    // Rodina kouzel class (gen_spells.js FAMILY), kouzla hrdiny maji bit 32 az 63.
    uint32 family = 0;
    switch (pPlayer->getClass())
    {
        case CLASS_WARRIOR: family = SPELLFAMILY_WARRIOR; break;
        case CLASS_HUNTER:  family = SPELLFAMILY_HUNTER;  break;
        case CLASS_MAGE:    family = SPELLFAMILY_MAGE;    break;
        case CLASS_WARLOCK: family = SPELLFAMILY_WARLOCK; break;
        case CLASS_SHAMAN:  family = SPELLFAMILY_SHAMAN;  break;
        default: return false;
    }
    if (pSpell->SpellFamilyName != family || !HdHasHeroSpellBit(pSpell))
        return false;
    chance = HD_HERO_BASE_CRIT_PCT;
    // Aspect of the Eagle: hodnota aury (s vylepsenim Sila z karet).
    if (AuraEffect* pEagle = const_cast<Player*>(pPlayer)->GetAuraEffect(HD_SPELL_ASPECT_EAGLE, EFFECT_0))
        chance += float(std::max<int32>(0, pEagle->GetAmount()));
    // Talent Combustion (Mage): sance roste s ohnivymi zasahy bez kritu.
    chance += HdTalents::CritBonus(pPlayer, pSpell);
    return true;
}

bool HdSpellbook::SpellCoeff(SpellInfo const* pSpell, uint8 effIndex, uint8 damageType, float& coeff)
{
    if (!pSpell || effIndex >= MAX_SPELL_EFFECTS || !HdHasHeroSpellBit(pSpell))
        return false;
    // Shaman (changelog 123): soky jako kouzla casteru.
    if (pSpell->SpellFamilyName != SPELLFAMILY_MAGE && pSpell->SpellFamilyName != SPELLFAMILY_WARLOCK
        && pSpell->SpellFamilyName != SPELLFAMILY_SHAMAN)
        return false;
    if (damageType != SPELL_DIRECT_DAMAGE && damageType != DOT)
        return false;
    // Prumer efektu: zaklad + 1..kostka (jako SpellInfo::CalculateSimpleValue a hod v jadru).
    int32 const die = pSpell->Effects[effIndex].DieSides;
    float const avg = float(pSpell->Effects[effIndex].BasePoints) + (die > 1 ? float(die + 1) / 2.0f : float(die));
    coeff = std::max(0.0f, avg) * HD_SPELL_POWER_PCT_OF_BASE / 100.0f;
    return true;
}

uint32 HdSpellbook::HeroCritBonusPct(Unit const* pCaster)
{
    Player* pPlayer = pCaster ? const_cast<Unit*>(pCaster)->ToPlayer() : nullptr;
    if (!pPlayer || !pPlayer->HasAura(HD_SPELL_ASPECT_EAGLE))
        return 0;
    return Sum(pPlayer, HD_SPELL_ASPECT_EAGLE, HD_OP_CRITDMG);
}

void HdSpellbook::OnCast(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget)
{
    HdBookSpell const* book = HdFindBookSpell(pSpell->Id);
    if (!book || book->cls != pPlayer->getClass())
        return;
    HdGame* pGame = GameOf(pPlayer);
    if (!pGame)
        return;
    ObjectGuid const guid = pPlayer->GetGUID();
    // Talenty Huntera pri seslani (Rapid mana, hod Dazing Multishot).
    HdTalents::OnCast(pPlayer, pSpell);
    // Shaman: Healing Wave, totemy, stity, Bloodlust (cile vybira server).
    HdShaman::OnCast(pGame, pPlayer, pSpell);

    // Explosive Trap: vybuch a horici zem (13812, triggered: bez many a cooldownu) pod nejblizsiho
    // nepritele do HD_EXPLOSIVE_TRAP_RANGE yd. Vylepseni z knizek ma i ucinek (stejny bit, LINKED).
    // Frost Trap stejne: zamrzla zem (13810, persistentni plocha) pod nejblizsiho nepritele, zpomaleni
    // dela hd_enemyAI (HD_HE_TRAP_SLOW). Pasti WoW (gameobject) na nepratele Hero Defense nereaguji.
    if (pSpell->Id == HD_SPELL_EXPLOSIVE_TRAP || pSpell->Id == HD_SPELL_FROST_TRAP)
    {
        std::vector<Creature*> enemies;
        for (Creature* pEnemy : pGame->HeroEnemiesNear(pPlayer, pPlayer->GetPositionX(), pPlayer->GetPositionY(), HD_EXPLOSIVE_TRAP_RANGE))
            if (pEnemy->IsAlive())
                enemies.push_back(pEnemy);
        std::sort(enemies.begin(), enemies.end(), [pPlayer](Creature* a, Creature* b)
            { return pPlayer->GetDistance(a) < pPlayer->GetDistance(b); });
        uint32 const effect = pSpell->Id == HD_SPELL_FROST_TRAP ? HD_SPELL_FROST_TRAP_EFFECT : HD_SPELL_EXPLOSIVE_TRAP_EFFECT;
        auto place = [&](Creature* pAt)
        {
            pPlayer->CastSpell(pAt->GetPositionX(), pAt->GetPositionY(), pAt->GetPositionZ(), effect, true);
        };
        if (enemies.empty())
            return;
        Creature* pFirst = enemies.front();
        place(pFirst);
        // Talent Double trap: druha past pod dalsiho nejblizsiho nepritele. Nejdriv takoveho, ktery stoji
        // mimo prvni past (dve pasti pres sebe: zpomaleni se nescita), kdyz zadny neni, hned vedle.
        if (HdTalents::Pct(guid, HD_TE_DOUBLE_TRAP) && enemies.size() > 1)
        {
            float const apart = float(book->radius) * (100 + RadiusPct(pPlayer, pSpell->Id)) / 100.0f;
            Creature* pSecond = nullptr;
            for (Creature* pEnemy : enemies)
                if (pEnemy != pFirst && pFirst->GetDistance2d(pEnemy) >= apart)
                {
                    pSecond = pEnemy;
                    break;
                }
            place(pSecond ? pSecond : enemies[1]);
        }
        return;
    }
    uint32 const power = PowerPct(pPlayer, pSpell->Id);
    uint32 const dur = DurationPct(pPlayer, pSpell->Id);
    float const radius = float(book->radius) * (100 + RadiusPct(pPlayer, pSpell->Id)) / 100.0f;

    // Cile navic: stejne kouzlo (triggered: bez many, cooldownu a sesilani) na dalsi nejblizsi
    // nepratele u cile, kteri jsou na dosah.
    // Talenty: Double barrel (+1 vsem strelam, v Sum), Arcane potential (+1 dalsimu Arcane Shot po kritickem
    // zasahu). Retezove kouzlo (Multi-Shot) ma cile navic od jadra (Apply, SPELLMOD_JUMP_TARGETS).
    uint32 extraTargets = IsChainSpell(pSpell->Id) ? 0 : Sum(pPlayer, pSpell->Id, HD_OP_TARGETS);
    if (pSpell->Id == HD_SPELL_ARCANE_SHOT)
        extraTargets += HdTalents::TakeArcaneBonus(pPlayer);
    // Talent Maelstrom (Shaman): sok po viru Windfury ma cile navic.
    if (pPlayer->getClass() == CLASS_SHAMAN && pTarget && pTarget != pPlayer)
        extraTargets += HdShaman::TakeMaelstrom(pPlayer, pSpell->Id);
    if (uint32 const extra = extraTargets)
    {
        if (pTarget && pTarget != pPlayer && pTarget->GetTypeId() == TYPEID_UNIT)
        {
            float const spellRange = SpellRange(pPlayer, pSpell);
            float const maxRange = spellRange > 5.0f ? spellRange : 8.0f;
            // Dalsi cile v dosahu kouzla od hrdiny, nejblizsi k hlavnimu cili. Nepratele se u cile
            // shlukuji (bijou stejnou jednotku), takze nejdriv cile aspon HD_EXTRA_TARGET_SPREAD yd
            // od uz zasazenych, at strely leti viditelne na ruzne nepratele; az pak i blizke.
            std::vector<Creature*> enemies = pGame->HeroEnemiesNear(pPlayer, pPlayer->GetPositionX(), pPlayer->GetPositionY(), maxRange);
            std::sort(enemies.begin(), enemies.end(), [pTarget](Creature* a, Creature* b)
                { return pTarget->GetDistance(a) < pTarget->GetDistance(b); });
            std::vector<Unit*> hit = { pTarget };
            for (float spread : { HD_EXTRA_TARGET_SPREAD, 0.0f })
                for (Creature* pEnemy : enemies)
                {
                    if (hit.size() > extra)
                        break;
                    if (!pEnemy->IsAlive() || std::find(hit.begin(), hit.end(), pEnemy) != hit.end())
                        continue;
                    // Jedova strela bez Serpent Sting hrdiny na cili nic neudela: jen na otravene.
                    if (pSpell->Id == HD_SPELL_ENVENOMING_SHOT && !pEnemy->GetAura(HD_SPELL_SERPENT_STING, guid))
                        continue;
                    bool const apart = std::all_of(hit.begin(), hit.end(), [&](Unit* u) { return u->GetDistance2d(pEnemy) >= spread; });
                    if (!apart)
                        continue;
                    pPlayer->CastSpell(pEnemy, pSpell, true);
                    hit.push_back(pEnemy);
                }
        }
    }

    // Podpora a leceni (vlastni ucinky, ktere nezasahnou nepritele).
    auto apply = [&](HdHeroSpellEffect const& e, bool legend)
    {
        // Talenty Commander (Trueshot Aura) a Demonic resilience (Blood Pact): vlastni ucinek kouzla na
        // jednotky o tolik procentnich bodu silnejsi. Legendary ucinek z karty ne.
        bool const units = e.kind == HD_HE_UNITS_DMG || e.kind == HD_HE_UNITS_ARMOR;
        uint32 const talent = units && !legend ? HdTalents::SpellValue(guid, HD_TE_SPELL_POWER, pSpell->Id) : 0;
        uint32 const pct = (e.a + talent) * (100 + power) / 100;
        uint32 const ms = e.b * (100 + dur) / 100;
        switch (e.kind)
        {
            case HD_HE_UNITS_DMG:
            case HD_HE_UNITS_ARMOR:
                for (Creature* pUnit : pGame->PlayerUnitsNear(pPlayer->GetGUID(), pPlayer->GetPositionX(), pPlayer->GetPositionY(), radius))
                {
                    HdUnitHeroBuff(pUnit, e.kind == HD_HE_UNITS_ARMOR, std::min<uint32>(pct, 90), ms);
                    HdSendSpellGo(pPlayer, pUnit, pSpell->Id);    // vizual kouzla na jednotce
                }
                break;
            case HD_HE_UNITS_HEAL:
                for (Creature* pUnit : pGame->PlayerUnitsNear(pPlayer->GetGUID(), pPlayer->GetPositionX(), pPlayer->GetPositionY(), radius))
                {
                    uint32 const amount = std::min(pUnit->GetMaxHealth() * pct / 100, pUnit->GetMaxHealth() - pUnit->GetHealth());
                    if (amount)
                    {
                        pUnit->SetHealth(pUnit->GetHealth() + amount);
                        HdSendHealLog(pPlayer, pUnit, pSpell->Id, amount);
                    }
                    HdSendSpellGo(pPlayer, pUnit, pSpell->Id);
                }
                break;
            case HD_HE_HEAL:
            {
                uint32 const amount = std::min(pPlayer->GetMaxHealth() * pct / 100, pPlayer->GetMaxHealth() - pPlayer->GetHealth());
                if (amount)
                {
                    pPlayer->SetHealth(pPlayer->GetHealth() + amount);
                    HdSendHealLog(pPlayer, pPlayer, pSpell->Id, amount);
                }
                break;
            }
            case HD_HE_RESET_CD:
                // Rychle utoky (Legendary): ostatni kouzla class hned pripravena.
                for (HdBookSpell const& s : HD_BOOK_SPELLS)
                    if (s.cls == pPlayer->getClass() && s.spell != pSpell->Id && pPlayer->HasSpell(s.spell))
                        if (SpellInfo const* pOther = sSpellMgr->GetSpellInfo(s.spell))
                            if (!HdSpellReady(pPlayer, pOther))
                                HdResetCooldown(pPlayer, pOther, true);
                break;
            default:
                break;  // ostatni ucinky jsou pri zasahu nepritele (hd_enemyAI::SpellHit)
        }
    };
    for (HdHeroSpellEffect const& e : HD_HERO_EFFECTS)
        if (e.spell == pSpell->Id)
            apply(e, false);
    if (HdHeroSpellEffect const* legend = Legend(pPlayer, pSpell->Id))
        apply(*legend, true);
}

uint32 HdSpellbook::Luck(Player* pPlayer)
{
    Hero* hero = FindHero(pPlayer);
    // + itemy (modifikator Stesti, Four-leaf Clover).
    return HdTalents::Pct(pPlayer->GetGUID(), HD_TE_LUCK) + (hero ? hero->cheatLuck : 0) + HdItems::Luck(pPlayer);
}

void HdSpellbook::CheatLuck(Player* pPlayer, uint32 add)
{
    Hero& hero = HeroOf(pPlayer);
    hero.cheatLuck += add;
    HdSysMsg(pPlayer, "Stesti: %u", Luck(pPlayer));
}

uint32 HdSpellbook::DamagePct(Player* pPlayer, uint32 spellId) { return Sum(pPlayer, spellId, HD_OP_DMG); }
uint32 HdSpellbook::PowerPct(Player* pPlayer, uint32 spellId) { return std::min(Sum(pPlayer, spellId, HD_OP_POWER), PowerCap(spellId)); }
uint32 HdSpellbook::DurationPct(Player* pPlayer, uint32 spellId) { return Sum(pPlayer, spellId, HD_OP_DUR); }
uint32 HdSpellbook::RadiusPct(Player* pPlayer, uint32 spellId) { return Sum(pPlayer, spellId, HD_OP_RADIUS); }
uint32 HdSpellbook::OpSum(Player* pPlayer, uint32 spellId, uint8 op)
{
    if (op >= HD_OPS)
        return 0;
    return op == HD_OP_POWER ? PowerPct(pPlayer, spellId) : Sum(pPlayer, spellId, op);
}

HdHeroSpellEffect const* HdSpellbook::Legend(Player* pPlayer, uint32 spellId)
{
    Hero* hero = FindHero(pPlayer);
    Owned* owned = hero ? FindOwned(*hero, spellId) : nullptr;
    if (!owned || !owned->legend)
        return nullptr;
    HdBookSpell const* book = HdFindBookSpell(spellId);
    return book && book->legend.kind != HD_HE_NONE ? &book->legend : nullptr;
}

std::string HdSpellbook::WikiLegend(HdBookSpell const& book)
{
    return book.legend.kind != HD_HE_NONE ? EffectText(book.legend) : "";
}

std::string HdSpellbook::WikiDamageType(uint32 spellId)
{
    std::string const line = DamageTypeLine(spellId);
    if (line.empty())
        return "";
    return line.find("Fyzicke") != std::string::npos ? "Fyzicke" : "Magicke";
}
