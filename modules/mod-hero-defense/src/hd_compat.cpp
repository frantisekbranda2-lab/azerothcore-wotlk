/*
 * Hero Defense - most mezi puvodnim kodem a AzerothCore (popis v hd_compat.h).
 */

#include "hd_compat.h"

#include <cstdio>
#include <limits>

namespace
{
    // Text podle printf do std::string (delka podle potreby).
    std::string HdVFormat(char const* fmt, va_list ap)
    {
        va_list copy;
        va_copy(copy, ap);
        int const len = vsnprintf(nullptr, 0, fmt, copy);
        va_end(copy);
        if (len <= 0)
            return std::string();
        std::string out(size_t(len) + 1, '\0');
        vsnprintf(&out[0], out.size(), fmt, ap);
        out.resize(size_t(len));
        return out;
    }

    // CreatureScript, ktery preda volani funkcim ze struktury Script.
    class HdCreatureScript : public CreatureScript
    {
    public:
        explicit HdCreatureScript(Script const& script) : CreatureScript(script.Name.c_str()), m_script(script) {}

        CreatureAI* GetAI(Creature* pCreature) const override
        {
            return m_script.GetAI ? m_script.GetAI(pCreature) : nullptr;
        }

        bool OnGossipHello(Player* pPlayer, Creature* pCreature) override
        {
            return m_script.pGossipHello ? m_script.pGossipHello(pPlayer, pCreature) : false;
        }

        bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 sender, uint32 action) override
        {
            // Skript bez vlastniho vyberu (Spirit Healer): volbu vyridi jadro, menu musi zustat.
            if (!m_script.pGossipSelect)
                return false;
            // vmangos menu pred zavolanim skriptu smaze, AzerothCore ne.
            ClearGossipMenuFor(pPlayer);
            return m_script.pGossipSelect(pPlayer, pCreature, sender, action);
        }

    private:
        Script m_script;
    };
}

#define HD_FORMAT(text, fmt)            \
    va_list ap;                         \
    va_start(ap, fmt);                  \
    std::string const text = HdVFormat(fmt, ap); \
    va_end(ap)

void HdLogErr(char const* fmt, ...)
{
    HD_FORMAT(text, fmt);
    LOG_ERROR("server.herodefense", "{}", text);
}

void HdLogInfo(char const* fmt, ...)
{
    HD_FORMAT(text, fmt);
    LOG_INFO("server.herodefense", "{}", text);
}

void HdSysMsg(Player* pPlayer, char const* fmt, ...)
{
    HD_FORMAT(text, fmt);
    HdSysText(pPlayer, text);
}

void HdSysText(Player* pPlayer, std::string const& text)
{
    if (pPlayer && pPlayer->GetSession())
        ChatHandler(pPlayer->GetSession()).SendSysMessage(text);
}

QueryResult HdWorldPQuery(char const* fmt, ...)
{
    HD_FORMAT(sql, fmt);
    return WorldDatabase.Query(std::string_view(sql));
}

QueryResult HdCharPQuery(char const* fmt, ...)
{
    HD_FORMAT(sql, fmt);
    return CharacterDatabase.Query(std::string_view(sql));
}

void HdCharPExecute(char const* fmt, ...)
{
    HD_FORMAT(sql, fmt);
    CharacterDatabase.Execute(std::string_view(sql));
}

void HdCharDirectPExecute(char const* fmt, ...)
{
    HD_FORMAT(sql, fmt);
    CharacterDatabase.DirectExecute(std::string_view(sql));
}

void HdWorldPExecute(char const* fmt, ...)
{
    HD_FORMAT(sql, fmt);
    WorldDatabase.Execute(std::string_view(sql));
}

Player* HdMapPlayer(Map* pMap, ObjectGuid guid)
{
    return (pMap && guid.IsPlayer()) ? ObjectAccessor::GetPlayer(pMap, guid) : nullptr;
}

Unit* HdMapUnit(Map* pMap, ObjectGuid guid)
{
    if (!pMap || guid.IsEmpty())
        return nullptr;
    if (guid.IsPlayer())
        return ObjectAccessor::GetPlayer(pMap, guid);
    if (guid.IsPet())
        return pMap->GetPet(guid);
    return pMap->GetCreature(guid);
}

