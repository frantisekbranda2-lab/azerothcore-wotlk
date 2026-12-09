/*
 * Hero Defense: encyklopedie (popis a protokol v hd_wiki.h).
 *
 * Obsah se sklada z tabulek hry pri prvnim dotazu a drzi se v pameti HD_WIKI_CACHE_S sekund, pak se
 * slozi znovu (zmena tabulek se projevi bez restartu). Jednotky a vlny nacita HdGame bez hradu
 * (LoadWikiData), at plati stejne prepocty jako ve hre (hd_config); predmety, talenty a schopnosti
 * bossu se ctou primo z tabulek, kouzla hrdinu z katalogu hd_hero_spells.h a z kouzel serveru.
 */

#include "hd_compat.h"
#include "hd_defs.h"
#include "hd_game.h"
#include "hd_boss.h"
#include "hd_hero_spells.h"
#include "hd_items.h"
#include "hd_spellbook.h"
#include "hd_talent.h"
#include "hd_wiki.h"
#include "hd_wiki_spells.h"

#include "GameTime.h"

#include <algorithm>
#include <map>
#include <mutex>

using namespace HeroDefense;

namespace
{
    time_t const HD_WIKI_CACHE_S = 300;
    size_t const HD_WIKI_WRAP = 70;         // znaku na radek textu detailu
    size_t const HD_WIKI_LINE_MAX = 240;    // zprava addonu ma nejvys 255 znaku
    uint8 const HD_WIKI_TABS = 4;
    enum { TAB_UNITS = 1, TAB_ITEMS = 2, TAB_HEROES = 3, TAB_WAVES = 4 };

    struct Entry
    {
        std::string id;         // prazdne = nadpis v seznamu
        std::string group;
        uint8 indent = 0;
        char color = 'w';
        std::string name;
        std::string title;      // nadpis detailu, kdyz se lisi od jmena v seznamu
        std::string note;
        std::vector<std::string> detail;    // hotove radky WD a WDL
    };

    struct Tab
    {
        std::vector<std::pair<std::string, std::string>> groups;
        std::vector<Entry> entries;
    };

    Tab s_tabs[HD_WIKI_TABS + 1];
    time_t s_built = 0;
    std::mutex s_mutex;

    // ---- text -----------------------------------------------------------------------------

    // Oddelovace protokolu a barev klienta z textu pryc.
    std::string Clean(std::string text)
    {
        for (char& c : text)
        {
            if (c == ';')
                c = ',';
            else if (c == '|')
                c = '/';
            else if (c == '\n' || c == '\r' || c == '\t')
                c = ' ';
        }
        return text;
    }

    std::string Num(uint32 v) { return std::to_string(v); }

    // 12.5 -> "12,5", 12.0 -> "12".
    std::string Dec(float v)
    {
        char buf[32];
        if (std::fabs(v - std::floor(v + 0.5f)) < 0.05f)
            snprintf(buf, sizeof(buf), "%d", int32(std::floor(v + 0.5f)));
        else
            snprintf(buf, sizeof(buf), "%.1f", v);
        std::string text = buf;
        std::replace(text.begin(), text.end(), '.', ',');
        return text;
    }

    std::string Sec(uint32 ms) { return Dec(float(ms) / 1000.0f) + " s"; }
    std::string Gold(uint32 copper) { return Dec(float(copper) / 10000.0f) + " g"; }
    std::string Range(uint32 a, uint32 b) { return a == b ? Num(a) : Num(a) + "-" + Num(b); }

    void Head(Entry& e, std::string const& text) { e.detail.push_back("WD;h;" + Clean(text)); }
    void Stat(Entry& e, std::string const& name, std::string const& value)
    {
        e.detail.push_back("WD;s;" + Clean(name) + ": " + Clean(value));
    }
    void Gap(Entry& e) { e.detail.push_back("WD;e;"); }
    // Odstavec, zalomeny po slovech.
    void Text(Entry& e, std::string const& raw)
    {
        std::string const text = Clean(raw);
        size_t at = 0;
        while (at < text.size())
        {
            while (at < text.size() && text[at] == ' ')
                ++at;
            if (at >= text.size())
                break;
            size_t end = std::min(text.size(), at + HD_WIKI_WRAP);
            if (end < text.size())
            {
                size_t const space = text.rfind(' ', end);
                if (space != std::string::npos && space > at)
                    end = space;
            }
            e.detail.push_back("WD;t;" + text.substr(at, end - at));
            at = end;
        }
    }
    void Link(Entry& e, std::string const& id, uint8 indent, bool current, std::string const& text, std::string const& note = "")
    {
        e.detail.push_back("WDL;" + id + ";" + Num(indent) + ";" + (current ? "1" : "0") + ";" + Clean(text) + ";" + Clean(note));
    }

    Entry& Add(Tab& tab, std::string const& id, std::string const& group, uint8 indent, char color,
        std::string const& name, std::string const& note = "")
    {
        Entry e;
        e.id = id;
        e.group = group;
        e.indent = indent;
        e.color = color;
        e.name = Clean(name);
        e.note = Clean(note);
        tab.entries.push_back(e);
        return tab.entries.back();
    }

    char const* ClassName(uint8 cls)
    {
        switch (cls)
        {
            case CLASS_WARRIOR: return "Melee";
            case CLASS_HUNTER:  return "Ranged";
            case CLASS_SHAMAN:  return "Shaman";
            case CLASS_MAGE:    return "Spell";
            case CLASS_WARLOCK: return "DoT";
            default:            return "?";
        }
    }
    uint8 const WIKI_CLASSES[] = { CLASS_WARRIOR, CLASS_HUNTER, CLASS_MAGE, CLASS_WARLOCK, CLASS_SHAMAN };

    std::string ClassMaskText(uint32 mask)
    {
        if (!mask)
            return "vsichni";
        std::string text;
        for (uint8 cls : WIKI_CLASSES)
            if (mask & (1u << (cls - 1)))
                text += (text.empty() ? "" : ", ") + std::string(ClassName(cls));
        return text.empty() ? "nikdo" : text;
    }

    // ---- jednotky -------------------------------------------------------------------------

    char const* const UNIT_ROLE_NAMES[HD_UR_COUNT] = { "", "Strelec", "Kouzelnik", "Boj zblizka", "Tank", "Lecitel", "Oblehaci stroj" };

    // Nazev schopnosti jednotky (hd_tower_ability.ability) do udaju; co presne dela, rika popis varianty.
    // Sloupce value a count znamenaji u kazde schopnosti neco jineho, proto se nevypisuji (jsou v popisu).
    char const* const ABILITY_NAMES[HD_AB_COUNT] =
    {
        "", "Zpomalujici aura", "Aura zranitelnosti", "Aura poskozeni v case", "Aura poskozeni hrdiny", "Aura goldu",
        "Aura zkusenosti", "Bloodlust", "Vyvolavani", "Plocha u nepritele", "Plocha na nejvetsi skupinu",
        "Plocha v miste dopadu", "Sud TNT", "Zmrazeni kolem sebe", "Korinky", "Arcane Explosion", "Paprsek",
        "Dalsi Moonfire", "Starfall", "Kuzel pred sebou", "Jed, ktery se siri", "Aura poskozeni jednotek",
        "Aura brneni jednotek", "Zrychleni jednotek", "Velitelske aury", "Aura vysavani zivota", "Ozivovani",
        "Kletba", "Strely", "Hniloba", "Retezove leceni", "Sit"
    };

    std::string UnitId(uint32 entry) { return "u" + Num(entry); }

    void UnitTreeLinks(Entry& e, HdGame& data, uint32 entry, uint32 current, uint8 depth)
    {
        HdTowerStats const* stats = data.GetTowerStats(entry);
        if (!stats || depth > 6)
            return;
        Link(e, UnitId(entry), depth, entry == current, stats->name, Gold(stats->cost));
        std::vector<HdTowerStats const*> upgrades = data.GetUpgrades(entry);
        std::sort(upgrades.begin(), upgrades.end(), [](HdTowerStats const* a, HdTowerStats const* b) { return a->entry < b->entry; });
        for (HdTowerStats const* up : upgrades)
            UnitTreeLinks(e, data, up->entry, current, depth + 1);
    }

