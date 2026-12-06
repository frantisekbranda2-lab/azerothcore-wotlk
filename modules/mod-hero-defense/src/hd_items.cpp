/*
 * Hero Defense - itemy. Popis v hd_items.h a HERO_DEFENSE_ITEMS.md.
 */

#include "hd_compat.h"
#include "Bag.h"
#include "Chat.h"
#include "hd_items.h"
#include "hd_spellbook.h"
#include "hd_hero_spells.h"
#include "hd_enemy.h"
#include "hd_game.h"
#include "hd_shaman.h"
#include <algorithm>
#include <cstdlib>
#include <iterator>

using namespace HeroDefense;

namespace
{
    struct AffixRange
    {
        char pool = 'D';    // D obranne, S jen stit, O utocne, C jen pool classy (mana, rage)
        bool pct = false;
        uint32 min = 0, max = 0;
    };

    std::unordered_map<uint32, HdItemDef> s_items;
    // [typ][rarita 2..4]
    AffixRange s_affix[HD_AF_COUNT][3];
    bool s_affixLoaded = false;

    struct HeroState
    {
        HdHeroItems items;
        uint64 signature = 0;
        Player* appliedTo = nullptr;
        std::vector<SpellModifier*> mods;
        int32 appliedMana = 0, appliedRage = 0;     // mana a max. rage z itemu (HandleStatModifier)
        float regenCarry = 0.0f;
        // Trinkety (WorldTimer::getMSTime): pripraveny znovu, Roh zurivosti a Utheruv stit do.
        uint32 trinketReadyAt = 0;
        uint32 hornUntil = 0;
        uint32 utherUntil = 0;
        HdGame* game = nullptr;     // hra hrdiny (Update), pro hook poskozeni kouzlem
        uint32 whirlCut = 0;        // Vichrova sekera: o kolik ms uz zasahy zkratily cooldown Whirlwindu
        std::string sentStats;      // posledni soucty pro okno postavy (IS), znovu pri zmene nebo po 10 s
        uint32 sentAt = 0;
        // Statistika trinketu ve hre (popisek nasazeneho trinketu, TT; changelog 78): zasahy hrdiny
        // (Amulet boure), spusteni a poskozeni (po brneni a odolnosti nepratel).
        uint32 trinketHits = 0, trinketProcs = 0, trinketTargets = 0;
        uint64 trinketDamage = 0;
        std::string sentTrinket;
        std::map<uint32, uint32> procShown;    // ShowProc: kdy se ikona itemu ukazala naposled
    };


    // Trinkety (HERO_DEFENSE_ITEMS.md, cast 6), cisla ktera nejsou v hd_item.
    uint32 const HD_SPELL_DIVINE_SHIELD = 642;     // Utheruv stit: vizual a imunita na kouzla WoW
    uint32 const HD_UTHER_HEALTH_PCT = 10;
    uint32 const HD_HORN_MIN_COOLDOWN_MS = 20000;
    uint32 const HD_HORN_MS = 6000;
    uint32 const HD_PROC_SHOW_GAP_MS = 1500;       // plovouci ikona stejneho itemu nejvys takhle casto
    uint32 const HD_FROST_SLOW_PCT = 30, HD_FROST_SLOW_MS = 3000;
    float const  HD_STORM_RANGE = 10.0f;
    uint32 const HD_STORM_TARGETS = 3;
    uint32 const HD_SPELL_STORM = 421;              // Chain Lightning: jmeno a skola blesku v logu
    float const  HD_FLAMES_RANGE = 8.0f;
    uint32 const HD_SPELL_FLAMES = 9552;            // Searing Flames: jmeno a skola ohne v logu
    bool s_proc = false;                            // poskozeni z trinketu (bez dalsich ucinku)

    // Legendary (HERO_DEFENSE_ITEMS.md, cast 7): kouzla a cisla.
    uint32 const HD_SPELL_WHIRLWIND = 1680, HD_SPELL_THUNDER = 6343, HD_SPELL_MULTISHOT = 2643,
        HD_SPELL_AIMED = 19434, HD_SPELL_MARK = 1130, HD_SPELL_PYROBLAST = 11366, HD_SPELL_FROSTNOVA = 122,
        HD_SPELL_CORRUPTION = 172, HD_SPELL_SHADOWBOLT = 686;
    uint32 const HD_LG_WHIRL_DELAY_MS = 1000, HD_LG_WHIRL_CUT_MS = 500, HD_LG_WHIRL_CUT_MAX_MS = 4000;
    uint32 const HD_LG_THUNDER_DMG_PCT = 50, HD_LG_THUNDER_STUN_MS = 1500;
    int32 const  HD_LG_MULTI_TARGETS = 3;
    uint32 const HD_LG_MULTI_AIMED_CUT_MS = 500;
    float const  HD_LG_MARK_RANGE = 20.0f;
    uint32 const HD_LG_MARK_VULN_PCT = 10;
    float const  HD_LG_PYRO_RANGE = 8.0f;
    uint32 const HD_LG_PYRO_PCT = 60;
    int32 const  HD_LG_PYRO_CD_MS = 4000;
    uint32 const HD_LG_NOVA_VULN_PCT = 30;
    int32 const  HD_LG_NOVA_CD_MS = 5000;
    int32 const  HD_LG_CORRUPTION_TICK_PCT = 23;     // perioda x 0,77 = tika o 30 % rychleji
    float const  HD_LG_CORRUPTION_RANGE = 20.0f;
    uint32 const HD_LG_CORRUPTION_JUMPS = 2;
    float const  HD_LG_BOLT_RANGE = 10.0f;
    uint32 const HD_LG_BOLT_TARGETS = 2, HD_LG_BOLT_PCT = 50;

    // Bit kouzla hrdiny ve spellFamilyFlags (modifikator jen na nej), 0 = neni kouzlo hrdiny.
    uint64 SpellBit(uint32 spellId)
    {
        HdBookSpell const* book = HdFindBookSpell(spellId);
        return book && book->familyBit < 64 ? uint64(1) << book->familyBit : 0;
    }

    // Vichrova sekera: Whirlwind se po 1 s zatoci podruhe (nova instance, triggered).
    class HdWhirlAgainEvent : public BasicEvent
    {
    public:
        explicit HdWhirlAgainEvent(Player& player) : m_player(player) {}
        bool Execute(uint64, uint32) override
        {
            if (m_player.IsInWorld() && m_player.IsAlive())
            {
                m_player.CastSpell(&m_player, HD_SPELL_WHIRLWIND, true);
                HdItems::ShowProc(&m_player, true, HD_LG_WHIRLWIND, "Druhy Whirlwind");
            }
            return true;
        }
    private:
        Player& m_player;
    };

    // Lebka zatracence: odrazeny Shadow Bolt da poskozeni az po doletu strely k dalsimu nepriteli
    // (do 20. 11. 2026 hned pri zasahu prvniho cile, strela byla jen efekt). Nepritel, ktery mezitim
    // padl nebo zmizel, nedostane nic.
    class HdBoltBounceEvent : public BasicEvent
    {
    public:
        HdBoltBounceEvent(Player& player, ObjectGuid target, uint32 damage) : m_player(player), m_target(target), m_damage(damage) {}
        bool Execute(uint64, uint32) override
        {
            if (!m_player.IsInWorld())
                return true;
            Creature* pTarget = m_player.GetMap()->GetCreature(m_target);
            if (!pTarget || !pTarget->IsAlive())
                return true;
            s_proc = true;      // bez dalsich ucinku itemu (odraz se dal neodrazi)
            HdDealDamage(&m_player, pTarget, m_damage, HD_SPELL_SHADOWBOLT);
            s_proc = false;
            return true;
        }
    private:
        Player& m_player;
        ObjectGuid m_target;
        uint32 m_damage;
    };

    // Pozdejsi cas (WorldTimer s pretecenim).
    bool Reached(uint32 now, uint32 at)
    {
        return int32(now - at) >= 0;
    }

    // Soucty modifikatoru do okna postavy (addon Character.lua): IS;stesti;zivoty;...;cooldown;kriticka
    // sance celkem;kriticke poskozeni celkem;mana;maximalni rage.
    // Popisek nasazeneho trinketu (addon Character.lua, TT;radek~radek): jak se pocita a statistika ve hre.
    std::string TrinketText(HeroState const& st)
    {
        HdHeroItems const& it = st.items;
        char buf[256];
        switch (it.trinket)
        {
            case HD_TR_STORM:
            {
                std::string text = "Blesk: " + std::to_string(it.trinketValue * 625 / 100)
                    + " % poskozeni zasahu, ktery ho spustil (zasah uz ma vsechny bonusy hrdiny: silu kouzel a utoku, level, karty, talenty)."
                    + "~Sance " + std::to_string(it.trinketValue) + " % se hazi pri kazdem primem zasahu schopnosti (i kazdy cil plosneho kouzla), ne pri tiku DoT, plose na zemi ani utoku zbrani.";
                if (st.trinketHits)
                {
                    snprintf(buf, sizeof(buf), "~Tato hra: %u zasahu schopnosti, %u blesku (%.1f %%), poskozeni blesky %llu (prumer %u na cil).",
                        st.trinketHits, st.trinketProcs, 100.0f * float(st.trinketProcs) / float(st.trinketHits),
                        (unsigned long long)st.trinketDamage, st.trinketTargets ? uint32(st.trinketDamage / st.trinketTargets) : 0u);
                    text += buf;
                }
                return text;
            }
            case HD_TR_FLAMES:
            case HD_TR_THORNS:
                if (!st.trinketDamage)
                    return "";
                snprintf(buf, sizeof(buf), "Tato hra: poskozeni %llu (%u zasahu).", (unsigned long long)st.trinketDamage, st.trinketTargets);
                return buf;
            default:
                return "";
        }
    }

