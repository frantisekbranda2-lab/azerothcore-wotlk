/*
 * Hero Defense - schopnosti jednotky hrace (cast hd_towerAI, hd_tower_internal.h): leceni, provokace,
 * aury spojencu, schopnosti z hd_tower_ability (UseAbility), aury nemrtvych.
 */

#include "hd_compat.h"
#include "MoveSpline.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_slots.h"
#include "hd_tower_internal.h"

using namespace HeroDefense;

std::vector<Creature*> hd_towerAI::Allies(HdGame& game, bool boss, float radius)
{
    std::vector<Creature*> result;
    auto scan = [&](HdArena* pArena)
    {
        if (!pArena)
            return;
        for (auto const& tower : pArena->GetTowers())
        {
            Creature* pUnit = me->GetMap()->GetCreature(tower.first);
            if (pUnit && pUnit->IsAlive() && !HdUnitIsDown(pUnit) && me->IsWithinDist2d(pUnit->GetPositionX(), pUnit->GetPositionY(), radius))
                result.push_back(pUnit);
        }
    };
    if (boss)
        for (uint8 i = 0; i < HD_ARENA_COUNT; ++i)
            scan(game.GetArena(i));
    else
        scan(game.GetArena(m_arena));
    return result;
}

void hd_towerAI::UpdateHeal(HdTowerStats const& stats, HdGame& game, bool boss, uint32 diff)
{
    if (!stats.healHp || !stats.healMs)
        return;
    if (m_healTimer > diff)
    {
        m_healTimer -= diff;
        return;
    }
    m_healTimer = stats.healMs;
    std::vector<Unit*> hurt;
    for (Creature* pUnit : Allies(game, boss, stats.healRadius))
        if (pUnit->GetHealth() < pUnit->GetMaxHealth())
            hurt.push_back(pUnit);
    // I hrdinove: zivi hraci teto areny (v boss kole kazdy) v okruhu.
    for (auto const& ref : me->GetMap()->GetPlayers())
    {
        Player* pHero = ref.GetSource();
        if (!pHero || !pHero->IsInWorld() || !pHero->IsAlive() || pHero->GetHealth() >= pHero->GetMaxHealth()
            || !me->IsWithinDist2d(pHero->GetPositionX(), pHero->GetPositionY(), stats.healRadius))
            continue;
        uint8 const arena = game.GetPlayerArena(pHero->GetGUID());
        if (arena == HD_ARENA_NONE || (!boss && arena != m_arena))
            continue;
        hurt.push_back(pHero);
    }
    std::sort(hurt.begin(), hurt.end(), [](Unit* a, Unit* b)
        { return a->GetHealthPct() < b->GetHealthPct(); });
    // Chain heal (Dark Cleric): nejvic zraneny a pak vzdy nejvic zraneny do abRadius od predchoziho.
    if (stats.ability == HD_AB_CHAIN_HEAL)
    {
        ChainHeal(hurt, stats);
        return;
    }
    // Jeden cil, T3 (vlna leceni) dva, varianta muze mit vlastni pocet (Undead Bishop jako T2).
    size_t const targets = stats.healTargets ? stats.healTargets
        : stats.tier >= 2 ? HD_UNIT_HEAL_TARGETS_T3 : HD_UNIT_HEAL_TARGETS;
    for (size_t i = 0; i < hurt.size() && i < targets; ++i)
    {
        Unit* pUnit = hurt[i];
        uint32 const amount = std::min(stats.healHp, pUnit->GetMaxHealth() - pUnit->GetHealth());
        pUnit->SetHealth(pUnit->GetHealth() + amount);
        if (i == 0)
            me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);   // animace leceni
        uint32 const visual = HdUnitHealSpell(stats.line);
        HdSendSpellGo(me, pUnit, visual);
        HdSendHealLog(me, pUnit, visual, amount);
    }
}

