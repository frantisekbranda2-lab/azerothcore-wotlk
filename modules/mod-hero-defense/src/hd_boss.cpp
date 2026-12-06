/*
 * Hero Defense - mechaniky bossu (viz hd_boss.h).
 */

#include "hd_compat.h"
#include "MoveSpline.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_boss.h"
#include "hd_items.h"
#include "hd_talent.h"
#include "hd_shaman.h"

using namespace HeroDefense;

float HeroDefense::HdLoadBossReach(uint32 bossEntry)
{
    QueryResult result = HdWorldPQuery("SELECT `reach` FROM `hd_boss` WHERE `entry` = %u", bossEntry);
    return result ? std::max(0.0f, result->Fetch()[0].Get<float>()) : 0.0f;
}

std::vector<HdBossAbility> HeroDefense::HdLoadBossAbilities(uint32 bossEntry)
{
    std::vector<HdBossAbility> list;
    QueryResult result = HdWorldPQuery(
        "SELECT `ability`, `name`, `first_ms`, `cooldown_ms`, `warn_ms`, `radius`, `width`, `damage`, `damage_pct`, "
        "`unit_damage_pct`, `duration_ms`, `interval_ms`, `count`, `speed`, `arc`, `entry`, `zone_radius`, `zone_ms`, "
        "`zone_damage_pct`, `add_health`, `uses` FROM `hd_boss_ability` WHERE `boss` = %u ORDER BY `ability`",
        bossEntry);
    if (!result)
        return list;
    do
    {
        Field* f = result->Fetch();
        HdBossAbility a;
        a.boss = bossEntry;
        a.kind = f[0].Get<uint32>();
        a.name = f[1].Get<std::string>();
        a.firstMs = f[2].Get<uint32>();
        a.cooldownMs = f[3].Get<uint32>();
        a.warnMs = std::max<uint32>(500, f[4].Get<uint32>());
        a.radius = f[5].Get<float>();
        a.width = f[6].Get<float>();
        a.damage = f[7].Get<uint32>();
        a.damagePct = f[8].Get<uint32>();
        a.unitDamagePct = f[9].Get<uint32>();
        a.durationMs = f[10].Get<uint32>();
        a.intervalMs = std::max<uint32>(200, f[11].Get<uint32>());
        a.count = f[12].Get<uint32>();
        a.speed = f[13].Get<float>();
        a.arc = f[14].Get<float>();
        a.entry = f[15].Get<uint32>();
        a.zoneRadius = f[16].Get<float>();
        a.zoneMs = f[17].Get<uint32>();
        a.zoneDamagePct = f[18].Get<uint32>();
        a.addHealth = f[19].Get<uint32>();
        a.uses = f[20].Get<uint32>();
        if (a.kind >= HD_BA_CHARGE && a.kind <= HD_BA_WHELPS)
            list.push_back(a);
    } while (result->NextRow());
    return list;
}

HdBossMechanics::HdBossMechanics(hd_enemyAI* pAI, HdGame* pGame, std::vector<HdBossAbility> abilities) :
    m_ai(pAI), m_game(pGame), m_abilities(std::move(abilities)), m_gapMs(0)
{
    for (HdBossAbility const& a : m_abilities)
    {
        m_ready.push_back(a.firstMs);
        m_usesLeft.push_back(a.uses ? a.uses : UINT32_MAX);
    }
}

HdBossMechanics::~HdBossMechanics() = default;

Creature* HdBossMechanics::Boss() const
{
    return m_ai->me;
}

std::vector<Player*> HdBossMechanics::HeroesInRange() const
{
    std::vector<Player*> heroes;
    Creature* me = Boss();
    for (auto const& ref : me->GetMap()->GetPlayers())
    {
        Player* pPlayer = ref.GetSource();
        if (!pPlayer || !pPlayer->IsInWorld() || !pPlayer->IsAlive() || pPlayer->IsGameMaster())
            continue;
        if (m_game->IsRunning() && !m_game->IsJoined(pPlayer->GetGUID()))
            continue;
        if (me->GetDistance2d(pPlayer) <= HD_BOSS_MECH_RANGE)
            heroes.push_back(pPlayer);
    }
    return heroes;
}

