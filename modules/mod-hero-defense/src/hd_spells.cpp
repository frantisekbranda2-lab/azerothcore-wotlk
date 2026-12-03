/*
 * Hero Defense - upravy kouzel klienta 3.3.5a pri startu serveru.
 *
 * Klient zna jen kouzla ze sveho Spell.dbc (nazev, ikona, mireni). Hra proto pouziva existujici NPC
 * kouzla jako "nosice" a server jim da jiny ucinek:
 *   - kouzla stavby (HD_LINES): vyvolaji zakladni jednotku linie na misto, kam hrac klikl,
 *   - vizualni aury (HdVisual a dalsi): neskodna aura, ktera je jen ikona a efekt na modelu; ucinek
 *     pocita server sam,
 *   - rychlost strel a svitek zkusenosti.
 *
 * Ve verzi pro WoW 1.12 to delalo SQL nad tabulkou spell_template (hero_defense_towers.sql,
 * hero_defense_loot.sql). AzerothCore cte kouzla z Spell.dbc; modul je upravi v pameti hned po
 * nacteni (GlobalScript::OnLoadSpellCustomAttr), do databaze ani do souboru DBC nic nepise.
 * Klient ma k tymz kouzlum nazvy, ikony a mireni v benilla-formats spells/hero_defense.rs: cisla
 * kouzel v obou mistech musi sedet.
 *
 * Kouzla hrdinu (knizky kouzel) jsou ve vygenerovanem hd_hero_spell_patches.cpp (tools/prevod/gen_hero_spells.js):
 * hodnoty a stavba efektu podle verze 1.12, viz docs/PREVOD.md.
 */

#include "hd_compat.h"
#include "hd_defs.h"
#include "DBCStores.h"
#include "ScriptMgr.h"
#include "SpellInfo.h"

using namespace HeroDefense;

// hd_hero_spell_patches.cpp (vygenerovano)
bool HdApplyHeroSpellPatch(SpellInfo* s);
uint32 HdHeroSpellPatchCount();

namespace
{
    // SummonProperties.dbc 64: vyvolani bez vlastnika a bez slotu (kategorie 0, typ 0). Spell::EffectSummonType
    // pak vola Player::SummonCreature: vyvolany je TempSummon hrace, jak cte hd_tower.cpp (GetSummonerGUID).
    constexpr int32 HD_SUMMON_PROPERTIES = 64;
    // SpellRange.dbc 13: 0 az 50 000 yd ("Anywhere"). Stavi se i z rezimu divaka daleko od hrdiny.
    constexpr uint32 HD_RANGE_ANYWHERE = 13;
    constexpr uint32 HD_RANGE_SELF = 1;
    // SpellCastTimes.dbc 1: okamzite.
    constexpr uint32 HD_CAST_INSTANT = 1;

    // Vizualni aury: kouzlo a jestli je to debuff (1) nebo buff (0). Cisla jako HdVisual v hd_defs.h
    // a kouzla ploch z tabulky hd_tower_ability.
    struct HdVisualAura
    {
        uint32 spell;
        bool negative;
    };

    HdVisualAura const HD_VISUAL_AURAS[] =
    {
        { HD_VISUAL_POISON,        true  },
        { HD_VISUAL_FIRE,          true  },
        { HD_VISUAL_SHADOW,        true  },
        { HD_VISUAL_FROST,         true  },
        { HD_VISUAL_SLOW,          true  },
        { HD_VISUAL_DISEASE,       true  },
        { HD_VISUAL_ROOT,          true  },
        { HD_VISUAL_NET,           true  },
        { HD_VISUAL_BLEED,         true  },
        { HD_VISUAL_FREEZE,        true  },
        { HD_VISUAL_STUN,          true  },
        { HD_VISUAL_UNIT_STUN,     true  },
        { HD_VISUAL_FEAR,          true  },
        { HD_VISUAL_HASTE,         false },
        { HD_VISUAL_OVERCHARGE,    false },
        { HD_VISUAL_HERO_DAMAGE,   false },
        { HD_VISUAL_HERO_ARMOR,    false },
        { HD_VISUAL_ENEMY_SHIELD,  false },
        { HD_VISUAL_ENEMY_ENRAGE,  false },
        { HD_VISUAL_ENEMY_REGEN,   false },
        { HD_SPELL_ENEMY_WEAKEN,   true  },   // oslabeni jednotky hrace od nepritele (HD_TRAIT_WEAKEN)
        { 6982,                    false },   // Gust of Wind: plocha jedovy vir (Whirlwind Wyvern)
        { 3742,                    false },   // Static Electricity: plocha bourka (Stormy Wyvern)
        { 10092,                   false },   // Sand Storm: plocha hurikan (Stormcaller)
        { HD_VISUAL_GLAIVE_SPIN,   false },   // Whirlwind: plocha rotujici gleva
        { 12187,                   false },   // Disease Cloud: plocha jedovata zem (Toxic Treant)
        { 974,                     false },   // Earth Shield: stit zeme Shamana (HD_VISUAL_EARTH_SHIELD)
    };