    void SendStats(Player* pPlayer, HeroState& st)
    {
        std::string const trinket = "TT;" + TrinketText(st);
        if (trinket != st.sentTrinket)
        {
            st.sentTrinket = trinket;
            HdSendAddonTo(pPlayer, trinket);
        }
        std::string text = "IS;" + std::to_string(HdSpellbook::Luck(pPlayer));
        for (uint8 a = HD_AF_HEALTH; a <= HD_AF_COOLDOWN; ++a)
            text += ";" + std::to_string(HdItems::Affix(pPlayer, HdAffix(a)));
        // Celkem (okno postavy, changelog 78): sance na kriticky zasah vsech schopnosti (zaklad, itemy,
        // Aspect of the Eagle; karty Kriticky zasah jsou jen pro sve kouzlo) a kriticke poskozeni v % zasahu
        // (zaklad 150 %, Aspect of the Eagle s kartou a itemy jako jadro SpellCriticalDamageBonus).
        int32 eagle = 0;
        if (AuraEffect* pEagle = pPlayer->GetAuraEffect(HD_SPELL_ASPECT_EAGLE, EFFECT_0))
            eagle = std::max<int32>(0, pEagle->GetAmount());
        int32 const crit = int32(HD_HERO_BASE_CRIT_PCT + 0.5f) + HdItems::Affix(pPlayer, HD_AF_CRIT) + eagle;
        uint64 const critDamage = 100 + 50ULL * (100 + HdSpellbook::HeroCritBonusPct(pPlayer))
            * uint64(100 + std::max<int32>(0, HdItems::Affix(pPlayer, HD_AF_CRIT_DAMAGE))) / 10000;
        text += ";" + std::to_string(crit) + ";" + std::to_string(critDamage);
        // Mana a maximalni rage az za soucty (changelog 120), at starsi addon cte poradi jako driv.
        text += ";" + std::to_string(HdItems::Affix(pPlayer, HD_AF_MANA)) + ";" + std::to_string(HdItems::Affix(pPlayer, HD_AF_RAGE));
        uint32 const now = getMSTime();
        if (text == st.sentStats && !Reached(now, st.sentAt + 10 * IN_MILLISECONDS))
            return;
        st.sentStats = text;
        st.sentAt = now;
        HdSendAddonTo(pPlayer, text);
    }
    std::unordered_map<uint64, HeroState> s_heroes;
    HdHeroItems const s_none;

    // Sloty, ktere hrdina nosi (Player::FindEquipSlot).
    uint8 const WORN_SLOTS[] = { EQUIPMENT_SLOT_HEAD, EQUIPMENT_SLOT_CHEST, EQUIPMENT_SLOT_LEGS, EQUIPMENT_SLOT_FEET,
        EQUIPMENT_SLOT_FINGER1, EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND, EQUIPMENT_SLOT_RANGED,
        EQUIPMENT_SLOT_TRINKET1 };

    // Kotva modifikatoru kouzel z itemu: kouzlo rodiny class, ktere neni kouzlo hrdiny (modifikatory
    // z karet maji jako kotvu kouzla hrdiny). Kotva urcuje jen rodinu kouzel; vlastni modifikatory se
    // hledaji podle ukazatele (Player::HasSpellMod), protoze kotvu a op jich muze sdilet vic.
    uint32 ModAnchor(uint8 cls)
    {
        switch (cls)
        {
            case CLASS_WARRIOR: return 2457;    // Battle Stance (rodina 4)
            case CLASS_HUNTER:  return 2973;    // Raptor Strike (rodina 9)
            case CLASS_MAGE:    return 5143;    // Arcane Missiles (rodina 3)
            case CLASS_WARLOCK: return 1454;    // Life Tap (rodina 5)
            case CLASS_SHAMAN:  return 403;     // Lightning Bolt (rodina 11)
            default:            return 0;
        }
    }

    // Vsechna kouzla hrdinu class (bity spellFamilyFlags, hd_hero_spells.h).
    uint64 ClassMask(uint8 cls)
    {
        uint64 mask = 0;
        for (HdBookSpell const& s : HD_BOOK_SPELLS)
            if (s.cls == cls && s.familyBit < 64)
                mask |= uint64(1) << s.familyBit;
        return mask;
    }

    // Kouzla hrdinu class, ktera nedavaji poskozeni zbrane (zadny efekt typu poskozeni zbrani).
    uint64 NoWeaponMask(uint8 cls)
    {
        uint64 mask = 0;
        for (HdBookSpell const& s : HD_BOOK_SPELLS)
        {
            SpellInfo const* pSpell = s.cls == cls && s.familyBit < 64 ? sSpellMgr->GetSpellInfo(s.spell) : nullptr;
            if (!pSpell)
                continue;
            bool weapon = false;
            for (SpellEffectInfo const& effectInfo : pSpell->Effects)
            {
                uint32 const effect = effectInfo.Effect;
                if (effect == SPELL_EFFECT_WEAPON_DAMAGE || effect == SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL
                    || effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE || effect == SPELL_EFFECT_NORMALIZED_WEAPON_DMG)
                    weapon = true;
            }
            if (!weapon)
                mask |= uint64(1) << s.familyBit;
        }
        return mask;
    }

    // Hunter: % poskozeni za DPS zbrane na dalku (jako drive HdGame::DamageBonusPct).
    int32 RangedWeaponPct(Player* pPlayer)
    {
        Item* pWeapon = pPlayer->GetWeaponForAttack(RANGED_ATTACK, true);
        ItemTemplate const* proto = pWeapon ? pWeapon->GetTemplate() : nullptr;
        if (!proto || !proto->Delay)
            return 0;
        float const dps = (proto->Damage[0].DamageMin + proto->Damage[0].DamageMax) * 0.5f / (float(proto->Delay) / 1000.0f);
        return int32(dps * HD_RANGED_WEAPON_PCT_PER_DPS + 0.5f);
    }

    // Melee a Ranged: % poskozeni schopnosti bez poskozeni zbrane za silu utoku z predmetu. Pocita se jako
    // DPS zbrane (HD_ATTACK_POWER_PER_DPS bodu = 1 bod DPS), aby sila utoku pomahala vsem schopnostem a ne
    // jen tem se zbrani (changelog 103). Jen z predmetu: zakladni sila utoku postavy (level, staty) by
    // zvedla zaklad vsem hrdinum. Spell a DoT 0.
    int32 AttackPowerPct(uint8 cls, HdHeroItems const& it)
    {
        float pctPerDps = 0.0f;
        if (cls == CLASS_WARRIOR)
            pctPerDps = HD_MELEE_WEAPON_PCT_PER_DPS;
        else if (cls == CLASS_HUNTER)
            pctPerDps = HD_RANGED_WEAPON_PCT_PER_DPS;
        int32 const power = it.affix[HD_AF_ATTACK_POWER];
        return power > 0 ? int32(float(power) / HD_ATTACK_POWER_PER_DPS * pctPerDps + 0.5f) : 0;
    }

    // Vazeny los: index podle vah (vsechny 0 = -1).
    int32 Weighted(std::vector<double> const& weights)
    {
        double total = 0.0;
        for (double w : weights)
            total += w;
        if (total <= 0.0)
            return -1;
        double roll = rand_norm() * total;
        for (size_t i = 0; i < weights.size(); ++i)
        {
            if (roll < weights[i])
                return int32(i);
            roll -= weights[i];
        }
        for (size_t i = weights.size(); i > 0; --i)
            if (weights[i - 1] > 0.0)
                return int32(i - 1);
        return -1;
    }

    // Uroven itemu podle vlny a stesti (hd_items.h, HD_ITEM_TIER_LUCK_DIV).
    uint8 RollTier(uint32 wave, uint32 luck)
    {
        double const s = double(wave) + double(luck) / double(HD_ITEM_TIER_LUCK_DIV);
        std::vector<double> const w = { std::max(1.0, 20.0 - s), std::min(16.0, std::max(0.0, s - 4.0)), std::max(0.0, s - 14.0) };
        int32 const pick = Weighted(w);
        return uint8(pick < 0 ? 1 : pick + 1);
    }

    // Rarita: vahy x (1 + stesti / HD_ITEM_RARITY_LUCK_DIV) ^ stupen.
    uint8 RollRarity(uint32 luck, HdDropSource source)
    {
        uint32 const* base = source == HD_DROP_BOSS ? HD_BOSS_RARITY_WEIGHTS
            : source == HD_DROP_CHAMPION ? HD_CHAMPION_RARITY_WEIGHTS : HD_ITEM_RARITY_WEIGHTS;
        double const step = 1.0 + double(luck) / double(HD_ITEM_RARITY_LUCK_DIV);
        std::vector<double> w;
        for (uint32 i = 0; i < 4; ++i)
            w.push_back(double(base[i]) * std::pow(step, double(i)));
        int32 const pick = Weighted(w);
        return uint8(HD_QUALITY_UNCOMMON + (pick < 0 ? 0 : pick));
    }

    bool Fits(HdItemDef const& def, Player* pPlayer)
    {
        return !def.classMask || (def.classMask & pPlayer->getClassMask());
    }

    // Slot, ktery hrdina nosi (classa): zbran do ruky ne Ranged, luk jen Ranged, stit jen Melee.
    bool KindFor(uint8 kind, Player* pPlayer)
    {
        switch (kind)
        {
            case HD_IK_WEAPON: return pPlayer->getClass() != CLASS_HUNTER;   // Shaman: sekery i hole
            case HD_IK_RANGED: return pPlayer->getClass() == CLASS_HUNTER;
            case HD_IK_SHIELD: return pPlayer->getClass() == CLASS_WARRIOR;
            default:           return true;
        }
    }

    HeroState& State(Player* pPlayer)
    {
        return s_heroes[pPlayer->GetGUID().GetRawValue()];
    }

