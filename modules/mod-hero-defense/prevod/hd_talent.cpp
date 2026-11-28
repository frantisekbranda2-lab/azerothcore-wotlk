/*
 * Hero Defense - talenty ve hre. Popis v hd_talent.h.
 */

#include "scriptPCH.h"
#include "hd_talent.h"
#include "hd_game.h"
#include "hd_spellbook.h"
#include "hd_enemy.h"
#include "hd_shaman.h"
#include "Chat.h"

using namespace HeroDefense;

namespace
{
    struct TalentDef
    {
        uint32 id = 0;
        uint8 cls = 0;
        uint8 tree = 0;
        uint8 tier = 0;
        uint8 col = 0;
        uint8 maxRank = 0;
        uint8 effect = 0;
        uint32 value = 0;
        uint32 base = 0;                // hodnota = base + value x rank
        std::vector<uint32> spells;     // kouzla, kterych se talent tyka (talenty kouzel)
        uint32 req1 = 0, req2 = 0;      // navaznost: plny rank req1 (nebo req2, kdyz je take)
        std::string icon, name, descr;

        uint32 Value(uint8 rank) const { return rank ? base + value * rank : 0; }
        bool Affects(uint32 spell) const { return std::find(spells.begin(), spells.end(), spell) != spells.end(); }
    };

    std::map<uint32, TalentDef> s_defs;                         // podle id
    std::map<std::pair<uint8, uint8>, std::string> s_trees;     // (class, strom) -> nazev
    bool s_loaded = false;

    // Naucene ranky podle hrace (jen po dobu hry).
    std::map<ObjectGuid, std::map<uint32, uint8>> s_ranks;
    // Objekt hrace, na kterem jsou ucinky na statech. Po odhlaseni a prihlaseni je to novy
    // objekt bez nich: ucinky se nastavi znovu (EnsureApplied), reset je z noveho neodecte.
    std::map<ObjectGuid, Player const*> s_appliedTo;
    // Rozehrane talenty (jen po dobu hry). Hunter: pripraveny cil navic pro Arcane Shot (Arcane potential)
    // a do kdy plati uspesny hod Dazing Multishot (cas serveru v ms, 0 = neplati).
    struct Runtime
    {
        bool arcaneNext = false;
        uint32 dazeUntil = 0;
        bool nightfall = false;     // Warlock: pristi Shadow Bolt da dvojnasobek
        bool clearcast = false;     // Mage: pristi kouzlo nestoji manu
        uint32 impactUntil = 0;     // Mage: do kdy plati uspesny hod Impact (jako dazeUntil)
        uint32 combustion = 0;      // Mage: kolik ohnivych zasahu bez kritu v rade
        uint32 combustionUntil = 0; //       a do kdy plati (kazdy dalsi zasah trvani obnovi)
        struct IceAge { float x, y, z, radius; uint32 at; };
        std::vector<IceAge> iceAges;    // Mage: kde a kdy skonci Blizzard (cas serveru v ms)
        uint32 rampagePct = 0;      // Warrior: bonus poskozeni za zabiti
        uint32 rampageUntil = 0;    //          a do kdy plati
        bool bastionUsed = false;   // Warrior: Last bastion uz v teto vlne zachranil
    };
    std::map<ObjectGuid, Runtime> s_runtime;

    // Cas serveru v ms pretece jednou za 49 dni: "jeste neni" se pozna rozdilem. 0 = nenastaveno.
    bool Before(uint32 until)
    {
        return until && int32(until - WorldTimer::getMSTime()) > 0;
    }

    uint32 After(uint32 ms)
    {
        uint32 const at = WorldTimer::getMSTime() + ms;
        return at ? at : 1;
    }

    bool HasRootIn(std::map<uint32, uint8> const& ranks)
    {
        for (auto const& r : ranks)
        {
            auto def = s_defs.find(r.first);
            if (r.second && def != s_defs.end() && def->second.effect == HD_TE_START_SPELL)
                return true;
        }
        return false;
    }

    // Zprava addonu (hd_game_client.cpp, HdSendAddonTo).
    void Send(Player* pPlayer, std::string const& message)
    {
        HdSendAddonTo(pPlayer, message);
    }

