/*
 * Hero Defense - utok jednotky hrace (cast hd_towerAI, hd_tower_internal.h): strela a dopad, splash,
 * preskoky, paprsek, Starfall, plochy na zemi a sudy TNT.
 */

#include "hd_compat.h"
#include "MoveSpline.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_slots.h"
#include "hd_tower_internal.h"

using namespace HeroDefense;

void hd_towerAI::HitUnit(Creature* pTarget, uint32 damage, bool crit, HdTowerStats const& stats)
{
    uint32 const dealt = stats.melee ? HdDealMelee(me, pTarget, damage) : HdDealDamage(me, pTarget, damage, stats.spell, crit);
    hd_enemyAI* pAI = EnemyAI(pTarget);
    if (!pAI)
        return;
    if (stats.dotPct && stats.dotMs && dealt && urand(1, 100) <= stats.dotChance)
    {
        hd_enemyAI::Dot venom{};
        if (stats.ability == HD_AB_VENOM)
        {
            venom.venomDamageMin = stats.abDamageMin;
            venom.venomDamageMax = stats.abDamageMax;
            venom.venomRadius = stats.abRadius;
            venom.venomSpell = stats.abSpell;
        }
        pAI->ApplyDot(me, stats.dotSpell, dealt * stats.dotPct / 100, stats.dotMs,
                      stats.ability == HD_AB_VENOM ? &venom : nullptr, m_dotRolling);
    }
    if (stats.slowPct)
        pAI->ApplySlow(stats.slowPct, stats.slowMs, HdSlowVisual(stats.spell));
    if (stats.attackSlowPct)
        pAI->ApplyAttackSlow(stats.attackSlowPct, std::max<uint32>(stats.slowMs, 1000));
    if (stats.vulnPct)
        pAI->ApplyVuln(stats.vulnPct, stats.vulnMs, HdDotVisual(stats.spell) == HD_VISUAL_SHADOW ? HD_VISUAL_SHADOW : HD_VISUAL_DISEASE);
}

void hd_towerAI::Impact(PendingHit const& hit, HdTowerStats const& stats, HdArena& arena)
{
    Creature* pTarget = me->GetMap()->GetCreature(hit.target);
    if (!pTarget || !pTarget->IsAlive())
        return;
    float const x = pTarget->GetPositionX(), y = pTarget->GetPositionY(), z = pTarget->GetPositionZ();
    if (stats.impactSpell)
        HdSendSpellGo(pTarget, pTarget, stats.impactSpell); // vybuch v miste dopadu

    if (stats.splashRadius > 0.0f && stats.splashPct > 0)
    {
        uint32 const splash = hit.damage * stats.splashPct / 100;
        // Strop plosnych utoku: cil a nejblizsi dalsi do m_aoeCap (cil je v seznamu prvni).
        for (Creature* pOther : AoeTargets(arena.EnemiesInRange(x, y, stats.splashRadius)))
            if (pOther != pTarget)
                HitUnit(pOther, splash, false, stats);
    }

    // Preskoky: vzdy na nejblizsiho dosud nezasazeneho do chainRadius od predchoziho.
    std::vector<Creature*> chained;
    if (stats.chainCount)
    {
        chained.push_back(pTarget);
        Creature* pPrev = pTarget;
        for (uint32 i = 0; i < stats.chainCount; ++i)
        {
            Creature* pNext = nullptr;
            for (Creature* pCand : arena.EnemiesInRange(pPrev->GetPositionX(), pPrev->GetPositionY(), stats.chainRadius))
                if (std::find(chained.begin(), chained.end(), pCand) == chained.end())
                {
                    pNext = pCand;
                    break;
                }
            if (!pNext)
                break;
            HdSendSpellGo(pPrev, pNext, stats.spell);
            chained.push_back(pNext);
            pPrev = pNext;
        }
    }

    // Cleave (kostlivci): cast rany dalsim nepratelum kolem cile.
    if (stats.cleaveCount && stats.cleavePct)
    {
        uint32 hits = 0;
        for (Creature* pOther : arena.EnemiesInRange(x, y, stats.cleaveRadius))
        {
            if (pOther == pTarget)
                continue;
            if (!hits)
                HdSendSpellGo(me, pTarget, HD_SPELL_UNIT_CLEAVE);
            HitUnit(pOther, std::max<uint32>(1, hit.damage * stats.cleavePct / 100), false, stats);
            if (++hits >= stats.cleaveCount)
                break;
        }
    }

    // Nova (Chilling Frost Wyrm): sance zmrazit nepratele kolem dopadu (boss ne).
    if (stats.freezeChance && urand(1, 100) <= stats.freezeChance)
    {
        std::vector<Creature*> frozen;
        for (Creature* pOther : arena.EnemiesInRange(x, y, stats.freezeRadius))
            if (hd_enemyAI* pAI = EnemyAI(pOther))
                if (!pAI->IsBoss())
                {
                    pAI->Hold(stats.freezeMs, nullptr, HD_VISUAL_FREEZE);
                    frozen.push_back(pOther);
                }
        SpellGoArea(pTarget, HD_SPELL_UNIT_NOVA, frozen);
    }

    HitUnit(pTarget, hit.damage, hit.crit, stats);
    uint32 damage = hit.damage;
    for (size_t i = 1; i < chained.size(); ++i)
    {
        damage = damage * stats.chainPct / 100;
        HitUnit(chained[i], damage, false, stats);
    }

    if (stats.ability == HD_AB_IMPACT_ZONE)
        AddZone(x, y, z, stats);
}