    // Pool modifikatoru classy pro helmu, hrudnik, nohy, boty a prsten (hd_items.h, HD_CLASS_AFFIXES_*).
    std::vector<uint8> ClassPool(uint8 cls)
    {
        switch (cls)
        {
            case CLASS_WARRIOR: return { std::begin(HD_CLASS_AFFIXES_WARRIOR), std::end(HD_CLASS_AFFIXES_WARRIOR) };
            case CLASS_HUNTER:  return { std::begin(HD_CLASS_AFFIXES_HUNTER), std::end(HD_CLASS_AFFIXES_HUNTER) };
            case CLASS_SHAMAN:  return { std::begin(HD_CLASS_AFFIXES_SHAMAN), std::end(HD_CLASS_AFFIXES_SHAMAN) };
            default:            return { std::begin(HD_CLASS_AFFIXES_CASTER), std::end(HD_CLASS_AFFIXES_CASTER) };
        }
    }

    // Modifikatory kusu jako id enchantu: [0] uroven (slot 2), dal modifikatory (sloty HD_AFFIX_SLOTS,
    // bez opakovani). Stesti a classa hrace pPlayer (helma, hrudnik, nohy, boty a prsten hazi z poolu
    // jeho classy, changelog 120).
    std::vector<uint32> RollIds(Player* pPlayer, HdItemDef const& def, uint32 wave)
    {
        std::vector<uint32> ids;
        uint8 const tier = def.tier ? def.tier : RollTier(wave, HdSpellbook::Luck(pPlayer) + wave * HD_ITEM_LUCK_PER_WAVE);
        ids.push_back(HD_ENCHANT_TIER + tier);

        uint32 const* range = HD_AFFIX_COUNT[std::min<uint8>(std::max<uint8>(def.rarity, HD_QUALITY_UNCOMMON), HD_QUALITY_LEGENDARY) - HD_QUALITY_UNCOMMON];
        uint32 count = urand(range[0], std::max(range[0], range[1]));
        // Trinket ma jen svou mechaniku (legendary trinket utocne modifikatory).
        if (def.kind == HD_IK_TRINKET && !def.legendary)
            count = 0;
        bool const byClass = def.kind == HD_IK_HEAD || def.kind == HD_IK_CHEST || def.kind == HD_IK_LEGS
            || def.kind == HD_IK_FEET || def.kind == HD_IK_RING;
        bool const offensive = def.legendary || def.kind == HD_IK_WEAPON || def.kind == HD_IK_RANGED;
        // Kus jen pro nekterou classu (zbran, luk, legendary): sila kouzel jen pro Spell a DoT, sila utoku
        // jen pro Melee a Ranged.
        uint32 const physical = (1 << (CLASS_WARRIOR - 1)) | (1 << (CLASS_HUNTER - 1));
        uint32 const magic = (1 << (CLASS_MAGE - 1)) | (1 << (CLASS_WARLOCK - 1));
        // Shaman (changelog 123): sekera muze mit silu utoku i silu kouzel (ohen Fiery Weapon a soky),
        // hul jen silu kouzel jako u casteru.
        bool const shaman = pPlayer->getClass() == CLASS_SHAMAN;
        bool const noSpell = def.classMask && !(def.classMask & magic) && !shaman;
        bool const noAttack = def.classMask && !(def.classMask & physical);
        std::vector<uint8> pool;
        if (byClass)
        {
            // Legendary prsten je jen pro svou classu, ostatni kusy pro classu hrace, kteremu padly.
            for (uint8 a : ClassPool(pPlayer->getClass()))
                if (a < HD_AF_COUNT && s_affix[a][0].max)   // bez radku v hd_affix (stara tabulka) nic
                    pool.push_back(a);
        }
        else for (uint8 a = 1; a < HD_AF_COUNT; ++a)
        {
            if ((a == HD_AF_SPELL_POWER && noSpell) || (a == HD_AF_ATTACK_POWER && noAttack))
                continue;
            char const p = s_affix[a][0].pool;
            if (offensive ? p == 'O' : (p == 'D' || (p == 'S' && def.kind == HD_IK_SHIELD)))
                pool.push_back(a);
        }
        uint8 const rarityIdx = uint8(std::min<uint8>(def.rarity, HD_QUALITY_EPIC) - HD_QUALITY_UNCOMMON);
        // Hul (zbran jen Spell a DoT, changelog 79): sila kouzel vzdy (prvni modifikator) a s dvojnasobnym
        // rozsahem (HD_STAFF_SPELL_POWER_MULT), jako zbran Melee vzdy sili DPS.
        bool const staff = def.kind == HD_IK_WEAPON && noAttack;   // i legendary hul
        for (uint32 i = 0; i < count && i < HD_MAX_AFFIXES && !pool.empty(); ++i)
        {
            size_t at = urand(0, uint32(pool.size()) - 1);
            if (staff && i == 0)
                at = std::find(pool.begin(), pool.end(), uint8(HD_AF_SPELL_POWER)) - pool.begin();
            if (at >= pool.size())
                at = 0;
            uint8 const a = pool[at];
            pool.erase(pool.begin() + at);
            AffixRange const& r = s_affix[a][rarityIdx];
            uint32 lo = r.min, hi = r.max;
            if (staff && a == HD_AF_SPELL_POWER)
            {
                lo *= HD_STAFF_SPELL_POWER_MULT;
                hi *= HD_STAFF_SPELL_POWER_MULT;
            }
            if (def.rarity == HD_QUALITY_LEGENDARY)
                lo = (r.min + r.max + 1) / 2;   // horni polovina Epic
            float const mult = (r.pct ? HD_AFFIX_TIER_PCT : HD_AFFIX_TIER_FLAT)[tier - 1];
            uint32 const value = std::min<uint32>(999, std::max<uint32>(1, uint32(float(urand(lo, std::max(lo, hi))) * mult + 0.5f)));
            ids.push_back(HD_ENCHANT_AFFIX + a * 1000 + value);
        }
        return ids;
    }

    void ApplyIds(Player* pPlayer, Item* pItem, std::vector<uint32> const& ids)
    {
        for (size_t i = 0; i < ids.size() && i <= HD_MAX_AFFIXES; ++i)
            pItem->SetEnchantment(EnchantmentSlot(i == 0 ? HD_ENCHANT_SLOT_TIER : HD_AFFIX_SLOTS[i - 1]), ids[i], 0, 0);
        pItem->SetState(ITEM_CHANGED, pPlayer);
    }

    // Modifikatory hozene uz pri vzniku koristi (mrtvola, truhla, boss), at je popisek ukaze pred
    // vylootovanim. Kus je dostane pri prvnim objeveni v inventari: kus pro daneho hrace (owner),
    // pak spolecny (owner 0 = hod skupiny o kus bosse). Po HD_PREROLL_MS propadnou.
    struct PreRolled
    {
        uint64 owner;
        uint32 at;
        std::vector<uint32> ids;
    };
    std::multimap<uint32, PreRolled> s_preRolled;   // item -> hozene modifikatory
    uint32 const HD_PREROLL_MS = 15 * MINUTE * IN_MILLISECONDS;

    bool TakePreRolled(uint32 entry, uint64 owner, std::vector<uint32>& out)
    {
        uint32 const now = getMSTime();
        auto range = s_preRolled.equal_range(entry);
        auto pick = s_preRolled.end();
        for (auto itr = range.first; itr != range.second;)
        {
            if (getMSTimeDiff(itr->second.at, now) > HD_PREROLL_MS)
            {
                itr = s_preRolled.erase(itr);
                continue;
            }
            if (itr->second.owner == owner || (itr->second.owner == 0 && pick == s_preRolled.end()))
            {
                pick = itr;
                if (itr->second.owner == owner)
                    break;
            }
            ++itr;
        }
        if (pick == s_preRolled.end())
            return false;
        out = std::move(pick->second.ids);
        s_preRolled.erase(pick);
        return true;
    }