    void UnitDetail(Entry& e, HdGame& data, HdTowerStats const& s, uint8 race)
    {
        HdConfig const& cfg = data.Config();
        Stat(e, "Rasa", HD_RACE_NAMES[race]);
        if (s.role && s.role < HD_UR_COUNT)
            Stat(e, "Role", UNIT_ROLE_NAMES[s.role]);
        Stat(e, "Uroven", Num(s.tier + 1) + " ze 3");
        if (s.parent)
            Stat(e, "Cena vylepseni", Gold(s.cost) + " (cela jednotka " + Gold(s.treeCost) + ")");
        else
            Stat(e, "Cena stavby", Gold(s.cost));
        Stat(e, "Zivoty", Num(s.health));
        if (s.armorPct)
            Stat(e, "Brneni", Num(s.armorPct) + " % (o tolik mene poskozeni od nepratel)");
        if (s.speedPct != 100)
            Stat(e, "Rychlost pohybu", Num(s.speedPct) + " %");
        if (s.targets && s.damageMax)
        {
            char const* type = s.pure ? "neredukovatelne" : (s.magic ? "magicke" : "fyzicke");
            Stat(e, "Poskozeni", Range(s.damageMin, s.damageMax) + " (" + type + ")");
            Stat(e, "Utok", std::string("kazdych ") + Sec(s.intervalMs) + (s.melee ? ", zblizka" : ", na dalku"));
            float const dps = float(s.damageMin + s.damageMax) * 0.5f * 1000.0f / float(s.intervalMs);
            Stat(e, "Poskozeni za sekundu", Dec(dps) + (s.targets > 1 ? " na kazdy z " + Num(s.targets) + " cilu" : ""));
            Stat(e, "Dosah", Dec(s.range) + " yd");
        }
        else
            Stat(e, "Utok", "neutoci");
        if (s.crit)
            Stat(e, "Kriticke zasahy", "ano");
        if (s.splashRadius > 0.0f && s.splashPct)
            Stat(e, "Plosny zasah", Num(s.splashPct) + " % poskozeni do " + Dec(s.splashRadius) + " yd od cile");
        if (s.chainCount)
            Stat(e, "Preskoky", Num(s.chainCount) + "x na dalsi nepratele do " + Dec(s.chainRadius) + " yd, kazdy "
                + Num(s.chainPct) + " % predchoziho");
        if (s.dotPct && s.dotMs)
            Stat(e, "Poskozeni v case", Num(s.dotPct) + " % zasahu behem " + Sec(s.dotMs)
                + (s.dotChance < 100 ? " (sance " + Num(s.dotChance) + " %)" : ""));
        if (s.slowPct && s.slowMs)
            Stat(e, "Zpomaleni", "o " + Num(s.slowPct) + " % na " + Sec(s.slowMs));
        if (s.attackSlowPct && s.slowMs)
            Stat(e, "Zpomaleni utoku", "o " + Num(s.attackSlowPct) + " % na " + Sec(s.slowMs));
        if (s.vulnPct && s.vulnMs)
            Stat(e, "Zranitelnost", "zasazeny dostava o " + Num(s.vulnPct) + " % vic poskozeni " + Sec(s.vulnMs));
        if (s.healHp)
            Stat(e, "Leceni", Num(s.healHp) + " HP kazdych " + Sec(s.healMs) + " do " + Dec(s.healRadius) + " yd"
                + (s.healTargets ? ", " + Num(s.healTargets) + " cile" : (s.tier >= 2 ? ", 2 cile" : "")));
        if (s.tank)
            Stat(e, "Tank", "jde do prvni linie, kazdych " + Sec(s.tauntMs) + " provokuje nepratele do " + Dec(s.tauntRadius) + " yd");
        if (s.reviveMs)
            Stat(e, "Vzkriseni", Sec(s.reviveMs) + " po padu vstane s plnymi zivoty, jednou za vlnu");
        if (s.cleaveCount)
            Stat(e, "Cleave", Num(s.cleavePct) + " % poskozeni dalsim " + Num(s.cleaveCount) + " nepratelum do "
                + Dec(s.cleaveRadius) + " yd od cile");
        if (s.enrageChance)
            Stat(e, "Enrage", Num(s.enrageChance) + " % sance pri utoku: +" + Num(s.enrageDamagePct) + " % poskozeni a +"
                + Num(s.enrageHastePct) + " % rychlosti utoku na " + Sec(s.enrageMs));
        if (s.coilChance)
            Stat(e, "Death Coil", Num(s.coilChance) + " % sance pri utoku: " + Range(s.coilDamageMin, s.coilDamageMax)
                + " neredukovatelneho poskozeni " + Num(s.coilTargets) + " nepratelum");
        if (s.explodeDamageMax)
            Stat(e, "Vybuch pri padu", Range(s.explodeDamageMin, s.explodeDamageMax) + " poskozeni do " + Dec(s.explodeRadius) + " yd");
        if (s.freezeChance)
            Stat(e, "Zmrazeni", Num(s.freezeChance) + " % sance pri dopadu zmrazit nepratele do " + Dec(s.freezeRadius)
                + " yd na " + Sec(s.freezeMs));

        if (s.ability != HD_AB_NONE)
        {
            Gap(e);
            Head(e, std::string("Schopnost: ") + ABILITY_NAMES[s.ability]);
            if (s.abCooldownMs)
                Stat(e, "Jak casto", "kazdych " + Sec(s.abCooldownMs));
            if (s.abRadius > 0.0f)
                Stat(e, "Polomer", Dec(s.abRadius) + " yd");
            if (s.abDurationMs)
                Stat(e, "Trvani", Sec(s.abDurationMs));
            if (s.abDamageMax)
                Stat(e, "Poskozeni", Range(s.abDamageMin, s.abDamageMax));
            if (s.abDotPct && s.abDotMs)
                Stat(e, "Poskozeni v case", Num(s.abDotPct) + " % behem " + Sec(s.abDotMs));
            if (s.abSlowPct)
                Stat(e, "Zpomaleni", "o " + Num(s.abSlowPct) + " %");
            if (s.abSummon)
            {
                CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(s.abSummon);
                std::string text = info ? info->Name : "jednotka";
                if (s.abSummonHealth)
                    text += ", " + Num(s.abSummonHealth) + " HP";
                if (s.abSummonArmor)
                    text += ", brneni " + Num(s.abSummonArmor) + " %";
                Stat(e, "Vyvola", text);
            }
        }

        Gap(e);
        Head(e, "Popis");
        Text(e, s.description);

        Gap(e);
        Head(e, "Strom vylepseni");
        UnitTreeLinks(e, data, HdLineBase(s.line), s.entry, 0);
        if (data.GetUpgrades(s.entry).empty() && cfg.unitRankMax && cfg.unitRankBonusPct)
        {
            Gap(e);
            Head(e, "Hodnosti");
            Text(e, "Posledni uroven stromu jde dal vylepsovat hodnostmi, nejvys " + Num(cfg.unitRankMax) + "x. Kazda hodnost stoji "
                + Gold(HdGoldUp(uint32(uint64(s.treeCost) * cfg.unitRankCostPct / 100))) + " a pridava " + Num(cfg.unitRankBonusPct)
                + " % poskozeni, zivotu a leceni (pocita se ze zakladu).");
        }
    }

    void BuildUnits(Tab& tab, HdGame& data)
    {
        HdConfig const& cfg = data.Config();
        Entry& intro = Add(tab, "u0", "", 0, 'y', "Jak jednotky funguji");
        Head(intro, "Stavba a vylepseni");
        Text(intro, "Jednotky stavis kouzly sve rasy ve stavebni fazi. Kazda linie ma tri urovne: zakladni jednotku, vylepseni "
            "a dve koncove varianty, ze kterych si vybiras. Vylepseni se plati zvlast, cena cele jednotky je soucet.");
        Text(intro, "Rasu si vybiras na zacatku hry na kartach, zmenit ji jde u Game mastera.");
        if (cfg.unitRankMax && cfg.unitRankBonusPct)
            Text(intro, "Koncova varianta jde dal vylepsovat hodnostmi: nejvys " + Num(cfg.unitRankMax) + "x, kazda stoji "
                + Num(cfg.unitRankCostPct) + " % ceny cele jednotky a pridava " + Num(cfg.unitRankBonusPct) + " % poskozeni, zivotu a leceni.");
        Text(intro, "Prodej jednotky vrati " + Num(cfg.sellPct) + " % zaplacenych goldu (stavba, vylepseni i hodnosti).");
        Gap(intro);
        Head(intro, "Boj");
        Text(intro, "Jednotka, ktera padne, se na konci kola vrati. Fyzicke utoky snizuje brneni nepratel, magicke jejich "
            "magicka odolnost, neredukovatelne poskozeni neodoli nic.");
        if (cfg.unitAoeMaxTargets)
            Text(intro, "Plosny utok jednotky zasahne nejvys " + Num(cfg.unitAoeMaxTargets) + " nepratel najednou.");
        Text(intro, "Zivoty jednotky rostou s jeji cenou: " + Num(HD_UNIT_HEALTH_BASE) + " a " + Num(HD_UNIT_HEALTH_PER_GOLD)
            + " za kazdy gold stavby a vylepseni, tank ma vic.");
        Gap(intro);
        Head(intro, "Rasy");
        for (uint8 race = 0; race < HD_RACE_COUNT; ++race)
            Stat(intro, HD_RACE_NAMES[race], HD_RACE_CARDS[race].tag);

        for (uint8 race = 0; race < HD_RACE_COUNT; ++race)
        {
            std::string const group = "r" + Num(race);
            tab.groups.push_back({ group, HD_RACE_NAMES[race] });
            for (uint8 line = 0; line < HD_LINE_COUNT; ++line)
            {
                if (line / HD_LINES_PER_RACE != race)
                    continue;
                // Strom linie do hloubky: zaklad, vylepseni, koncove varianty.
                std::vector<uint32> order;
                std::vector<uint32> stack{ HdLineBase(line) };
                while (!stack.empty())
                {
                    uint32 const entry = stack.back();
                    stack.pop_back();
                    if (!data.GetTowerStats(entry) || order.size() > 20)
                        continue;
                    order.push_back(entry);
                    std::vector<HdTowerStats const*> upgrades = data.GetUpgrades(entry);
                    std::sort(upgrades.begin(), upgrades.end(), [](HdTowerStats const* a, HdTowerStats const* b) { return a->entry > b->entry; });
                    for (HdTowerStats const* up : upgrades)
                        stack.push_back(up->entry);
                }
                for (uint32 const entry : order)
                {
                    HdTowerStats const& s = *data.GetTowerStats(entry);
                    Entry& e = Add(tab, UnitId(entry), group, s.tier, s.tier ? 'w' : 'y', s.name, Gold(s.cost));
                    UnitDetail(e, data, s, race);
                }
            }
            if (race == HD_RACE_VENTURE)
                Add(tab, "", group, 0, 'd', "a " + Num(HD_VENTURE_RANDOM_LINES) + " nahodnych linii jinych ras");
        }
    }