bool HdBossMechanics::Update(uint32 diff)
{
    if (m_abilities.empty() || !Boss()->IsAlive())
        return false;
    UpdateHazards(diff);    // miny a louze i mimo mechaniku

    if (m_active >= 0)
    {
        m_phaseMs += diff;
        switch (m_abilities[m_active].kind)
        {
            case HD_BA_CHARGE:   UpdateCharge(diff); break;
            case HD_BA_SLAM:     UpdateSlam(diff); break;
            case HD_BA_BOULDERS: UpdateBoulders(diff); break;
            case HD_BA_ROCKETS:  UpdateRockets(diff); break;
            case HD_BA_FLAME:    UpdateFlame(diff); break;
            case HD_BA_MINES:    UpdateMines(diff); break;
            case HD_BA_OVERHEAT: UpdateOverheat(diff); break;
            case HD_BA_BREATH:   UpdateBreath(diff); break;
            case HD_BA_DEEP:     UpdateDeep(diff); break;
            default:             Finish(); break;    // mladata: hned (Begin je vyvola)
        }
        return m_active >= 0;
    }

    // Bez hrdinu v dosahu casovace stoji (boss jde po draze, mechaniky az v boji).
    std::vector<Player*> const heroes = HeroesInRange();
    if (heroes.empty())
        return false;
    for (uint32& ready : m_ready)
        ready = ready > diff ? ready - diff : 0;
    if (m_gapMs > diff)
    {
        m_gapMs -= diff;
        return false;
    }
    m_gapMs = 0;
    for (size_t i = 0; i < m_abilities.size(); ++i)
        if (!m_ready[i] && m_usesLeft[i])
        {
            if (m_usesLeft[i] != UINT32_MAX)
                --m_usesLeft[i];
            Begin(i, heroes);
            return m_active >= 0;
        }
    return false;
}

// Zvuk, kterym addon ohlasi zacatek mechaniky (klic za SND;, soubory v addonu Sounds.lua).
static char const* HdBossSound(uint32 kind)
{
    switch (kind)
    {
        case HD_BA_CHARGE:   return "BossCharge";
        case HD_BA_SLAM:     return "BossSlam";
        case HD_BA_BOULDERS: return "BossBoulders";
        case HD_BA_ROCKETS:  return "BossRockets";
        case HD_BA_FLAME:    return "BossFlame";
        case HD_BA_MINES:    return "BossMines";
        case HD_BA_OVERHEAT: return "BossOverheat";
        case HD_BA_BREATH:   return "BossBreath";
        case HD_BA_DEEP:     return "BossDeep";
        case HD_BA_WHELPS:   return "BossWhelps";
        default:             return nullptr;
    }
}

