/*
 * Hero Defense - jednotka vyvolana jednotkou hrace (skript hd_minion, trida v hd_tower_internal.h):
 * vojaci, Kodo, Ent, kostenny strelec, Infernal.
 */

#include "scriptPCH.h"
#include "MoveSpline.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_slots.h"
#include "hd_tower_internal.h"

using namespace HeroDefense;

void hd_minionAI::Setup(ObjectGuid castle, uint8 arena, Creature* pTower, HdTowerStats const& stats)
{
    m_setup = true;
    m_castleGuid = castle;
    // Zivoty vojaka: ctvrtina zivotu jednotky, ktera ho vyvolala (aspon 30), nebo vlastni ze
    // schopnosti (nemrtvi: strelec 50, Infernal 200).
    me->SetMaxHealth(stats.abSummonHealth ? stats.abSummonHealth : std::max<uint32>(30, stats.health / 4));
    me->SetHealth(me->GetMaxHealth());
    m_armorPct = stats.abSummonArmor;
    m_ranged = me->GetEntry() == NPC_HD_ARCHER;
    if (me->GetEntry() == NPC_HD_INFERNAL)
    {
        m_immolateDamage = stats.abValue;
        m_immolateRadius = stats.abRadius;
    }
    // Stavitel veze: klient pak kresli poskozeni jednotky jako od mazlicka (plovouci cisla).
    if (pTower->IsTemporarySummon())
        me->SetCreatorGuid(static_cast<TemporarySummon*>(pTower)->GetSummonerGuid());
    m_flashMs = 600; // zablesk az po case: klient jednotku jeste nemusi znat
    m_arena = arena;
    m_homeX = pTower->GetPositionX();
    m_homeY = pTower->GetPositionY();
    m_leash = std::max(10.0f, stats.range);
    m_damageMin = stats.abDamageMin;
    m_damageMax = stats.abDamageMax;
    if (me->GetEntry() == NPC_HD_MINION_FIRST + 1)  // Shield Soldier
    {
        m_tauntRadius = stats.abRadius;
        m_tauntMs = stats.abValue;
    }
    if (me->GetEntry() == NPC_HD_MINION_FIRST + 3)  // Kodo
        m_chargeCooldown = stats.abValue;
}

void hd_minionAI::DamageTaken(Unit*, uint32& damage)
{
    if (m_armorPct && damage)
        damage = std::max<uint32>(1, uint32(uint64(damage) * (100 - m_armorPct) / 100));
}

void hd_minionAI::UpdateImmolation(HdArena& arena, uint32 diff)
{
    if (!m_immolateDamage)
        return;
    if (m_immolateTimer > diff)
    {
        m_immolateTimer -= diff;
        return;
    }
    m_immolateTimer = IN_MILLISECONDS;
    HdShowAura(me, HD_VISUAL_FIRE, 2 * IN_MILLISECONDS);
    std::vector<Creature*> nearby = arena.EnemiesInRange(me->GetPositionX(), me->GetPositionY(), m_immolateRadius);
    // Strop plosnych utoku jednotek (hd_config.unit_aoe_max_targets).
    Creature* pCastle = me->GetMap()->GetCreature(m_castleGuid);
    HdGame* pGame = pCastle ? GetCastleGame(pCastle) : nullptr;
    uint32 const cap = pGame ? pGame->Config().unitAoeMaxTargets : 0;
    if (cap && nearby.size() > cap)
        nearby.resize(cap);
    for (Creature* pEnemy : nearby)
        if (HdAuraTick(pEnemy->GetObjectGuid(), HD_TICK_IMMOLATION, IN_MILLISECONDS - 100))
            HdDealDamage(me, pEnemy, m_immolateDamage, HD_SPELL_UNIT_IMMOLATE, false, false, HD_DMG_MAGIC);
}

HdArena* hd_minionAI::GetArena() const
{
    Creature* pCastle = me->GetMap()->GetCreature(m_castleGuid);
    HdGame* pGame = pCastle ? GetCastleGame(pCastle) : nullptr;
    return pGame ? pGame->GetArena(m_arena) : nullptr;
}

Creature* hd_minionAI::PickTarget(HdArena& arena)
{
    Creature* pBest = nullptr;
    float best = 0.0f;
    for (Creature* pEnemy : arena.EnemiesInRange(m_homeX, m_homeY, m_leash))
    {
        float const d = me->GetDistance2d(pEnemy);
        if (!pBest || d < best)
        {
            pBest = pEnemy;
            best = d;
        }
    }
    return pBest;
}