    // Ucinek jednoho ranku na statech hrace (zdravi, mana, brneni, kriticky zasah).
    void ApplyStat(Player* pPlayer, TalentDef const& def, bool apply)
    {
        float const value = float(def.value);
        switch (def.effect)
        {
            case HD_TE_HEALTH:
                pPlayer->HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_PCT, value, apply);
                break;
            case HD_TE_MANA:
                pPlayer->HandleStatModifier(UNIT_MOD_MANA, TOTAL_PCT, value, apply);
                break;
            case HD_TE_ARMOR:
                pPlayer->HandleStatModifier(UNIT_MOD_ARMOR, TOTAL_PCT, value, apply);
                break;
            case HD_TE_CRIT:
                pPlayer->HandleBaseModValue(CRIT_PERCENTAGE, FLAT_MOD, value, apply);
                pPlayer->HandleBaseModValue(RANGED_CRIT_PERCENTAGE, FLAT_MOD, value, apply);
                break;
            case HD_TE_OFFHAND:
                // Shaman, Dual wield: vedlejsi ruka dava 50 % poskozeni zbrane (jadro); kazdy rank ji nasobi
                // (hodnota 20 = x 1,2: 60 % a 72 %).
                pPlayer->HandleStatModifier(UNIT_MOD_DAMAGE_OFFHAND, TOTAL_PCT, value, apply);
                break;
            default:
                break;  // poskozeni, goldy, XP pocita hra (Pct)
        }
    }

    uint32 Spent(std::map<uint32, uint8> const& ranks)
    {
        uint32 points = 0;
        for (auto const& r : ranks)
            points += r.second;
        return points;
    }

    // Ucinky naucenych talentu na tento objekt hrace, pokud na nem jeste nejsou.
    void EnsureApplied(Player* pPlayer)
    {
        ObjectGuid const guid = pPlayer->GetObjectGuid();
        auto it = s_ranks.find(guid);
        if (it == s_ranks.end() || s_appliedTo[guid] == pPlayer)
            return;
        for (auto const& r : it->second)
        {
            auto def = s_defs.find(r.first);
            if (def == s_defs.end())
                continue;
            for (uint8 i = 0; i < r.second; ++i)
                ApplyStat(pPlayer, def->second, true);
        }
        s_appliedTo[guid] = pPlayer;
    }
}

void HdTalents::Load()
{
    s_defs.clear();
    s_trees.clear();
    s_loaded = true;
    if (std::unique_ptr<QueryResult> result = WorldDatabase.Query(
        "SELECT `id`, `class`, `tree`, `tier`, `col`, `max_rank`, `effect`, `value`, `icon`, `name`, `descr`, "
        "`base`, `spells`, `req1`, `req2` FROM `hd_talent`"))
    {
        do
        {
            Field* f = result->Fetch();
            TalentDef def;
            def.id = f[0].GetUInt32();
            def.cls = f[1].GetUInt8();
            def.tree = f[2].GetUInt8();
            def.tier = f[3].GetUInt8();
            def.col = f[4].GetUInt8();
            def.maxRank = f[5].GetUInt8();
            def.effect = f[6].GetUInt8();
            def.value = f[7].GetUInt32();
            def.icon = f[8].GetCppString();
            def.name = f[9].GetCppString();
            def.descr = f[10].GetCppString();
            def.base = f[11].GetUInt32();
            // spells: cisla kouzel oddelena carkou.
            std::string const list = f[12].GetCppString();
            for (size_t at = 0; at < list.size();)
            {
                size_t const end = std::min(list.find(',', at), list.size());
                if (uint32 const spell = uint32(atoi(list.substr(at, end - at).c_str())))
                    def.spells.push_back(spell);
                at = end + 1;
            }
            def.req1 = f[13].GetUInt32();
            def.req2 = f[14].GetUInt32();
            s_defs[def.id] = def;
        } while (result->NextRow());
    }
    else
        sLog.Out(LOG_BASIC, LOG_LVL_ERROR, "HeroDefense: tabulka hd_talent je prazdna nebo chybi (hero_defense_talents.sql)");

    if (std::unique_ptr<QueryResult> result = WorldDatabase.Query("SELECT `class`, `tree`, `name` FROM `hd_talent_tree`"))
    {
        do
        {
            Field* f = result->Fetch();
            s_trees[std::make_pair(f[0].GetUInt8(), f[1].GetUInt8())] = f[2].GetCppString();
        } while (result->NextRow());
    }
}