    // Kazdy kus v inventari hrdiny (vybava, batoh i tasky), prazdne sloty jako nullptr.
    template <typename Visit>
    void EachItem(Player* pPlayer, Visit&& visit)
    {
        for (uint8 slot = EQUIPMENT_SLOT_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            visit(pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, slot));
        for (uint8 bagSlot = INVENTORY_SLOT_BAG_START; bagSlot < INVENTORY_SLOT_BAG_END; ++bagSlot)
            if (Bag* pBag = dynamic_cast<Bag*>(pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, bagSlot)))
                for (uint32 j = 0; j < pBag->GetBagSize(); ++j)
                    visit(pBag->GetItemByPos(uint8(j)));
    }

    // Novy kus v inventari (bez urovne): modifikatory (hozene pri vzniku koristi, jinak ted).
    void RollNew(Player* pPlayer, Item* pItem, uint32 wave)
    {
        if (!pItem || pItem->GetEnchantmentId(EnchantmentSlot(HD_ENCHANT_SLOT_TIER)))
            return;
        HdItemDef const* def = HdItems::Find(pItem->GetEntry());
        if (!def)
            return;
        std::vector<uint32> ids;
        if (!TakePreRolled(pItem->GetEntry(), pPlayer->GetGUID().GetRawValue(), ids))
            ids = RollIds(pPlayer, *def, wave);
        ApplyIds(pPlayer, pItem, ids);
    }

    void Unapply(Player* pPlayer, HeroState& st)
    {
        if (st.appliedTo == pPlayer)
        {
            for (SpellModifier* mod : st.mods)
                if (HdHasSpellMod(pPlayer, mod))      // presne tento: kotvu a op jich sdili vic (changelog 86)
                    pPlayer->AddSpellMod(mod, false);   // smaze ho
            for (uint32 spell : { HD_SPELL_ITEM_HEALTH, HD_SPELL_ITEM_ARMOR, HD_SPELL_ITEM_SPELL, HD_SPELL_ITEM_ATTACK })
                pPlayer->RemoveAurasDueToSpell(spell);
            if (st.appliedMana)
                HdStatModifier(pPlayer, UNIT_MOD_MANA, TOTAL_VALUE, float(st.appliedMana), false);
            if (st.appliedRage)
                HdStatModifier(pPlayer, UNIT_MOD_RAGE, TOTAL_VALUE, float(st.appliedRage), false);
        }
        st.mods.clear();
        st.appliedMana = st.appliedRage = 0;
        st.appliedTo = nullptr;
    }

    void Apply(Player* pPlayer, HeroState& st)
    {
        // Zivoty v pomeru, at vymena helmy hrdinu nezrani ani nevyleci.
        float const ratio = pPlayer->GetMaxHealth() ? float(pPlayer->GetHealth()) / float(pPlayer->GetMaxHealth()) : 1.0f;
        // Mana a rage: co hrdina mel, at mu vymena kusu (maximum na chvili klesne) nic nesebere.
        uint32 const mana = pPlayer->GetPower(POWER_MANA), rage = pPlayer->GetPower(POWER_RAGE);
        Unapply(pPlayer, st);
        st.appliedTo = pPlayer;
        auto aura = [&](uint32 spell, int32 value, bool both)
        {
            if (value <= 0 || !sSpellMgr->GetSpellInfo(spell))
                return;
            if (both)
                pPlayer->CastCustomSpell(pPlayer, spell, &value, &value, nullptr, true);
            else
                pPlayer->CastCustomSpell(pPlayer, spell, &value, nullptr, nullptr, true);
        };
        HdHeroItems const& it = st.items;
        aura(HD_SPELL_ITEM_HEALTH, it.affix[HD_AF_HEALTH], false);
        aura(HD_SPELL_ITEM_ARMOR, it.affix[HD_AF_ARMOR], false);
        aura(HD_SPELL_ITEM_SPELL, it.affix[HD_AF_SPELL_POWER], true);
        aura(HD_SPELL_ITEM_ATTACK, it.affix[HD_AF_ATTACK_POWER], true);
        if (pPlayer->IsAlive())
            pPlayer->SetHealth(std::max<uint32>(1, uint32(float(pPlayer->GetMaxHealth()) * ratio + 0.5f)));
        // Mana a maximalni rage (changelog 120): primo modifikator statu, rage v desetinach.
        st.appliedMana = std::max(0, it.affix[HD_AF_MANA]);
        st.appliedRage = std::max(0, it.affix[HD_AF_RAGE]) * 10;
        if (st.appliedMana)
            HdStatModifier(pPlayer, UNIT_MOD_MANA, TOTAL_VALUE, float(st.appliedMana), true);
        if (st.appliedRage)
            HdStatModifier(pPlayer, UNIT_MOD_RAGE, TOTAL_VALUE, float(st.appliedRage), true);
        if (pPlayer->getPowerType() == POWER_MANA)
            pPlayer->SetPower(POWER_MANA, std::min(mana, pPlayer->GetMaxPower(POWER_MANA)));
        else if (pPlayer->getPowerType() == POWER_RAGE)
            pPlayer->SetPower(POWER_RAGE, std::min(rage, pPlayer->GetMaxPower(POWER_RAGE)));

        // Kriticka sance, kriticke poskozeni a cooldown: modifikatory vsech kouzel hrdiny class.
        uint32 const anchor = ModAnchor(pPlayer->getClass());
        uint64 const mask = ClassMask(pPlayer->getClass());
        if (!anchor || !mask || !sSpellMgr->GetSpellInfo(anchor))
            return;
        auto mod = [&](SpellModOp op, SpellModType type, int32 value)
        {
            if (!value)
                return;
            SpellModifier* m = HdNewSpellMod(op, type, value, anchor, mask);
            pPlayer->AddSpellMod(m, true);
            st.mods.push_back(m);
        };
        mod(SPELLMOD_CRITICAL_CHANCE, SPELLMOD_FLAT, std::min(it.affix[HD_AF_CRIT], HD_CAP_CRIT));
        mod(SPELLMOD_CRIT_DAMAGE_BONUS, SPELLMOD_PCT, it.affix[HD_AF_CRIT_DAMAGE]);
        // Cooldown: bez kouzel s pevnym cooldownem (Quick Strike Shamana, HdShaman::FixedCooldownMask).
        if (uint64 const cdMask = mask & ~HdShaman::FixedCooldownMask(pPlayer->getClass()))
            if (int32 const cdPct = std::min(it.affix[HD_AF_COOLDOWN], HD_CAP_COOLDOWN))
            {
                SpellModifier* m = HdNewSpellMod(SPELLMOD_COOLDOWN, SPELLMOD_PCT, -cdPct, anchor, cdMask);
                pPlayer->AddSpellMod(m, true);
                st.mods.push_back(m);
            }

        // Schopnosti, ktere poskozeni zbrane nedavaji (Hunter: Serpent Sting, Volley, Explosive Trap,
        // Jedova strela; Warrior: Rend, Thunder Clap), sili % misto zbrane:
        //   Ranged (Hunter): DPS zbrane na dalku, +HD_RANGED_WEAPON_PCT_PER_DPS % za bod DPS. Strely
        //   (Arcane, Aimed, Multi-Shot) davaji poskozeni zbrane primo.
        //   Melee i Ranged: sila utoku z predmetu jako DPS zbrane (AttackPowerPct). Schopnostem se zbrani
        //   ji jadro pricita do poskozeni zbrane, tem bez zbrane by jinak nedala nic.
        //   Explosive Trap (changelog 118): DPS zbrane ji nesili, jen sila utoku z predmetu.
        uint64 const noWeapon = NoWeaponMask(pPlayer->getClass());
        auto noWeaponMod = [&](int32 pct, uint64 spells)
        {
            if (!pct || !spells)
                return;
            for (SpellModOp op : { SPELLMOD_DAMAGE, SPELLMOD_DOT })
            {
                SpellModifier* m = HdNewSpellMod(op, SPELLMOD_PCT, pct, anchor, spells);
                pPlayer->AddSpellMod(m, true);
                st.mods.push_back(m);
            }
        };
        if (pPlayer->getClass() == CLASS_HUNTER)
            noWeaponMod(RangedWeaponPct(pPlayer), noWeapon & ~SpellBit(HD_SPELL_EXPLOSIVE_TRAP));
        noWeaponMod(AttackPowerPct(pPlayer->getClass(), it), noWeapon);

        // Legendary: modifikatory jedne schopnosti (ostatni mechaniky v OnCast, OnSpellDamage, VulnPct
        // a DeathCarry).
        auto spellMod = [&](HdLegendary legendary, uint32 spellId, SpellModOp op, SpellModType type, int32 value)
        {
            uint64 const bit = SpellBit(spellId);
            if (!((it.legendaryMask >> legendary) & 1) || !bit)
                return;
            SpellModifier* m = HdNewSpellMod(op, type, value, anchor, bit);
            pPlayer->AddSpellMod(m, true);
            st.mods.push_back(m);
        };
        spellMod(HD_LG_THUNDER, HD_SPELL_THUNDER, SPELLMOD_DAMAGE, SPELLMOD_PCT, int32(HD_LG_THUNDER_DMG_PCT));
        spellMod(HD_LG_MULTISHOT, HD_SPELL_MULTISHOT, SPELLMOD_JUMP_TARGETS, SPELLMOD_FLAT, HD_LG_MULTI_TARGETS);
        spellMod(HD_LG_PYROBLAST, HD_SPELL_PYROBLAST, SPELLMOD_COOLDOWN, SPELLMOD_FLAT, -HD_LG_PYRO_CD_MS);
        spellMod(HD_LG_FROSTNOVA, HD_SPELL_FROSTNOVA, SPELLMOD_COOLDOWN, SPELLMOD_FLAT, -HD_LG_NOVA_CD_MS);
        spellMod(HD_LG_CORRUPTION, HD_SPELL_CORRUPTION, SPELLMOD_ACTIVATION_TIME, SPELLMOD_PCT, -HD_LG_CORRUPTION_TICK_PCT);
    }
}

void HdItems::Load()
{
    s_items.clear();
    QueryResult result = HdWorldPQuery(
        "SELECT `item`, `kind`, `tier`, `rarity`, `class_mask`, `trinket`, `value`, `cooldown_ms`, `legendary` FROM `hd_item`");
    if (!result)
        HdLogErr("HeroDefense: tabulka hd_item je prazdna nebo chybi (hero_defense_items.sql), itemy nepadaji");
    else do
    {
        Field* f = result->Fetch();
        HdItemDef def;
        def.item = f[0].Get<uint32>();
        def.kind = f[1].Get<uint8>();
        def.tier = f[2].Get<uint8>();
        def.rarity = f[3].Get<uint8>();
        def.classMask = f[4].Get<uint32>();
        def.trinket = f[5].Get<uint8>();
        def.value = f[6].Get<uint32>();
        def.cooldownMs = f[7].Get<uint32>();
        def.legendary = f[8].Get<uint8>();
        if (def.kind >= HD_IK_COUNT || def.tier > 3 || def.rarity < HD_QUALITY_UNCOMMON || def.rarity > HD_QUALITY_LEGENDARY
            || !sObjectMgr->GetItemTemplate(def.item))
        {
            HdLogErr("HeroDefense: hd_item %u je chybny nebo chybi sablona, preskakuji", def.item);
            continue;
        }
        s_items[def.item] = def;
    } while (result->NextRow());

    s_affixLoaded = false;
    QueryResult affix = HdWorldPQuery("SELECT `affix`, `rarity`, `pool`, `pct`, `min`, `max` FROM `hd_affix`");
    if (!affix)
    {
        HdLogErr("HeroDefense: tabulka hd_affix chybi (hero_defense_items.sql), itemy bez modifikatoru");
        return;
    }
    do
    {
        Field* f = affix->Fetch();
        uint8 const a = f[0].Get<uint8>();
        uint8 const rarity = f[1].Get<uint8>();
        if (!a || a >= HD_AF_COUNT || rarity < HD_QUALITY_UNCOMMON || rarity > HD_QUALITY_EPIC)
            continue;
        AffixRange& r = s_affix[a][rarity - HD_QUALITY_UNCOMMON];
        std::string const pool = f[2].Get<std::string>();
        r.pool = pool.empty() ? 'D' : pool[0];
        r.pct = f[3].Get<uint8>() != 0;
        r.min = f[4].Get<uint32>();
        r.max = std::max(r.min, f[5].Get<uint32>());
    } while (affix->NextRow());
    s_affixLoaded = true;
}