void hd_minionAI::UpdateAI(uint32 const uiDiff)
{
    if (!m_setup || !me->IsAlive())
        return;
    if (HdGamePaused())     // pauza: vojak stoji a nebojuje
        return;
    HdArena* pArena = GetArena();
    if (!pArena)
        return;

    if (m_flashMs)
    {
        if (m_flashMs <= uiDiff)
        {
            m_flashMs = 0;
            me->SendSpellGo(me, HD_SPELL_SUMMON_FLASH);
        }
        else
            m_flashMs -= uiDiff;
    }
    m_swingTimer = m_swingTimer > uiDiff ? m_swingTimer - uiDiff : 0;
    m_tauntTimer = m_tauntTimer > uiDiff ? m_tauntTimer - uiDiff : 0;
    m_chargeTimer = m_chargeTimer > uiDiff ? m_chargeTimer - uiDiff : 0;
    UpdateImmolation(*pArena, uiDiff);
    if (m_thinkTimer > uiDiff)
    {
        m_thinkTimer -= uiDiff;
        return;
    }
    m_thinkTimer = 250;

    // Cil: drzi ho, dokud zije a je v arene u veze, jinak nejblizsi.
    Creature* pTarget = m_target.IsEmpty() ? nullptr : me->GetMap()->GetCreature(m_target);
    bool valid = false;
    if (pTarget && EnemyAI(pTarget))
        for (Creature* pEnemy : pArena->EnemiesInRange(m_homeX, m_homeY, m_leash + 5.0f))
            if (pEnemy == pTarget)
                valid = true;
    if (!valid)
    {
        pTarget = PickTarget(*pArena);
        m_target = pTarget ? pTarget->GetObjectGuid() : ObjectGuid();
        m_charging = false;
    }
    if (!pTarget)
    {
        if (!me->IsWithinDist2d(m_homeX, m_homeY, 4.0f) && me->movespline->Finalized())
            me->GetMotionMaster()->MovePoint(1, m_homeX, m_homeY, me->GetPositionZ(), MOVE_RUN_MODE);
        return;
    }

    // Provokace (Shield Soldier): nejblizsi nepritel do dosahu stoji a "bojuje" s vojakem.
    if (m_tauntRadius > 0.0f && !m_tauntTimer)
    {
        std::vector<Creature*> const nearby = pArena->EnemiesInRange(me->GetPositionX(), me->GetPositionY(), m_tauntRadius);
        if (hd_enemyAI* pAI = nearby.empty() ? nullptr : EnemyAI(nearby.front()))
        {
            me->SendSpellGo(nearby.front(), 355); // Taunt, jen vizual
            HdEnemyTaunt(nearby.front(), me);   // nepritel jde bit vojaka (HERO_DEFENSE_UNITS.md)
            m_target = nearby.front()->GetObjectGuid();
            pTarget = nearby.front();
            m_tauntTimer = HD_TAUNT_COOLDOWN_MS;
        }
    }

    float const dist = me->GetDistance2d(pTarget);
    // Kostenny strelec: na dosah stoji a strili (sip je vizual, zasah hned), jinak jde blize.
    if (m_ranged)
    {
        if (dist > HD_ARCHER_RANGE)
        {
            HdPoint const spot = HdClaimSlot(pTarget, me, HD_ARCHER_RANGE - 2.0f, false);
            float const sdx = spot.x - m_moveX, sdy = spot.y - m_moveY;
            if (sdx * sdx + sdy * sdy > 1.0f || me->movespline->Finalized())
            {
                m_moveX = spot.x;
                m_moveY = spot.y;
                me->GetMotionMaster()->MovePoint(1, spot.x, spot.y, pTarget->GetPositionZ(), MOVE_RUN_MODE);
            }
            return;
        }
        if (!me->movespline->Finalized())
            me->StopMoving();
        HdFaceTarget(me, pTarget);
        if (!m_swingTimer)
        {
            me->HandleEmote(EMOTE_ONESHOT_ATTACKTHROWN);
            me->SendSpellGo(pTarget, HD_SPELL_UNIT_ARROW);
            HdDealDamage(me, pTarget, Roll(m_damageMin, m_damageMax), HD_SPELL_UNIT_ARROW);
            m_swingTimer = HD_MINION_SWING_MS;
        }
        return;
    }
    // Kodo: charge na vzdalenejsiho nepritele, po dobehu dvojita rana a kratke omraceni.
    if (m_chargeCooldown && !m_chargeTimer && dist > 6.0f && !m_charging)
    {
        m_charging = true;
        m_chargeTimer = m_chargeCooldown;
        me->GetMotionMaster()->MovePoint(2, pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ(), MOVE_RUN_MODE, 25.0f);
        return;
    }

    // Charge jeste bezi: nerusit.
    if (m_charging && !me->movespline->Finalized())
        return;
    // Za cilem na sve misto u nej (hd_slots.h, volne misto, at se vojaci nestackuji v sobe):
    // novy pohyb, kdyz se misto pohnulo (cil sel dal), nebo kdyz dobehl a cil je porad z dosahu.
    HdPoint const slot = HdClaimSlot(pTarget, me, 3.0f, true);
    float const mdx = slot.x - m_moveX, mdy = slot.y - m_moveY;
    bool const slotMoved = mdx * mdx + mdy * mdy > 1.0f;
    if ((slotMoved && me->GetDistance2dToCenter(slot.x, slot.y) > HD_SLOT_ARRIVE)
        || (dist > 3.0f && me->movespline->Finalized()))
    {
        m_moveX = slot.x;
        m_moveY = slot.y;
        me->GetMotionMaster()->MovePoint(1, slot.x, slot.y, pTarget->GetPositionZ(), MOVE_RUN_MODE);
        return;
    }
    // Jeste bezi na sve misto (i na dosah: az na nem zacne bit).
    if (!me->movespline->Finalized() || dist > 3.0f)
        return;

    if (!me->movespline->Finalized())
        me->StopMoving();
    HdFaceTarget(me, pTarget);
    if (m_charging)
    {
        m_charging = false;
        HdDealMelee(me, pTarget, Roll(m_damageMin, m_damageMax) * 2);
        if (hd_enemyAI* pAI = EnemyAI(pTarget))
            pAI->Hold(HD_CHARGE_STUN_MS, nullptr, HD_VISUAL_STUN);
        m_swingTimer = HD_MINION_SWING_MS;
        return;
    }
    if (!m_swingTimer)
    {
        HdDealMelee(me, pTarget, Roll(m_damageMin, m_damageMax));
        m_swingTimer = HD_MINION_SWING_MS;
    }
}

CreatureAI* GetAI_hd_minion(Creature* pCreature)
{
    return new hd_minionAI(pCreature);
}