void hd_towerAI::Fire(Creature* pTarget, HdTowerStats const& stats, HdArena& arena)
{
    uint32 damage = HdRoll(stats.damageMin, stats.damageMax);
    if (m_enrageMs)     // Enrage (Skeletal Berserker)
        damage = damage * (100 + stats.enrageDamagePct) / 100;
    bool crit = false;
    if (stats.crit)
    {
        // 10 % x4, 25 % x3, 50 % x2, zbytek (15 %) bez kritu (HERO_DEFENSE_TOWERS.md).
        uint32 const roll = urand(1, 100);
        uint32 const mult = roll <= 10 ? 4 : roll <= 35 ? 3 : roll <= 85 ? 2 : 1;
        damage *= mult;
        crit = mult > 1;
    }

    // Veze stoji, k cili se otaci jen utok zblizka (Ironhoof). Animaci utoku spusti
    // SMSG_ATTACKERSTATEUPDATE (HdDealMelee).
    if (stats.melee)
    {
        HdFaceTarget(me, pTarget);
        Impact({ pTarget->GetGUID(), 0, damage, crit }, stats, arena);
        return;
    }
    // Jednotka na dalku: otocit k cili a animace utoku (strela sama animaci nespusti).
    SpellInfo const* spell = stats.spell ? sSpellMgr->GetSpellInfo(stats.spell) : nullptr;
    HdFaceTarget(me, pTarget);
    if (spell && GetFirstSchoolInMask(spell->GetSchoolMask()) != SPELL_SCHOOL_NORMAL)
        me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);           // kouzelnik
    else if (stats.splashRadius > 0.0f || stats.impactSpell)
        me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK1H);            // oblehaci stroj
    else
        me->HandleEmoteCommand(EMOTE_ONESHOT_ATTACK_THROWN);        // strelec, vrhac
    if (stats.spell)
        HdSendSpellGo(me, pTarget, stats.spell);
    // Doba letu strely podle rychlosti kouzla (0 = okamzite).
    float const speed = spell ? spell->Speed : 0.0f;
    int32 const delay = speed > 0.0f ? int32(me->GetDistance2d(pTarget) / speed * 1000.0f) : 0;
    m_pending.push_back({ pTarget->GetGUID(), delay, damage, crit });
}

void hd_towerAI::BeamTick(std::vector<Creature*> const& inRange, HdTowerStats const& stats, uint32 interval)
{
    uint32 const count = std::max<uint32>(1, stats.targets);
    std::vector<Beam> beams;
    for (Beam const& beam : m_beams)
        for (Creature* pEnemy : inRange)
            if (pEnemy->GetGUID() == beam.target && beams.size() < count)
                beams.push_back({ beam.target, beam.ms + interval });
    for (Creature* pEnemy : inRange)
    {
        if (beams.size() >= count)
            break;
        bool taken = false;
        for (Beam const& beam : beams)
            taken = taken || beam.target == pEnemy->GetGUID();
        if (!taken)
            beams.push_back({ pEnemy->GetGUID(), 0 });
    }
    m_beams = beams;
    for (Beam const& beam : m_beams)
    {
        Creature* pTarget = me->GetMap()->GetCreature(beam.target);
        if (!pTarget || !pTarget->IsAlive())
            continue;
        uint32 const pct = 100 + stats.abValue * (beam.ms / IN_MILLISECONDS);
        HdSendSpellGo(me, pTarget, stats.spell);
        HitUnit(pTarget, HdRoll(stats.damageMin, stats.damageMax) * pct / 100, false, stats);
    }
}