void hd_towerAI::ChainHeal(std::vector<Unit*> const& hurt, HdTowerStats const& stats)
{
    if (hurt.empty())
        return;
    std::vector<Unit*> healed;
    Unit* pPrev = me;
    Unit* pNext = hurt.front();
    me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
    while (pNext && healed.size() < std::max<uint32>(1, stats.abCount))
    {
        uint32 const amount = std::min(stats.abValue, pNext->GetMaxHealth() - pNext->GetHealth());
        pNext->SetHealth(pNext->GetHealth() + amount);
        HdSendSpellGo(pPrev, pNext, HD_SPELL_UNIT_CHAIN_HEAL);
        HdSendHealLog(me, pNext, HD_SPELL_UNIT_CHAIN_HEAL, amount);
        healed.push_back(pNext);
        pPrev = pNext;
        pNext = nullptr;
        for (Unit* pCand : hurt)     // podle zraneni, prvni nevylecny v dosahu odrazu
            if (std::find(healed.begin(), healed.end(), pCand) == healed.end()
                && pPrev->IsWithinDist2d(pCand->GetPositionX(), pCand->GetPositionY(), stats.abRadius))
            {
                pNext = pCand;
                break;
            }
    }
}

std::vector<Player*> hd_towerAI::ArenaHeroes(HdGame& game, float radius)
{
    std::vector<Player*> result;
    for (auto const& ref : me->GetMap()->GetPlayers())
    {
        Player* pHero = ref.GetSource();
        if (!pHero || !pHero->IsInWorld() || !pHero->IsAlive()
            || !me->IsWithinDist2d(pHero->GetPositionX(), pHero->GetPositionY(), radius))
            continue;
        if (game.GetPlayerArena(pHero->GetGUID()) != m_arena)
            continue;
        result.push_back(pHero);
    }
    return result;
}

void hd_towerAI::UpdateTaunt(HdTowerStats const& stats, HdArena& fight, uint32 diff)
{
    if (!stats.tank || !stats.tauntMs || stats.tauntRadius <= 0.0f)
        return;
    if (m_tauntTimer > diff)
    {
        m_tauntTimer -= diff;
        return;
    }
    std::vector<Creature*> const nearby = fight.EnemiesInRange(me->GetPositionX(), me->GetPositionY(), stats.tauntRadius);
    if (nearby.empty())
    {
        m_tauntTimer = 250;
        return;
    }
    m_tauntTimer = stats.tauntMs;
    HdSendSpellGo(me, me, HD_SPELL_UNIT_TAUNT);
    for (Creature* pEnemy : nearby)
        HdEnemyTaunt(pEnemy, me);
}

void hd_towerAI::ApplyAllyBuff(HdAbility kind, uint32 pct, uint32 ms)
{
    if (kind == HD_AB_ALLY_DAMAGE)
    {
        if (!m_buffDamageMs || pct >= m_buffDamagePct)
            m_buffDamagePct = pct;
        m_buffDamageMs = std::max(m_buffDamageMs, ms);
    }
    else if (kind == HD_AB_ALLY_ARMOR)
    {
        if (!m_buffArmorMs || pct >= m_buffArmorPct)
            m_buffArmorPct = pct;
        m_buffArmorMs = std::max(m_buffArmorMs, ms);
    }
}

void hd_towerAI::ApplyHaste(uint32 pct, uint32 ms)
{
    m_hastePct = pct;
    m_hasteMs = ms;
    HdShowAura(me, HD_VISUAL_HASTE, ms);
}

Creature* hd_towerAI::Densest(std::vector<Creature*> const& inRange, HdArena& arena, float radius)
{
    Creature* pBest = nullptr;
    size_t best = 0;
    for (Creature* pEnemy : inRange)
    {
        size_t const n = arena.EnemiesInRange(pEnemy->GetPositionX(), pEnemy->GetPositionY(), radius).size();
        if (!pBest || n > best)
        {
            pBest = pEnemy;
            best = n;
        }
    }
    return pBest;
}