    // ---- vlny -----------------------------------------------------------------------------

    struct TraitInfo { uint32 bit; char const* name; std::string text; };

    std::vector<TraitInfo> TraitTable()
    {
        return {
            { HD_TRAIT_ASSASSIN, "Assassin", "Jde prednostne po hrdinovi sve areny." },
            { HD_TRAIT_HEALER, "Lecitel", "Kazdych " + Sec(HD_HEALER_INTERVAL_MS) + " vyleci " + Num(HD_HEALER_TARGETS)
                + " nejvic zranene nepratele do " + Dec(HD_HEALER_RADIUS) + " yd o " + Num(HD_HEALER_PCT) + " % zivotu." },
            { HD_TRAIT_SHIELD, "Stitonos", "Kazdych " + Sec(HD_SHIELD_INTERVAL_MS) + " da nepratelum do " + Dec(HD_SHIELD_RADIUS)
                + " yd stit na " + Sec(HD_SHIELD_MS) + ", ktery pohlti " + Num(HD_SHIELD_PCT) + " % jejich zivotu." },
            { HD_TRAIT_SPLIT, "Rozpad", "Po smrti se rozpadne na " + Num(HD_SPLIT_COUNT) + " mensi s " + Num(HD_SPLIT_HEALTH_PCT)
                + " % zivotu, ti uz se nerozpadaji a davaji " + Num(HD_SPLIT_REWARD_PCT) + " % odmeny." },
            { HD_TRAIT_REGEN, "Regenerace", "Kdyz " + Sec(HD_REGEN_DELAY_MS) + " nedostane zasah, leci si " + Num(HD_REGEN_PCT)
                + " % zivotu za sekundu." },
            { HD_TRAIT_ENRAGE, "Zurivost", "Pod " + Num(HD_ENRAGE_HEALTH_PCT) + " % zivotu je o " + Num(HD_ENRAGE_SPEED_PCT)
                + " % rychlejsi a dava o " + Num(HD_ENRAGE_DAMAGE_PCT) + " % vic poskozeni." },
            { HD_TRAIT_ELITE, "Miniboss", "Zmrazeni, omraceni, site a strach na nem trvaji jen " + Num(HD_ELITE_CC_PCT) + " % doby." },
            { HD_TRAIT_RANGED, "Strelec", "Strili na " + Dec(HD_RANGED_REACH) + " yd a bliz k cili nejde." },
            { HD_TRAIT_WEAKEN, "Oslabovac", "Kazdych " + Sec(HD_WEAKEN_INTERVAL_MS) + " oslabi jednotky hracu do " + Dec(HD_WEAKEN_RADIUS)
                + " yd: na " + Sec(HD_WEAKEN_MS) + " davaji o " + Num(HD_WEAKEN_PCT) + " % mene poskozeni. Hrdinu neoslabuje." },
            { HD_TRAIT_STUN, "Omraceni", "Kazdych " + Sec(HD_ELITE_STUN_COOLDOWN_MS) + " plni varovny kruh " + Dec(HD_ELITE_STUN_RADIUS)
                + " yd, pak omraci jednotky a hrdinu v nem na " + Sec(HD_ELITE_STUN_MS) + "." },
            { HD_TRAIT_BLAST, "Vybuch", "Kazdych " + Sec(HD_ELITE_BLAST_COOLDOWN_MS) + " plni varovny kruh " + Dec(HD_ELITE_BLAST_RADIUS)
                + " yd, pak da vsem v nem " + Num(HD_ELITE_BLAST_PCT) + " % sve rany." },
        };
    }

    void TraitLines(Entry& e, uint32 traits)
    {
        for (TraitInfo const& t : TraitTable())
            if (traits & t.bit)
                Text(e, std::string(t.name) + ": " + t.text);
    }

    std::string TraitNames(uint32 traits)
    {
        std::string text;
        for (TraitInfo const& t : TraitTable())
            if (traits & t.bit)
                text += (text.empty() ? "" : ", ") + std::string(t.name);
        return text;
    }

    // Co schopnost bosse dela (HdBossAbilityKind), s cisly z radku hd_boss_ability.
    std::string BossAbilityText(uint32 kind, Field* f)
    {
        // Sloupce dotazu v BossAbilities: 4 warn_ms, 5 radius, 6 width, 8 damage_pct, 10 duration_ms, 11 interval_ms,
        // 12 count, 14 arc, 15 zone_radius, 16 zone_ms, 17 zone_damage_pct.
        std::string const warn = Sec(f[4].Get<uint32>()), radius = Dec(f[5].Get<float>()), count = Num(f[12].Get<uint32>());
        switch (kind)
        {
            case HD_BA_CHARGE:
                return "Sipka nad hrdinou a pruh siroky " + Dec(f[6].Get<float>()) + " yd, ktery ho " + warn
                    + " sleduje. Pak boss vybehne az " + radius + " yd a zasahne vse v pruhu. Uhni do strany.";
            case HD_BA_SLAM:
                return "Kruh " + radius + " yd kolem bosse se " + warn + " plni, pak uder. Utec z kruhu.";
            case HD_BA_BOULDERS:
                return "Boss " + Sec(f[10].Get<uint32>()) + " dupe. Kazdych " + Sec(f[11].Get<uint32>()) + " pada kamen na kazdeho hrdinu a "
                    + count + " dalsi nahodne, kruhy " + radius + " yd dopadnou za " + warn + ".";
            case HD_BA_ROCKETS:
                return count + " salvy po " + Sec(f[11].Get<uint32>()) + ": kruh " + radius + " yd u kazdeho hrdiny, dopad za " + warn + ".";
            case HD_BA_FLAME:
                return "Vysec " + Dec(f[14].Get<float>()) + " stupnu do " + radius + " yd k nahodnemu hrdinovi, varovani " + warn
                    + ". Pak " + Sec(f[10].Get<uint32>()) + " hori a otaci se, zasah kazdych " + Sec(f[11].Get<uint32>()) + ".";
            case HD_BA_MINES:
                return count + " min kolem bosse, lezi " + Sec(f[16].Get<uint32>()) + ". Slapnuti = vybuch do " + radius + " yd.";
            case HD_BA_OVERHEAT:
                return "Prehrati: boss " + Sec(f[10].Get<uint32>()) + " stoji a dostava o " + Num(f[8].Get<uint32>())
                    + " % vic poskozeni. Cas na nejsilnejsi utoky.";
            case HD_BA_BREATH:
                return "Mrazivy dech: sipka nad hrdinou, vysec " + Dec(f[14].Get<float>()) + " stupnu do " + radius + " yd, zasah za "
                    + warn + ". Zustane " + count + " louzi ledu (" + Dec(f[15].Get<float>()) + " yd, " + Sec(f[16].Get<uint32>())
                    + "), ktere berou " + Num(f[17].Get<uint32>()) + " % zivotu za sekundu.";
            case HD_BA_DEEP:
                return "Hluboky dech: pruh " + radius + " x " + Dec(f[6].Get<float>()) + " yd, varovani " + warn
                    + ", pak boss pruh preleti a zmrazi ho. Louze ledu berou " + Num(f[17].Get<uint32>()) + " % zivotu za sekundu.";
            case HD_BA_WHELPS:
                return "Privola " + count + " mladat (assassini, jdou po hrdinech).";
            default:
                return "";
        }
    }