uint32 HdTalents::Pct(ObjectGuid player, HdTalentEffect effect)
{
    auto it = s_ranks.find(player);
    if (it == s_ranks.end())
        return 0;
    uint32 total = 0;
    for (auto const& r : it->second)
    {
        auto def = s_defs.find(r.first);
        if (def != s_defs.end() && def->second.effect == effect)
            total += def->second.Value(r.second);
    }
    return total;
}

uint32 HdTalents::SpellValue(ObjectGuid player, HdTalentEffect effect, uint32 spellId)
{
    auto it = s_ranks.find(player);
    if (it == s_ranks.end())
        return 0;
    uint32 total = 0;
    for (auto const& r : it->second)
    {
        auto def = s_defs.find(r.first);
        if (def != s_defs.end() && def->second.effect == effect && def->second.Affects(spellId))
            total += def->second.Value(r.second);
    }
    return total;
}

void HdTalents::Reset(Player* pPlayer)
{
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    s_runtime.erase(guid);
    auto it = s_ranks.find(guid);
    if (it == s_ranks.end())
        return;
    bool const applied = s_appliedTo[guid] == pPlayer;
    s_appliedTo.erase(guid);
    for (auto const& r : it->second)
    {
        if (!applied)
            break;
        auto def = s_defs.find(r.first);
        if (def == s_defs.end())
            continue;
        for (uint8 i = 0; i < r.second; ++i)
            ApplyStat(pPlayer, def->second, false);
    }
    s_ranks.erase(it);
    HdSpellbook::Refresh(pPlayer);      // modifikatory kouzel bez talentu
    SendState(pPlayer);
}

char const* HdTalents::Learn(Player* pPlayer, uint32 id)
{
    if (!s_loaded)
        Load();
    auto def = s_defs.find(id);
    if (def == s_defs.end() || def->second.cls != pPlayer->GetClass())
        return "Tento talent nepatri tve class.";

    EnsureApplied(pPlayer);
    std::map<uint32, uint8>& ranks = s_ranks[pPlayer->GetObjectGuid()];
    s_appliedTo[pPlayer->GetObjectGuid()] = pPlayer;
    uint8& rank = ranks[id];
    if (rank >= def->second.maxRank)
        return "Talent uz ma nejvyssi rank.";
    if (Spent(ranks) >= pPlayer->GetLevel())
        return "Nemas volny bod talentu (dalsi s levelem).";
    // Koren (startovni kouzlo): jen jeden za hru a prvni talent vubec.
    bool const root = def->second.effect == HD_TE_START_SPELL;
    bool const hasRoot = HasRootIn(ranks);
    if (root && hasRoot)
        return "Startovni kouzlo uz mas, vzit jde jen jedno.";
    if (!root && !hasRoot)
        return "Nejdriv vyber startovni kouzlo (horni talent jednoho ze stromu).";
    // Navaznost: plny rank predchoziho talentu (u dvou staci jeden). Prvnimu talentu stromu staci koren.
    if (def->second.req1 || def->second.req2)
    {
        auto full = [&](uint32 req)
        {
            auto need = s_defs.find(req);
            auto have = ranks.find(req);
            return need != s_defs.end() && have != ranks.end() && have->second >= need->second.maxRank;
        };
        if (!full(def->second.req1) && !full(def->second.req2))
            return "Nejdriv nauc predchozi talent ve vetvi na plny rank.";
    }

    ++rank;
    ApplyStat(pPlayer, def->second, true);
    if (root && !def->second.spells.empty())
    {
        HdSpellbook::GrantStart(pPlayer, def->second.spells.front());
        // Shaman: startovni zbrane podle stromu (dve sekery nebo hul), Restoration upozorneni.
        HdShaman::OnRoot(pPlayer, def->second.spells.front());
    }
    HdSpellbook::Refresh(pPlayer);      // talenty kouzel: modifikatory kouzel znovu
    return nullptr;
}