void hd_towerAI::Pulse(HdTowerStats const& stats, HdArena& arena)
{
    std::vector<Creature*> nearby = arena.EnemiesInRange(me->GetPositionX(), me->GetPositionY(), stats.abRadius);
    if (stats.ability == HD_AB_AURA_DOT)
        nearby = AoeTargets(nearby);    // poskozeni ma strop, zpomaleni a zranitelnost ne
    for (Creature* pEnemy : nearby)
    {
        hd_enemyAI* pAI = EnemyAI(pEnemy);
        if (!pAI)
            continue;
        switch (stats.ability)
        {
            case HD_AB_AURA_SLOW:
                pAI->ApplySlow(stats.abValue, stats.abDurationMs, HdSlowVisual(stats.abSpell));
                break;
            case HD_AB_AURA_VULN:
                pAI->ApplyVuln(stats.abValue, stats.abDurationMs, HD_VISUAL_DISEASE);
                break;
            case HD_AB_AURA_DOT:
            {
                // Poskozeni za sekundu po celou dobu doznivani (obnovuje se kazdy puls).
                uint32 const seconds = std::max<uint32>(1, stats.abDurationMs / IN_MILLISECONDS);
                pAI->ApplyDot(me, stats.abSpell, HdRoll(stats.abDamageMin, stats.abDamageMax) * seconds, stats.abDurationMs);
                break;
            }
            default:
                break;
        }
    }
}