    void BossAbilities(Entry& e, uint32 boss, HdConfig const& cfg)
    {
        QueryResult result = HdWorldPQuery(
            "SELECT `ability`, `name`, `first_ms`, `cooldown_ms`, `warn_ms`, `radius`, `width`, `damage`, `damage_pct`, "
            "`unit_damage_pct`, `duration_ms`, `interval_ms`, `count`, `speed`, `arc`, `zone_radius`, `zone_ms`, "
            "`zone_damage_pct`, `add_health`, `uses` FROM `hd_boss_ability` WHERE `boss` = %u ORDER BY `first_ms`", boss);
        if (!result)
            return;
        Gap(e);
        Head(e, "Schopnosti bosse");
        Text(e, "Poskozeni schopnosti je pevne (cast maximalnich zivotu), prezit ho jde jen uhnutim. Stity hrdinu ho pohlti.");
        do
        {
            Field* f = result->Fetch();
            uint32 const kind = f[0].Get<uint32>();
            Gap(e);
            Head(e, f[1].Get<std::string>());
            std::string when = "poprve za " + Sec(f[2].Get<uint32>()) + ", pak nejdriv po " + Sec(f[3].Get<uint32>());
            if (uint32 const uses = f[19].Get<uint32>())
                when += ", nejvys " + Num(uses) + "x za boj";
            Stat(e, "Kdy", when);
            if (kind == HD_BA_WHELPS)
            {
                Stat(e, "Mladata", Num(uint32(uint64(f[18].Get<uint32>()) * cfg.enemyHealthPct / 100)) + " HP, rana "
                    + Num(uint32(uint64(f[7].Get<uint32>()) * cfg.enemyDamagePct / 100)));
            }
            else if (kind != HD_BA_OVERHEAT)
            {
                std::string dmg;
                if (uint32 const flat = f[7].Get<uint32>())
                    dmg = Num(flat);
                if (uint32 const pct = f[8].Get<uint32>())
                    dmg += (dmg.empty() ? "" : " + ") + Num(pct) + " % maximalnich zivotu";
                if (!dmg.empty())
                    Stat(e, "Hrdinovi", dmg);
                if (uint32 const unitPct = f[9].Get<uint32>())
                    Stat(e, "Jednotkam", Num(unitPct) + " % maximalnich zivotu");
            }
            Text(e, BossAbilityText(kind, f));
        } while (result->NextRow());
    }

    void BuildWaves(Tab& tab, HdGame& data)
    {
        HdConfig const& cfg = data.Config();
        std::vector<HdWaveInfo> const& waves = data.WaveTable();
        auto health = [&](uint32 base) { return std::max<uint32>(1, uint32(uint64(base) * cfg.enemyHealthPct / 100)); };
        auto damage = [&](uint32 base) { return base ? std::max<uint32>(1, uint32(uint64(base) * cfg.enemyDamagePct / 100)) : 0u; };

        Entry& intro = Add(tab, "w0", "", 0, 'y', "Jak vlny funguji");
        Head(intro, "Prubeh hry");
        Text(intro, "Hra ma " + Num(uint32(waves.size())) + " vln. Pred prvni vlnou je " + Sec(cfg.firstBuildMs)
            + " na stavbu, mezi vlnami " + Sec(cfg.buildMs) + " od zabiti posledniho nepritele.");
        Text(intro, "Kazdy hrac ma svou arenu a v ni cely pocet nepratel vlny. Nepritel, ktery projde, jde na hrad a ubere mu zivoty. "
            "Boss jde po vlastni ceste na vsechny hrace najednou, posledni boss hrad znici.");
        Gap(intro);
        Head(intro, "Goldy a zkusenosti");
        Stat(intro, "Goldy na startu", Gold(cfg.startMoney));
        Stat(intro, "Prijem po vlne", Gold(cfg.incomeBase) + (cfg.incomeStepWaves ? ", roste o 1 g kazde " + Num(cfg.incomeStepWaves) + " vlny" : ""));
        Text(intro, "Goldy za zabiti dostava hrac, v jehoz arene nepritel padl. Zkusenosti jsou v encyklopedii uz prepoctene, "
            "kazdy level hrdiny je bod talentu a vyber karty kouzla.");
        Gap(intro);
        Head(intro, "Obtiznost");
        Text(intro, "Zivoty nepratel v encyklopedii plati pro hrdiny na levelu 1."
            + (cfg.enemyHealthLevelPct ? " Za kazdy level prumerneho hrdiny ve hre maji nepratele o " + Num(cfg.enemyHealthLevelPct) + " % zivotu vic." : "")
            + " Zivoty bosse se nasobi poctem hracu.");
        Text(intro, "Odolnost fyzicka snizuje fyzicke poskozeni (zbrane, vetsina jednotek), magicka poskozeni kouzel.");
        if (cfg.championFromWave)
        {
            Gap(intro);
            Head(intro, "Elita na zavolani");
            Text(intro, "Od vlny " + Num(cfg.championFromWave) + " jde u Vyvolavace elit zavolat silnejsiho nepritele: "
                + Num(cfg.championHealthPct) + " % zivotu, " + Num(cfg.championDamagePct) + " % poskozeni a " + Num(cfg.championRewardPct)
                + " % odmeny bezneho nepritele vlny, s lepsi sanci na predmet.");
        }

        for (HdWaveInfo const& w : waves)
        {
            CreatureTemplate const* info = sObjectMgr->GetCreatureTemplate(w.entry);
            bool const elite = (w.traits & HD_TRAIT_ELITE) != 0;
            // V seznamu jmeno bez poznamek v zavorkach ("Doomguardi (minibossove, odolni magii)" je moc dlouhe),
            // cele je v nadpisu detailu.
            std::string brief = w.name;
            for (size_t open = brief.find(" ("); open != std::string::npos; open = brief.find(" ("))
            {
                size_t const close = brief.find(')', open);
                if (close == std::string::npos)
                    break;
                brief.erase(open, close - open + 1);
            }
            Entry& e = Add(tab, "w" + Num(w.wave), "", 0, w.boss ? 'r' : (elite ? '4' : 'w'), Num(w.wave) + ". " + brief,
                w.boss ? "boss" : Num(w.TotalCount()) + "x");
            e.title = Clean(Num(w.wave) + ". " + w.name);
            Stat(e, "Nepritel", info ? info->Name : w.name);
            if (w.boss)
                Stat(e, "Zivoty", Num(health(w.health)) + " x pocet hracu");
            else
            {
                Stat(e, "Pocet", Num(w.count) + " na arenu, jeden kazdych " + Sec(w.intervalMs));
                Stat(e, "Zivoty", Num(health(w.health)));
            }
            Stat(e, "Rychlost", Num(uint32(w.speed * 100.0f + 0.5f)) + " %");
            if (w.damage)
                Stat(e, "Rana", Num(damage(w.damage)) + " kazdych " + Sec(w.attackMs));
            Stat(e, "Odolnost", "fyzicka " + Num(w.armorPct) + " %, magicka " + Num(w.resistPct) + " %");
            if (w.boss)
                Stat(e, "Kdyz dojde k hradu", w.wave == waves.back().wave ? "znici hrad" :
                    (w.castleDamage ? "ubere " + Num(w.castleDamage) + " zivotu hradu" : "ubere polovinu zivotu hradu"));
            else
                Stat(e, "Prunik k hradu", "ubere " + Num(w.castleDamage) + " zivotu hradu");
            Stat(e, "Odmena za zabiti", Gold(w.bounty) + ", " + Num(w.xp * cfg.xpPct / 100) + " XP");
            if (w.chestGold)
                Stat(e, "Goldy po vlne", Gold(w.chestGold) + " kazdemu hraci" + std::string(cfg.chests ? " (truhla)" : ""));
            if (w.traits)
            {
                Gap(e);
                Head(e, "Vlastnosti");
                TraitLines(e, w.traits);
            }
            if (!w.groups.empty())
            {
                Gap(e);
                Head(e, "Skupiny navic");
                for (HdWaveGroup const& g : w.groups)
                {
                    Stat(e, Num(g.count) + "x " + g.name, Num(health(w.health) * g.healthPct / 100) + " HP, rana "
                        + Num(damage(w.damage) * g.damagePct / 100) + ", rychlost " + Num(uint32(w.speed * float(g.speedPct) + 0.5f)) + " %");
                    TraitLines(e, g.traits);
                }
            }
            if (w.boss)
                BossAbilities(e, w.entry, cfg);
        }
    }

    // ---- predmety -------------------------------------------------------------------------

    char const* const KIND_NAMES[HD_IK_COUNT] = { "Helma", "Hrudnik", "Nohy", "Boty", "Prsten", "Zbran", "Luk a puska", "Stit", "Trinket" };
    // Kratke nazvy na tlacitka filtru (11 vedle sebe).
    char const* const KIND_FILTERS[HD_IK_COUNT] = { "Helma", "Hrudnik", "Nohy", "Boty", "Prsten", "Zbran", "Strelne", "Stit", "Trinket" };
    char const* const QUALITY_NAMES[4] = { "Uncommon", "Rare", "Epic", "Legendary" };
    char const* const AFFIX_NAMES[HD_AF_COUNT] =
    {
        "", "Stesti", "Zivoty", "Brneni", "Zivoty za 5 s", "Uhyb (%)", "Blok (%)", "Sila bloku", "Sila kouzel", "Sila utoku",
        "Kriticka sance (%)", "Kriticke poskozeni (%)", "Kratsi cooldown schopnosti (%)", "Mana", "Maximalni rage"
    };