void HdTalents::SendDefinitions(Player* pPlayer)
{
    if (!s_loaded)
        Load();
    char buf[512];
    for (uint8 tree = 1; tree <= 2; ++tree)
    {
        auto name = s_trees.find(std::make_pair(uint8(pPlayer->GetClass()), tree));
        snprintf(buf, sizeof(buf), "TT;%u;%s", uint32(tree), name != s_trees.end() ? name->second.c_str() : "?");
        Send(pPlayer, buf);
    }
    for (auto const& d : s_defs)
    {
        TalentDef const& def = d.second;
        if (def.cls != pPlayer->GetClass())
            continue;
        snprintf(buf, sizeof(buf), "TD;%u;%u;%u;%u;%u;%s;%s;%s;%u;%u;%u;%u;%u", def.id, uint32(def.tree), uint32(def.tier),
            uint32(def.col), uint32(def.maxRank), def.icon.c_str(), def.name.c_str(), def.descr.c_str(), def.value,
            def.base, def.req1, def.req2, uint32(def.effect == HD_TE_START_SPELL ? 1 : 0));
        Send(pPlayer, buf);
    }
}

void HdTalents::SendState(Player* pPlayer)
{
    EnsureApplied(pPlayer);
    std::string list;
    uint32 spent = 0;
    auto it = s_ranks.find(pPlayer->GetObjectGuid());
    if (it != s_ranks.end())
    {
        for (auto const& r : it->second)
        {
            if (!r.second)
                continue;
            if (!list.empty())
                list += ",";
            list += std::to_string(r.first) + ":" + std::to_string(r.second);
            spent += r.second;
        }
    }
    uint32 const level = pPlayer->GetLevel();
    Send(pPlayer, "TS;" + std::to_string(level > spent ? level - spent : 0) + ";" + std::to_string(level) + ";" + list);
}

// ---- talenty Huntera ----------------------------------------------------------------------------

void HdTalents::OnCast(Player* pPlayer, SpellEntry const* pSpell)
{
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    if (s_ranks.find(guid) == s_ranks.end())
        return;
    // Rapid mana: dokud bezi Rychle utoky, strela (kouzla talentu, bez pasti) s sanci vrati manu.
    if (uint32 const chance = SpellValue(guid, HD_TE_RAPID_MANA, pSpell->Id))
        if (pPlayer->HasAura(HD_SPELL_QUICK_ATTACKS) && roll_chance_i(int32(chance)))
            pPlayer->EnergizeBySpell(pPlayer, HD_SPELL_QUICK_ATTACKS, int32(HD_TALENT_RAPID_MANA), POWER_MANA);
    // Dazing Multishot: jeden hod na seslani, plati pro vsechny cile te salvy (hd_enemyAI::SpellHit).
    if (pSpell->Id == HD_SPELL_MULTI_SHOT)
        if (uint32 const chance = Pct(guid, HD_TE_MULTI_DAZE))
            s_runtime[guid].dazeUntil = roll_chance_i(int32(chance)) ? After(HD_TALENT_DAZE_WINDOW_MS) : 0;
    // Impact: totez pro Flamestrike (omraceni pri dopadu).
    if (pSpell->Id == HD_TALENT_SPELL_FLAMESTRIKE)
        if (uint32 const chance = Pct(guid, HD_TE_IMPACT))
            s_runtime[guid].impactUntil = roll_chance_i(int32(chance)) ? After(HD_TALENT_DAZE_WINDOW_MS) : 0;
    // Clearcasting: pripravene kouzlo zdarma vrati manu tomuto seslani (jadro ji uz strhlo); pak hod za
    // toto seslani (kouzlo, ktere sanci spustilo, zdarma neni).
    auto rt = s_runtime.find(guid);
    if (rt != s_runtime.end() && rt->second.clearcast && pPlayer->GetPowerType() == POWER_MANA)
    {
        rt->second.clearcast = false;
        uint32 const cost = Spell::CalculatePowerCost(pSpell, pPlayer, nullptr, nullptr, false);
        if (cost)
            pPlayer->ModifyPower(POWER_MANA, int32(cost));
    }
    if (uint32 const chance = SpellValue(guid, HD_TE_CLEARCAST, pSpell->Id))
        if (roll_chance_i(int32(chance)) && !s_runtime[guid].clearcast)
        {
            s_runtime[guid].clearcast = true;
            Send(pPlayer, "PX;S;Spell_Shadow_ManaBurn;Clearcasting: kouzlo zdarma");
        }
}

uint32 HdTalents::TakeArcaneBonus(Player* pPlayer)
{
    auto it = s_runtime.find(pPlayer->GetObjectGuid());
    if (it == s_runtime.end() || !it->second.arcaneNext)
        return 0;
    it->second.arcaneNext = false;
    return Pct(pPlayer->GetObjectGuid(), HD_TE_ARCANE_POTENTIAL);
}