HdItemDef const* HdItems::Find(uint32 entry)
{
    auto itr = s_items.find(entry);
    return itr == s_items.end() ? nullptr : &itr->second;
}

namespace
{
    // Sablona pro hrdinu v rarite a urovni (slot podle vah, jen co classa nosi). Legendary bez kusu
    // v urovni = Epic. 0 = nic.
    uint32 PickWith(Player* pPlayer, uint8 rarity, uint8 tier)
    {
        auto pickFrom = [](std::vector<HdItemDef const*> const& list) -> uint32
        {
            return list.empty() ? 0 : list[urand(0, uint32(list.size()) - 1)]->item;
        };

        // Legendary: jeden ze dvou legendary classy hrdiny (v urovni podle vlny).
        if (rarity == HD_QUALITY_LEGENDARY)
        {
            std::vector<HdItemDef const*> list;
            for (auto const& e : s_items)
                if (e.second.legendary && e.second.tier == tier && Fits(e.second, pPlayer))
                    list.push_back(&e.second);
            if (uint32 item = pickFrom(list))
                return item;
            rarity = HD_QUALITY_EPIC;
        }

        // Slot podle vah (jen sloty, ktere classa nosi).
        std::vector<double> weights;
        for (uint8 k = 0; k < HD_IK_COUNT; ++k)
            weights.push_back(KindFor(k, pPlayer) ? double(HD_ITEM_KIND_WEIGHTS[k]) : 0.0);
        for (uint32 attempt = 0; attempt < 8; ++attempt)
        {
            int32 const kind = Weighted(weights);
            if (kind < 0)
                return 0;
            std::vector<HdItemDef const*> list;
            for (auto const& e : s_items)
            {
                HdItemDef const& d = e.second;
                if (d.legendary || d.kind != kind || !Fits(d, pPlayer))
                    continue;
                // Trinket: uroven az pri dropu; Ankh jen Rare (v jine rarite ho nenajde).
                if (d.rarity == rarity && (kind == HD_IK_TRINKET || d.tier == tier))
                    list.push_back(&d);
            }
            if (uint32 item = pickFrom(list))
                return item;
            weights[kind] = 0.0;    // v teto rarite nic, zkusit jiny slot
        }
        return 0;
    }
}

uint32 HdItems::Pick(Player* pPlayer, uint32 wave, HdDropSource source)
{
    if (!pPlayer || s_items.empty())
        return 0;
    uint32 const luck = HdSpellbook::Luck(pPlayer) + wave * HD_ITEM_LUCK_PER_WAVE;
    return PickWith(pPlayer, RollRarity(luck, source), RollTier(wave, luck));
}

bool HdItems::AddMarketOffer(Player* pPlayer, uint32 wave, std::vector<HdMarketOffer>& offers)
{
    if (!pPlayer || s_items.empty())
        return false;
    uint32 const luck = HdSpellbook::Luck(pPlayer);
    double const step = 1.0 + double(luck) / double(HD_MARKET_LUCK_DIV);
    std::vector<double> weights;
    for (uint32 i = 0; i < 4; ++i)
        weights.push_back(double(HD_MARKET_RARITY_WEIGHTS[i]) * std::pow(step, double(i)));
    uint32 const discount = std::min(luck / HD_MARKET_DISCOUNT_DIV, HD_MARKET_MAX_DISCOUNT_PCT);
    // Ruzne sablony: klient kupuje podle cisla itemu (CMSG_BUY_ITEM), dva stejne by nesly rozlisit.
    for (uint32 attempt = 0; attempt < 8; ++attempt)
    {
        int32 const pick = Weighted(weights);
        uint8 const rarity = uint8(HD_QUALITY_UNCOMMON + (pick < 0 ? 0 : pick));
        uint32 const item = PickWith(pPlayer, rarity, RollTier(wave, luck + wave * HD_ITEM_LUCK_PER_WAVE));
        HdItemDef const* def = item ? Find(item) : nullptr;
        if (!def || std::any_of(offers.begin(), offers.end(), [item](HdMarketOffer const& o) { return o.item == item; }))
            continue;
        // Cena podle skutecne rarity kusu (Legendary bez kusu v urovni je Epic).
        uint32 const* range = HD_MARKET_PRICE_GOLD[std::min<uint8>(def->rarity, HD_QUALITY_LEGENDARY) - HD_QUALITY_UNCOMMON];
        // Rozsah roste s vlnou: vlna 1 x1, kazda dalsi +HD_MARKET_PRICE_WAVE_PCT % (vlna 10 x2,35, vlna 30 x5,35).
        uint32 const scale = 100 + (std::max<uint32>(wave, 1) - 1) * HD_MARKET_PRICE_WAVE_PCT;
        uint32 const lo = (range[0] * scale + 50) / 100, hi = (range[1] * scale + 50) / 100;
        uint32 const gold = std::max<uint32>(1, (urand(lo, std::max(lo, hi)) * (100 - discount) + 50) / 100);
        HdMarketOffer offer;
        offer.item = item;
        offer.price = gold * 10000;
        offer.ids = RollIds(pPlayer, *def, wave);
        // Zeton prehozeni karet zustava v seznamu posledni.
        auto const token = std::find_if(offers.begin(), offers.end(),
            [](HdMarketOffer const& o) { return o.item == ITEM_HD_REROLL_TOKEN; });
        offers.insert(token, offer);
        return true;
    }
    return false;
}

std::vector<HdMarketOffer> HdItems::RollMarket(Player* pPlayer, uint32 wave, uint32 count)
{
    std::vector<HdMarketOffer> offers;
    if (!pPlayer || s_items.empty())
        return offers;
    for (uint32 i = 0; i < count; ++i)
        AddMarketOffer(pPlayer, wave, offers);
    // Zeton prehozeni karet (changelog 120): kus navic s mensi sanci nez ostatni, cena nahodna v pevnem
    // rozsahu (s vlnou neroste, stesti ji nesnizuje).
    if (roll_chance_i(int32(HD_REROLL_MARKET_CHANCE_PCT)) && sObjectMgr->GetItemTemplate(ITEM_HD_REROLL_TOKEN))
    {
        HdMarketOffer token;
        token.item = ITEM_HD_REROLL_TOKEN;
        token.price = urand(HD_REROLL_MARKET_PRICE_GOLD[0], HD_REROLL_MARKET_PRICE_GOLD[1]) * 10000;
        offers.push_back(token);
    }
    return offers;
}

bool HdItems::DropsToken(Player* pPlayer)
{
    if (!pPlayer || !sObjectMgr->GetItemTemplate(ITEM_HD_REROLL_TOKEN))
        return false;
    uint32 total = HD_REROLL_DROP_WEIGHT;
    for (uint8 k = 0; k < HD_IK_COUNT; ++k)
        if (KindFor(k, pPlayer))
            total += HD_ITEM_KIND_WEIGHTS[k];
    return urand(1, total) <= HD_REROLL_DROP_WEIGHT;
}

bool HdItems::GiveRolled(Player* pPlayer, uint32 entry, std::vector<uint32> const& ids, uint8 bag, uint8 slot)
{
    ItemPosCountVec dest;
    InventoryResult const msg = pPlayer->CanStoreNewItem(bag, slot, dest, entry, 1);
    if (msg != EQUIP_ERR_OK)
    {
        pPlayer->SendEquipError(msg, nullptr, nullptr, entry);
        return false;
    }
    Item* pItem = pPlayer->StoreNewItem(dest, entry, true);
    if (!pItem)
        return false;
    ApplyIds(pPlayer, pItem, ids);
    pPlayer->SendNewItem(pItem, 1, true, false);
    return true;
}

void HdItems::MarkPlain(Player* pPlayer, Item* pItem, uint8 tier)
{
    if (pPlayer && pItem)
        ApplyIds(pPlayer, pItem, { HD_ENCHANT_TIER + std::min<uint32>(3, std::max<uint32>(1, tier)) });
}