void HdBossMechanics::Begin(size_t index, std::vector<Player*> const& heroes)
{
    Creature* me = Boss();
    HdBossAbility const& a = m_abilities[index];
    m_active = int32(index);
    m_phase = 0;
    m_phaseMs = 0;
    m_hit.clear();
    m_tgIds.clear();
    m_timedIds.clear();
    m_shapeId = 0;
    m_tickTimer = 0;
    m_laneTimer = 0;
    m_volleys = 0;
    m_rocks.clear();
    m_shape = HdTelegraph();
    // Boss se zastavi: behem mechaniky nejde ani nebije.
    me->GetMotionMaster()->MoveIdle();
    me->StopMoving();

    // Zvuk mechaniky hrdinum v dosahu (addon Sounds.lua).
    if (char const* sound = HdBossSound(a.kind))
        for (Player* pHero : heroes)
            HdSendAddonTo(pHero, std::string("SND;") + sound);

    std::string const who = me->GetName().c_str();
    switch (a.kind)
    {
        case HD_BA_CHARGE:
        {
            Player* pTarget = heroes[urand(0, uint32(heroes.size()) - 1)];
            m_target = pTarget->GetGUID();
            m_laneId = 0;
            m_laneTimer = 0;
            m_game->MarkUnit(m_target, a.warnMs + 1000);
            m_game->Notify(pTarget, who + " se na tebe rozbehne! Utec od nej a pak uhni do strany.", 'B');
            HdFaceTarget(me, pTarget);
            break;
        }
        case HD_BA_SLAM:
        {
            HdTelegraph t;
            t.x = me->GetPositionX();
            t.y = me->GetPositionY();
            t.z = me->GetPositionZ();
            t.radius = a.radius;
            t.ms = a.warnMs;
            t.fill = true;
            t.color = 'R';
            t.fx = 'S';     // klient: tlakova vlna a prach na konci plneni
            m_timedIds.push_back(m_game->Telegraph(t));
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + ": " + a.name + "! Vypadni z kruhu.", 'B');
            break;
        }
        case HD_BA_BOULDERS:
            m_spawnTimer = 0;
            m_stompTimer = 0;
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + ": " + a.name + "! Uhybej kamenum.", 'B');
            break;
        case HD_BA_ROCKETS:
            m_spawnTimer = 0;
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + ": " + a.name + "! Nestuj na miste.", 'B');
            break;
        case HD_BA_FLAME:
        case HD_BA_BREATH:
        {
            Player* pTarget = heroes[urand(0, uint32(heroes.size()) - 1)];
            m_target = pTarget->GetGUID();
            m_angle = me->GetAngle(pTarget);
            m_turn = urand(0, 1) ? 1.0f : -1.0f;
            HdFaceTarget(me, pTarget);
            if (a.kind == HD_BA_BREATH)
            {
                m_game->MarkUnit(m_target, a.warnMs + 500);
                m_game->Notify(pTarget, who + " na tebe dychne mraz! Utec z cesty do strany.", 'B');
            }
            else
                for (Player* pHero : heroes)
                    m_game->Notify(pHero, who + ": " + a.name + "! Drz se mimo plamen.", 'B');
            break;
        }
        case HD_BA_MINES:
        {
            // Miny kolem bosse (ne primo pod nim), hned na zemi.
            for (uint32 i = 0; i < a.count; ++i)
            {
                float const angle = frand(0.0f, 2.0f * M_PI_F), off = frand(6.0f, HD_BOSS_ROCK_SPREAD);
                AddHazard(me->GetPositionX() + off * std::cos(angle), me->GetPositionY() + off * std::sin(angle),
                          me->GetPositionZ(), a, true);
            }
            HdSendSpellGo(me, me, HD_SPELL_BOSS_SLAM);
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + ": " + a.name + "! Nesslapni na ne.", 'B');
            break;
        }
        case HD_BA_OVERHEAT:
            // Zranitelnost s ikonou a horenim na modelu (hd_enemyAI::ApplyVuln).
            m_ai->ApplyVuln(a.damagePct, a.durationMs, HD_VISUAL_FIRE);
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + " se prehral! " + std::to_string(a.durationMs / 1000) + " s dostava +"
                    + std::to_string(a.damagePct) + " % poskozeni.", 'W');
            break;
        case HD_BA_DEEP:
        {
            // Pruh pres celou arenu smerem k nahodnemu hrdinovi.
            Player* pTarget = heroes[urand(0, uint32(heroes.size()) - 1)];
            m_angle = me->GetAngle(pTarget);
            HdFaceTarget(me, pTarget);
            m_shape = Shape(HD_TG_LANE, m_angle, a.radius, a.width, 0.0f);
            m_shape.ms = a.warnMs;
            m_shape.fill = true;
            m_shape.color = 'R';
            m_shape.fx = 'I';   // klient: led po celem pruhu na konci plneni
            m_timedIds.push_back(m_game->Telegraph(m_shape));
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + ": " + a.name + "! Vypadni z pruhu, nebo umres.", 'B');
            break;
        }
        case HD_BA_WHELPS:
        {
            uint32 const health = m_game->EnemyHealth(a.addHealth ? a.addHealth : 500);
            m_game->SpawnBossAdds(a.entry, a.count, HD_TRAIT_ASSASSIN, health, a.damage,
                                  me->GetPositionX(), me->GetPositionY(), me->GetPositionZ());
            HdSendSpellGo(me, me, HD_SPELL_BOSS_WHELPS);
            for (Player* pHero : heroes)
                m_game->Notify(pHero, who + ": " + a.name + "! Jdou po hrdinech!", 'A');
            break;
        }
        default:
            break;
    }
}

void HdBossMechanics::Finish()
{
    if (m_active < 0)
        return;
    HdBossAbility const& a = m_abilities[m_active];
    m_ready[m_active] = a.cooldownMs;
    m_active = -1;
    m_gapMs = HD_BOSS_MECH_GAP_MS;
    for (uint32 id : m_tgIds)
        m_game->ClearTelegraph(id);
    m_tgIds.clear();
    if (!m_target.IsEmpty())
        m_game->MarkUnit(m_target, 0);
    m_target.Clear();
    m_timedIds.clear();     // slam a kameny klient dohraje sam (efekt dopadu)
    m_rocks.clear();
    if (m_shapeId)
        m_game->ClearTelegraph(m_shapeId);
    m_shapeId = 0;

    // Zpet do boje: cil bossovi zustava (backlog 70, driv ho po kazde mechanice pustil a hrdinu dal nez
    // 15 yd uz nenasel), pohyb za nim znovu posle UpdateFight. Bez cile dal po ceste k hradu.
    Creature* me = Boss();
    if (a.kind == HD_BA_CHARGE || a.kind == HD_BA_DEEP)
        me->SetSpeed(MOVE_RUN, m_savedSpeed);
    if (me->IsAlive())
    {
        m_ai->m_chasing = false;
        m_ai->m_chaseTimer = 0;
        if (m_ai->m_fightTarget.IsEmpty())
            m_ai->ResumePath();
    }
}

void HdBossMechanics::Stop()
{
    for (uint32 id : m_tgIds)
        m_game->ClearTelegraph(id);
    m_tgIds.clear();
    for (uint32 id : m_timedIds)
        m_game->ClearTelegraph(id);
    m_timedIds.clear();
    for (Rock const& rock : m_rocks)
        m_game->ClearTelegraph(rock.tgId);
    m_rocks.clear();
    for (Hazard const& h : m_hazards)
        m_game->ClearTelegraph(h.tgId);
    m_hazards.clear();
    if (m_shapeId)
        m_game->ClearTelegraph(m_shapeId);
    m_shapeId = 0;
    if (!m_target.IsEmpty())
        m_game->MarkUnit(m_target, 0);
    m_target.Clear();
    m_active = -1;
}

