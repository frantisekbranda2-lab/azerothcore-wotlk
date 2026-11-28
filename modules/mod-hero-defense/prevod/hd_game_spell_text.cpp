/*
 * Hero Defense - rozpis poskozeni kouzel hrdiny (popis kouzla v klientu).
 * Cast tridy HdGame (hd_game.h).
 */

#include "scriptPCH.h"
#include "Database/DatabaseEnv.h"
#include "Chat.h"
#include "Bag.h"
#include "Corpse.h"
#include "Group.h"
#include "hd_game.h"
#include "hd_game_internal.h"
#include "hd_talent.h"
#include "hd_spellbook.h"
#include "hd_items.h"
#include "hd_enemy.h"
#include "hd_boss.h"
#include "hd_log.h"

using namespace HeroDefense;

// ---- rozpis poskozeni kouzel hrdiny (popis kouzla v klientu) ------------------------------------
// Server pocita poskozeni stejnymi kroky jako jadro a Hero Defense: zaklad efektu (s vylepsenim sily
// z knizek), sila kouzel x koeficient kouzla (SpellCaster::SpellBonusWithCoeffs), aury % poskozeni,
// modifikatory kouzel (knizky, predmety, u Huntera DPS zbrane na dalku, sila utoku z predmetu) a bonus hrdiny
// (hd_enemyAI::DamageTaken: level, zbran Warriora, talenty, aura jednotky, Roh zurivosti). Bez
// kritickeho zasahu, zranitelnosti cile a brneni. Klient (benilla hero_defense/spell_text.rs) ho pripoji
// pod popis kouzla: prvni radky bile (vysledek), radky "+" zelene (z ceho se sklada).
namespace
{
    std::string HdNum(float v)
    {
        return std::to_string(int32(std::floor(v + 0.5f)));
    }

    std::string HdRangeText(float a, float b)
    {
        std::string const x = HdNum(a), y = HdNum(b);
        return x == y ? x : x + "-" + y;
    }

    std::string HdSecText(uint32 ms)
    {
        char buf[16];
        if (ms % 1000)
            snprintf(buf, sizeof(buf), "%.1f", ms / 1000.0f);
        else
            snprintf(buf, sizeof(buf), "%u", ms / 1000);
        return buf;
    }

    bool HdIsWeaponEffect(uint32 effect)
    {
        return effect == SPELL_EFFECT_WEAPON_DAMAGE || effect == SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL
            || effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE || effect == SPELL_EFFECT_NORMALIZED_WEAPON_DMG;
    }
}