void HdTalents::OnSpellDamage(Player* pPlayer, Unit* /*pVictim*/, SpellEntry const* pSpell, uint32 /*damage*/, bool crit)
{
    // Arcane potential: kriticky zasah Arcane Shot (i strely na cil navic) pripravi cil navic pro pristi.
    if (crit && pPlayer && pSpell && pSpell->Id == HD_SPELL_ARCANE_SHOT
        && Pct(pPlayer->GetObjectGuid(), HD_TE_ARCANE_POTENTIAL))
        s_runtime[pPlayer->GetObjectGuid()].arcaneNext = true;
}

bool HdTalents::DazeActive(Player* pPlayer)
{
    auto it = s_runtime.find(pPlayer->GetObjectGuid());
    return it != s_runtime.end() && Before(it->second.dazeUntil);
}

bool HdTalents::ImpactActive(Player* pPlayer)
{
    auto it = s_runtime.find(pPlayer->GetObjectGuid());
    return it != s_runtime.end() && Before(it->second.impactUntil);
}

// ---- talenty Warlocka ---------------------------------------------------------------------------

void HdTalents::ArmNightfall(Player* pPlayer)
{
    Runtime& rt = s_runtime[pPlayer->GetObjectGuid()];
    if (rt.nightfall)
        return;
    rt.nightfall = true;
    Send(pPlayer, "PX;S;Spell_Shadow_Twilight;Nightfall: Shadow Bolt x2");
}

void HdTalents::ModifyHit(Player* pPlayer, Unit* pVictim, SpellEntry const* pSpell, uint32& damage, bool crit)
{
    if (!pPlayer || !pVictim || !pSpell || !damage)
        return;
    // Shaman: Quick Strike pricte vedlejsi ruku a pripravi ocarovani (i bez talentu).
    if (pPlayer->GetClass() == CLASS_SHAMAN)
        HdShaman::ModifyHit(pPlayer, pVictim, pSpell, damage, crit);
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    if (s_ranks.find(guid) == s_ranks.end())
        return;
    Creature* pEnemy = pVictim->ToCreature();
    hd_enemyAI* pAI = pEnemy ? dynamic_cast<hd_enemyAI*>(pEnemy->AI()) : nullptr;
    HdBookSpell const* book = HdFindBookSpell(pSpell->Id);

    // ---- o kolik % je zasah silnejsi podle cile (scita se) ----
    uint32 bonus = 0;
    // Warlock, Malediction: Shadow Bolt za Corruption a za Immolate hrdiny na cili.
    if (pSpell->Id == HD_TALENT_SPELL_SHADOW_BOLT)
        if (uint32 const pct = Pct(guid, HD_TE_MALEDICTION))
            for (uint32 spell : { HD_TALENT_SPELL_CORRUPTION, HD_TALENT_SPELL_IMMOLATE })
                if (pVictim->GetSpellAuraHolder(spell, guid))
                    bonus += pct;
    // Mage, Shatter: kouzla mage do zmrazeneho nebo omraceneho cile.
    if (book && book->cls == CLASS_MAGE)
        if (uint32 const pct = Pct(guid, HD_TE_SHATTER))
            if ((pAI && pAI->IsHeld()) || pVictim->HasAuraType(SPELL_AURA_MOD_ROOT) || pVictim->HasAuraType(SPELL_AURA_MOD_STUN))
                bonus += pct;
    // Warrior, Impale: kouzla talentu do cile s Rend hrdiny.
    if (uint32 const pct = SpellValue(guid, HD_TE_IMPALE, pSpell->Id))
        if (pVictim->GetSpellAuraHolder(HD_TALENT_SPELL_REND, guid))
            bonus += pct;
    // Warrior, Sudden death: schopnosti do cile s malo zivoty.
    if (book && book->cls == CLASS_WARRIOR)
        if (uint32 const pct = Pct(guid, HD_TE_SUDDEN_DEATH))
            if (uint64(pVictim->GetHealth()) * 100 < uint64(pVictim->GetMaxHealth()) * HD_TALENT_EXECUTE_HEALTH_PCT)
                bonus += pct;
    uint64 total = uint64(damage) * (100 + bonus) / 100;

    Runtime& rt = s_runtime[guid];
    // Warlock, Nightfall: prvni zasah Shadow Boltu po uspesnem tiku Corruption.
    if (pSpell->Id == HD_TALENT_SPELL_SHADOW_BOLT && rt.nightfall)
    {
        rt.nightfall = false;
        total *= 2;
    }
    damage = uint32(std::min<uint64>(total, std::numeric_limits<uint32>::max()));

    // ---- reakce na zasah ----
    // Mage, Ignite: kriticky zasah ohnivym kouzlem zapali cil (% zasahu, horeni se scita se zbytkem stareho).
    // Vlastni kouzlo Ignite, at se nemicha s horenim z Legendary karty Fireballu.
    if (crit && pAI)
        if (uint32 const pct = SpellValue(guid, HD_TE_IGNITE, pSpell->Id))
            pAI->ApplyDot(pPlayer, HD_TALENT_SPELL_IGNITE, std::max<uint32>(1, uint32(uint64(damage) * pct / 100)),
                HD_TALENT_IGNITE_MS, nullptr, true);
    // Mage, Hot streak: kriticky Fireball obnovi cooldown Pyroblastu.
    if (crit && pSpell->Id == HD_TALENT_SPELL_FIREBALL)
        if (uint32 const chance = Pct(guid, HD_TE_HOT_STREAK))
            if (SpellEntry const* pyro = sSpellMgr.GetSpellEntry(HD_TALENT_SPELL_PYROBLAST))
                if (pPlayer->HasSpell(pyro->Id) && !pPlayer->IsSpellReady(pyro) && roll_chance_i(int32(chance)))
                {
                    pPlayer->RemoveSpellCooldown(pyro, true);
                    Send(pPlayer, "PX;S;Spell_Fire_Fireball02;Hot streak: Pyroblast pripraven");
                }
    // Mage, Combustion: zasah bez kritu pridava sanci na krit (CritBonus), krit ji vynuluje. Bonus vydrzi
    // HD_TALENT_COMBUSTION_MS od posledniho zasahu bez kritu (kazdy dalsi trvani obnovi), pak zacina od nuly.
    if (SpellValue(guid, HD_TE_COMBUSTION, pSpell->Id))
    {
        if (crit || !Before(rt.combustionUntil))
            rt.combustion = 0;
        if (!crit)
        {
            ++rt.combustion;
            rt.combustionUntil = After(HD_TALENT_COMBUSTION_MS);
        }
    }
}