bool hd_towerAI::UseAbility(HdTowerStats const& stats, HdArena& arena, HdGame& game)
{
    float const x = me->GetPositionX(), y = me->GetPositionY();
    switch (stats.ability)
    {
        case HD_AB_BLOODLUST:
        {
            // Prednostne hrdina (stavitel) do abRadius, jinak nahodna utocici vez v okruhu.
            if (Player* pHero = GetBuilder())
                if (pHero->IsAlive() && pHero->IsWithinDist2d(x, y, stats.abRadius))
                {
                    me->CastSpell(pHero, stats.abSpell, true);
                    // Kouzlo klienta ma vlastni delku (30 s), plati abDurationMs.
                    if (Aura* holder = pHero->GetAura(stats.abSpell))
                    {
                        holder->SetMaxDuration(int32(stats.abDurationMs));
                        holder->SetDuration(int32(stats.abDurationMs));
                        holder->SetNeedClientUpdateForTargets();
                    }
                    return true;
                }
            std::vector<Creature*> towers;
            for (auto const& tower : arena.GetTowers())
            {
                Creature* pTower = me->GetMap()->GetCreature(tower.first);
                if (!pTower || pTower == me || !pTower->IsWithinDist2d(x, y, stats.abRadius))
                    continue;
                HdTowerStats const* other = game.GetTowerStats(game.GetTowerVariant(pTower));
                if (other && other->targets && dynamic_cast<hd_towerAI*>(pTower->AI()))
                    towers.push_back(pTower);
            }
            if (towers.empty())
                return false;
            Creature* pLucky = towers[urand(0, uint32(towers.size() - 1))];
            HdSendSpellGo(me, pLucky, stats.abSpell);
            static_cast<hd_towerAI*>(pLucky->AI())->ApplyHaste(stats.abValue, stats.abDurationMs);
            return true;
        }
        case HD_AB_SUMMON:
        {
            // Jen kdyz je u veze nepritel (mezi vlnami by vojaci jen stali).
            if (arena.EnemiesInRange(x, y, stats.range).empty())
                return false;
            for (uint32 i = 0; i < std::max<uint32>(1, stats.abCount); ++i)
            {
                float const a = frand(0.0f, 2.0f * float(M_PI));
                float const sx = x + 2.5f * std::cos(a), sy = y + 2.5f * std::sin(a);
                // Infernal (Gul'dan) dopadne z nebe.
                if (stats.abSummon == NPC_HD_INFERNAL)
                    SpellGoAt(me, sx, sy, me->GetPositionZ(), HD_SPELL_UNIT_INFERNO);
                Creature* pMinion = me->SummonCreature(stats.abSummon, sx, sy,
                    me->GetPositionZ(), me->GetOrientation(), TEMPSUMMON_TIMED_DESPAWN, stats.abDurationMs);
                if (hd_minionAI* pAI = pMinion ? dynamic_cast<hd_minionAI*>(pMinion->AI()) : nullptr)
                {
                    // Vojak bojuje tam, kde jednotka (v boss kole na lince bosse) a nepratele na nej utoci.
                    pAI->Setup(m_castleGuid, arena.GetIndex(), me, stats);
                    arena.AddMinion(pMinion->GetGUID());
                }
            }
            return true;
        }
        case HD_AB_ZONE:
        case HD_AB_ZONE_DENSE:
        case HD_AB_TNT:
        case HD_AB_ROOT:
        case HD_AB_CONE:
        {
            std::vector<Creature*> const inRange = arena.EnemiesInRange(x, y, stats.range);
            if (inRange.empty())
                return false;
            Creature* pTarget = stats.ability == HD_AB_ZONE_DENSE ? Densest(inRange, arena, stats.abRadius) : inRange.front();
            float const tx = pTarget->GetPositionX(), ty = pTarget->GetPositionY(), tz = pTarget->GetPositionZ();
            if (stats.ability == HD_AB_ZONE || stats.ability == HD_AB_ZONE_DENSE)
                AddZone(tx, ty, tz, stats);
            else if (stats.ability == HD_AB_TNT)
            {
                Barrel barrel;
                Creature* pProp = me->SummonCreature(stats.abSummon ? stats.abSummon : uint32(NPC_HD_TNT), tx, ty, tz, 0.0f,
                    TEMPSUMMON_TIMED_DESPAWN, HD_TNT_LIFE_MS + 1000);
                barrel.prop = pProp ? pProp->GetGUID() : ObjectGuid();
                barrel.x = tx;
                barrel.y = ty;
                barrel.z = tz;
                barrel.armMs = stats.abValue;
                barrel.lifeMs = int32(HD_TNT_LIFE_MS);
                barrel.trigger = float(std::max<uint32>(1, stats.abCount));
                barrel.radius = stats.abRadius;
                barrel.damageMin = stats.abDamageMin;
                barrel.damageMax = stats.abDamageMax;
                barrel.stunMs = stats.abDurationMs;
                barrel.spell = stats.abSpell;
                m_barrels.push_back(barrel);
                SpellGoAt(me, tx, ty, tz, stats.abSpell);
            }
            else if (stats.ability == HD_AB_ROOT)
            {
                // Korinky: stoji abDurationMs a kazdou sekundu dostava poskozeni.
                HdSendSpellGo(me, pTarget, stats.abSpell);
                if (hd_enemyAI* pAI = EnemyAI(pTarget))
                {
                    pAI->Hold(stats.abDurationMs, nullptr, HD_VISUAL_ROOT);
                    uint32 const seconds = std::max<uint32>(1, stats.abDurationMs / IN_MILLISECONDS);
                    pAI->ApplyDot(me, stats.abSpell, HdRoll(stats.abDamageMin, stats.abDamageMax) * seconds, stats.abDurationMs);
                }
            }
            else // HD_AB_CONE
            {
                // Vsichni do abRadius v kuzelu (uhel abValue) smerem k nejblizsimu.
                float const dir = me->GetAngle(pTarget);
                float const half = float(stats.abValue) * float(M_PI) / 360.0f;
                uint32 hits = 0;
                for (Creature* pEnemy : arena.EnemiesInRange(x, y, stats.abRadius))
                {
                    if (pEnemy != pTarget && AngleDiff(me->GetAngle(pEnemy), dir) > half)
                        continue;
                    if (m_aoeCap && ++hits > m_aoeCap)
                        break;
                    HdSendSpellGo(me, pEnemy, stats.abSpell);
                    uint32 const dealt = HdDealDamage(me, pEnemy, HdRoll(stats.abDamageMin, stats.abDamageMax), stats.abSpell);
                    if (stats.abDotPct && stats.abDotMs && dealt)
                        if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                            pAI->ApplyDot(me, stats.abSpell, dealt * stats.abDotPct / 100, stats.abDotMs);
                }
            }
            return true;
        }
        case HD_AB_NET:
        {
            // Sit (Murlok): na nejblizsiho nepritele v dosahu utoku, ktery v siti neni (aktivni sit se
            // nehazi znovu), a az abCount dalsich nejblizsich do abRadius kolem nej. Chyceny se nehne,
            // ale bije toho, kdo je na dosah rany (hd_enemyAI::Net). Kdyz jsou v dosahu vsichni
            // chyceni, sit zustane pripravena (false = zkusi to znovu za chvili).
            auto free = [](Creature* pEnemy)
            {
                hd_enemyAI* pAI = EnemyAI(pEnemy);
                return pAI && !pAI->IsNetted() && !pAI->IsBoss() ? pAI : nullptr;
            };
            Creature* pTarget = nullptr;
            for (Creature* pEnemy : arena.EnemiesInRange(x, y, stats.range))
                if (free(pEnemy))
                {
                    pTarget = pEnemy;
                    break;
                }
            if (!pTarget)
                return false;
            std::vector<Creature*> caught = { pTarget };
            for (Creature* pEnemy : arena.EnemiesInRange(pTarget->GetPositionX(), pTarget->GetPositionY(), stats.abRadius))
            {
                if (caught.size() > stats.abCount)
                    break;
                if (pEnemy != pTarget && free(pEnemy))
                    caught.push_back(pEnemy);
            }
            HdSendSpellGo(me, pTarget, HD_VISUAL_NET);    // sit leti na cil
            for (Creature* pEnemy : caught)
            {
                hd_enemyAI* pAI = EnemyAI(pEnemy);
                pAI->Net(stats.abDurationMs);
                // Ostnata sit: chyceni dostavaji vic poskozeni a krvaceji, dokud sit drzi.
                if (stats.abValue)
                    pAI->ApplyVuln(stats.abValue, stats.abDurationMs);
                if (stats.abDamageMax)
                    pAI->ApplyDot(me, 0, HdRoll(stats.abDamageMin, stats.abDamageMax), stats.abDurationMs);
            }
            return true;
        }
        case HD_AB_ROOT_NOVA:
        {
            std::vector<Creature*> const nearby = AoeTargets(arena.EnemiesInRange(x, y, stats.abRadius));
            if (nearby.empty())
                return false;
            SpellGoArea(me, stats.abSpell, nearby);
            for (Creature* pEnemy : nearby)
            {
                HdDealDamage(me, pEnemy, HdRoll(stats.abDamageMin, stats.abDamageMax), stats.abSpell);
                if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                    pAI->Hold(stats.abDurationMs, nullptr, HD_VISUAL_FREEZE);
            }
            return true;
        }
        case HD_AB_ALLY_HASTE:
        {
            // Skupinovy Bloodlust: vsechny utocici jednotky do abRadius (jen kdyz se bojuje).
            if (!game.IsFighting() || arena.EnemiesInRange(x, y, stats.abRadius + HD_UNIT_AGGRO).empty())
                return false;
            bool any = false;
            for (Creature* pAlly : Allies(game, false, stats.abRadius))
            {
                HdTowerStats const* other = game.GetTowerStats(game.GetTowerVariant(pAlly));
                hd_towerAI* pAI = dynamic_cast<hd_towerAI*>(pAlly->AI());
                if (!pAI || !other || !other->targets)
                    continue;
                HdSendSpellGo(me, pAlly, stats.abSpell);
                pAI->ApplyHaste(stats.abValue, stats.abDurationMs);
                any = true;
            }
            return any;
        }
        case HD_AB_OVERCHARGE:
        {
            // Kazdy vybuch +abValue % poskozeni a dosahu, sila drzi abDurationMs od posledniho.
            float const radius = stats.abRadius * float(100 + stats.abValue * m_overStacks) / 100.0f;
            std::vector<Creature*> const nearby = arena.EnemiesInRange(x, y, radius);
            if (nearby.empty())
                return false;
            SpellGoArea(me, stats.abSpell, nearby);
            uint32 const pct = 100 + stats.abValue * m_overStacks;
            for (Creature* pEnemy : nearby)
                HdDealDamage(me, pEnemy, HdRoll(stats.abDamageMin, stats.abDamageMax) * pct / 100, stats.abSpell);
            ++m_overStacks;
            m_overMs = stats.abDurationMs;
            // Sila je videt jako buff veze s poctem stacku (ikona u cile).
            HdShowAura(me, HD_VISUAL_OVERCHARGE, stats.abDurationMs);
            if (Aura* holder = me->GetAura(HD_VISUAL_OVERCHARGE))
            {
                holder->SetMaxDuration(int32(stats.abDurationMs));
                holder->SetDuration(int32(stats.abDurationMs));
                holder->SetNeedClientUpdateForTargets();
                holder->SetStackAmount(std::min<uint32>(m_overStacks, 255));
            }
            return true;
        }
        case HD_AB_RAISE_DEAD:
        {
            // Kel'Thuzad: nejsilnejsi (nejvic zivotu) padla jednotka sve areny v okruhu vstane.
            if (!game.IsFighting())
                return false;
            Creature* pBest = nullptr;
            for (auto const& tower : arena.GetTowers())
            {
                Creature* pUnit = me->GetMap()->GetCreature(tower.first);
                if (!pUnit || pUnit == me || !HdUnitIsDown(pUnit) || !pUnit->IsWithinDist2d(x, y, stats.abRadius))
                    continue;
                if (!pBest || pUnit->GetMaxHealth() > pBest->GetMaxHealth())
                    pBest = pUnit;
            }
            if (!pBest)
                return false;
            me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
            HdUnitRaise(pBest, stats.abValue);
            // Plovouci ikona majiteli (addon Procs.lua, PX;S;ikona;text): ozivena jednotka.
            if (Player* pOwner = HdMapPlayer(me->GetMap(), HdGame::UnitOwner(me)))
            {
                HdTowerStats const* raised = game.GetTowerStats(game.GetTowerVariant(pBest));
                std::string const msg = "PX;S;Spell_Shadow_AnimateDead;Raise dead: " + (raised ? raised->name : std::string(pBest->GetName().c_str()));
                HdSendAddonTo(pOwner, msg);
            }
            return true;
        }
        case HD_AB_CURSE:
        {
            // Cursed Spirit: kletba na nejvetsi skupinu v dosahu utoku.
            std::vector<Creature*> const inRange = arena.EnemiesInRange(x, y, stats.range);
            if (inRange.empty())
                return false;
            Creature* pCenter = Densest(inRange, arena, stats.abRadius);
            me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
            for (Creature* pEnemy : arena.EnemiesInRange(pCenter->GetPositionX(), pCenter->GetPositionY(), stats.abRadius))
                if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                {
                    HdSendSpellGo(me, pEnemy, stats.abSpell ? stats.abSpell : HD_SPELL_UNIT_CURSE);
                    pAI->ApplyCurse(stats.abValue, stats.abDurationMs);
                }
            return true;
        }
        case HD_AB_MISSILES:
        {
            // Vengeful Spirit: strely na nahodne nepratele v dosahu, poskozeni a omraceni (boss jen poskozeni).
            std::vector<Creature*> const inRange = arena.EnemiesInRange(x, y, stats.range);
            if (inRange.empty())
                return false;
            me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
            std::vector<Creature*> pool = inRange;
            for (uint32 i = 0; i < std::max<uint32>(1, stats.abCount); ++i)
            {
                if (pool.empty())
                    pool = inRange;     // mene nepratel nez strel: dalsi strela znovu na nekoho
                size_t const pick = urand(0, uint32(pool.size() - 1));
                Creature* pEnemy = pool[pick];
                pool.erase(pool.begin() + pick);
                if (!pEnemy->IsAlive())
                    continue;
                uint32 const spell = stats.abSpell ? stats.abSpell : HD_SPELL_UNIT_MISSILE;
                HdSendSpellGo(me, pEnemy, spell);
                HdDealDamage(me, pEnemy, HdRoll(stats.abDamageMin, stats.abDamageMax), spell);
                if (hd_enemyAI* pAI = EnemyAI(pEnemy))
                    if (!pAI->IsBoss())
                        pAI->Hold(stats.abDurationMs, nullptr, HD_VISUAL_STUN);
            }
            return true;
        }
        default:
            return true;
    }
}