    // Strely, ktere jsou v klientu moc rychle (yd/s). Klient ma stejne hodnoty (HD_SPELL_SPEEDS):
    // server podle rychlosti pocita, kdy strela doleti.
    struct HdSpellSpeed
    {
        uint32 spell;
        float speed;
    };

    HdSpellSpeed const HD_SPELL_SPEEDS[] =
    {
        { 24020, 20.0f },   // Axe Flurry: sekery (puvodne 40)
        {  9483, 15.0f },   // Boulder: katapult a delo (puvodne 30)
        // Strely jednotek z 3.3.5a (changelog 15): stejne pomale jako strely, ktere nahradily.
        { 58858, 15.0f },   // Boulder Assault: delo tanku (puvodne 25)
        { 59464, 15.0f },   // Hurl Boulder: horici koule Oblehaciho stroje a Lavoveho golema (puvodne 35)
        { 74307, 15.0f },   // Tank Buster: delo Plamenometu (puvodne 30)
        { 55818, 15.0f },   // Hurl Boulder: balvan golemu (puvodne 20)
        { 39635, 20.0f },   // Throw Glaive: Dvojita gleva (puvodne 40; Glaive 36500 ma 20 sama)
    };

    // Svitek zkusenosti (item 90200): kouzlo vyvola u sesilatele neviditelne NPC, ktere da XP.
    constexpr uint32 HD_SPELL_XP_SCROLL = 5202;

    void ClearEffect(SpellInfo* pSpell, uint8 index)
    {
        SpellEffectInfo& effect = pSpell->Effects[index];
        effect.Effect = 0;
        effect.ApplyAuraName = SPELL_AURA_NONE;
        effect.Amplitude = 0;
        effect.DieSides = 0;
        effect.RealPointsPerLevel = 0.0f;
        effect.BasePoints = 0;
        effect.PointsPerComboPoint = 0.0f;
        effect.MiscValue = 0;
        effect.MiscValueB = 0;
        effect.Mechanic = MECHANIC_NONE;
        effect.TargetA = SpellImplicitTargetInfo(0);
        effect.TargetB = SpellImplicitTargetInfo(0);
        effect.RadiusEntry = nullptr;
        effect.ChainTarget = 0;
        effect.ItemType = 0;
        effect.TriggerSpell = 0;
        effect.SpellClassMask = flag96();
    }

    // Nosic bez ceny, cooldownu, predmetu a pozadavku (NPC kouzla je casto maji).
    void MakeFree(SpellInfo* pSpell)
    {
        pSpell->CastTimeEntry = sSpellCastTimesStore.LookupEntry(HD_CAST_INSTANT);
        pSpell->RecoveryTime = 0;
        pSpell->CategoryRecoveryTime = 0;
        pSpell->StartRecoveryTime = 0;
        pSpell->StartRecoveryCategory = 0;
        pSpell->CategoryEntry = nullptr;
        pSpell->ManaCost = 0;
        pSpell->ManaCostPercentage = 0;
        pSpell->ManaCostPerlevel = 0;
        pSpell->ManaPerSecond = 0;
        pSpell->ManaPerSecondPerLevel = 0;
        pSpell->RuneCostID = 0;
        pSpell->Reagent.fill(0);
        pSpell->ReagentCount.fill(0);
        pSpell->Totem.fill(0);
        pSpell->TotemCategory.fill(0);
        pSpell->EquippedItemClass = -1;
        pSpell->EquippedItemSubClassMask = 0;
        pSpell->EquippedItemInventoryTypeMask = 0;
        pSpell->RequiresSpellFocus = 0;
        pSpell->Stances = 0;
        pSpell->StancesNot = 0;
        pSpell->TargetCreatureType = 0;
        pSpell->CasterAuraState = 0;
        pSpell->TargetAuraState = 0;
        pSpell->CasterAuraStateNot = 0;
        pSpell->TargetAuraStateNot = 0;
        pSpell->CasterAuraSpell = 0;
        pSpell->TargetAuraSpell = 0;
        pSpell->ExcludeCasterAuraSpell = 0;
        pSpell->ExcludeTargetAuraSpell = 0;
        pSpell->FacingCasterFlags = 0;
        pSpell->AreaGroupId = 0;
        pSpell->MaxAffectedTargets = 0;
    }