    struct AffixRow { char pool = 0; bool pct = false; uint32 lo = 0, hi = 0; };
    struct ItemRow
    {
        HdItemDef def;
        std::string name, descr;
        uint32 armor = 0, block = 0, dmgMin = 0, dmgMax = 0, delay = 0;
    };

    struct AffixTable
    {
        AffixRow rows[HD_AF_COUNT][3];      // podle rarity Uncommon, Rare, Epic

        // Rozsah modifikatoru na kusu: rarita 0 az 3 (Legendary = horni polovina Epic), uroven 1 az 3.
        std::string RangeText(uint8 affix, uint8 quality, uint8 tier, bool staff) const
        {
            AffixRow const& r = rows[affix][std::min<uint8>(quality, 2)];
            if (!r.hi)
                return "";
            uint32 lo = r.lo, hi = r.hi;
            if (staff && affix == HD_AF_SPELL_POWER)
            {
                lo *= HD_STAFF_SPELL_POWER_MULT;
                hi *= HD_STAFF_SPELL_POWER_MULT;
            }
            if (quality >= 3)
                lo = (r.lo + r.hi + 1) / 2;
            float const mult = (r.pct ? HD_AFFIX_TIER_PCT : HD_AFFIX_TIER_FLAT)[std::max<uint8>(1, std::min<uint8>(tier, 3)) - 1];
            auto scale = [mult](uint32 v) { return std::min<uint32>(999, std::max<uint32>(1, uint32(float(v) * mult + 0.5f))); };
            return Range(scale(lo), scale(std::max(lo, hi)));
        }
    };

    bool AffixInClassPool(uint8 affix, uint8 cls)
    {
        auto has = [affix](uint8 const* begin, uint8 const* end) { return std::find(begin, end, affix) != end; };
        switch (cls)
        {
            case CLASS_WARRIOR: return has(std::begin(HD_CLASS_AFFIXES_WARRIOR), std::end(HD_CLASS_AFFIXES_WARRIOR));
            case CLASS_HUNTER:  return has(std::begin(HD_CLASS_AFFIXES_HUNTER), std::end(HD_CLASS_AFFIXES_HUNTER));
            case CLASS_SHAMAN:  return has(std::begin(HD_CLASS_AFFIXES_SHAMAN), std::end(HD_CLASS_AFFIXES_SHAMAN));
            default:            return has(std::begin(HD_CLASS_AFFIXES_CASTER), std::end(HD_CLASS_AFFIXES_CASTER));
        }
    }

    // Modifikatory, ktere kus muze dostat (stejna pravidla jako hd_items.cpp RollIds), s rozsahy pro
    // rarity od first do last (0 Uncommon .. 3 Legendary) na dane urovni.
    void AffixLines(Entry& e, AffixTable const& affixes, HdItemDef const& def, uint8 tier, uint8 first, uint8 last)
    {
        bool const byClass = def.kind == HD_IK_HEAD || def.kind == HD_IK_CHEST || def.kind == HD_IK_LEGS
            || def.kind == HD_IK_FEET || def.kind == HD_IK_RING;
        bool const offensive = def.legendary || def.kind == HD_IK_WEAPON || def.kind == HD_IK_RANGED;
        uint32 const physical = (1 << (CLASS_WARRIOR - 1)) | (1 << (CLASS_HUNTER - 1));
        uint32 const magic = (1 << (CLASS_MAGE - 1)) | (1 << (CLASS_WARLOCK - 1));
        uint32 const shamanBit = 1 << (CLASS_SHAMAN - 1);
        bool const noAttack = def.classMask && !(def.classMask & physical);
        bool const staff = def.kind == HD_IK_WEAPON && noAttack;
        for (uint8 a = 1; a < HD_AF_COUNT; ++a)
        {
            if (!affixes.rows[a][0].hi)
                continue;
            std::string who;
            if (byClass)
            {
                uint8 count = 0, all = 0;
                for (uint8 cls : WIKI_CLASSES)
                {
                    if (def.classMask && !(def.classMask & (1u << (cls - 1))))
                        continue;
                    ++all;
                    if (AffixInClassPool(a, cls))
                    {
                        ++count;
                        who += (who.empty() ? "" : ", ") + std::string(ClassName(cls));
                    }
                }
                if (!count)
                    continue;
                if (count == all)
                    who.clear();
            }
            else
            {
                char const p = affixes.rows[a][0].pool;
                if (!(offensive ? p == 'O' : (p == 'D' || (p == 'S' && def.kind == HD_IK_SHIELD))))
                    continue;
                if (a == HD_AF_ATTACK_POWER && noAttack)
                    continue;
                if (a == HD_AF_SPELL_POWER && def.classMask && !(def.classMask & magic))
                {
                    // Sila kouzel na zbrani Melee a Ranged jen Shamanovi (sekera).
                    if (!(def.classMask & shamanBit))
                        continue;
                    who = "jen Shaman";
                }
            }
            std::string values;
            for (uint8 q = first; q <= last; ++q)
                values += (values.empty() ? "" : " / ") + affixes.RangeText(a, q, tier, staff);
            if (staff && a == HD_AF_SPELL_POWER)
                who = "vzdy";
            Stat(e, AFFIX_NAMES[a], values + (who.empty() ? "" : " (" + who + ")"));
        }
    }

    std::string AffixCountText(uint8 first, uint8 last)
    {
        std::string text;
        for (uint8 q = first; q <= last; ++q)
            text += (text.empty() ? "" : " / ") + Range(HD_AFFIX_COUNT[q][0], HD_AFFIX_COUNT[q][1]);
        return text;
    }

    void BaseStatLine(Entry& e, std::string const& label, ItemRow const& it)
    {
        std::string text;
        if (it.dmgMax && it.delay)
        {
            float const dps = float(it.dmgMin + it.dmgMax) * 0.5f * 1000.0f / float(it.delay);
            text = "poskozeni " + Range(it.dmgMin, it.dmgMax) + ", rychlost " + Sec(it.delay) + ", DPS " + Dec(dps);
        }
        if (it.armor)
            text += (text.empty() ? "" : ", ") + std::string("brneni ") + Num(it.armor);
        if (it.block)
            text += (text.empty() ? "" : ", ") + std::string("sila bloku ") + Num(it.block);
        if (!text.empty())
            Stat(e, label, text);
    }