void HdItems::Update(Player* pPlayer, uint32 wave, HdGame* pGame)
{
    if (!pPlayer || !pPlayer->IsInWorld() || s_items.empty())
        return;
    HeroState& st = State(pPlayer);
    st.game = pGame;

    // Zeton prehozeni karet z koristi: v batohu nezustava, zmeni se v nabiti (HdSpellbook::AddRerolls).
    if (uint32 const tokens = pPlayer->GetItemCount(ITEM_HD_REROLL_TOKEN))
    {
        pPlayer->DestroyItemCount(ITEM_HD_REROLL_TOKEN, tokens, true);
        HdSpellbook::AddRerolls(pPlayer, tokens);
    }

    // Nove kusy (bez urovne) kdekoli v inventari: modifikatory.
    EachItem(pPlayer, [&](Item* pItem) { RollNew(pPlayer, pItem, wave); });

    // Soucet nasazenych kusu a podpis (zmena vybaveni = znovu nastavit staty).
    HdHeroItems items;
    uint64 sig = 1469598103934665603ULL;
    auto mix = [&sig](uint64 v) { sig = (sig ^ v) * 1099511628211ULL; };
    for (uint8 slot : WORN_SLOTS)
    {
        Item* pItem = pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
        HdItemDef const* def = pItem ? Find(pItem->GetEntry()) : nullptr;
        if (!def)
            continue;
        mix(pItem->GetGUID().GetCounter());
        uint8 tier = 1;
        for (uint8 e = 0; e < HD_ENCHANT_SLOTS; ++e)
        {
            uint32 const id = pItem->GetEnchantmentId(EnchantmentSlot(e));
            mix(id);
            if (id > HD_ENCHANT_TIER && id <= HD_ENCHANT_TIER + 3)
                tier = uint8(id - HD_ENCHANT_TIER);
            else if (id > HD_ENCHANT_AFFIX && id < HD_ENCHANT_AFFIX + HD_AF_COUNT * 1000)
            {
                uint32 const a = (id - HD_ENCHANT_AFFIX) / 1000;
                if (a && a < HD_AF_COUNT)
                    items.affix[a] += int32((id - HD_ENCHANT_AFFIX) % 1000);
            }
        }
        if (def->trinket)
        {
            items.trinket = def->trinket;
            items.trinketValue = def->value;
            items.trinketCooldownMs = def->cooldownMs;
            items.trinketTier = tier;
        }
        if (def->legendary)
            items.legendaryMask |= 1u << def->legendary;
        if (def->kind == HD_IK_SHIELD)
            items.shield = true;
    }
    mix(uint64(pPlayer->getClass()));
    // Zbran na dalku huntera (i ne z lootu): sili jeho schopnosti bez poskozeni zbrane (Apply).
    if (pPlayer->getClass() == CLASS_HUNTER)
        if (Item* pRanged = pPlayer->GetWeaponForAttack(RANGED_ATTACK, true))
            mix(pRanged->GetGUID().GetCounter());
    if (sig != st.signature || st.appliedTo != pPlayer)
    {
        st.items = items;
        st.signature = sig;
        Apply(pPlayer, st);
    }

    UpdateTrinket(pPlayer, pGame);
    SendStats(pPlayer, st);

    // Regenerace: zivoty za 5 s, kazdou sekundu petina (zlomky se scitaji).
    int32 const regen = st.items.affix[HD_AF_REGEN];
    if (regen > 0 && pPlayer->IsAlive() && pPlayer->GetHealth() < pPlayer->GetMaxHealth())
    {
        st.regenCarry += float(regen) / 5.0f;
        uint32 const heal = uint32(st.regenCarry);
        if (heal)
        {
            st.regenCarry -= float(heal);
            pPlayer->ModifyHealth(int32(heal));
        }
    }
}

std::vector<uint32> HdItems::PreRoll(Player* pFor, uint32 entry, uint32 wave, Player* pOwner)
{
    HdItemDef const* def = Find(entry);
    if (!def || !pFor)
        return {};
    std::vector<uint32> ids = RollIds(pFor, *def, wave);
    s_preRolled.emplace(entry, PreRolled{ pOwner ? pOwner->GetGUID().GetRawValue() : 0, getMSTime(), ids });
    return ids;
}

void HdItems::SendLootAffixes(Player* pTo, uint32 entry, std::vector<uint32> const& ids)
{
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(entry);
    if (!pTo || !proto || ids.empty())
        return;
    std::string line = std::string("LR;") + proto->Name1.c_str() + ";";
    for (size_t i = 0; i < ids.size(); ++i)
        line += (i ? "," : "") + std::to_string(ids[i]);
    HdSendAddonTo(pTo, line);
}

// Sloty enchantu, ktere nese odkaz predmetu v chatu: trvaly enchant a tri "drahokamy".
static uint8 const HD_LINK_SLOTS[] = { 0, 2, 3, 4 };

std::vector<uint32> HdItems::IdsOf(Item const* pItem)
{
    std::vector<uint32> ids;
    uint32 const tier = pItem ? pItem->GetEnchantmentId(EnchantmentSlot(HD_ENCHANT_SLOT_TIER)) : 0;
    if (tier <= HD_ENCHANT_TIER || tier >= HD_ENCHANT_AFFIX)
        return ids;

    ids.push_back(tier);
    for (uint8 slot : HD_AFFIX_SLOTS)
    {
        uint32 const id = pItem->GetEnchantmentId(EnchantmentSlot(slot));
        if (id > HD_ENCHANT_AFFIX)
            ids.push_back(id);
    }
    return ids;
}

std::string HdItems::LinkInfo(uint32 entry, std::vector<uint32> const& ids)
{
    // Kde ktery modifikator na kusu sedi (jako ApplyIds).
    uint32 bySlot[HD_ENCHANT_SLOTS] = {};
    for (size_t i = 0; i < ids.size() && i <= HD_MAX_AFFIXES; ++i)
        bySlot[i == 0 ? HD_ENCHANT_SLOT_TIER : HD_AFFIX_SLOTS[i - 1]] = ids[i];

    std::string info = std::to_string(entry);
    for (uint8 slot : HD_LINK_SLOTS)
        info += ":" + std::to_string(bySlot[slot]);
    // Popisek kusu jde po slotech.
    char const* sep = ";";
    for (uint32 id : bySlot)
        if (id)
        {
            info += sep + std::to_string(id);
            sep = ",";
        }
    if (*sep == ';')
        info += sep;    // kus bez modifikatoru: seznam prazdny, strednik zustava
    return info;
}

std::string HdItems::ChatLink(uint32 entry, std::vector<uint32> const& ids)
{
    ItemTemplate const* proto = sObjectMgr->GetItemTemplate(entry);
    if (!proto)
        return "";

    std::string const info = LinkInfo(entry, ids);
    uint32 const quality = proto->Quality < MAX_ITEM_QUALITY ? proto->Quality : uint32(ITEM_QUALITY_NORMAL);
    char color[12];
    snprintf(color, sizeof(color), "%08x", ItemQualityColors[quality]);
    // Za enchanty ctvrty drahokam, nahodna vlastnost, jeji zaklad a level: kus hry je nema.
    return std::string("|c") + color + "|Hitem:" + info.substr(0, info.find(';')) + ":0:0:0:0|h[" + proto->Name1
        + "]|h|r";
}

void HdItems::ShareLinks(Player* pPlayer, std::string const& text)
{
    static char const TAG[] = "|Hitem:";
    static uint32 const HD_LINKS_PER_MESSAGE = 4;
    std::vector<std::string> sent;
    for (size_t pos = text.find(TAG); pos != std::string::npos && sent.size() < HD_LINKS_PER_MESSAGE;
         pos = text.find(TAG, pos + 1))
    {
        // Zacatek odkazu: entry a enchanty slotu HD_LINK_SLOTS.
        char const* p = text.c_str() + pos + sizeof(TAG) - 1;
        char* end = nullptr;
        uint32 const entry = uint32(std::strtoul(p, &end, 10));
        uint32 linked[std::size(HD_LINK_SLOTS)] = {};
        for (uint32& id : linked)
        {
            if (end == p || *end != ':')
                break;

            p = end + 1;
            id = uint32(std::strtoul(p, &end, 10));
        }
        if (!Find(entry))
            continue;

        // Kus, ze ktereho odkaz vznikl: v inventari pisatele se stejnymi enchanty v techto slotech.
        std::vector<uint32> ids;
        EachItem(pPlayer, [&](Item* pItem)
        {
            if (!ids.empty() || !pItem || pItem->GetEntry() != entry)
                return;

            for (size_t i = 0; i < std::size(HD_LINK_SLOTS); ++i)
                if (pItem->GetEnchantmentId(EnchantmentSlot(HD_LINK_SLOTS[i])) != linked[i])
                    return;

            ids = IdsOf(pItem);
        });
        if (ids.empty())
            continue;

        std::string const line = "IL;" + LinkInfo(entry, ids);
        if (std::find(sent.begin(), sent.end(), line) != sent.end())
            continue;

        sent.push_back(line);
        for (auto const& ref : pPlayer->GetMap()->GetPlayers())
            HdSendAddonTo(ref.GetSource(), line);
    }
}

void HdItems::Reset(Player* pPlayer)
{
    if (!pPlayer)
        return;
    auto itr = s_heroes.find(pPlayer->GetGUID().GetRawValue());
    if (itr == s_heroes.end())
        return;
    Unapply(pPlayer, itr->second);
    s_heroes.erase(itr);
}

HdHeroItems const& HdItems::Get(Player* pPlayer)
{
    if (!pPlayer)
        return s_none;
    auto itr = s_heroes.find(pPlayer->GetGUID().GetRawValue());
    return itr == s_heroes.end() ? s_none : itr->second.items;
}

int32 HdItems::Affix(Player* pPlayer, HdAffix affix)
{
    if (affix == HD_AF_NONE || affix >= HD_AF_COUNT)
        return 0;
    int32 const v = Get(pPlayer).affix[affix];
    switch (affix)
    {
        case HD_AF_DODGE:    return std::min(v, HD_CAP_DODGE);
        case HD_AF_BLOCK:    return std::min(v, HD_CAP_BLOCK);
        case HD_AF_CRIT:     return std::min(v, HD_CAP_CRIT);
        case HD_AF_COOLDOWN: return std::min(v, HD_CAP_COOLDOWN);
        default:             return v;
    }
}

uint32 HdItems::Luck(Player* pPlayer)
{
    HdHeroItems const& it = Get(pPlayer);
    uint32 luck = uint32(std::max(0, it.affix[HD_AF_LUCK]));
    if (it.trinket == HD_TR_CLOVER)
        luck += it.trinketValue;
    return luck;
}

bool HdItems::HasLegendary(Player* pPlayer, HdLegendary legendary)
{
    return (Get(pPlayer).legendaryMask >> legendary) & 1;
}

bool HdItems::Dodge(Player* pVictim)
{
    int32 const chance = Affix(pVictim, HD_AF_DODGE);
    return chance > 0 && roll_chance_i(chance);
}

uint32 HdItems::Block(Player* pVictim, uint32 damage)
{
    HdHeroItems const& it = Get(pVictim);
    int32 const chance = Affix(pVictim, HD_AF_BLOCK);
    if (!it.shield || chance <= 0 || !roll_chance_i(chance))
        return 0;
    // Sila bloku stitu (sablona) a modifikatoru.
    uint32 value = uint32(std::max(0, it.affix[HD_AF_BLOCK_VALUE]));
    if (Item* pShield = pVictim->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND))
        value += pShield->GetTemplate()->Block;
    return std::min(damage, value);
}

// ---- trinkety ---------------------------------------------------------------------------------