// ---- zasahy -----------------------------------------------------------------

void HdBossMechanics::HitHero(Player* pHero, HdBossAbility const& a, uint32 spellId)
{
    HitHeroPct(pHero, a.damage, a.damagePct, spellId);
    // Rage Warriora i za zasah mechanikou (changelog 111). Louze ne, ty jdou primo pres HitHeroPct.
    HdHeroRage(pHero, m_game->Config().ragePerMechanic);
}

void HdBossMechanics::HitHeroPct(Player* pHero, uint32 flat, uint32 pct, uint32 spellId)
{
    if (!pHero || !pHero->IsAlive())
        return;
    uint32 damage = flat + pHero->GetMaxHealth() * pct / 100;
    // Sam hrac: mechaniky slabsi (HD_BOSS_SOLO_PCT).
    if (m_game->OnlinePlayerCount() <= 1)
        damage = damage * HD_BOSS_SOLO_PCT / 100;
    if (!damage)
        return;
    // Utheruv stit (trinket): pri poklesu na 10 % zivotu imunita.
    damage = HdItems::BeforeHeroDamage(pHero, damage);
    if (!damage)
        return;
    Creature* me = Boss();
    // Pevne poskozeni bez brneni; stity (Ice Barrier, Mana Shield, Power Word: Shield) pohlti.
    uint32 absorb = 0;
    int32 resist = 0;
    HdCalcAbsorbResist(pHero, me, SPELL_SCHOOL_MASK_NORMAL, SPELL_DIRECT_DAMAGE, damage, &absorb, &resist);
    absorb = std::min(absorb, damage);
    damage -= absorb;
    // Earth Shield Shamana (a preleceni Hole prilivu) pohlti jako ostatni stity.
    if (damage)
    {
        uint32 const left = HdShaman::OnAllyHit(me, pHero, damage);
        absorb += damage - left;
        damage = left;
    }
    if (damage)
        me->DealDamageMods(pHero, damage, &absorb);
    // Talent Last bastion (Warrior): smrtelnou ranu jednou za vlnu odvrati.
    if (damage && HdTalents::CheatDeath(pHero, damage))
        return;
    HdSendSpellDamageLog(me, pHero, spellId, damage, SPELL_SCHOOL_MASK_NORMAL, absorb, 0, false, 0, false);
    if (damage)
        Unit::DealDamage(me, pHero, damage, nullptr, SPELL_DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, nullptr, false);
}

void HdBossMechanics::HitUnits(HdTelegraph const& t, HdBossAbility const& a, bool once)
{
    HitUnitsPct(t, a.unitDamagePct, once);
}

void HdBossMechanics::HitShape(HdTelegraph const& t, HdBossAbility const& a, uint32 spellId, bool once)
{
    for (Player* pHero : HeroesInRange())
        if (HdInTelegraph(t, pHero->GetPositionX(), pHero->GetPositionY()) && (!once || m_hit.insert(pHero->GetGUID()).second))
            HitHero(pHero, a, spellId);
    HitUnits(t, a, once);
}

void HdBossMechanics::HitUnitsPct(HdTelegraph const& t, uint32 pct, bool once)
{
    if (!pct)
        return;
    Creature* me = Boss();
    auto hit = [&](Creature* pUnit)
    {
        if (!pUnit || !pUnit->IsAlive() || HdUnitIsDown(pUnit))
            return;
        if (!HdInTelegraph(t, pUnit->GetPositionX(), pUnit->GetPositionY(), pUnit->GetObjectSize()))
            return;
        if (once && !m_hit.insert(pUnit->GetGUID()).second)
            return;
        HdDealMelee(me, pUnit, std::max<uint32>(1, pUnit->GetMaxHealth() * pct / 100));
    };
    for (uint8 i = 0; i <= HD_ARENA_COUNT; ++i)
    {
        HdArena* pArena = m_game->GetArena(i == HD_ARENA_COUNT ? uint8(HD_ARENA_BOSS) : i);
        if (!pArena)
            continue;
        for (auto const& tower : pArena->GetTowers())
            hit(me->GetMap()->GetCreature(tower.first));
        for (ObjectGuid const& guid : pArena->GetMinions())
            hit(me->GetMap()->GetCreature(guid));
    }
}

// ---- Charge -------------------------------------------------------------------