namespace
{
    // SMSG_SPELL_GO 3.3.5a: sesilatel dvakrat, cislo seslani, kouzlo, priznaky, cas, zasazeni,
    // minuti, cil (jednotka, nebo misto na zemi).
    void HdSpellGoPacket(Unit* pCaster, uint32 spellId, std::vector<ObjectGuid> const& hits, Unit* pUnitTarget,
                         bool dest, float x, float y, float z)
    {
        WorldPacket data(SMSG_SPELL_GO, 64 + 8 * hits.size());
        data << pCaster->GetPackGUID();
        data << pCaster->GetPackGUID();
        data << uint8(0);
        data << uint32(spellId);
        data << uint32(CAST_FLAG_UNKNOWN_9);
        data << uint32(GameTime::GetGameTimeMS().count());
        uint8 const count = uint8(std::min<size_t>(hits.size(), 255));
        data << count;
        for (uint8 i = 0; i < count; ++i)
            data << hits[i];
        data << uint8(0);
        if (dest)
        {
            data << uint32(TARGET_FLAG_DEST_LOCATION);
            data << uint8(0);       // zadny transport (prazdny zabaleny GUID)
            data << x << y << z;
        }
        else
        {
            data << uint32(TARGET_FLAG_UNIT);
            data << pUnitTarget->GetPackGUID();
        }
        pCaster->SendMessageToSet(&data, true);
    }
}

void HdSendSpellGo(Unit* pCaster, Unit* pTarget, uint32 spellId)
{
    if (!pCaster || !pCaster->IsInWorld())
        return;
    if (!pTarget)
        pTarget = pCaster;
    HdSpellGoPacket(pCaster, spellId, { pTarget->GetGUID() }, pTarget, false, 0.0f, 0.0f, 0.0f);
}

void HdSendSpellGoAt(Unit* pCaster, float x, float y, float z, uint32 spellId)
{
    if (!pCaster || !pCaster->IsInWorld() || !spellId)
        return;
    HdSpellGoPacket(pCaster, spellId, {}, nullptr, true, x, y, z);
}

void HdSendSpellGoArea(Unit* pCaster, uint32 spellId, std::vector<Creature*> const& hits)
{
    if (!pCaster || !pCaster->IsInWorld() || !spellId)
        return;
    std::vector<ObjectGuid> guids;
    guids.reserve(hits.size());
    for (Creature* pHit : hits)
        if (pHit)
            guids.push_back(pHit->GetGUID());
    HdSpellGoPacket(pCaster, spellId, guids, pCaster, false, 0.0f, 0.0f, 0.0f);
}

void HdSendSpellGoChain(Unit* pCaster, uint32 spellId, std::vector<Unit*> const& hops)
{
    if (!pCaster || !pCaster->IsInWorld() || !spellId || hops.empty() || !hops.front())
        return;
    std::vector<ObjectGuid> guids;
    guids.reserve(hops.size());
    for (Unit* pHop : hops)
        if (pHop)
            guids.push_back(pHop->GetGUID());
    HdSpellGoPacket(pCaster, spellId, guids, hops.front(), false, 0.0f, 0.0f, 0.0f);
}

void HdSendSpellStart(Unit* pCaster, Unit* pTarget, uint32 spellId)
{
    if (!pCaster || !pCaster->IsInWorld() || !pTarget)
        return;
    // SMSG_SPELL_START 3.3.5a: sesilatel dvakrat, cislo seslani, kouzlo, priznaky, doba sesilani, cil.
    WorldPacket data(SMSG_SPELL_START, 40);
    data << pCaster->GetPackGUID();
    data << pCaster->GetPackGUID();
    data << uint8(0);
    data << uint32(spellId);
    data << uint32(CAST_FLAG_HAS_TRAJECTORY);
    data << uint32(0);
    data << uint32(TARGET_FLAG_UNIT);
    data << pTarget->GetPackGUID();
    pCaster->SendMessageToSet(&data, true);
}