// ---- koreny stromu ------------------------------------------------------------------------------

std::vector<HdTalents::Root> HdTalents::Roots(Player* pPlayer)
{
    if (!s_loaded)
        Load();
    std::vector<Root> roots;
    for (uint8 tree = 1; tree <= 2; ++tree)
        for (auto const& d : s_defs)
        {
            TalentDef const& def = d.second;
            if (def.cls != pPlayer->GetClass() || def.tree != tree || def.effect != HD_TE_START_SPELL || def.spells.empty())
                continue;
            auto name = s_trees.find(std::make_pair(def.cls, tree));
            roots.push_back({ def.id, def.spells.front(), tree, name != s_trees.end() ? name->second : std::string() });
        }
    return roots;
}

bool HdTalents::HasRoot(Player* pPlayer)
{
    auto it = s_ranks.find(pPlayer->GetObjectGuid());
    return it != s_ranks.end() && HasRootIn(it->second);
}

bool HdTalents::Wants(ObjectGuid player, uint32 spellId)
{
    auto it = s_ranks.find(player);
    if (it == s_ranks.end())
        return false;
    for (auto const& r : it->second)
    {
        auto def = s_defs.find(r.first);
        if (r.second && def != s_defs.end() && def->second.effect != HD_TE_START_SPELL && def->second.Affects(spellId))
            return true;
    }
    return false;
}

// ---- talenty Mage a Warriora --------------------------------------------------------------------

void HdTalents::OnCastAt(Player* pPlayer, SpellEntry const* pSpell, bool hasDest, float x, float y, float z)
{
    // Ice age: Blizzard na zem. Kde a kdy skonci (trvani a plocha s vylepsenimi), zmrazi az Update.
    if (!pPlayer || !pSpell || !hasDest || pSpell->Id != HD_TALENT_SPELL_BLIZZARD
        || !Pct(pPlayer->GetObjectGuid(), HD_TE_ICE_AGE))
        return;
    HdBookSpell const* book = HdFindBookSpell(pSpell->Id);
    int32 duration = pSpell->GetDuration();
    pPlayer->ApplySpellMod(pSpell->Id, SPELLMOD_DURATION, duration, nullptr, false);
    if (!book || duration <= 0)
        return;
    float const radius = float(book->radius) * (100 + HdSpellbook::RadiusPct(pPlayer, pSpell->Id)) / 100.0f;
    s_runtime[pPlayer->GetObjectGuid()].iceAges.push_back({ x, y, z, radius, After(uint32(duration)) });
}