void hd_towerAI::Starfall(std::vector<Creature*> const& inRange, HdTowerStats const& stats)
{
    for (uint32 i = 0; i < stats.abCount && !inRange.empty(); ++i)
    {
        Creature* pStar = inRange[urand(0, uint32(inRange.size() - 1))];
        if (!pStar->IsAlive())
            continue;
        HdSendSpellGo(me, pStar, stats.abSpell);
        HdDealDamage(me, pStar, HdRoll(stats.abDamageMin, stats.abDamageMax), stats.abSpell);
    }
}

void hd_towerAI::Attack(HdTowerStats const& stats, HdArena& arena, uint32 diff)
{
    if (!stats.targets)
        return;
    uint32 const interval = stats.intervalMs * 100
        / (100 + std::max(m_hastePct, ShamanHastePct()) + (m_enrageMs ? stats.enrageHastePct : 0));
    if (m_attackTimer > diff)
    {
        m_attackTimer -= diff;
        return;
    }

    std::vector<Creature*> targets = arena.EnemiesInRange(me->GetPositionX(), me->GetPositionY(), stats.range);
    if (targets.empty())
    {
        m_attackTimer = 200; // nikdo v dosahu, zkusit brzy znovu
        m_beams.clear();
        return;
    }
    m_attackTimer = interval;

    if (stats.ability == HD_AB_BEAM)
    {
        BeamTick(targets, stats, interval);
        return;
    }

    // "Vsichni kolem" (targets 99): strop plosnych utoku.
    size_t const count = std::min<size_t>(stats.targets >= 99 && m_aoeCap ? m_aoeCap : stats.targets, targets.size());
    for (size_t i = 0; i < count; ++i)
        Fire(targets[i], stats, arena);
    ++m_shots;

    // Enrage (Skeletal Berserker): sance pri utoku, dalsi az po vnitrnim cooldownu.
    if (stats.enrageChance && !m_enrageIcdMs && urand(1, 100) <= stats.enrageChance)
    {
        m_enrageMs = stats.enrageMs;
        m_enrageIcdMs = std::max(stats.enrageIcdMs, stats.enrageMs);
        HdShowAura(me, HD_VISUAL_HASTE, stats.enrageMs);
    }

    // Death Coil (Banshee): sance pri utoku, nahodni nepratele v dosahu, neredukovatelne poskozeni.
    if (stats.coilChance && urand(1, 100) <= stats.coilChance)
    {
        std::vector<Creature*> pool = targets;
        for (uint32 i = 0; i < std::max<uint32>(1, stats.coilTargets) && !pool.empty(); ++i)
        {
            size_t const pick = urand(0, uint32(pool.size() - 1));
            Creature* pCoil = pool[pick];
            pool.erase(pool.begin() + pick);
            if (!pCoil->IsAlive())
                continue;
            HdSendSpellGo(me, pCoil, HD_SPELL_UNIT_COIL);
            HdDealDamage(me, pCoil, HdRoll(stats.coilDamageMin, stats.coilDamageMax), HD_SPELL_UNIT_COIL, false, false, HD_DMG_PURE);
        }
    }

    if (stats.ability == HD_AB_STARFALL && stats.abValue && m_shots % stats.abValue == 0)
        Starfall(targets, stats);

    // Eclipse: sance na dalsi Moonfire na jiny cil do abRadius od prvniho, jinak na stejny.
    if (stats.ability == HD_AB_ECLIPSE && urand(1, 100) <= stats.abValue)
    {
        Creature* pFirst = targets[0];
        Creature* pExtra = pFirst;
        for (Creature* pCand : arena.EnemiesInRange(pFirst->GetPositionX(), pFirst->GetPositionY(), stats.abRadius))
            if (pCand != pFirst)
            {
                pExtra = pCand;
                break;
            }
        Fire(pExtra, stats, arena);
    }
}