uint32 HdItems::Trinket(Player* pPlayer, HdTrinket trinket)
{
    HdHeroItems const& it = Get(pPlayer);
    return it.trinket == trinket ? it.trinketValue : 0;
}

bool HdItems::InProc()
{
    return s_proc;
}

void HdItems::OnCast(Player* pPlayer, SpellInfo const* pSpell, Unit* pTarget, bool hasDest, float x, float y, float z)
{
    if (!pPlayer || !pSpell)
        return;
    HdHeroItems const& it = Get(pPlayer);
    // Vichrova sekera: druha otocka po 1 s, zkraceni cooldownu zasahy se pocita znovu.
    if (pSpell->Id == HD_SPELL_WHIRLWIND && HasLegendary(pPlayer, HD_LG_WHIRLWIND))
    {
        State(pPlayer).whirlCut = 0;
        pPlayer->m_Events.AddEvent(new HdWhirlAgainEvent(*pPlayer), pPlayer->m_Events.CalculateTime(HD_LG_WHIRL_DELAY_MS));
    }
    if (!it.trinket)
        return;
    uint32 const now = getMSTime();
    // Roh zurivosti: schopnost s cooldownem aspon 20 s.
    if (it.trinket == HD_TR_HORN && std::max(pSpell->RecoveryTime, pSpell->CategoryRecoveryTime) >= HD_HORN_MIN_COOLDOWN_MS)
    {
        State(pPlayer).hornUntil = now + HD_HORN_MS;
        ShowProc(pPlayer, false, HD_TR_HORN, "Roh zurivosti");
    }
    // Gem of Echoes: utocne kouzlo hrdiny znovu, jako nova instance (triggered: bez many a cooldownu,
    // plosne kouzlo na stejne misto, poskozeni se scita).
    if (it.trinket == HD_TR_ECHOES && roll_chance_i(int32(it.trinketValue)))
    {
        HdBookSpell const* book = HdFindBookSpell(pSpell->Id);
        if (!book || (book->cat != HD_BOOK_SINGLE && book->cat != HD_BOOK_AOE))
            return;
        ShowProc(pPlayer, false, HD_TR_ECHOES, "Gem of Echoes");
        // Explosive Trap: vybuch dela server (dalsi pod nejblizsim nepritelem), kouzlo samo nic.
        if (pSpell->Id == HD_SPELL_EXPLOSIVE_TRAP)
        {
            HdSpellbook::OnCast(pPlayer, pSpell, pTarget);
            return;
        }
        if (hasDest)
            pPlayer->CastSpell(x, y, z, pSpell->Id, true);
        else if (pTarget && pTarget->IsAlive())
            pPlayer->CastSpell(pTarget, pSpell, true);
        else
            pPlayer->CastSpell(pPlayer, pSpell, true);
    }
}

void HdItems::ShowProc(Player* pPlayer, bool legendary, uint8 id, char const* text)
{
    if (!pPlayer || !pPlayer->IsInWorld())
        return;
    HeroState& st = State(pPlayer);
    uint32 const now = getMSTime();
    uint32& last = st.procShown[(legendary ? 1000u : 0u) + id];
    if (last && !Reached(now, last + HD_PROC_SHOW_GAP_MS))
        return;
    last = now ? now : 1;
    // Sablona nasazeneho kusu: addon podle ni najde ikonu ve vybave.
    uint32 entry = 0;
    for (uint8 slot = EQUIPMENT_SLOT_START; slot < EQUIPMENT_SLOT_END && !entry; ++slot)
        if (Item* pItem = pPlayer->GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
            if (HdItemDef const* def = Find(pItem->GetEntry()))
                if (legendary ? def->legendary == id : def->trinket == id)
                    entry = pItem->GetEntry();
    char buf[160];
    snprintf(buf, sizeof(buf), "PX;I;%u;%s", entry, text);
    HdSendAddonTo(pPlayer, buf);
}

int32 HdItems::RangedWeaponBonusPct(Player* pPlayer)
{
    return pPlayer && pPlayer->getClass() == CLASS_HUNTER ? RangedWeaponPct(pPlayer) : 0;
}

int32 HdItems::AttackPowerBonusPct(Player* pPlayer)
{
    return pPlayer ? AttackPowerPct(pPlayer->getClass(), Get(pPlayer)) : 0;
}

uint32 HdItems::HornPct(Player* pPlayer)
{
    if (!pPlayer)
        return 0;
    auto itr = s_heroes.find(pPlayer->GetGUID().GetRawValue());
    if (itr == s_heroes.end() || itr->second.items.trinket != HD_TR_HORN)
        return 0;
    return Reached(getMSTime(), itr->second.hornUntil) ? 0 : itr->second.items.trinketValue;
}

void HdItems::OnHeroHit(Player* pHero, Creature* pVictim, uint32 damage, HdGame* pGame)
{
    if (s_proc || !pHero || !pVictim || !damage)
        return;
    HdHeroItems const& it = Get(pHero);
    switch (it.trinket)
    {
        case HD_TR_FANG:
            // Upiri tesak: % poskozeni leci hrdinu.
            if (pHero->IsAlive())
                if (uint32 const heal = damage * it.trinketValue / 100)
                    pHero->ModifyHealth(int32(heal));
            break;
        case HD_TR_FROST:
            // Mrazivy krystal: sance zpomalit cil.
            if (pVictim->IsAlive() && roll_chance_i(int32(it.trinketValue)))
                if (hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pVictim->AI()))
                {
                    pAI->ApplySlow(HD_FROST_SLOW_PCT, HD_FROST_SLOW_MS);
                    ShowProc(pHero, false, HD_TR_FROST, "Mrazivy krystal");
                }
            break;
        default:
            break;
    }
}

uint32 HdItems::BeforeHeroDamage(Player* pHero, uint32 damage)
{
    if (!pHero || !damage)
        return damage;
    HdHeroItems const& it = Get(pHero);
    if (it.trinket != HD_TR_UTHER)
        return damage;
    HeroState& st = State(pHero);
    uint32 const now = getMSTime();
    if (!Reached(now, st.utherUntil))
        return 0;   // stit trva
    // Pokles na 10 % zivotu (nebo smrt): Divine Shield na hodnotu trinketu (s), cooldown.
    uint32 const left = pHero->GetHealth() > damage ? pHero->GetHealth() - damage : 0;
    if (!Reached(now, st.trinketReadyAt) || uint64(left) * 100 > uint64(pHero->GetMaxHealth()) * HD_UTHER_HEALTH_PCT)
        return damage;
    st.utherUntil = now + it.trinketValue * IN_MILLISECONDS;
    st.trinketReadyAt = now + it.trinketCooldownMs;
    ShowProc(pHero, false, HD_TR_UTHER, "Utheruv stit");
    pHero->CastSpell(pHero, HD_SPELL_DIVINE_SHIELD, true);
    HdSysMsg(pHero, "|cffffd100Utheruv stit:|r %u s bez poskozeni.", it.trinketValue);
    return 0;
}

void HdItems::OnHeroDamaged(Player* pHero, Unit* pSource, uint32 damage)
{
    if (s_proc || !pHero || !pSource || !damage)
        return;
    uint32 const pct = Trinket(pHero, HD_TR_THORNS);
    Creature* pEnemy = pSource->ToCreature();
    if (!pct || !pEnemy || !pEnemy->IsAlive() || !dynamic_cast<hd_enemyAI*>(pEnemy->AI()))
        return;
    // Trnity idol: cast rany zpet na utocnika.
    s_proc = true;
    HeroState& st = State(pHero);
    st.trinketDamage += HdDealDamage(pHero, pEnemy, std::max<uint32>(1, damage * pct / 100), 0);
    ++st.trinketTargets;
    s_proc = false;
}

bool HdItems::UseAnkh(Player* pHero, uint32 deadMs)
{
    HdHeroItems const& it = Get(pHero);
    if (it.trinket != HD_TR_ANKH || deadMs < it.trinketValue * IN_MILLISECONDS)
        return false;
    HeroState& st = State(pHero);
    uint32 const now = getMSTime();
    if (!Reached(now, st.trinketReadyAt))
        return false;
    st.trinketReadyAt = now + it.trinketCooldownMs;
    ShowProc(pHero, false, HD_TR_ANKH, "Ankh vzkriseni");
    return true;
}

void HdItems::UpdateTrinket(Player* pHero, HdGame* pGame)
{
    HeroState& st = State(pHero);
    HdHeroItems const& it = st.items;
    // Utheruv stit skoncil: aura pryc.
    if (st.utherUntil && Reached(getMSTime(), st.utherUntil))
    {
        st.utherUntil = 0;
        pHero->RemoveAurasDueToSpell(HD_SPELL_DIVINE_SHIELD);
    }
    // Cloak of Flames: kazdou sekundu nepratelum do 8 yd (hodnota x uroven trinketu).
    if (it.trinket == HD_TR_FLAMES && pGame && pHero->IsAlive())
    {
        uint8 const tier = std::min<uint8>(3, std::max<uint8>(1, it.trinketTier));
        uint32 const damage = uint32(float(it.trinketValue) * HD_AFFIX_TIER_FLAT[tier - 1] + 0.5f);
        s_proc = true;
        HeroState& st = State(pHero);
        for (Creature* pEnemy : pGame->EnemiesNear(pHero->GetPositionX(), pHero->GetPositionY(), HD_FLAMES_RANGE))
            if (pEnemy->IsAlive())
            {
                st.trinketDamage += HdDealDamage(pHero, pEnemy, damage, HD_SPELL_FLAMES, false, true);
                ++st.trinketTargets;
            }
        s_proc = false;
    }
}

// ---- legendary --------------------------------------------------------------------------------