void hd_towerAI::PulseUndead(HdTowerStats const& stats, HdArena& arena, HdGame& game)
{
    float const x = me->GetPositionX(), y = me->GetPositionY();
    switch (stats.ability)
    {
        case HD_AB_COMMAND:
        case HD_AB_LIFESTEAL:
        {
            std::vector<Unit*> allies;
            for (Creature* pAlly : Allies(game, false, stats.abRadius))
                allies.push_back(pAlly);
            for (Player* pHero : ArenaHeroes(game, stats.abRadius))
                allies.push_back(pHero);
            for (Unit* pAlly : allies)
            {
                if (stats.ability == HD_AB_LIFESTEAL)
                {
                    HdGiveLifesteal(pAlly, stats.abValue, HD_AURA_PULSE_MS + 500);
                    continue;
                }
                // Aura zurivosti: jednotkam jako Svetice (hrdinovi HdGame::HeroBonusParts).
                if (Creature* pUnit = pAlly->ToCreature())
                    if (hd_towerAI* pAI = dynamic_cast<hd_towerAI*>(pUnit->AI()))
                        pAI->ApplyAllyBuff(HD_AB_ALLY_DAMAGE, stats.abValue, HD_AURA_PULSE_MS + 500);
                // Aura regenerace: count HP za sekundu, od vice Commanderu jen jednou.
                if (stats.abCount && pAlly->GetHealth() < pAlly->GetMaxHealth()
                    && HdAuraTick(pAlly->GetGUID(), HD_TICK_REGEN, HD_AURA_PULSE_MS - 100))
                    pAlly->SetHealth(std::min(pAlly->GetMaxHealth(), pAlly->GetHealth() + stats.abCount));
            }
            return;
        }
        case HD_AB_ROT:
        {
            std::vector<Creature*> const nearby = AoeTargets(arena.EnemiesInRange(x, y, stats.abRadius));
            if (nearby.empty())
                return;
            HdShowAura(me, HD_VISUAL_DISEASE, HD_AURA_PULSE_MS + 500);
            for (Creature* pEnemy : nearby)
                if (HdAuraTick(pEnemy->GetGUID(), HD_TICK_ROT, HD_AURA_PULSE_MS - 100))
                    HdDealDamage(me, pEnemy, HdRoll(stats.abDamageMin, stats.abDamageMax), stats.abSpell, false, false, HD_DMG_PURE);
            return;
        }
        default:
            return;
    }
}