void HdGame::SendSpellDamage(Player* pPlayer)
{
    if (!pPlayer || !pPlayer->GetSession())
        return;
    HeroBonus const hero = HeroBonusParts(pPlayer);
    // Sila utoku z predmetu: u schopnosti se zbrani je v poskozeni zbrane, u ostatnich jako % (changelog 103).
    int32 const itemAttackPower = HdItems::Get(pPlayer).affix[HD_AF_ATTACK_POWER];
    uint32 const now = WorldTimer::getMSTime();
    auto& sentAll = m_spellDamageSent[pPlayer->GetObjectGuid()];
    for (HdBookSpell const& book : HD_BOOK_SPELLS)
    {
        if (book.cls != pPlayer->GetClass())
            continue;
        // Kouzlo, ktere poskozeni dava (Explosive Trap: past na zemi sesle 13812).
        uint32 const id = book.spell == HD_SPELL_EXPLOSIVE_TRAP ? HD_SPELL_EXPLOSIVE_TRAP_EFFECT : book.spell;
        SpellEntry const* e = sSpellMgr.GetSpellEntry(id);
        if (!e)
            continue;

        std::vector<std::string> head;      // vysledek (bile)
        std::vector<std::string> parts;     // z ceho se sklada (zelene)
        bool direct = false, dot = false, weaponSpell = false;
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            if (HdIsWeaponEffect(e->Effect[i]))
                weaponSpell = true;

        // Spolecne % (stejne pro zasah i tiky, modifikator kouzel podle druhu).
        float const auraMod = pPlayer->GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE, e->GetSpellSchoolMask());
        auto spellModPct = [&](SpellModOp op)
        {
            float v = 1000.0f;
            pPlayer->ApplySpellMod(e->Id, op, v, nullptr, false);
            return int32(std::floor(v / 10.0f - 100.0f + 0.5f));
        };
        int32 const heroPct = int32(hero.Total());
        auto finish = [&](float v, SpellModOp op)
        {
            pPlayer->ApplySpellMod(e->Id, op, v, nullptr, false);
            return v * auraMod * float(100 + heroPct) / 100.0f;
        };

        // Jedova strela: poskozeni dela server (hd_enemyAI::Envenom), strela sama je jen dummy. Zbytek
        // Serpent Sting (0 az cely jed, podle zbylych tiku) + jed navic, vse s bonusy strely.
        if (book.spell == HD_SPELL_ENVENOMING_SHOT)
            if (SpellEntry const* sting = sSpellMgr.GetSpellEntry(HD_SPELL_SERPENT_STING))
            {
                float tick = float(sting->EffectBasePoints[0] + 1);
                pPlayer->ApplySpellMod(sting->Id, SPELLMOD_ALL_EFFECTS, tick, nullptr, false);
                int32 const stingPower = pPlayer->SpellBaseDamageBonusDone(sting->GetSpellSchoolMask());
                if (stingPower)
                    tick += pPlayer->SpellBonusWithCoeffs(sting, EFFECT_INDEX_0, 0.0f, float(stingPower), DOT, true, pPlayer, nullptr);
                pPlayer->ApplySpellMod(sting->Id, SPELLMOD_DOT, tick, nullptr, false);
                uint32 const period = sting->EffectAmplitude[0] ? sting->EffectAmplitude[0] : 3000;
                int32 duration = sting->GetDuration();
                pPlayer->ApplySpellMod(sting->Id, SPELLMOD_DURATION, duration, nullptr, false);
                uint32 const ticks = duration > 0 ? std::max<uint32>(1, uint32(duration) / period) : 1;
                float extra = float(e->EffectBasePoints[0] + 1);
                pPlayer->ApplySpellMod(e->Id, SPELLMOD_ALL_EFFECTS, extra, nullptr, false);
                int32 const power = pPlayer->SpellBaseDamageBonusDone(e->GetSpellSchoolMask());
                float const sp = power ? pPlayer->SpellBonusWithCoeffs(e, EFFECT_INDEX_0, 0.0f, float(power), SPELL_DIRECT_DAMAGE, true, pPlayer, nullptr) : 0.0f;
                direct = true;
                head.push_back("Poskozeni: " + HdRangeText(finish(extra + sp, SPELLMOD_DAMAGE), finish(extra + sp + tick * ticks, SPELLMOD_DAMAGE)));
                head.push_back("Jen s tvym Serpent Sting na cili (spotrebuje ho)");
                parts.push_back("+ Zbytek Serpent Sting: 0-" + HdNum(tick * ticks) + " (" + HdNum(tick) + " za kazdy zbyly tik, nejvic "
                    + std::to_string(ticks) + ")");
                std::string line = "+ Jed navic: " + HdNum(extra);
                if (power)
                {
                    char buf[96];
                    snprintf(buf, sizeof(buf), ", sila kouzel %d x %.2f = +%s", power, sp / float(power), HdNum(sp).c_str());
                    line += buf;
                }
                parts.push_back(line);
            }

        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            uint32 const effect = e->Effect[i];
            uint32 const aura = e->EffectApplyAuraName[i];
            bool const periodic = (effect == SPELL_EFFECT_APPLY_AURA || effect == SPELL_EFFECT_PERSISTENT_AREA_AURA
                || effect == SPELL_EFFECT_APPLY_AREA_AURA_PARTY)
                && (aura == SPELL_AURA_PERIODIC_DAMAGE || aura == SPELL_AURA_PERIODIC_LEECH);
            bool const weapon = HdIsWeaponEffect(effect);
            if (effect != SPELL_EFFECT_SCHOOL_DAMAGE && !weapon && !periodic)
                continue;

            // Zaklad efektu: BasePoints + kostka (vylepseni sily z knizek: SPELLMOD_ALL_EFFECTS).
            int32 const bp = e->EffectBasePoints[i];
            int32 const dice = int32(e->EffectBaseDice[i]);
            int32 const sides = int32(e->EffectDieSides[i]);
            float lo = float(bp + (sides > 1 ? std::min(dice, sides) : dice));
            float hi = float(bp + (sides > 1 ? std::max(dice, sides) : dice));
            pPlayer->ApplySpellMod(e->Id, SPELLMOD_ALL_EFFECTS, lo, nullptr, false);
            pPlayer->ApplySpellMod(e->Id, SPELLMOD_ALL_EFFECTS, hi, nullptr, false);

            if (weapon)
            {
                // Poskozeni zbrane z okna postavy (vcetne sily utoku) + pevny bonus efektu.
                bool const ranged = e->GetWeaponAttackType() == RANGED_ATTACK;
                float const wMin = pPlayer->GetFloatValue(ranged ? UNIT_FIELD_MINRANGEDDAMAGE : UNIT_FIELD_MINDAMAGE);
                float const wMax = pPlayer->GetFloatValue(ranged ? UNIT_FIELD_MAXRANGEDDAMAGE : UNIT_FIELD_MAXDAMAGE);
                float bMin = 0.0f, bMax = 0.0f, mul = 1.0f;
                if (effect == SPELL_EFFECT_WEAPON_PERCENT_DAMAGE)
                    mul = lo / 100.0f;
                else
                {
                    bMin = lo;
                    bMax = hi;
                }
                direct = true;
                head.push_back("Poskozeni: " + HdRangeText(finish(wMin * mul + bMin, SPELLMOD_DAMAGE), finish(wMax * mul + bMax, SPELLMOD_DAMAGE)));
                std::string line = "+ Zbran " + std::string(ranged ? "na dalku" : "v ruce") + ": " + HdRangeText(wMin * mul, wMax * mul);
                if (mul != 1.0f)
                    line += " (" + HdNum(mul * 100.0f) + " % zbrane)";
                parts.push_back(line);
                // Sila utoku z predmetu uz v poskozeni zbrane je (jadro: sila utoku / 14 x rychlost zbrane),
                // radek jen rika, kolik z nej dela.
                if (itemAttackPower > 0)
                {
                    float const share = float(itemAttackPower) / HD_ATTACK_POWER_PER_DPS
                        * float(pPlayer->GetAttackTime(ranged ? RANGED_ATTACK : BASE_ATTACK)) / 1000.0f * mul;
                    parts.push_back("+ Z toho sila utoku z predmetu (" + std::to_string(itemAttackPower) + "): " + HdNum(share));
                }
                if (bMax > 0.0f)
                    parts.push_back("+ Pevny bonus kouzla: " + HdRangeText(bMin, bMax));
                continue;
            }

            // Sila kouzel x koeficient (bez postihu za nizky level kouzla, kdyz ho tabulka ma).
            DamageEffectType const type = periodic ? DOT : SPELL_DIRECT_DAMAGE;
            int32 const power = pPlayer->SpellBaseDamageBonusDone(e->GetSpellSchoolMask());
            float const sp = power ? pPlayer->SpellBonusWithCoeffs(e, SpellEffectIndex(i), 0.0f, float(power), type, true, pPlayer, nullptr) : 0.0f;
            SpellModOp const op = periodic ? SPELLMOD_DOT : SPELLMOD_DAMAGE;
            std::string spText;
            if (power)
            {
                char buf[96];
                snprintf(buf, sizeof(buf), ", sila kouzel %d x %.2f = +%s", power, sp / float(power), HdNum(sp).c_str());
                spText = buf;
            }
            if (!periodic)
            {
                direct = true;
                head.push_back("Poskozeni: " + HdRangeText(finish(lo + sp, op), finish(hi + sp, op)));
                parts.push_back("+ Zaklad kouzla: " + HdRangeText(lo, hi) + spText);
                continue;
            }
            // Tiky: trvani (s vylepsenim z knizek) / perioda.
            dot = true;
            uint32 const period = e->EffectAmplitude[i] ? e->EffectAmplitude[i] : 1000;
            int32 duration = e->GetDuration();
            pPlayer->ApplySpellMod(e->Id, SPELLMOD_DURATION, duration, nullptr, false);
            uint32 const ticks = duration > 0 ? std::max<uint32>(1, uint32(duration) / period) : 1;
            float const tLo = finish(lo + sp, op), tHi = finish(hi + sp, op);
            head.push_back("Kazde " + HdSecText(period) + " s: " + HdRangeText(tLo, tHi) + ", celkem "
                + HdRangeText(tLo * ticks, tHi * ticks) + " (" + std::to_string(ticks) + "x)");
            parts.push_back("+ Zaklad tiku: " + HdRangeText(lo, hi) + spText);
        }
        // Kouzla bez poskozeni (podpora, obrana) jen s vysledkem uciku a vylepsenimi z karet (changelog 78).
        bool const damageSpell = !head.empty();

        // Spolecne %: aury, modifikatory kouzel, bonus hrdiny.
        if (damageSpell)
        {
            int32 const auraPct = int32(std::floor(auraMod * 100.0f - 100.0f + 0.5f));
            if (auraPct)
                parts.push_back("+ Aury: " + std::string(auraPct > 0 ? "+" : "") + std::to_string(auraPct) + " %");
            // Explosive Trap DPS zbrane nesili (changelog 118), jen sila utoku z predmetu.
            int32 const ranged = (!weaponSpell && pPlayer->GetClass() == CLASS_HUNTER && book.spell != HD_SPELL_EXPLOSIVE_TRAP)
                ? HdItems::RangedWeaponBonusPct(pPlayer) : 0;
            int32 const attack = !weaponSpell ? HdItems::AttackPowerBonusPct(pPlayer) : 0;
            for (SpellModOp op : { SPELLMOD_DAMAGE, SPELLMOD_DOT })
            {
                if ((op == SPELLMOD_DAMAGE && !direct) || (op == SPELLMOD_DOT && !dot))
                    continue;
                int32 const mods = spellModPct(op) - ranged - attack;
                if (op == SPELLMOD_DOT && direct && mods == spellModPct(SPELLMOD_DAMAGE) - ranged - attack)
                    continue;   // stejne jako u zasahu, podruhe ne
                if (mods)
                    parts.push_back(std::string("+ Vylepseni kouzla (knizky, predmety)") + (op == SPELLMOD_DOT && direct ? ", tiky" : "")
                        + ": " + (mods > 0 ? "+" : "") + std::to_string(mods) + " %");
            }
            if (ranged)
                parts.push_back("+ DPS zbrane na dalku: +" + std::to_string(ranged) + " %");
            if (attack)
                parts.push_back("+ Sila utoku z predmetu (" + std::to_string(itemAttackPower) + "): +" + std::to_string(attack) + " %");
            if (hero.level)
                parts.push_back("+ Level hrdiny: +" + std::to_string(hero.level) + " %");
            if (hero.weapon)
                parts.push_back("+ DPS zbrane v ruce: +" + std::to_string(hero.weapon) + " %");
            if (hero.talent)
                parts.push_back("+ Talenty: +" + std::to_string(hero.talent) + " %");
            if (hero.aura)
                parts.push_back("+ Aura jednotky: +" + std::to_string(hero.aura) + " %");
            if (hero.horn)
                parts.push_back("+ Roh zurivosti: +" + std::to_string(hero.horn) + " %");
        }

        // Ucinek kouzel bez poskozeni, ktery z popisu neni videt (s vylepsenim Sila).
        if (book.spell == HD_SPELL_ASPECT_EAGLE)
        {
            float crit = float(e->EffectBasePoints[0] + 1);
            pPlayer->ApplySpellMod(e->Id, SPELLMOD_ALL_EFFECTS, crit, nullptr, false);
            head.push_back("Kriticka sance vsech schopnosti: +" + HdNum(crit) + " %");
            if (uint32 const critDmg = HdSpellbook::OpSum(pPlayer, book.spell, HD_OP_CRITDMG))
            {
                char buf[96];
                snprintf(buf, sizeof(buf), "Kriticky zasah: %.2fx misto 1.50x (+%u %% kritickeho poskozeni)",
                    1.0f + 0.5f * float(100 + critDmg) / 100.0f, critDmg);
                head.push_back(buf);
            }
        }
        else if (book.spell == HD_SPELL_QUICK_ATTACKS)
        {
            float cd = float(-(e->EffectBasePoints[1] + 1));
            pPlayer->ApplySpellMod(e->Id, SPELLMOD_ALL_EFFECTS, cd, nullptr, false);
            int32 duration = e->GetDuration();
            pPlayer->ApplySpellMod(e->Id, SPELLMOD_DURATION, duration, nullptr, false);
            head.push_back("Cooldown ostatnich schopnosti: -" + HdNum(cd) + " % na " + HdSecText(uint32(std::max(0, duration))) + " s"
                + " (celkem se vsim nejvys -" + std::to_string(HD_MAX_TOTAL_CD_REDUCTION_PCT) + " %)");
        }

        // Vylepseni z karet (zelene, i u kouzel s poskozenim: to je vyse v rozpisu).
        struct OpLine { uint8 op; char const* text; char const* unit; char sign; };
        static OpLine const OP_LINES[] = {
            { HD_OP_POWER, "sila", " %", '+' }, { HD_OP_CD, "cooldown", " %", '-' }, { HD_OP_COST, "cena", " %", '-' },
            { HD_OP_DUR, "trvani", " %", '+' }, { HD_OP_RADIUS, "plocha", " %", '+' },
            { HD_OP_CRIT, "kriticky zasah tohoto kouzla", " %", '+' }, { HD_OP_TARGETS, "cile", "", '+' },
            { HD_OP_CRITDMG, "kriticke poskozeni vsech schopnosti (dokud aspekt trva)", " %", '+' },
        };
        for (OpLine const& l : OP_LINES)
            if (uint32 const v = HdSpellbook::OpSum(pPlayer, book.spell, l.op))
                // Cile navic, sila a kriticky zasah jsou z karet i z talentu, ostatni radky jen z karet.
                parts.push_back(std::string(l.op == HD_OP_TARGETS || l.op == HD_OP_POWER || l.op == HD_OP_CRIT
                    ? "+ Karty a talenty: " : "+ Karty: ") + l.text + " " + l.sign + std::to_string(v) + l.unit);
        if (head.empty() && parts.empty())
            continue;

        std::string text;
        for (std::string const& line : head)
            text += (text.empty() ? "" : "~") + line;
        for (std::string const& line : parts)
            text += "~" + line;
        auto& sent = sentAll[book.spell];
        if (sent.first == text && WorldTimer::getMSTimeDiff(sent.second, now) < 30000)
            continue;
        sent.first = text;
        sent.second = now;
        std::string const line = "SD;" + std::to_string(book.spell) + ";" + text;
        WorldPacket data(SMSG_DBLOOKUP, line.size() + 1);
        data << line;
        pPlayer->GetSession()->SendPacket(&data);
    }
}