void HdBossMechanics::UpdateCharge(uint32 diff)
{
    Creature* me = Boss();
    HdBossAbility const& a = m_abilities[m_active];
    Player* pTarget = HdMapPlayer(me->GetMap(), m_target);

    if (m_phase == 0)
    {
        // Pruh od bosse k oznacenemu hrdinovi ho sleduje (kousek za nej, at je videt, ze v nem stoji).
        if (pTarget && pTarget->IsAlive())
        {
            m_toX = pTarget->GetPositionX();
            m_toY = pTarget->GetPositionY();
            m_toZ = pTarget->GetPositionZ();
        }
        if (m_laneTimer <= diff || m_phaseMs >= a.warnMs)
        {
            m_laneTimer = 150;
            float const dx = m_toX - me->GetPositionX(), dy = m_toY - me->GetPositionY();
            float const dist = std::sqrt(dx * dx + dy * dy);
            HdTelegraph lane;
            lane.shape = HD_TG_LANE;
            lane.x = me->GetPositionX();
            lane.y = me->GetPositionY();
            lane.z = me->GetPositionZ();
            lane.tx = m_toX;
            lane.ty = m_toY;
            lane.radius = std::min(dist + 4.0f, a.radius);
            lane.width = a.width;
            lane.color = 'O';
            bool const first = !m_laneId;
            m_laneId = m_game->Telegraph(lane, m_laneId);
            if (first)
                m_tgIds.push_back(m_laneId);
            if (pTarget)
                HdFaceTarget(me, pTarget);
        }
        else
            m_laneTimer -= diff;

        if (m_phaseMs < a.warnMs)
            return;

        // Rozbeh na misto, kde hrdina prave stoji (nejdal a.radius).
        m_fromX = me->GetPositionX();
        m_fromY = me->GetPositionY();
        float dx = m_toX - m_fromX, dy = m_toY - m_fromY;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < 1.0f)
        {
            Finish();
            return;
        }
        if (dist > a.radius)
        {
            m_toX = m_fromX + dx / dist * a.radius;
            m_toY = m_fromY + dy / dist * a.radius;
            dist = a.radius;
        }
        HdTelegraph lane;
        lane.shape = HD_TG_LANE;
        lane.x = m_fromX;
        lane.y = m_fromY;
        lane.z = me->GetPositionZ();
        lane.tx = m_toX;
        lane.ty = m_toY;
        lane.radius = dist;
        lane.width = a.width;
        lane.color = 'R';
        m_game->Telegraph(lane, m_laneId);
        m_game->MarkUnit(m_target, 0);
        m_savedSpeed = me->GetSpeedRate(MOVE_RUN);
        me->SetSpeed(MOVE_RUN, std::max(1.0f, a.speed / 7.0f));    // zakladni beh 7 yd/s
        ++m_ai->m_moveId;   // neni bod trasy (MovementInform ho ignoruje)
        HdMovePoint(me, m_ai->m_moveId, m_toX, m_toY, m_toZ);
        if (pTarget)
            HdSendSpellGo(me, pTarget, HD_SPELL_BOSS_CHARGE);
        m_phase = 1;
        m_phaseMs = 0;
        return;
    }

    // Beh: kazdy hrdina v probehnutem useku pruhu dostane zasah (jednou).
    HdTelegraph run;
    run.shape = HD_TG_LANE;
    run.x = m_fromX;
    run.y = m_fromY;
    run.tx = m_toX;
    run.ty = m_toY;
    float const rx = me->GetPositionX() - m_fromX, ry = me->GetPositionY() - m_fromY;
    run.radius = std::sqrt(rx * rx + ry * ry) + 1.0f;
    run.width = a.width;
    // Zasah jen uvnitr nakresleneho pruhu (o 0,5 yd uz): pozice hrdiny na serveru je kousek za
    // klientem, kdo z pruhu na obrazovce vybehl, nesmi dostat zasah.
    for (Player* pHero : HeroesInRange())
        if (!m_hit.count(pHero->GetGUID()) && HdInTelegraph(run, pHero->GetPositionX(), pHero->GetPositionY(), -0.5f))
        {
            m_hit.insert(pHero->GetGUID());
            HitHero(pHero, a, HD_SPELL_BOSS_CHARGE);
        }
    HitUnits(run, a, true);     // jednotky v ceste uslape (kazdou jednou)
    bool const arrived = me->GetExactDist2d(m_toX, m_toY) <= 2.0f || (m_phaseMs > 300 && me->movespline->Finalized());
    if (arrived || m_phaseMs > 5000)
        Finish();
}

// ---- Slam ---------------------------------------------------------------------

void HdBossMechanics::UpdateSlam(uint32 /*diff*/)
{
    HdBossAbility const& a = m_abilities[m_active];
    if (m_phaseMs < a.warnMs)
        return;
    Creature* me = Boss();
    HdTelegraph t;
    t.x = me->GetPositionX();
    t.y = me->GetPositionY();
    t.radius = a.radius;
    HdSendSpellGo(me, me, HD_SPELL_BOSS_SLAM);
    for (Player* pHero : HeroesInRange())
        if (HdInTelegraph(t, pHero->GetPositionX(), pHero->GetPositionY()))
            HitHero(pHero, a, HD_SPELL_BOSS_SLAM);
    HitUnits(t, a);
    Finish();
}