    void BuildItems(Tab& tab)
    {
        AffixTable affixes;
        if (QueryResult result = HdWorldPQuery("SELECT `affix`, `rarity`, `pool`, `pct`, `min`, `max` FROM `hd_affix`"))
            do
            {
                Field* f = result->Fetch();
                uint32 const a = f[0].Get<uint32>(), rarity = f[1].Get<uint32>();
                if (a >= HD_AF_COUNT || rarity < HD_QUALITY_UNCOMMON || rarity > HD_QUALITY_EPIC)
                    continue;
                AffixRow& r = affixes.rows[a][rarity - HD_QUALITY_UNCOMMON];
                std::string const pool = f[2].Get<std::string>();
                r.pool = pool.empty() ? 'D' : pool[0];
                r.pct = f[3].Get<uint32>() != 0;
                r.lo = f[4].Get<uint32>();
                r.hi = f[5].Get<uint32>();
            } while (result->NextRow());
        // Pool je u vsech rarit stejny, cte se z prvni.
        for (uint8 a = 1; a < HD_AF_COUNT; ++a)
            if (!affixes.rows[a][0].pool)
                affixes.rows[a][0].pool = 'D';

        std::vector<ItemRow> items;
        if (QueryResult result = HdWorldPQuery(
            "SELECT `item`, `kind`, `tier`, `rarity`, `class_mask`, `trinket`, `value`, `cooldown_ms`, `legendary` FROM `hd_item` ORDER BY `item`"))
            do
            {
                Field* f = result->Fetch();
                ItemRow it;
                it.def.item = f[0].Get<uint32>();
                it.def.kind = uint8(f[1].Get<uint32>());
                it.def.tier = uint8(f[2].Get<uint32>());
                it.def.rarity = uint8(f[3].Get<uint32>());
                it.def.classMask = f[4].Get<uint32>();
                it.def.trinket = uint8(f[5].Get<uint32>());
                it.def.value = f[6].Get<uint32>();
                it.def.cooldownMs = f[7].Get<uint32>();
                it.def.legendary = uint8(f[8].Get<uint32>());
                ItemTemplate const* proto = sObjectMgr->GetItemTemplate(it.def.item);
                if (!proto || it.def.kind >= HD_IK_COUNT || it.def.rarity < HD_QUALITY_UNCOMMON || it.def.rarity > HD_QUALITY_LEGENDARY)
                    continue;
                it.name = proto->Name1;
                it.descr = proto->Description;
                it.armor = proto->Armor;
                it.block = proto->Block;
                it.dmgMin = uint32(proto->Damage[0].DamageMin + 0.5f);
                it.dmgMax = uint32(proto->Damage[0].DamageMax + 0.5f);
                it.delay = proto->Delay;
                items.push_back(it);
            } while (result->NextRow());

        // ---- obecne ----
        Entry& intro = Add(tab, "i0", "", 0, 'y', "Jak predmety funguji");
        Head(intro, "Odkud jsou");
        Text(intro, "Predmety padaji z nepratel (bezny nepritel mene casto, miniboss a boss casteji) a kupuji se na Cernem trhu "
            "v arene. Plati jen pro jednu hru. Hrdina dostane jen kusy, ktere unese jeho class.");
        auto shares = [](uint32 const* weights)
        {
            uint32 total = 0;
            for (uint8 i = 0; i < 4; ++i)
                total += weights[i];
            std::string text;
            for (uint8 i = 0; i < 4; ++i)
                text += (text.empty() ? "" : " / ") + Dec(total ? float(weights[i]) * 100.0f / float(total) : 0.0f);
            return text + " %";
        };
        Text(intro, "Sance na raritu bez stesti, v poradi Uncommon / Rare / Epic / Legendary:");
        Stat(intro, "Z nepritele", shares(HD_ITEM_RARITY_WEIGHTS));
        Stat(intro, "Z elity na zavolani", shares(HD_CHAMPION_RARITY_WEIGHTS));
        Stat(intro, "Z bosse", shares(HD_BOSS_RARITY_WEIGHTS));
        Stat(intro, "Na Cernem trhu", shares(HD_MARKET_RARITY_WEIGHTS));
        Text(intro, "Stesti a cislo vlny posouvaji raritu i uroven nahoru. Uroven kusu (1 az 3) roste s vlnou: do vlny 4 jen "
            "uroven 1, od vlny 5 i uroven 2, od vlny 15 i uroven 3 (stesti to uspisi).");
        Gap(intro);
        Head(intro, "Modifikatory");
        Text(intro, "Kazdy kus krome trinketu dostane nahodne modifikatory, ktere se neopakuji. Pocet podle rarity:");
        Stat(intro, "Uncommon / Rare / Epic / Legendary", AffixCountText(0, 3));
        Text(intro, "Helma, hrudnik, nohy, boty a prsten hazi z modifikatoru classy hrdiny, zbrane a legendarni kusy z utocnych, "
            "stit z obrannych a stitovych. Hodnoty se nasobi urovni kusu: cisla x1 / x1,5 / x2, procenta x1 / x1,25 / x1,5. "
            "Legendarni kus ma horni polovinu rozsahu Epic.");
        Text(intro, "U kazdeho kusu v encyklopedii jsou rozsahy uz prepoctene na jeho uroven, v poradi Uncommon / Rare / Epic.");
        Stat(intro, "Stropy z predmetu", "uhyb " + Num(HD_CAP_DODGE) + " %, blok " + Num(HD_CAP_BLOCK) + " %, kriticka sance "
            + Num(HD_CAP_CRIT) + " %, cooldown " + Num(HD_CAP_COOLDOWN) + " %");
        Gap(intro);
        Head(intro, "Cerny trh");
        Text(intro, "Obchodnik v arene ma kazdou vlnu novou nabidku. Zacinas s " + Num(HD_MARKET_SLOTS_START) + " slotem nabidky, dalsi "
            "se kupuji (prvni " + Num(HD_MARKET_SLOT_GOLD) + " g, kazdy dalsi o tolik drazsi, nejvys " + Num(HD_MARKET_SLOTS_MAX)
            + "). Novou nabidku jde koupit za " + Num(HD_MARKET_REFRESH_GOLD) + " g.");
        Stat(intro, "Ceny na vlne 1 (g)", Range(HD_MARKET_PRICE_GOLD[0][0], HD_MARKET_PRICE_GOLD[0][1]) + " / "
            + Range(HD_MARKET_PRICE_GOLD[1][0], HD_MARKET_PRICE_GOLD[1][1]) + " / " + Range(HD_MARKET_PRICE_GOLD[2][0], HD_MARKET_PRICE_GOLD[2][1])
            + " / " + Range(HD_MARKET_PRICE_GOLD[3][0], HD_MARKET_PRICE_GOLD[3][1]) + ", kazda vlna +" + Num(HD_MARKET_PRICE_WAVE_PCT) + " %");
        Text(intro, "Stesti cenu snizuje, nejvys o " + Num(HD_MARKET_MAX_DISCOUNT_PCT) + " %. Obcas je v nabidce zeton prehozeni karet.");

        // ---- bezne kusy: rodina = druh, class a jmeno (uroven), varianty podle rarity ----
        for (uint8 kind = 0; kind < HD_IK_COUNT; ++kind)
        {
            std::string const group = "k" + Num(kind);
            tab.groups.push_back({ group, KIND_FILTERS[kind] });
            if (kind == HD_IK_TRINKET)
                continue;
            std::vector<std::string> done;
            std::vector<ItemRow const*> sorted;
            for (ItemRow const& it : items)
                if (it.def.kind == kind && !it.def.legendary)
                    sorted.push_back(&it);
            std::stable_sort(sorted.begin(), sorted.end(), [](ItemRow const* a, ItemRow const* b)
            {
                if (a->def.classMask != b->def.classMask)
                    return a->def.classMask < b->def.classMask;
                return a->def.tier < b->def.tier;
            });
            for (ItemRow const* first : sorted)
            {
                std::string const key = first->name + "/" + Num(first->def.classMask);
                if (std::find(done.begin(), done.end(), key) != done.end())
                    continue;
                done.push_back(key);
                Entry& e = Add(tab, "i" + Num(first->def.item), group, 0, 'w', first->name, "uroven " + Num(first->def.tier));
                Stat(e, "Druh", KIND_NAMES[kind]);
                Stat(e, "Uroven", Num(first->def.tier) + " ze 3");
                Stat(e, "Pro", ClassMaskText(first->def.classMask));
                Gap(e);
                Head(e, "Zaklad podle rarity");
                for (ItemRow const& it : items)
                    if (it.def.kind == kind && !it.def.legendary && it.name == first->name && it.def.classMask == first->def.classMask)
                        BaseStatLine(e, QUALITY_NAMES[it.def.rarity - HD_QUALITY_UNCOMMON], it);
                if (kind == HD_IK_RING)
                    Text(e, "Prsten nema zakladni staty, jen modifikatory.");
                Gap(e);
                Head(e, "Mozne modifikatory (Uncommon / Rare / Epic)");
                Stat(e, "Pocet", AffixCountText(0, 2));
                AffixLines(e, affixes, first->def, first->def.tier, 0, 2);
            }
        }

        // ---- trinkety: jeden radek na mechaniku, varianty podle rarity ----
        for (uint8 trinket = 1; trinket < HD_TR_COUNT; ++trinket)
        {
            std::vector<ItemRow const*> variants;
            for (ItemRow const& it : items)
                if (it.def.kind == HD_IK_TRINKET && !it.def.legendary && it.def.trinket == trinket)
                    variants.push_back(&it);
            if (variants.empty())
                continue;
            std::sort(variants.begin(), variants.end(), [](ItemRow const* a, ItemRow const* b) { return a->def.rarity < b->def.rarity; });
            // Jmeno bez privlastku rarity ("Opotrebovany", "Zarivy", "Prastary").
            std::string name = variants.back()->name;
            size_t const space = name.find(' ');
            if (space != std::string::npos)
                name = name.substr(space + 1);
            Entry& e = Add(tab, "i" + Num(variants.front()->def.item), "k" + Num(uint32(HD_IK_TRINKET)), 0, 'w', name);
            Stat(e, "Druh", "Trinket");
            Stat(e, "Pro", ClassMaskText(variants.front()->def.classMask));
            Text(e, "Trinket nema modifikatory, jen svou mechaniku. Sila roste s raritou.");
            for (ItemRow const* it : variants)
            {
                Gap(e);
                Head(e, std::string(QUALITY_NAMES[it->def.rarity - HD_QUALITY_UNCOMMON]) + ": " + it->name);
                Text(e, it->descr);
            }
        }

        // ---- legendarni: jeden radek na legendarni mechaniku, varianty podle urovne ----
        tab.groups.push_back({ "kl", "Legenda" });
        for (uint8 legendary = 1; legendary < HD_LG_COUNT; ++legendary)
        {
            std::vector<ItemRow const*> variants;
            for (ItemRow const& it : items)
                if (it.def.legendary == legendary)
                    variants.push_back(&it);
            if (variants.empty())
                continue;
            std::sort(variants.begin(), variants.end(), [](ItemRow const* a, ItemRow const* b) { return a->def.tier < b->def.tier; });
            ItemRow const& first = *variants.front();
            Entry& e = Add(tab, "i" + Num(first.def.item), "kl", 0, '5', first.name, ClassMaskText(first.def.classMask));
            Stat(e, "Druh", KIND_NAMES[first.def.kind]);
            Stat(e, "Pro", ClassMaskText(first.def.classMask));
            Gap(e);
            Head(e, "Legendarni ucinek");
            Text(e, first.descr);
            Text(e, "Legendarni kus pada jen hrdinovi sve class, v urovni podle vlny.");
            bool base = false;
            for (ItemRow const* it : variants)
                if (it->dmgMax || it->armor || it->block)
                {
                    if (!base)
                    {
                        Gap(e);
                        Head(e, "Zaklad podle urovne");
                        base = true;
                    }
                    BaseStatLine(e, "Uroven " + Num(it->def.tier), *it);
                }
            Gap(e);
            Head(e, "Mozne modifikatory (uroven 1 / 2 / 3)");
            Stat(e, "Pocet", AffixCountText(3, 3));
            // Rozsahy pro vsechny tri urovne vedle sebe.
            {
                Entry t1, t2, t3;
                AffixLines(t1, affixes, first.def, 1, 3, 3);
                AffixLines(t2, affixes, first.def, 2, 3, 3);
                AffixLines(t3, affixes, first.def, 3, 3, 3);
                for (size_t i = 0; i < t1.detail.size() && i < t2.detail.size() && i < t3.detail.size(); ++i)
                {
                    // "WD;s;Nazev: a (kdo)" -> hodnoty tri urovni za sebou.
                    auto value = [](std::string const& line)
                    {
                        size_t const colon = line.find(": ");
                        std::string v = colon == std::string::npos ? "" : line.substr(colon + 2);
                        size_t const paren = v.find(" (");
                        return paren == std::string::npos ? v : v.substr(0, paren);
                    };
                    std::string const& line = t1.detail[i];
                    size_t const colon = line.find(": ");
                    size_t const paren = line.find(" (", colon == std::string::npos ? 0 : colon);
                    std::string const tail = paren == std::string::npos ? "" : line.substr(paren);
                    e.detail.push_back(line.substr(0, colon == std::string::npos ? line.size() : colon) + ": " + value(t1.detail[i]) + " / "
                        + value(t2.detail[i]) + " / " + value(t3.detail[i]) + tail);
                }
            }
        }
    }