SpellModifier* HdNewSpellMod(SpellModOp op, SpellModType type, int32 value, uint32 spellId, uint64 mask)
{
    SpellModifier* mod = new SpellModifier(nullptr);
    mod->op = op;
    mod->type = type;
    mod->value = value;
    mod->spellId = spellId;
    mod->mask = flag96(uint32(mask & 0xFFFFFFFF), uint32(mask >> 32), 0);
    return mod;
}

bool HdHasSpellMod(Player* pPlayer, SpellModifier* mod)
{
    if (!pPlayer || !mod)
        return false;
    for (uint32 op = 0; op < MAX_SPELLMOD; ++op)
        if (pPlayer->GetSpellModList(op).count(mod))
            return true;
    return false;
}

float HdSpellPowerBonus(Unit* pCaster, SpellInfo const* pSpell, uint8 effIndex, float power, DamageEffectType type)
{
    if (!pCaster || !pSpell)
        return 0.0f;
    float coeff = 0.0f;
    if (HeroDefense_SpellCoeff && HeroDefense_SpellCoeff(pSpell, effIndex, uint8(type), coeff))
        return power * coeff;
    if (SpellBonusEntry const* pBonus = sSpellMgr->GetSpellBonusData(pSpell->Id))
        coeff = type == DOT ? pBonus->dot_damage : pBonus->direct_damage;
    else
        coeff = pCaster->CalculateDefaultCoefficient(pSpell, type);
    return power * coeff;
}

float HdSpellDamageBonusDone(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell, uint8 effIndex, float damage,
                             DamageEffectType type)
{
    if (!pCaster || !pSpell || damage <= 0.0f)
        return damage;
    return float(pCaster->SpellDamageBonusDone(pVictim, pSpell, uint32(damage + 0.5f), type, effIndex));
}

bool HdRollSpellCrit(Unit* pCaster, Unit* pVictim, SpellInfo const* pSpell)
{
    if (!pCaster || !pSpell)
        return false;
    float chance = 0.0f;
    if (HeroDefense_HeroSpellCrit && HeroDefense_HeroSpellCrit(pCaster, pSpell, chance))
        return roll_chance_f(chance);
    chance = pCaster->SpellDoneCritChance(pVictim, pSpell, pSpell->GetSchoolMask(), BASE_ATTACK, false);
    if (pVictim)
        chance = pVictim->SpellTakenCritChance(pCaster, pSpell, pSpell->GetSchoolMask(), chance, BASE_ATTACK, false);
    return roll_chance_f(chance);
}

ActionButtonList HdActionButtons(Player* pPlayer)
{
    ActionButtonList list;
    if (pPlayer)
        for (uint32 button = 0; button < MAX_ACTION_BUTTONS; ++button)
            if (ActionButton const* pButton = pPlayer->GetActionButton(uint8(button)))
                list[uint8(button)] = *pButton;
    return list;
}

bool HdSpellReady(Player* pPlayer, SpellInfo const* pSpell)
{
    return pPlayer && pSpell && !pPlayer->GetSpellHistory()->HasCooldown(pSpell);
}

bool HdSpellReady(Player* pPlayer, uint32 spellId)
{
    return pPlayer && !pPlayer->GetSpellHistory()->HasCooldown(spellId);
}

void HdResetCooldown(Player* pPlayer, SpellInfo const* pSpell, bool update)
{
    if (pPlayer && pSpell)
        pPlayer->GetSpellHistory()->ResetCooldown(pSpell->Id, update);
}

void HdResetCooldown(Player* pPlayer, uint32 spellId, bool update)
{
    if (pPlayer)
        pPlayer->GetSpellHistory()->ResetCooldown(spellId, update);
}

void HdShortenCooldown(Player* pPlayer, uint32 spellId, uint32 ms)
{
    if (pPlayer)
        pPlayer->GetSpellHistory()->ModifyCooldown(spellId, -int32(ms));
}

void HdResetAllCooldowns(Player* pPlayer)
{
    if (pPlayer)
        pPlayer->GetSpellHistory()->ResetAllCooldowns();
}