void HdItems::OnSpellDamage(Player* pPlayer, Unit* pVictim, SpellInfo const* pSpell, uint32 damage, bool crit)
{
    if (s_proc || !pPlayer || !pVictim || !pSpell || !damage)
        return;
    auto itr = s_heroes.find(pPlayer->GetGUID().GetRawValue());
    if (itr == s_heroes.end())
        return;
    HeroState& st = itr->second;
    Creature* pEnemy = pVictim->ToCreature();
    if (!pEnemy || !dynamic_cast<hd_enemyAI*>(pEnemy->AI()))
        return;

    // Amulet boure: jen primy zasah schopnosti hrdiny (tento hook: DealSpellDamage, i schopnosti zbrani
    // a kazdy cil plosneho kouzla), ne tiky DoT, plochy na zemi ani utok zbrani (Adam 18. 11., changelog 78).
    // Sance na blesk do 3 dalsich nepratel, 50 / 75 / 100 % zasahu podle rarity (hodnota 8 / 12 / 16 % x 6,25).
    HdGame* pGame = st.game;
    if (st.items.trinket == HD_TR_STORM && pGame && HdHasHeroSpellBit(pSpell))
    {
        ++st.trinketHits;
        if (roll_chance_i(int32(st.items.trinketValue)))
        {
            ++st.trinketProcs;
            ShowProc(pPlayer, false, HD_TR_STORM, "Amulet boure");
            uint32 const bolt = std::max<uint32>(1, std::min(damage, pEnemy->GetMaxHealth()) * st.items.trinketValue * 625 / 10000);
            uint32 hit = 0;
            s_proc = true;
            for (Creature* pOther : pGame->EnemiesNear(pEnemy->GetPositionX(), pEnemy->GetPositionY(), HD_STORM_RANGE))
            {
                if (pOther == pEnemy || !pOther->IsAlive())
                    continue;
                HdSendSpellGo(pPlayer, pOther, HD_SPELL_STORM);
                st.trinketDamage += HdDealDamage(pPlayer, pOther, bolt, HD_SPELL_STORM);
                ++st.trinketTargets;
                if (++hit >= HD_STORM_TARGETS)
                    break;
            }
            s_proc = false;
        }
    }
    if (!st.items.legendaryMask)
        return;
    auto has = [&](HdLegendary l) { return (st.items.legendaryMask >> l) & 1; };
    // Plosne poskozeni kolem zasazeneho nepritele (nova instance: bez dalsich ucinku itemu).
    // flight: poskozeni az po doletu strely od zasazeneho k dalsimu (rychlost kouzla), jinak hned.
    auto splash = [&](float range, uint32 pct, uint32 maxTargets, uint32 spellId, bool flight = false)
    {
        if (!st.game)
            return;
        uint32 const amount = std::max<uint32>(1, damage * pct / 100);
        std::vector<Creature*> nearby = st.game->EnemiesNear(pVictim->GetPositionX(), pVictim->GetPositionY(), range);
        std::sort(nearby.begin(), nearby.end(), [pVictim](Creature* a, Creature* b) { return pVictim->GetDistance(a) < pVictim->GetDistance(b); });
        uint32 hit = 0;
        s_proc = true;
        for (Creature* pOther : nearby)
        {
            if (pOther == pVictim || !pOther->IsAlive())
                continue;
            HdSendSpellGo(pVictim, pOther, spellId);  // strela/vybuch od zasazeneho k dalsimu
            if (flight && pSpell->Speed > 0.0f)
            {
                uint32 const ms = std::max<uint32>(50, uint32(pVictim->GetDistance(pOther) / pSpell->Speed * 1000.0f));
                pPlayer->m_Events.AddEvent(new HdBoltBounceEvent(*pPlayer, pOther->GetGUID(), amount), pPlayer->m_Events.CalculateTime(ms));
            }
            else
                HdDealDamage(pPlayer, pOther, amount, spellId);
            if (maxTargets && ++hit >= maxTargets)
                break;
        }
        s_proc = false;
    };
    switch (pSpell->Id)
    {
        case HD_SPELL_WHIRLWIND:
            // Vichrova sekera: kazdy zasah zkrati cooldown o 0,5 s, za jedno seslani nejvic 4 s.
            if (has(HD_LG_WHIRLWIND) && st.whirlCut < HD_LG_WHIRL_CUT_MAX_MS)
            {
                st.whirlCut += HD_LG_WHIRL_CUT_MS;
                HdShortenCooldown(pPlayer, HD_SPELL_WHIRLWIND, HD_LG_WHIRL_CUT_MS);
            }
            break;
        case HD_SPELL_MULTISHOT:
            // Struna tisice sipu: kazdy zasah zkrati cooldown Aimed Shot o 0,5 s.
            if (has(HD_LG_MULTISHOT))
                HdShortenCooldown(pPlayer, HD_SPELL_AIMED, HD_LG_MULTI_AIMED_CUT_MS);
            break;
        case HD_SPELL_PYROBLAST:
            // Hul plamenneho srdce: kriticky Pyroblast vybuchne kolem cile.
            if (has(HD_LG_PYROBLAST) && crit)
            {
                splash(HD_LG_PYRO_RANGE, HD_LG_PYRO_PCT, 0, HD_SPELL_PYROBLAST);
                ShowProc(pPlayer, true, HD_LG_PYROBLAST, "Vybuch Pyroblastu");
            }
            break;
        case HD_SPELL_SHADOWBOLT:
            // Lebka zatracence: odraz na 2 dalsi nepratele.
            if (has(HD_LG_SHADOWBOLT))
            {
                splash(HD_LG_BOLT_RANGE, HD_LG_BOLT_PCT, HD_LG_BOLT_TARGETS, HD_SPELL_SHADOWBOLT, true);
                ShowProc(pPlayer, true, HD_LG_SHADOWBOLT, "Odraz Shadow Boltu");
            }
            break;
        default:
            break;
    }
}

HdHeroSpellEffect const* HdItems::LegendaryHitEffect(Player* pPlayer, uint32 spellId)
{
    // Hromova pecet: Thunder Clap omraci (bosse ne, hd_enemyAI::ApplyHeroEffect).
    static HdHeroSpellEffect const thunderStun = { HD_SPELL_THUNDER, HD_HE_STUN, HD_LG_THUNDER_STUN_MS, 0 };
    if (spellId == HD_SPELL_THUNDER && HasLegendary(pPlayer, HD_LG_THUNDER))
        return &thunderStun;
    return nullptr;
}

namespace
{
    // Hrdina, ktery na nepriteli ma auru kouzla a nasazeny legendary (nebo nullptr pro kazdeho dalsiho).
    template <typename F>
    void ForLegendaryCasters(Creature* pEnemy, uint32 spellId, HdLegendary legendary, F&& f)
    {
        auto range = pEnemy->GetOwnedAuras().equal_range(spellId);
        for (auto itr = range.first; itr != range.second; ++itr)
            if (Player* pHero = HdMapPlayer(pEnemy->GetMap(), itr->second->GetCasterGUID()))
                if (HdItems::HasLegendary(pHero, legendary))
                    f(pHero);
    }
}

uint32 HdItems::VulnPct(Creature* pEnemy)
{
    if (!pEnemy)
        return 0;
    uint32 pct = 0;
    // Lovcova trofej: oznaceni Hunter's Mark dostavaji vic. Prsten vecne zimy: zmrazeni Frost Novou.
    bool mark = false, nova = false;
    ForLegendaryCasters(pEnemy, HD_SPELL_MARK, HD_LG_MARK, [&](Player*) { mark = true; });
    ForLegendaryCasters(pEnemy, HD_SPELL_FROSTNOVA, HD_LG_FROSTNOVA, [&](Player*) { nova = true; });
    if (mark)
        pct += HD_LG_MARK_VULN_PCT;
    if (nova)
        pct += HD_LG_NOVA_VULN_PCT;
    return pct;
}

void HdItems::DeathCarry(Creature* pEnemy, std::vector<std::pair<ObjectGuid, uint32>>& out)
{
    out.clear();
    if (!pEnemy)
        return;
    ForLegendaryCasters(pEnemy, HD_SPELL_MARK, HD_LG_MARK, [&](Player* pHero)
    {
        out.emplace_back(pHero->GetGUID(), HD_SPELL_MARK);
        ShowProc(pHero, true, HD_LG_MARK, "Hunter's Mark preskocil");
    });
    ForLegendaryCasters(pEnemy, HD_SPELL_CORRUPTION, HD_LG_CORRUPTION, [&](Player* pHero)
    {
        out.emplace_back(pHero->GetGUID(), HD_SPELL_CORRUPTION);
        ShowProc(pHero, true, HD_LG_CORRUPTION, "Corruption preskocila");
    });
}

void HdItems::Carry(Creature* pDead, std::vector<std::pair<ObjectGuid, uint32>> const& carry, std::vector<Creature*> nearby)
{
    if (!pDead || carry.empty())
        return;
    std::sort(nearby.begin(), nearby.end(), [pDead](Creature* a, Creature* b) { return pDead->GetDistance(a) < pDead->GetDistance(b); });
    for (auto const& c : carry)
    {
        Player* pHero = HdMapPlayer(pDead->GetMap(), c.first);
        if (!pHero || !pHero->IsInWorld())
            continue;
        bool const mark = c.second == HD_SPELL_MARK;
        // Lovcova trofej: znacka na nejblizsiho bez znacky. Hul morove duse: Corruption na 2 nejblizsi
        // bez Corruption od hrdiny.
        uint32 const count = mark ? 1 : HD_LG_CORRUPTION_JUMPS;
        float const range = mark ? HD_LG_MARK_RANGE : HD_LG_CORRUPTION_RANGE;
        uint32 done = 0;
        for (Creature* pOther : nearby)
        {
            if (pOther == pDead || !pOther->IsAlive() || pDead->GetDistance2d(pOther) > range)
                continue;
            bool const has = mark ? pOther->HasAura(HD_SPELL_MARK) : pOther->GetAura(HD_SPELL_CORRUPTION, c.first) != nullptr;
            if (has)
                continue;
            pHero->CastSpell(pOther, c.second, true);
            if (++done >= count)
                break;
        }
    }
}