    // ---- hrdinove -------------------------------------------------------------------------

    char const* const CATEGORY_TITLES[HD_BOOK_CATEGORIES] = { "Kouzla na jeden cil", "Plosna kouzla", "Podpora", "Obrana" };
    char const* const RARITY_NAMES[HD_RARITIES] = { "Common", "Uncommon", "Rare", "Epic", "Legendary" };
    char const* const OP_NAMES[HD_OPS] =
    {
        "Poskozeni +%", "Sila +%", "Cooldown -%", "Cena -%", "Sesilani -%", "Trvani +%", "Plocha +%", "Kriticky zasah +%",
        "Cile navic", "Kriticke poskozeni +%"
    };

    struct TalentRow
    {
        uint32 id = 0;
        uint8 cls = 0, tree = 0, tier = 0, col = 0, maxRank = 0, effect = 0;
        uint32 value = 0, base = 0, req1 = 0, req2 = 0;
        std::string name, descr;
        std::vector<uint32> spells;
    };

    std::string OpValues(uint8 op)
    {
        std::string text;
        for (uint8 r = 0; r < HD_RARITIES; ++r)
            text += (text.empty() ? "" : " / ") + (HD_OP_VALUES[op][r] ? Num(HD_OP_VALUES[op][r]) : std::string("-"));
        return text;
    }

    // Popis talentu s hodnotami vsech ranku misto %d ("5 / 10 / 15").
    std::string TalentText(TalentRow const& t)
    {
        std::string values;
        for (uint8 rank = 1; rank <= t.maxRank; ++rank)
            values += (values.empty() ? "" : " / ") + Num(t.base + t.value * rank);
        std::string text = t.descr;
        size_t const at = text.find("%d");
        if (at != std::string::npos)
            text.replace(at, 2, values);
        return text;
    }

    char const* SpellWikiText(uint32 spell)
    {
        for (HdWikiSpellText const& t : HD_WIKI_SPELL_TEXTS)
            if (t.spell == spell)
                return t.text;
        return "";
    }

    void SpellDetail(Entry& e, HdBookSpell const& book, std::vector<TalentRow> const& talents, bool root)
    {
        Stat(e, "Class", ClassName(book.cls));
        Stat(e, "Druh", CATEGORY_TITLES[book.cat]);
        if (root)
            Stat(e, "Startovni kouzlo", "ano, da ho koren stromu talentu");
        if (SpellInfo const* spell = sSpellMgr->GetSpellInfo(book.spell))
        {
            uint32 const cast = spell->CalcCastTime();
            Stat(e, "Sesilani", cast ? Sec(cast) : "okamzite");
            uint32 const cd = std::max(spell->RecoveryTime, spell->CategoryRecoveryTime);
            if (cd)
                Stat(e, "Cooldown", Sec(cd));
            if (spell->ManaCost)
                Stat(e, "Cena", Num(spell->PowerType == POWER_RAGE ? spell->ManaCost / 10 : spell->ManaCost)
                    + (spell->PowerType == POWER_RAGE ? " rage" : " many"));
            else if (spell->ManaCostPercentage)
                Stat(e, "Cena", Num(spell->ManaCostPercentage) + " % zakladni many");
            float const range = spell->GetMaxRange(false);
            if (range > 6.0f)
                Stat(e, "Dosah", Dec(range) + " yd");
            else if (range > 0.0f)
                Stat(e, "Dosah", "zblizka");
        }
        if (book.durationMs)
            Stat(e, "Trvani", Sec(book.durationMs));
        if (book.radius)
            Stat(e, "Polomer", Num(book.radius) + " yd");
        std::string const type = HdSpellbook::WikiDamageType(book.spell);
        if (!type.empty())
            Stat(e, "Typ poskozeni", type);
        Gap(e);
        Head(e, "Popis");
        Text(e, SpellWikiText(book.spell));

        Gap(e);
        Head(e, "Vylepseni z karet");
        Text(e, "Karta vylepseni prida kouzlu jedno z techto vylepseni (ktere, je nahoda). Hodnota je dana raritou karty: "
            "Common / Uncommon / Rare / Epic / Legendary.");
        for (uint8 op = 0; op < HD_OPS; ++op)
            if (book.ops & (1 << op))
                Stat(e, OP_NAMES[op], op == HD_OP_TARGETS ? "+1 za kartu (Uncommon a lepsi), nejvys +" + Num(HD_MAX_EXTRA_TARGETS) : OpValues(op));
        std::string const legend = HdSpellbook::WikiLegend(book);
        if (!legend.empty())
        {
            Stat(e, "Legendarni karta", legend);
            Text(e, "Legendarni karta da kouzlu tento ucinek. Kdyz ho uz ma, da bezne vylepseni v legendarni hodnote.");
        }

        bool any = false;
        for (TalentRow const& t : talents)
            if (t.cls == book.cls && std::find(t.spells.begin(), t.spells.end(), book.spell) != t.spells.end())
            {
                if (!any)
                {
                    Gap(e);
                    Head(e, "Talenty k tomuto kouzlu");
                    any = true;
                }
                Link(e, "t" + Num(t.id), 0, false, t.name);
            }
    }