    // Kouzlo stavby: vyvola jednotku `entry` na misto, kam hrac klikl. Jednotka zustava, dokud ji
    // hra neodstrani (bez trvani).
    void MakeBuildSpell(SpellInfo* pSpell, uint32 entry)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            ClearEffect(pSpell, i);
        SpellEffectInfo& effect = pSpell->Effects[EFFECT_0];
        effect.Effect = SPELL_EFFECT_SUMMON;
        effect.MiscValue = int32(entry);
        effect.MiscValueB = HD_SUMMON_PROPERTIES;
        effect.TargetA = SpellImplicitTargetInfo(TARGET_DEST_DEST);

        MakeFree(pSpell);
        pSpell->DurationEntry = nullptr;
        pSpell->Targets = TARGET_FLAG_DEST_LOCATION;
        pSpell->RangeEntry = sSpellRangeStore.LookupEntry(HD_RANGE_ANYWHERE);
        // Bez kanalu (nosic Blizzard): jinak by hrac "castil" dal a kouzlo stavelo znovu.
        pSpell->AttributesEx &= ~(SPELL_ATTR1_IS_CHANNELED | SPELL_ATTR1_IS_SELF_CHANNELED);
        pSpell->ChannelInterruptFlags = 0;
        pSpell->InterruptFlags = 0;
        // Bez "cooldown bezi, dokud vyvolany stoji" (Field Repair Bot, Goblin Land Mine).
        pSpell->Attributes &= ~SPELL_ATTR0_COOLDOWN_ON_EVENT;
        // Stavba i tam, kam hrdina nevidi (rezim divaka).
        pSpell->AttributesEx2 |= SPELL_ATTR2_IGNORE_LINE_OF_SIGHT;
        pSpell->_InitializeExplicitTargetMask();
    }

    // Vizualni aura: neskodna aura (dummy) na cili, jen ikona a efekt na modelu podle klienta.
    void MakeVisualAura(SpellInfo* pSpell, bool negative)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            ClearEffect(pSpell, i);
        SpellEffectInfo& effect = pSpell->Effects[EFFECT_0];
        effect.Effect = SPELL_EFFECT_APPLY_AURA;
        effect.ApplyAuraName = SPELL_AURA_DUMMY;
        effect.TargetA = SpellImplicitTargetInfo(TARGET_UNIT_CASTER);

        pSpell->Mechanic = MECHANIC_NONE;
        pSpell->Dispel = DISPEL_NONE;
        // Ne pasivni: ikona musi byt videt.
        pSpell->Attributes &= ~SPELL_ATTR0_PASSIVE;
        pSpell->ProcFlags = 0;
        pSpell->ProcChance = 0;
        pSpell->ProcCharges = 0;
        pSpell->AuraInterruptFlags = 0;
        pSpell->InterruptFlags = 0;
        // Sila Arcane Overcharger ukazuje pocet stacku.
        pSpell->StackAmount = pSpell->Id == HD_VISUAL_OVERCHARGE ? 255 : 0;
        MakeFree(pSpell);
        pSpell->Targets = 0;
        pSpell->AttributesCu &= ~(SPELL_ATTR0_CU_NEGATIVE | SPELL_ATTR0_CU_POSITIVE);
        pSpell->AttributesCu |= negative ? SPELL_ATTR0_CU_NEGATIVE : SPELL_ATTR0_CU_POSITIVE;
        pSpell->_InitializeExplicitTargetMask();
    }

    // Svitek zkusenosti: vyvola NPC 90030 u sesilatele, okamzite, bez ceny a cooldownu.
    void MakeXpScroll(SpellInfo* pSpell)
    {
        for (uint8 i = 0; i < MAX_SPELL_EFFECTS; ++i)
            ClearEffect(pSpell, i);
        SpellEffectInfo& effect = pSpell->Effects[EFFECT_0];
        effect.Effect = SPELL_EFFECT_SUMMON;
        effect.MiscValue = NPC_HD_XP_SCROLL;
        effect.MiscValueB = HD_SUMMON_PROPERTIES;
        effect.TargetA = SpellImplicitTargetInfo(TARGET_DEST_CASTER);

        MakeFree(pSpell);
        pSpell->DurationEntry = nullptr;
        pSpell->Targets = 0;
        pSpell->RangeEntry = sSpellRangeStore.LookupEntry(HD_RANGE_SELF);
        pSpell->_InitializeExplicitTargetMask();
    }

    class HdSpellOverrides : public GlobalScript
    {
    public:
        HdSpellOverrides() : GlobalScript("hd_spell_overrides") {}

        void OnLoadSpellCustomAttr(SpellInfo* pSpell) override
        {
            if (!pSpell)
                return;
            for (uint8 line = 0; line < HD_LINE_COUNT; ++line)
            {
                if (HD_LINES[line].spell == pSpell->Id)
                {
                    MakeBuildSpell(pSpell, HdLineBase(line));
                    ++m_changed;
                    return;
                }
            }
            for (HdVisualAura const& aura : HD_VISUAL_AURAS)
            {
                if (aura.spell == pSpell->Id)
                {
                    MakeVisualAura(pSpell, aura.negative);
                    ++m_changed;
                    return;
                }
            }
            for (HdSpellSpeed const& speed : HD_SPELL_SPEEDS)
            {
                if (speed.spell == pSpell->Id)
                {
                    pSpell->Speed = speed.speed;
                    ++m_changed;
                    return;
                }
            }
            if (pSpell->Id == HD_SPELL_XP_SCROLL)
            {
                MakeXpScroll(pSpell);
                ++m_changed;
                return;
            }
            if (HdApplyHeroSpellPatch(pSpell))
            {
                // Hrdina nemusi byt otoceny k cili, kouzla sesila i za behu kamkoli. (Strely bez
                // 0,5 s natazeni resi uz vygenerovana uprava kouzla: CastTimeEntry = nullptr.)
                pSpell->FacingCasterFlags = 0;
                // Kletby hrdiny DoT nejsou kletby WoW: 3.3.5a dovoli na cili jen jednu kletbu od jednoho
                // sesilatele (SPELL_SPECIFIC_CURSE). Automaticky boj sesila obe a Curse of the Elements
                // prepsala Curse of Weakness hned po seslani: aura na nepriteli nezustala a klient ji
                // nevidel ani v bojovem logu (backlog 9). Bez typu kletba stoji obe aury vedle sebe.
                // Typ kouzla (SpellSpecific) si jadro spocita pred timto hakem, proto znovu.
                if (pSpell->Id == HD_SPELL_CURSE_OF_WEAKNESS || pSpell->Id == HD_SPELL_CURSE_OF_ELEMENTS)
                {
                    pSpell->Dispel = DISPEL_NONE;
                    pSpell->_spellSpecific = pSpell->LoadSpellSpecific();
                }
                ++m_changed;
            }
        }

        uint32 Changed() const { return m_changed; }

    private:
        uint32 m_changed = 0;
    };

    HdSpellOverrides* g_spellOverrides = nullptr;
}

// Kolik kouzel modul pri startu upravil (kontrola v logu: chybejici kouzlo = nosic v Spell.dbc neni).
uint32 HdSpellOverridesChanged()
{
    return g_spellOverrides ? g_spellOverrides->Changed() : 0;
}

uint32 HdSpellOverridesExpected()
{
    return HD_LINE_COUNT + uint32(std::size(HD_VISUAL_AURAS)) + uint32(std::size(HD_SPELL_SPEEDS)) + 1 + HdHeroSpellPatchCount();
}

void AddSC_hd_spells()
{
    g_spellOverrides = new HdSpellOverrides();
}