// ---- Boulder Shower -------------------------------------------------------------

void HdBossMechanics::DropRock(float x, float y, float z, HdBossAbility const& a, char fx, uint32 spellId)
{
    Rock rock;
    rock.spellId = spellId ? spellId : uint32(HD_SPELL_BOSS_BOULDER);
    rock.shape.x = x;
    rock.shape.y = y;
    rock.shape.z = z;
    rock.shape.radius = a.radius;
    rock.shape.ms = a.warnMs;
    rock.shape.fill = true;
    rock.shape.color = 'R';
    rock.shape.fx = fx;     // klient: balvan (B) nebo pekelna strela (G) pada z nebe, dopad s naplnenim kruhu
    rock.msLeft = a.warnMs;
    rock.tgId = m_game->Telegraph(rock.shape);
    m_rocks.push_back(rock);
}

void HdBossMechanics::UpdateBoulders(uint32 diff)
{
    Creature* me = Boss();
    HdBossAbility const& a = m_abilities[m_active];

    // Boss dupe (vizual War Stomp), dokud kameny padaji.
    if (m_phaseMs < a.durationMs)
    {
        if (m_stompTimer <= diff)
        {
            m_stompTimer = 1500;
            HdSendSpellGo(me, me, HD_SPELL_BOSS_SLAM);
        }
        else
            m_stompTimer -= diff;

        if (m_spawnTimer <= diff)
        {
            m_spawnTimer = a.intervalMs;
            // Jeden kamen u kazdeho hrdiny (kousek vedle) a par nahodnych kolem bosse.
            for (Player* pHero : HeroesInRange())
            {
                float const angle = frand(0.0f, 2.0f * M_PI_F), off = frand(0.0f, 3.0f);
                DropRock(pHero->GetPositionX() + off * std::cos(angle), pHero->GetPositionY() + off * std::sin(angle),
                         pHero->GetPositionZ(), a);
            }
            for (uint32 i = 0; i < a.count; ++i)
            {
                float const angle = frand(0.0f, 2.0f * M_PI_F), off = frand(4.0f, HD_BOSS_ROCK_SPREAD);
                DropRock(me->GetPositionX() + off * std::cos(angle), me->GetPositionY() + off * std::sin(angle),
                         me->GetPositionZ(), a);
            }
        }
        else
            m_spawnTimer -= diff;
    }

    bool const landed = UpdateRocks(diff, a);
    if (m_phaseMs >= a.durationMs && landed)
        Finish();
}

bool HdBossMechanics::UpdateRocks(uint32 diff, HdBossAbility const& a)
{
    for (size_t i = 0; i < m_rocks.size();)
    {
        Rock& rock = m_rocks[i];
        rock.msLeft = rock.msLeft > diff ? rock.msLeft - diff : 0;
        if (rock.msLeft)
        {
            ++i;
            continue;
        }
        // Dopad: balvan nebo strelu a vybuch kresli klient (efekt B, G), tady jen zasah.
        for (Player* pHero : HeroesInRange())
            if (HdInTelegraph(rock.shape, pHero->GetPositionX(), pHero->GetPositionY()))
                HitHero(pHero, a, rock.spellId);
        HitUnits(rock.shape, a);
        m_rocks.erase(m_rocks.begin() + i);
    }
    return m_rocks.empty();
}

// ---- tvary od bosse a nebezpecna mista -----------------------------------------------

HdTelegraph HdBossMechanics::Shape(char shape, float angle, float length, float width, float arc) const
{
    Creature* me = Boss();
    HdTelegraph t;
    t.shape = shape;
    t.x = me->GetPositionX();
    t.y = me->GetPositionY();
    t.z = me->GetPositionZ();
    t.tx = t.x + length * std::cos(angle);
    t.ty = t.y + length * std::sin(angle);
    t.radius = length;
    t.width = width;
    t.arc = arc;
    return t;
}

void HdBossMechanics::AddHazard(float x, float y, float z, HdBossAbility const& a, bool mine)
{
    if (a.zoneRadius <= 0.0f || !a.zoneMs)
        return;
    Hazard h;
    h.shape.x = x;
    h.shape.y = y;
    h.shape.z = z;
    h.shape.radius = a.zoneRadius;
    h.shape.ms = a.zoneMs;
    h.shape.color = mine ? 'O' : 'R';
    h.shape.fx = mine ? 'N' : 'C';  // klient: mina na zemi, zmrzla zem (po dobu obrazce)
    h.msLeft = a.zoneMs;
    h.tick = 500;                   // louze: prvni tik chvili po vzniku
    h.mine = mine;
    for (size_t i = 0; i < m_abilities.size(); ++i)
        if (&m_abilities[i] == &a)
            h.ability = i;
    h.tgId = m_game->Telegraph(h.shape);
    m_hazards.push_back(h);
}