void HdUnlearnSpell(Player* pPlayer, uint32 spellId)
{
    if (pPlayer)
        pPlayer->removeSpell(spellId, SPEC_MASK_ALL, false);
}

void HdSendSpellDamageLog(Unit* pSource, Unit* pVictim, uint32 spellId, uint32 damage, SpellSchoolMask school,
                          uint32 absorb, uint32 resist, bool periodic, uint32 blocked, bool crit)
{
    SpellInfo const* pSpell = sSpellMgr->GetSpellInfo(spellId);
    if (pSource && pVictim && pSpell)
        pSource->SendSpellNonMeleeDamageLog(pVictim, pSpell, damage, school, absorb, resist, periodic, blocked, crit);
}

void HdSendAttackState(Unit* pSource, uint32 hitInfo, Unit* pVictim, SpellSchoolMask school, uint32 damage,
                       uint32 absorb, uint32 resist, VictimState state, uint32 blocked)
{
    if (pSource && pVictim)
        pSource->SendAttackStateUpdate(hitInfo, pVictim, 1, school, damage, absorb, resist, state, blocked);
}

void HdSendHealLog(Unit* pHealer, Unit* pTarget, uint32 spellId, uint32 amount, bool crit)
{
    SpellInfo const* pSpell = sSpellMgr->GetSpellInfo(spellId);
    if (!pHealer || !pTarget || !pSpell)
        return;
    HealInfo info(pHealer, pTarget, amount, pSpell, pSpell->GetSchoolMask());
    pHealer->SendHealSpellLog(info, crit);
}

void HdDealHeal(Unit* pHealer, Unit* pTarget, uint32 amount, SpellInfo const* pSpell, bool crit)
{
    if (!pHealer || !pTarget || !pSpell)
        return;
    HealInfo info(pHealer, pTarget, amount, pSpell, pSpell->GetSchoolMask());
    pHealer->HealBySpell(info, crit);
}

void HdCalcAbsorbResist(Unit* pVictim, Unit* pAttacker, SpellSchoolMask school, DamageEffectType type,
                        uint32 damage, uint32* absorb, int32* resist)
{
    if (!pVictim)
        return;
    DamageInfo info(pAttacker, pVictim, damage, nullptr, school, type);
    Unit::CalcAbsorbResist(info);
    if (absorb)
        *absorb = info.GetAbsorb();
    if (resist)
        *resist = int32(info.GetResist());
}

void HdSetCorpseTimer(Creature* pCorpse, uint32 ms)
{
    if (!pCorpse)
        return;
    // Vyvolane NPC (TEMPSUMMON_CORPSE_TIMED_DESPAWN) odpocitava vlastni casovac, ostatni cas mrtvoly.
    if (TempSummon* pSummon = pCorpse->ToTempSummon())
        pSummon->SetTimer(ms);
    pCorpse->SetCorpseDelay(ms / IN_MILLISECONDS);
    pCorpse->SetCorpseRemoveTime(ms / IN_MILLISECONDS);
}

// AzerothCore pusti hrace k mrtvole jen tehdy, kdyz do ni hraci sami dali aspon polovinu zivotu, se
// kterymi vznikla, a aspon jednu ranu (Creature::IsDamageEnoughForLootingAndReward v
// Player::isAllowedToLoot). Jinak hraci priznak koristi vubec neposle. Ve hre zabiji nepratele hlavne
// jednotky, ktere pro jadro hraci nejsou: korist ohlasila zprava a zvuk, ale mrtvola nesvitila a nesla
// otevrit (jadro 1.12 tu podminku nema). Tohle podminku splni.
void HdAllowLoot(Creature* pCorpse)
{
    if (pCorpse)
        pCorpse->LowerPlayerDamageReq(std::numeric_limits<uint32>::max());
}

void HdSetCheatGod(Player* pPlayer, bool on)
{
    if (!pPlayer)
        return;
    if (on)
        pPlayer->SetCommandStatusOn(CHEAT_GOD);
    else
        pPlayer->SetCommandStatusOff(CHEAT_GOD);
}

void Script::RegisterSelf()
{
    // ScriptMgr si skript prevezme a uvolni ho sam.
    new HdCreatureScript(*this);
    delete this;
}