void hd_towerAI::AddZone(float x, float y, float z, HdTowerStats const& stats)
{
    Zone zone;
    zone.x = x;
    zone.y = y;
    zone.z = z;
    zone.radius = stats.abRadius;
    zone.msLeft = int32(stats.abDurationMs);
    zone.tickTimer = 0;     // prvni tik hned
    zone.damageMin = stats.abDamageMin;
    zone.damageMax = stats.abDamageMax;
    zone.dotPct = stats.abDotPct;
    zone.dotMs = stats.abDotMs;
    zone.slowPct = stats.abSlowPct;
    zone.spell = stats.abSpell;
    // Rotujici gleva: velkou tocici se glevu na zemi kresli klient (benilla hero_defense
    // telegraphs.rs, HFX;G;x;y;z;ms;polomer), aura Whirlwind na neviditelne jednotce videt neni.
    if (stats.abVisual == HD_VISUAL_GLAIVE_SPIN)
    {
        char buf[96];
        snprintf(buf, sizeof(buf), "HFX;G;%.1f;%.1f;%.1f;%u;%.1f", x, y, z, stats.abDurationMs, stats.abRadius);
        HdGame::SendData(me->GetMap(), buf);
    }
    // Vizual plochy: neviditelna jednotka s aurou (tornado, bourka, hurikan) po dobu plochy.
    else if (stats.abVisual)
        if (Creature* pHelper = me->SummonCreature(NPC_HD_ZONE, x, y, z, 0.0f, TEMPSUMMON_TIMED_DESPAWN, stats.abDurationMs + 500))
        {
            pHelper->AddAura(stats.abVisual, pHelper);
            zone.helper = pHelper->GetGUID();
        }
    m_zones.push_back(zone);
}

void hd_towerAI::UpdateZones(HdArena& arena, uint32 diff)
{
    for (size_t i = 0; i < m_zones.size();)
    {
        Zone& zone = m_zones[i];
        if (zone.tickTimer <= diff)
        {
            zone.tickTimer = HD_ZONE_TICK_MS;
            // Bourka bez jedu strili blesky z plochy do kazdeho zasazeneho (jen vizual).
            Creature* pHelper = me->GetMap()->GetCreature(zone.helper);
            for (Creature* pEnemy : AoeTargets(arena.EnemiesInRange(zone.x, zone.y, zone.radius)))
            {
                if (pHelper && zone.spell && !zone.dotPct)
                    HdSendSpellGo(pHelper, pEnemy, zone.spell);
                uint32 const dealt = HdDealDamage(me, pEnemy, HdRoll(zone.damageMin, zone.damageMax), zone.spell);
                if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                {
                    if (zone.dotPct && zone.dotMs && dealt)
                        pAI->ApplyDot(me, zone.spell, dealt * zone.dotPct / 100, zone.dotMs);
                    if (zone.slowPct)
                        pAI->ApplySlow(zone.slowPct, HD_ZONE_TICK_MS + 500);
                }
            }
        }
        else
            zone.tickTimer -= diff;
        zone.msLeft -= int32(diff);
        if (zone.msLeft <= 0)
        {
            if (Creature* pHelper = me->GetMap()->GetCreature(zone.helper))
                pHelper->DespawnOrUnsummon();
            m_zones.erase(m_zones.begin() + i);
        }
        else
            ++i;
    }
}

void hd_towerAI::UpdateBarrels(HdArena& arena, uint32 diff)
{
    for (size_t i = 0; i < m_barrels.size();)
    {
        Barrel& barrel = m_barrels[i];
        barrel.armMs = barrel.armMs > diff ? barrel.armMs - diff : 0;
        barrel.lifeMs -= int32(diff);
        bool done = barrel.lifeMs <= 0;
        if (!done && !barrel.armMs && !arena.EnemiesInRange(barrel.x, barrel.y, barrel.trigger).empty())
        {
            // Vybuch: plosne poskozeni a omraceni.
            if (Creature* pProp = me->GetMap()->GetCreature(barrel.prop))
                HdSendSpellGo(pProp, pProp, HD_SPELL_BOMB);
            for (Creature* pEnemy : AoeTargets(arena.EnemiesInRange(barrel.x, barrel.y, barrel.radius)))
            {
                HdDealDamage(me, pEnemy, HdRoll(barrel.damageMin, barrel.damageMax), barrel.spell);
                if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                    pAI->Hold(barrel.stunMs, nullptr, HD_VISUAL_STUN);
            }
            done = true;
        }
        if (done)
        {
            if (Creature* pProp = me->GetMap()->GetCreature(barrel.prop))
                pProp->DespawnOrUnsummon();
            m_barrels.erase(m_barrels.begin() + i);
        }
        else
            ++i;
    }
}

void hd_towerAI::CleanupBarrels()
{
    for (Zone const& zone : m_zones)
        if (Creature* pHelper = me->GetMap()->GetCreature(zone.helper))
            pHelper->DespawnOrUnsummon();
    m_zones.clear();
    for (Barrel const& barrel : m_barrels)
        if (Creature* pProp = me->GetMap()->GetCreature(barrel.prop))
            pProp->DespawnOrUnsummon();
    m_barrels.clear();
}