void HdBossMechanics::UpdateHazards(uint32 diff)
{
    if (m_hazards.empty())
        return;
    std::vector<Player*> const heroes = HeroesInRange();
    for (size_t i = 0; i < m_hazards.size();)
    {
        Hazard& h = m_hazards[i];
        HdBossAbility const& a = m_abilities[h.ability];
        if (h.msLeft <= diff)
        {
            m_game->ClearTelegraph(h.tgId);
            m_hazards.erase(m_hazards.begin() + i);
            continue;
        }
        h.msLeft -= diff;
        if (h.mine)
        {
            // Slapnuti hrdiny nebo jednotky: vybuch (radius) a mina pryc.
            bool stepped = false;
            for (Player* pHero : heroes)
                if (HdInTelegraph(h.shape, pHero->GetPositionX(), pHero->GetPositionY()))
                    stepped = true;
            if (!stepped)
                for (uint8 k = 0; k <= HD_ARENA_COUNT && !stepped; ++k)
                    if (HdArena* pArena = m_game->GetArena(k == HD_ARENA_COUNT ? uint8(HD_ARENA_BOSS) : k))
                        for (auto const& tower : pArena->GetTowers())
                            if (Creature* pUnit = Boss()->GetMap()->GetCreature(tower.first))
                                if (pUnit->IsAlive() && !HdUnitIsDown(pUnit)
                                    && HdInTelegraph(h.shape, pUnit->GetPositionX(), pUnit->GetPositionY(), pUnit->GetObjectSize()))
                                    stepped = true;
            if (!stepped)
            {
                ++i;
                continue;
            }
            HdTelegraph blast = h.shape;
            blast.radius = std::max(a.radius, h.shape.radius);
            blast.ms = 600;
            blast.color = 'R';
            blast.fx = 'X';     // klient: vybuch hned
            m_game->ClearTelegraph(h.tgId);
            m_game->Telegraph(blast);
            for (Player* pHero : heroes)
                if (HdInTelegraph(blast, pHero->GetPositionX(), pHero->GetPositionY()))
                    HitHero(pHero, a, HD_SPELL_BOSS_MINE);
            HitUnits(blast, a);
            m_hazards.erase(m_hazards.begin() + i);
            continue;
        }
        // Louze (zmrzla zem): kazdou sekundu hrdinum zone_damage_pct %, jednotkam polovinu unit_damage_pct.
        if (h.tick <= diff)
        {
            h.tick = IN_MILLISECONDS;
            for (Player* pHero : heroes)
                if (HdInTelegraph(h.shape, pHero->GetPositionX(), pHero->GetPositionY()))
                    HitHeroPct(pHero, 0, a.zoneDamagePct, HD_SPELL_BOSS_POOL);
            HitUnitsPct(h.shape, std::max<uint32>(1, a.unitDamagePct / 2));
        }
        else
            h.tick -= diff;
        ++i;
    }
}

void HdBossMechanics::PoolsAlong(HdTelegraph const& t, HdBossAbility const& a)
{
    if (!a.count)
        return;
    float const dir = std::atan2(t.ty - t.y, t.tx - t.x);
    for (uint32 i = 0; i < a.count; ++i)
    {
        // Rovnomerne po delce, napric nahodne (vysec se k okraji rozsiruje).
        float const along = t.radius * (float(i) + 0.5f) / float(a.count);
        float half = t.shape == HD_TG_LANE ? t.width * 0.5f
            : along * std::tan(t.arc * 0.5f * float(M_PI) / 180.0f);
        half = std::max(0.0f, half - a.zoneRadius * 0.5f);
        float const side = frand(-half, half);
        float const x = t.x + along * std::cos(dir) - side * std::sin(dir);
        float const y = t.y + along * std::sin(dir) + side * std::cos(dir);
        AddHazard(x, y, t.z, a, false);
    }
}

// ---- Fel Reaver ----------------------------------------------------------------

void HdBossMechanics::UpdateRockets(uint32 diff)
{
    HdBossAbility const& a = m_abilities[m_active];
    if (m_volleys < std::max<uint32>(1, a.count))
    {
        if (m_spawnTimer <= diff)
        {
            m_spawnTimer = a.intervalMs;
            ++m_volleys;
            // Strela na misto, kde hrdina prave stoji: kdo se hybe, uteka.
            for (Player* pHero : HeroesInRange())
                DropRock(pHero->GetPositionX(), pHero->GetPositionY(), pHero->GetPositionZ(), a, 'G', HD_SPELL_BOSS_ROCKET);
        }
        else
            m_spawnTimer -= diff;
    }
    if (UpdateRocks(diff, a) && m_volleys >= std::max<uint32>(1, a.count))
        Finish();
}