void hd_towerAI::UpdateAbility(HdTowerStats const& stats, HdArena& arena, HdGame& game, uint32 diff)
{
    // Sila Arcane Overcharger vyprchava.
    if (m_overMs)
    {
        if (m_overMs <= diff)
        {
            m_overMs = 0;
            m_overStacks = 0;
        }
        else
            m_overMs -= diff;
    }

    switch (stats.ability)
    {
        case HD_AB_AURA_SLOW:
        case HD_AB_AURA_VULN:
        case HD_AB_AURA_DOT:
            if (m_pulseTimer <= diff)
            {
                m_pulseTimer = HD_AURA_PULSE_MS;
                Pulse(stats, arena);
            }
            else
                m_pulseTimer -= diff;
            return;
        case HD_AB_ALLY_DAMAGE:
        case HD_AB_ALLY_ARMOR:
            // Aura spojencu: jednotky do abRadius (vcetne sebe), obnova kazdou sekundu.
            if (m_pulseTimer <= diff)
            {
                m_pulseTimer = HD_AURA_PULSE_MS;
                for (Creature* pAlly : Allies(game, false, stats.abRadius))
                    if (hd_towerAI* pAI = dynamic_cast<hd_towerAI*>(pAlly->AI()))
                        pAI->ApplyAllyBuff(stats.ability, stats.abValue, HD_AURA_PULSE_MS + 500);
            }
            else
                m_pulseTimer -= diff;
            return;
        case HD_AB_COMMAND:
        case HD_AB_LIFESTEAL:
        case HD_AB_ROT:
            if (m_pulseTimer <= diff)
            {
                m_pulseTimer = HD_AURA_PULSE_MS;
                PulseUndead(stats, arena, game);
            }
            else
                m_pulseTimer -= diff;
            return;
        case HD_AB_ALLY_HASTE:
        case HD_AB_RAISE_DEAD:
        case HD_AB_CURSE:
        case HD_AB_MISSILES:
            break;
        case HD_AB_BLOODLUST:
        case HD_AB_SUMMON:
        case HD_AB_ZONE:
        case HD_AB_ZONE_DENSE:
        case HD_AB_TNT:
        case HD_AB_ROOT_NOVA:
        case HD_AB_ROOT:
        case HD_AB_OVERCHARGE:
        case HD_AB_CONE:
        case HD_AB_NET:
            break;
        default:
            return; // pasivni (aury Spire, venom) nebo soucast utoku (beam, eclipse, starfall, impact_zone)
    }

    if (m_abilityTimer > diff)
    {
        m_abilityTimer -= diff;
        return;
    }
    // Windfury Totem a Bloodlust Shamana zkracuji cooldown schopnosti (hd_shaman.h).
    m_abilityTimer = UseAbility(stats, arena, game) ? std::max<uint32>(250, stats.abCooldownMs * (100 - ShamanCdPct()) / 100) : 250;
}