    void BuildHeroes(Tab& tab)
    {
        std::vector<TalentRow> talents;
        if (QueryResult result = HdWorldPQuery(
            "SELECT `id`, `class`, `tree`, `tier`, `col`, `max_rank`, `effect`, `value`, `base`, `name`, `descr`, `spells`, `req1`, `req2` "
            "FROM `hd_talent` ORDER BY `class`, `tree`, `tier`, `col`"))
            do
            {
                Field* f = result->Fetch();
                TalentRow t;
                t.id = f[0].Get<uint32>();
                t.cls = uint8(f[1].Get<uint32>());
                t.tree = uint8(f[2].Get<uint32>());
                t.tier = uint8(f[3].Get<uint32>());
                t.col = uint8(f[4].Get<uint32>());
                t.maxRank = uint8(f[5].Get<uint32>());
                t.effect = uint8(f[6].Get<uint32>());
                t.value = f[7].Get<uint32>();
                t.base = f[8].Get<uint32>();
                t.name = f[9].Get<std::string>();
                t.descr = f[10].Get<std::string>();
                std::string const list = f[11].Get<std::string>();
                for (size_t at = 0; at < list.size();)
                {
                    size_t const end = std::min(list.find(',', at), list.size());
                    if (uint32 const spell = uint32(atoi(list.substr(at, end - at).c_str())))
                        t.spells.push_back(spell);
                    at = end + 1;
                }
                t.req1 = f[12].Get<uint32>();
                t.req2 = f[13].Get<uint32>();
                talents.push_back(t);
            } while (result->NextRow());
        std::map<std::pair<uint8, uint8>, std::string> trees;
        if (QueryResult result = HdWorldPQuery("SELECT `class`, `tree`, `name` FROM `hd_talent_tree`"))
            do
            {
                Field* f = result->Fetch();
                trees[{ uint8(f[0].Get<uint32>()), uint8(f[1].Get<uint32>()) }] = f[2].Get<std::string>();
            } while (result->NextRow());
        auto talentName = [&](uint32 id) -> std::string
        {
            for (TalentRow const& t : talents)
                if (t.id == id)
                    return t.name;
            return "";
        };
        auto isRoot = [&](uint32 spell)
        {
            for (TalentRow const& t : talents)
                if (t.effect == HD_TE_START_SPELL && !t.spells.empty() && t.spells.front() == spell)
                    return true;
            return false;
        };

        Entry& intro = Add(tab, "h0", "", 0, 'y', "Jak hrdinove funguji");
        Head(intro, "Kouzla");
        Text(intro, "Hrdina zacina bez kouzla. Prvni si vybere na kartach: startovni kouzlo jednoho ze dvou stromu talentu. "
            "Za kazdy novy level pak vybira ze " + Num(HD_BOOK_CARDS) + " karet: nove kouzlo, nebo vylepseni kouzla, ktere uz ma.");
        Stat(intro, "Nejvic kouzel", Num(HD_MAX_HERO_SPELLS));
        Stat(intro, "Nejvyssi rank kouzla", Num(HD_MAX_SPELL_RANK) + " (kazde vylepseni +1)");
        Stat(intro, "Prehozeni karet", Num(HD_CARD_REROLLS_START) + " na zacatku hry, dalsi ze zetonu");
        Text(intro, "Knizka kouzel da vyber navic. Kouzlo, na ktere mas nauceny talent, nabizeji karty " + Num(HD_TALENT_CARD_WEIGHT_MULT) + "x casteji.");
        Gap(intro);
        Head(intro, "Rarita karet");
        Stat(intro, "Sance bez stesti (%)", Num(HD_RARITY_WEIGHTS[0]) + " / " + Num(HD_RARITY_WEIGHTS[1]) + " / " + Num(HD_RARITY_WEIGHTS[2])
            + " / " + Num(HD_RARITY_WEIGHTS[3]) + " / " + Num(HD_RARITY_WEIGHTS[4]));
        Text(intro, "V poradi Common / Uncommon / Rare / Epic / Legendary. Stesti (talenty, predmety) posouva sance k lepsim raritam.");
        Gap(intro);
        Head(intro, "Hodnoty vylepseni podle rarity karty");
        for (uint8 op = 0; op < HD_OPS; ++op)
            Stat(intro, OP_NAMES[op], op == HD_OP_TARGETS ? "+1 za kartu (Uncommon a lepsi), nejvys +" + Num(HD_MAX_EXTRA_TARGETS) : OpValues(op));
        Text(intro, "Ktere vylepseni karta nabidne, je nahoda, kazde kouzlo ma ale svuj seznam moznych vylepseni (v jeho detailu). "
            "Cooldown, cenu a sesilani jde snizit nejvys o " + Num(HD_MAX_REDUCTION_PCT) + " %.");
        Gap(intro);
        Head(intro, "Talenty");
        Text(intro, "Za kazdy level jeden bod, prvni uz na levelu 1. Talenty plati jen pro jednu hru. Kazda class ma dva stromy: "
            "nahore koren (startovni kouzlo, vzit jde jen jeden), pod nim prvni talent, dve vetve a dole vrchol. Dalsi talent se "
            "odemkne, az ma predchozi plny rank.");

        for (uint8 cls : WIKI_CLASSES)
        {
            std::string const group = "c" + Num(cls);
            tab.groups.push_back({ group, ClassName(cls) });
            for (uint8 cat = 0; cat < HD_BOOK_CATEGORIES; ++cat)
            {
                bool head = false;
                for (HdBookSpell const& book : HD_BOOK_SPELLS)
                {
                    if (book.cls != cls || book.cat != cat)
                        continue;
                    if (!head)
                    {
                        Add(tab, "", group, 0, 'd', CATEGORY_TITLES[cat]);
                        head = true;
                    }
                    bool const root = isRoot(book.spell);
                    Entry& e = Add(tab, "s" + Num(book.spell), group, 1, root ? 'y' : 'w', book.name, root ? "startovni" : "");
                    SpellDetail(e, book, talents, root);
                }
            }
            for (uint8 tree = 1; tree <= 2; ++tree)
            {
                auto name = trees.find({ cls, tree });
                Add(tab, "", group, 0, 'd', "Talenty: " + (name != trees.end() ? name->second : Num(tree)));
                for (TalentRow const& t : talents)
                {
                    if (t.cls != cls || t.tree != tree)
                        continue;
                    bool const root = t.effect == HD_TE_START_SPELL;
                    Entry& e = Add(tab, "t" + Num(t.id), group, 1, root ? 'y' : 'w', t.name, root ? "koren" : "0/" + Num(t.maxRank));
                    Stat(e, "Class", ClassName(cls));
                    Stat(e, "Strom", name != trees.end() ? name->second : Num(tree));
                    Stat(e, "Rada", Num(t.tier));
                    Stat(e, "Ranku", Num(t.maxRank));
                    if (root)
                        Stat(e, "Vyzaduje", "nic, je to prvni talent hry");
                    else if (t.req1)
                    {
                        std::string req = talentName(t.req1);
                        if (t.req2)
                            req += " nebo " + talentName(t.req2);
                        Stat(e, "Vyzaduje", req + " (plny rank)");
                    }
                    else
                        Stat(e, "Vyzaduje", "koren nektereho stromu");
                    Gap(e);
                    Head(e, "Popis");
                    Text(e, TalentText(t));
                    if (t.maxRank > 1 && t.descr.find("%d") != std::string::npos)
                        Text(e, "Hodnoty jsou pro rank 1 az " + Num(t.maxRank) + ".");
                    bool any = false;
                    for (uint32 const spell : t.spells)
                        if (HdBookSpell const* book = HdFindBookSpell(spell))
                        {
                            if (!any)
                            {
                                Gap(e);
                                Head(e, root ? "Startovni kouzlo" : "Kouzla, kterych se tyka");
                                any = true;
                            }
                            Link(e, "s" + Num(spell), 0, false, book->name);
                        }
                }
            }
        }
    }

    // ---- sestaveni a odeslani -------------------------------------------------------------

    void Build()
    {
        for (Tab& tab : s_tabs)
            tab = Tab();
        // Tabulky hry bez hradu: jen data, zadna hra.
        HdGame data(nullptr);
        data.LoadWikiData();
        BuildUnits(s_tabs[TAB_UNITS], data);
        BuildItems(s_tabs[TAB_ITEMS]);
        BuildHeroes(s_tabs[TAB_HEROES]);
        BuildWaves(s_tabs[TAB_WAVES], data);
        // Zprava addonu ma omezenou delku: delsi radek uriznout (texty se lamou driv, tohle je pojistka).
        for (Tab& tab : s_tabs)
            for (Entry& e : tab.entries)
                for (std::string& line : e.detail)
                    if (line.size() > HD_WIKI_LINE_MAX)
                        line.resize(HD_WIKI_LINE_MAX);
        s_built = GameTime::GetGameTime().count();
    }

    // Odpoved na prikaz jako radky (pod zamkem).
    std::vector<std::string> Answer(std::string const& command)
    {
        std::vector<std::string> out;
        if (command.size() < 3 || command.size() > 40 || command[1] != ';')
            return out;
        std::lock_guard<std::mutex> guard(s_mutex);
        time_t const now = GameTime::GetGameTime().count();
        if (!s_built || now - s_built > HD_WIKI_CACHE_S)
            Build();
        uint32 const tabNo = uint32(atoi(command.c_str() + 2));
        if (tabNo < 1 || tabNo > HD_WIKI_TABS)
            return out;
        Tab const& tab = s_tabs[tabNo];
        std::string const no = Num(tabNo);
        if (command[0] == 'L')
        {
            out.push_back("WB;" + no);
            for (auto const& g : tab.groups)
                out.push_back("WG;" + g.first + ";" + Clean(g.second));
            for (Entry const& e : tab.entries)
                out.push_back("WE;" + e.id + ";" + e.group + ";" + Num(e.indent) + ";" + std::string(1, e.color) + ";" + e.name + ";" + e.note);
            out.push_back("WX;" + no);
        }
        else if (command[0] == 'D')
        {
            size_t const sep = command.find(';', 2);
            std::string const id = sep == std::string::npos ? "" : command.substr(sep + 1);
            for (Entry const& e : tab.entries)
                if (!id.empty() && e.id == id)
                {
                    out.push_back("WDB;" + no + ";" + e.id + ";" + std::string(1, e.color) + ";" + (e.title.empty() ? e.name : e.title));
                    out.insert(out.end(), e.detail.begin(), e.detail.end());
                    out.push_back("WDX;" + no + ";" + e.id);
                    break;
                }
        }
        return out;
    }
}

void HdWiki::HandleMenu(WorldSession* pSession, std::string const& text)
{
    if (!pSession)
        return;
    std::vector<std::string> lines;
    if (text.size() > 2)
        lines = Answer(text.substr(2));
    // Klient v menu ceka na radek LE za kazdym prikazem.
    lines.push_back("LE");
    for (std::string const& line : lines)
    {
        WorldPacket data(SMSG_DBLOOKUP, line.size() + 1);
        data << line;
        pSession->SendPacket(&data);
    }
}

void HdWiki::HandleGame(Player* pPlayer, std::string const& command)
{
    if (!pPlayer)
        return;
    for (std::string const& line : Answer(command))
        HdSendAddonTo(pPlayer, line);
}