void HdBossMechanics::UpdateFlame(uint32 diff)
{
    Creature* me = Boss();
    HdBossAbility const& a = m_abilities[m_active];
    bool const burning = m_phaseMs >= a.warnMs;
    if (burning)
        m_angle += m_turn * a.speed * float(M_PI) / 180.0f * float(diff) / 1000.0f;
    // Obrazec znovu kazdych 150 ms (otaceni), zasah kazdych interval_ms.
    if (m_laneTimer <= diff)
    {
        m_laneTimer = 150;
        HdTelegraph cone = Shape(HD_TG_CONE, m_angle, a.radius, 0.0f, a.arc);
        cone.color = burning ? 'R' : 'O';
        cone.fx = burning ? 'E' : 0;    // klient: pekelne plameny ve vyseci
        if (!burning)
        {
            cone.fill = true;
            cone.ms = a.warnMs;
        }
        // Konec varovani: novy obrazec (jiny vzhled), stary pryc.
        if (burning && m_shape.color == 'O' && m_shapeId)
        {
            m_game->ClearTelegraph(m_shapeId);
            m_shapeId = 0;
        }
        m_shapeId = m_game->Telegraph(cone, m_shapeId);
        m_shape = cone;
        me->SetFacingTo(m_angle);
    }
    else
        m_laneTimer -= diff;
    if (!burning)
        return;
    if (m_tickTimer <= diff)
    {
        m_tickTimer = a.intervalMs;
        HitShape(m_shape, a, HD_SPELL_BOSS_FLAME);
    }
    else
        m_tickTimer -= diff;
    if (m_phaseMs >= a.warnMs + a.durationMs)
        Finish();
}

void HdBossMechanics::UpdateMines(uint32 /*diff*/)
{
    // Miny polozi Begin, zbytek UpdateHazards: boss chvili stoji (hod), pak dal.
    if (m_phaseMs >= 1000)
        Finish();
}

void HdBossMechanics::UpdateOverheat(uint32 /*diff*/)
{
    if (m_phaseMs >= m_abilities[m_active].durationMs)
        Finish();
}

// ---- Sindragosa -----------------------------------------------------------------

void HdBossMechanics::UpdateBreath(uint32 diff)
{
    Creature* me = Boss();
    HdBossAbility const& a = m_abilities[m_active];
    Player* pTarget = HdMapPlayer(me->GetMap(), m_target);
    if (m_phaseMs < a.warnMs)
    {
        // Vysec sleduje oznaceneho hrdinu (plni se), dech jde tam, kde je na konci.
        if (m_laneTimer <= diff)
        {
            m_laneTimer = 150;
            if (pTarget && pTarget->IsAlive())
                m_angle = me->GetAngle(pTarget);
            HdTelegraph cone = Shape(HD_TG_CONE, m_angle, a.radius, 0.0f, a.arc);
            cone.color = 'R';
            cone.fill = true;
            cone.ms = a.warnMs;
            cone.fx = 'I';  // klient: led po cele vyseci na konci plneni
            bool const first = !m_shapeId;
            m_shapeId = m_game->Telegraph(cone, m_shapeId);
            if (first)
                m_timedIds.push_back(m_shapeId);
            m_shape = cone;
            me->SetFacingTo(m_angle);
        }
        else
            m_laneTimer -= diff;
        return;
    }
    m_shapeId = 0;      // klient ho dohraje (led na konci plneni)
    if (pTarget)
        HdSendSpellGo(me, pTarget, HD_SPELL_BOSS_BREATH);
    HitShape(m_shape, a, HD_SPELL_BOSS_BREATH);
    PoolsAlong(m_shape, a);
    Finish();
}

void HdBossMechanics::UpdateDeep(uint32 /*diff*/)
{
    Creature* me = Boss();
    HdBossAbility const& a = m_abilities[m_active];
    if (m_phase == 0)
    {
        if (m_phaseMs < a.warnMs)
            return;
        // Pruh je plny: zasah a led, wyrm preleti na jeho konec.
        HitShape(m_shape, a, HD_SPELL_BOSS_DEEP);
        PoolsAlong(m_shape, a);
        m_savedSpeed = me->GetSpeedRate(MOVE_RUN);
        me->SetSpeed(MOVE_RUN, std::max(1.0f, a.speed / 7.0f));
        ++m_ai->m_moveId;
        HdMovePoint(me, m_ai->m_moveId, m_shape.tx, m_shape.ty, m_shape.z);
        m_phase = 1;
        m_phaseMs = 0;
        return;
    }
    bool const arrived = me->GetExactDist2d(m_shape.tx, m_shape.ty) <= 2.0f || (m_phaseMs > 300 && me->movespline->Finalized());
    if (arrived || m_phaseMs > 6000)
        Finish();
}