void HdTalents::Update(Player* pPlayer)
{
    auto it = s_runtime.find(pPlayer->GetObjectGuid());
    if (it == s_runtime.end() || it->second.iceAges.empty())
        return;
    HdGame* pGame = HdGameNear(pPlayer);
    std::vector<Runtime::IceAge>& list = it->second.iceAges;
    for (size_t i = 0; i < list.size();)
    {
        if (Before(list[i].at))
        {
            ++i;
            continue;
        }
        Runtime::IceAge const age = list[i];
        list.erase(list.begin() + i);
        if (!pGame)
            continue;
        for (Creature* pEnemy : pGame->HeroEnemiesNear(pPlayer, age.x, age.y, age.radius))
            if (hd_enemyAI* pAI = pEnemy->IsAlive() ? dynamic_cast<hd_enemyAI*>(pEnemy->AI()) : nullptr)
                if (!pAI->IsBoss())
                    pAI->Hold(HD_TALENT_ICE_AGE_MS, nullptr, HD_VISUAL_FREEZE);
    }
}

float HdTalents::CritBonus(Player const* pPlayer, SpellEntry const* pSpell)
{
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    auto it = s_runtime.find(guid);
    if (it == s_runtime.end() || !it->second.combustion || !Before(it->second.combustionUntil))
        return 0.0f;
    return float(it->second.combustion * SpellValue(guid, HD_TE_COMBUSTION, pSpell->Id));
}

void HdTalents::OnHeroKill(Player* pPlayer)
{
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    if (s_ranks.find(guid) == s_ranks.end())
        return;
    if (uint32 const rage = Pct(guid, HD_TE_BLOOD_CRAZE))
        HdHeroRage(pPlayer, rage);
    if (uint32 const pct = Pct(guid, HD_TE_RAMPAGE))
    {
        Runtime& rt = s_runtime[guid];
        rt.rampagePct = std::min((Before(rt.rampageUntil) ? rt.rampagePct : 0) + pct, HD_TALENT_RAMPAGE_MAX_PCT);
        rt.rampageUntil = After(HD_TALENT_RAMPAGE_MS);
    }
}

uint32 HdTalents::RampagePct(ObjectGuid player)
{
    auto it = s_runtime.find(player);
    return it != s_runtime.end() && Before(it->second.rampageUntil) ? it->second.rampagePct : 0;
}

void HdTalents::OnWaveStart(Player* pPlayer)
{
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    if (s_ranks.find(guid) == s_ranks.end())
        return;
    s_runtime[guid].bastionUsed = false;
    if (uint32 const rage = Pct(guid, HD_TE_BLOODRAGE))
        HdHeroRage(pPlayer, rage);
}

bool HdTalents::CheatDeath(Player* pPlayer, uint32 damage)
{
    if (!pPlayer || !pPlayer->IsAlive() || damage < pPlayer->GetHealth())
        return false;
    ObjectGuid const guid = pPlayer->GetObjectGuid();
    uint32 const pct = Pct(guid, HD_TE_LAST_BASTION);   // na kolik % zivotu vyleci
    if (!pct)
        return false;
    Runtime& rt = s_runtime[guid];
    if (rt.bastionUsed)
        return false;
    rt.bastionUsed = true;
    uint32 const target = std::max<uint32>(1, pPlayer->GetMaxHealth() * std::min<uint32>(pct, 100) / 100);
    if (target > pPlayer->GetHealth())
    {
        pPlayer->SendHealSpellLog(pPlayer, HD_TALENT_SPELL_LAST_STAND, target - pPlayer->GetHealth());
        pPlayer->SetHealth(target);
    }
    pPlayer->SendSpellGo(pPlayer, HD_TALENT_SPELL_LAST_STAND);
    Send(pPlayer, "PX;S;Spell_Holy_AshesToAshes;Last bastion");
    return true;
}
