/*
 * Hero Defense - nepritel jdouci k hradu (skript hd_enemy, popis v hd_enemy.h): trasa, hledani cile, boj,
 * vlastnosti nepratel (traits), smrt. Ucinky kouzel a jednotek na nepritele jsou v hd_enemy_effects.cpp,
 * poskozeni a vizualy mimo AI v hd_damage.cpp.
 */

#include "hd_compat.h"
#include "MoveSpline.h"
#include "hd_enemy.h"
#include "hd_items.h"
#include "hd_game.h"
#include "hd_hero_spells.h"
#include "hd_spellbook.h"
#include "hd_talent.h"
#include "hd_boss.h"
#include "hd_slots.h"
#include "hd_shaman.h"

using namespace HeroDefense;

// Rozestup na ceste: kazdy nepritel jde kousek stranou od stredu trasy (podle guid), at vlna neni
// had v jedne stope. Posun kolmo na smer trasy v bode, v poli mrizky (HD_CELL_SIZE) zustane.
HdPoint hd_enemyAI::PathPoint(size_t k) const
{
    HdPoint p = m_path[k];
    if (m_laneOffset == 0.0f || m_path.size() < 2)
        return p;
    HdPoint const& a = m_path[k > 0 ? k - 1 : k];
    HdPoint const& b = m_path[k + 1 < m_path.size() ? k + 1 : k];
    float dx = b.x - a.x, dy = b.y - a.y;
    float const len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f)
        return p;
    dx /= len;
    dy /= len;
    p.x += -dy * m_laneOffset;
    p.y += dx * m_laneOffset;
    return p;
}

hd_enemyAI::~hd_enemyAI() = default;

hd_enemyAI::hd_enemyAI(Creature* pCreature) : ScriptedAI(pCreature),
    m_arenaIndex(0), m_castleDamage(HD_ENEMY_DAMAGE), m_bounty(0), m_xp(0), m_arenaPoints(0), m_next(0), m_moveId(0), m_arrived(false), m_atCastle(false),
    m_watchdogTimer(500), m_baseSpeed(0.0f), m_appliedSlow(0), m_holdMs(0)
{
    me->SetRegeneratingHealth(false); // nepritel se sam neleci
    me->SetMaxHealth(HD_ENEMY_HEALTH);
    me->SetHealth(HD_ENEMY_HEALTH);
}

void hd_enemyAI::SetPath(ObjectGuid castleGuid, uint8 arenaIndex, std::vector<HdPoint> const& path, size_t arenaPoints, size_t start)
{
    m_castleGuid = castleGuid;
    m_arenaIndex = arenaIndex;
    m_path = path;
    // Rozestup na ceste (PathPoint): -HD_LANE_SPREAD az +HD_LANE_SPREAD podle guid, boss jde stredem.
    m_laneOffset = arenaIndex == HD_ARENA_BOSS ? 0.0f
        : (float(me->GetGUID().GetCounter() % 5) - 2.0f) * 0.5f * HD_LANE_SPREAD;
    m_arenaPoints = arenaPoints;
    m_next = std::min(start, m_path.empty() ? size_t(0) : m_path.size() - 1);
    m_arrived = false;
    m_atCastle = m_path.empty();
    if (!m_atCastle)
        MoveToNext();
}

void hd_enemyAI::MoveToNext()
{
    HdPoint const p = PathPoint(m_next);
    // Nove cislo se nastavi PRED volanim MovePoint: nahrazeni stareho pohybu
    // vyvola MovementInform se starym cislem a to chceme ignorovat.
    ++m_moveId;
    HdMovePoint(me, m_moveId, p.x, p.y, p.z);
}

void hd_enemyAI::MovementInform(uint32 type, uint32 id)
{
    if (type != POINT_MOTION_TYPE || id != m_moveId || m_atCastle || m_next >= m_path.size())
        return;

    HdPoint const p = PathPoint(m_next);
    if (me->GetExactDist2d(p.x, p.y) <= HD_ARRIVE_TOLERANCE)
        m_arrived = true; // dalsi pohyb zada az UpdateAI, ne uprostred zpracovani pohybu
}

// Nepritel dosel k hradu: prehraje vybuch, zemre a ubere hradu HP.
void hd_enemyAI::ExplodeAtCastle()
{
    m_atCastle = true;

    Creature* pCastle = me->GetMap()->GetCreature(m_castleGuid);
    HdGame* pGame = pCastle ? GetCastleGame(pCastle) : nullptr;

    HdSendSpellGo(me, me, SPELL_HD_EXPLOSION); // jen efekt, kouzlo se doopravdy nesesle
    Unit::Kill(me, me);                        // zabije sam sebe, hrac za to nedostane odmenu
    me->DespawnOrUnsummon(1500ms);             // mrtvolka zmizi chvili po vybuchu

    // Az po smrti: hra uz tohoto nepritele nema v seznamu, takze pripadny
    // konec hry (zruseni vlny) ho nebude znovu odstranovat. Prunik se zapocita pred
    // zasahem hradu, ktery muze hru ukoncit a zapsat vysledky.
    if (pGame)
    {
        // Kletba hrdiny (Curse of Weakness): ubere hradu mene. Boss (0 = znici hrad) ne.
        uint32 damage = m_castleDamage;
        if (damage)
            for (HdHeroSpellEffect const& e : HD_HERO_EFFECTS)
                if (e.kind == HD_HE_CASTLE && (me->HasAura(e.spell) || m_castleCurseMs))   // i z Twin curse
                    damage = std::max<uint32>(1, damage * (100 - std::min<uint32>(e.a, 100)) / 100);
        if (m_arenaIndex != HD_ARENA_BOSS && damage) // 0 = zatezovy test, bez hlasky o pruniku
            pGame->CreditLeak(m_arenaIndex, damage);
        pGame->CastleHit(damage);
    }
}

HdGame* hd_enemyAI::GetGame() const
{
    Creature* pCastle = me->GetMap()->GetCreature(m_castleGuid);
    return pCastle ? GetCastleGame(pCastle) : nullptr;
}

// ---- hledani cile a boj -------------------------------------------------------------------------

// Vsichni, na ktere nepritel smi utocit. Jednotky a jejich vojaci: pomocnici bosse vsech aren, ostatni
// jen sve areny. Hrdinove: pomocnici bosse vsichni, v arene jen jeji hrdina, ktery v ni je, na finalni
// ceste kazdy (backlog 37).
template <typename Visit>
void hd_enemyAI::EachFoe(Visit&& visit) const
{
    HdGame* pGame = GetGame();
    if (!pGame)
        return;

    bool const lane = m_arenaIndex == HD_ARENA_BOSS;   // pomocnici bosse
    bool const hunt = Hunting();
    HdArena* pOwnArena = lane ? nullptr : pGame->GetArena(m_arenaIndex);
    auto scan = [&](HdArena* pArena)
    {
        if (!pArena)
            return;
        for (auto const& tower : pArena->GetTowers())
        {
            Creature* pUnit = me->GetMap()->GetCreature(tower.first);
            if (pUnit && pUnit->IsAlive() && !HdUnitIsDown(pUnit))
                visit(pUnit);
        }
        for (ObjectGuid const& guid : pArena->GetMinions())
            if (Creature* pMinion = me->GetMap()->GetCreature(guid))
                if (pMinion->IsAlive())
                    visit(pMinion);
    };
    if (lane)
    {
        for (uint8 i = 0; i < HD_ARENA_COUNT; ++i)
            scan(pGame->GetArena(i));
        scan(pGame->GetArena(HD_ARENA_BOSS));   // vojaci vyvolani na lince bosse
    }
    else
        scan(pOwnArena);
    for (auto const& ref : me->GetMap()->GetPlayers())
    {
        Player* pPlayer = ref.GetSource();
        if (pPlayer && pPlayer->IsInWorld() && pPlayer->IsAlive() && !pPlayer->IsGameMaster()
            && pGame->CanEnemyAttackPlayer(m_arenaIndex, pPlayer, IsInArena())
            && (!hunt || HeroInArena(pOwnArena, pPlayer)))
            visit(pPlayer);
    }
}

std::vector<Unit*> hd_enemyAI::FoesAround(float x, float y, float radius) const
{
    std::vector<Unit*> foes;
    EachFoe([&](Unit* pUnit)
    {
        if (pUnit->GetExactDist2d(x, y) <= radius + pUnit->GetObjectSize())
            foes.push_back(pUnit);
    });
    return foes;
}

Unit* hd_enemyAI::FindTarget(float maxDist) const
{
    if (!GetGame())
        return nullptr;
    // Boss: jen hrdinove (backlog 70). Jeho pomocnici hledaji cil jako nepritel z vlny.
    if (IsBoss())
        return BossTarget(nullptr, maxDist);
    // V arene hleda nejblizsi cil v cele arene (jednotky a hrdinu, ktery v ni je), k hradu jde, az
    // kdyz v arene nikdo nezbyl. Mimo arenu (finalni cesta) jen do HD_ENEMY_AGGRO.
    bool const hunt = Hunting();
    Unit* pBest = nullptr;
    float best = hunt ? 100000.0f : HD_ENEMY_AGGRO;
    // Assassin: hrdina pred vsim (v arene kdekoli v ni, jinak do HD_ASSASSIN_AGGRO), jednotky az bez nej.
    bool const assassin = m_traits & HD_TRAIT_ASSASSIN;
    Unit* pHero = nullptr;
    float heroBest = hunt ? 100000.0f : HD_ASSASSIN_AGGRO;
    if (maxDist > 0.0f)
    {
        best = std::min(best, maxDist);
        heroBest = std::min(heroBest, maxDist);
    }
    EachFoe([&](Unit* pUnit)
    {
        float const d = me->GetDistance2d(pUnit);
        if (assassin && pUnit->IsPlayer() && d <= heroBest)
        {
            heroBest = d;
            pHero = pUnit;
        }
        if (d <= best)
        {
            pBest = pUnit;
            best = d;
        }
    });
    return pHero ? pHero : pBest;
}

// Boss (backlog 70): jde vzdy po nejblizsim zivem hrdinovi do HD_BOSS_AGGRO, jednotek si nevsima.
// Hrdinu v arene (plosina, rampa) necha byt: boss patri na plan u hradu a na svou cestu, do areny by
// sel skalou. Provokace hrdiny (m_bossTauntMs) ma pred vzdalenosti prednost. Soucasny cil pusti, az
// kdyz je jiny hrdina aspon o HD_BOSS_SWITCH bliz.
Unit* hd_enemyAI::BossTarget(Unit* pCurrent, float maxDist) const
{
    HdGame* pGame = GetGame();
    if (!pGame)
        return nullptr;
    float const range = maxDist > 0.0f ? std::min(HD_BOSS_AGGRO, maxDist) : HD_BOSS_AGGRO;
    auto fights = [&](Unit* pUnit)
    {
        Player* pPlayer = pUnit ? pUnit->ToPlayer() : nullptr;
        if (!pPlayer || !pPlayer->IsInWorld() || !pPlayer->IsAlive() || pPlayer->IsGameMaster()
            || !pGame->CanEnemyAttackPlayer(m_arenaIndex, pPlayer, false) || me->GetDistance2d(pPlayer) > range)
            return false;
        for (uint8 i = 0; i < HD_ARENA_COUNT; ++i)
            if (HeroInArena(pGame->GetArena(i), pPlayer))
                return false;
        return true;
    };
    if (m_bossTauntMs)
        if (Unit* pTank = HdMapUnit(me->GetMap(), m_bossTaunter))
            if (fights(pTank))
                return pTank;
    Unit* pBest = nullptr;
    float best = range;
    for (auto const& ref : me->GetMap()->GetPlayers())
    {
        Player* pPlayer = ref.GetSource();
        if (!fights(pPlayer))
            continue;
        float const d = me->GetDistance2d(pPlayer);
        if (d <= best)
        {
            best = d;
            pBest = pPlayer;
        }
    }
    if (pBest && pCurrent && pBest != pCurrent && fights(pCurrent)
        && me->GetDistance2d(pCurrent) - best < HD_BOSS_SWITCH)
        return pCurrent;
    return pBest;
}

bool hd_enemyAI::Hunting() const
{
    return m_arenaIndex != HD_ARENA_BOSS && IsInArena();
}

bool hd_enemyAI::HeroInArena(HdArena const* pArena, Unit const* pUnit)
{
    // Cela oblast areny, ne jen mrizka: hrdina, ktery z mrizky ustoupi na okraj plosiny nebo na
    // rampu, zustava cilem (driv ho nepratele pustili a on je bil dal, backlog 51).
    return pArena && pUnit && pArena->InArea(pUnit->GetPositionX(), pUnit->GetPositionY());
}

void hd_enemyAI::ResumePath()
{
    // Po boji dal k hradu od nejblizsiho bodu cesty pred sebou (honicka ho mohla odvest stranou
    // nebo za bod, ke kteremu sel).
    if (m_next >= m_path.size())
        return;
    size_t bestIndex = m_next;
    HdPoint const first = PathPoint(m_next);
    float best = me->GetExactDist2d(first.x, first.y);
    for (size_t k = m_next + 1; k < m_path.size(); ++k)
    {
        HdPoint const p = PathPoint(k);
        float const d = me->GetExactDist2d(p.x, p.y);
        if (d < best)
        {
            best = d;
            bestIndex = k;
        }
    }
    m_next = bestIndex;
    MoveToNext();
}

bool hd_enemyAI::UpdateFight(uint32 diff)
{
    m_swingTimer = m_swingTimer > diff ? m_swingTimer - diff : 0;
    bool const boss = IsBoss();
    // Strelec nema misto u cile: stoji, jakmile je cil na dostrel.
    bool const ranged = m_shotSpell != 0;
    float const reach = Reach();

    // V arene to nevzda (zadne voditko), jen kdyz cil padne nebo hrdina arenu opusti.
    bool const hunt = Hunting();
    HdGame* pGame = hunt ? GetGame() : nullptr;
    Unit* pTarget = m_fightTarget.IsEmpty() ? nullptr : HdMapUnit(me->GetMap(), m_fightTarget);
    if (boss)
    {
        // Boss (backlog 70): voditko nema, cil urcuje jen BossTarget (nejblizsi hrdina, provokace).
        // Ma byt na jinem hrdinovi nebo na nikom: stary cil pusti a dal jako po boji (noveho da FindTarget).
        if (pTarget && pTarget != BossTarget(pTarget))
            pTarget = nullptr;
    }
    else if (pTarget && (!pTarget->IsAlive() || !pTarget->IsInWorld()
        || (pTarget->IsCreature() && HdUnitIsDown(pTarget->ToCreature()))
        || (!hunt && me->GetExactDist2d(m_leashX, m_leashY) > HD_ENEMY_LEASH)
        || (hunt && pTarget->IsPlayer() && !HeroInArena(pGame ? pGame->GetArena(m_arenaIndex) : nullptr, pTarget))))
        pTarget = nullptr;

    // Provokace tanku drzi assassina jen chvili (HD_ASSASSIN_TAUNT_MS): driv ho tank odvedl od hrdiny
    // natrvalo, dokud nepadl (test 17. 11.: jeden assassin sel po hrdinovi, druhy bil jednotky).
    if (m_taunted && (m_traits & HD_TRAIT_ASSASSIN))
    {
        if (m_tauntLeft <= diff)
            m_taunted = false;
        else
            m_tauntLeft -= diff;
    }

    // Assassin bije jednotku (hrdina nebyl): jakmile je hrdina na dosah, jde za nim (provokace ne).
    if (pTarget && (m_traits & HD_TRAIT_ASSASSIN) && !pTarget->IsPlayer() && !m_taunted)
    {
        if (m_assassinTimer <= diff)
        {
            m_assassinTimer = 1000;
            if (Unit* pHero = FindTarget())
                if (pHero->IsPlayer())
                {
                    pTarget = nullptr;
                    m_fightTarget.Clear();
                }
        }
        else
            m_assassinTimer -= diff;
    }

    if (!pTarget)
    {
        bool const wasFighting = !m_fightTarget.IsEmpty();
        m_fightTarget.Clear();
        m_taunted = false;
        if (wasFighting && !hunt && !boss && me->GetExactDist2d(m_leashX, m_leashY) > HD_ENEMY_LEASH)
            m_scanTimer = 2000;     // honicku vzdal: chvili si nikoho nevsima, at se hned nevraci
        else if (wasFighting || m_scanTimer <= diff)    // po boji hned dalsi cil (v arene nejblizsi)
        {
            m_scanTimer = 250;
            pTarget = FindTarget();
        }
        else
            m_scanTimer -= diff;

        if (!pTarget)
        {
            if (m_chaseHero)
            {
                m_chaseHero = false;
                UpdateSpeed();
            }
            // Boj skoncil (cil padl, utekl nebo je moc daleko): dal po ceste k hradu.
            if (wasFighting && m_next < m_path.size())
            {
                m_chasing = false;
                ResumePath();
            }
            return false;
        }
        m_fightTarget = pTarget->GetGUID();
        m_leashX = me->GetPositionX();
        m_leashY = me->GetPositionY();
        m_chasing = false;
        m_chaseTimer = 0;
        // Vlastni misto u cile prideli HdClaimSlot (volne, nejbliz strane, odkud prisel).
        m_inSlot = false;
        if (!m_swingTimer)
            m_swingTimer = 400; // prvni rana kratce po dojiti k cili
    }

    // Za cilem na sve misto u nej (rozestupy), dokud neni na dosah rany a na svem miste. Boss
    // je jediny, jde primo.
    float const dist = FightDist(pTarget);
    // Honi hrdinu (ne boss): aspon o kousek rychleji nez on, at mu hrdina neutika do nekonecna.
    bool const chaseHero = !boss && pTarget->IsPlayer() && dist > reach;
    if (chaseHero != m_chaseHero)
    {
        m_chaseHero = chaseHero;
        UpdateSpeed();
    }
    // Misto u cile (hd_slots.h): obnovuje se pri kazdem premysleni, jinak by ho zabral jiny.
    HdPoint const slot = boss || ranged
        ? HdPoint(pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ())
        : HdClaimSlot(pTarget, me, reach, true);
    float const sx = slot.x;
    float const sy = slot.y;
    // Misto se pohnulo (cil se pohnul) od chvile, kdy na nem nepritel stanul: znovu na nej.
    if (!boss && m_inSlot && (sx - m_slotX) * (sx - m_slotX) + (sy - m_slotY) * (sy - m_slotY) > 1.5f * 1.5f)
        m_inSlot = false;
    // Na miste, nebo na dosah a dobehl, kam to slo (misto muze byt ve skale za okrajem areny).
    if (!boss && !m_inSlot && dist <= reach
        && (ranged || me->GetExactDist2d(sx, sy) <= HD_SLOT_ARRIVE || (m_chasing && me->movespline->Finalized())))
    {
        m_inSlot = true;
        m_slotX = sx;
        m_slotY = sy;
    }
    // Kdyz cil odejde z dosahu, misto se hleda znovu.
    if (dist > reach)
        m_inSlot = false;
    if (dist > reach || (!boss && !m_inSlot))
    {
        if (!m_chasing || m_chaseTimer <= diff)
        {
            m_chasing = true;
            m_chaseTimer = 300;
            ++m_moveId; // pohyb za cilem neni bod trasy (MovementInform ho ignoruje)
            if (boss)
                HdMovePoint(me, m_moveId, pTarget->GetPositionX(), pTarget->GetPositionY(), pTarget->GetPositionZ());
            else
                HdMovePoint(me, m_moveId, sx, sy, pTarget->GetPositionZ());
        }
        else
            m_chaseTimer -= diff;
        // Na dosah uz muze tlouct i cestou na sve misto.
        if (dist > reach)
            return true;
    }

    if (m_inSlot && (m_chasing || !me->movespline->Finalized()))
    {
        m_chasing = false;
        me->GetMotionMaster()->MoveIdle();
        me->StopMoving();
    }
    SwingAt(pTarget);
    return true;
}

void hd_enemyAI::SwingAt(Unit* pTarget)
{
    HdFaceTarget(me, pTarget);
    if (m_swingTimer)
        return;
    // Zpomaleni utoku (ledovy drak): delsi pauza mezi ranami.
    uint32 const atkSlow = std::min<uint32>(MaxTimed(m_attackSlows), 90);
    m_swingTimer = m_attackMs * 100 / (100 - atkSlow);
    // Kletba (Cursed Spirit): rana s pct % sanci mine.
    uint32 const curse = MaxTimed(m_curses);
    if (curse && urand(1, 100) <= curse)
    {
        HdSendAttackState(me, HITINFO_MISS, pTarget, SPELL_SCHOOL_MASK_NORMAL, 0, 0, 0, VICTIMSTATE_HIT, 0);
        return;
    }
    // Oslabeni (Demoralizing Shout, Curse of Weakness): mene poskozeni, aspon 1. Zurivost vic.
    uint32 damage = m_damage * (100 - GetWeakenPct()) / 100;
    if (m_enraged)
        damage = damage * (100 + HD_ENRAGE_DAMAGE_PCT) / 100;
    damage = std::max<uint32>(1, damage);
    if (m_shotSpell)
        Shoot(pTarget, damage);
    else
        HdDealMelee(me, pTarget, damage);
}

float hd_enemyAI::Reach() const
{
    if (IsBoss())
        return m_centerReach > 0.0f ? m_centerReach : HD_BOSS_REACH;

    return m_shotSpell ? HD_RANGED_REACH : HD_ENEMY_ENGAGE;
}

float hd_enemyAI::FightDist(Unit* pTarget) const
{
    // Mezi okraji se odecita combat reach obou. Velky boss ho ma par yardu, takze by bil daleko od tela;
    // s vlastnim dosahem (hd_boss) se proto meri od stredu ke stredu.
    return IsBoss() && m_centerReach > 0.0f ? me->GetExactDist2d(pTarget) : me->GetDistance2d(pTarget);
}

// Strelec: animace vystrelu a strela (kouzlo jen pro vizual), rana prijde, az doleti. Jako strelci
// hracu (hd_towerAI::Fire).
void hd_enemyAI::Shoot(Unit* pTarget, uint32 damage)
{
    // Predchozi strela jeste leti (pomala strela, rychly utok): dopadne hned, rana se neztrati.
    if (m_shotMs)
        LandShot();

    SpellInfo const* spell = sSpellMgr->GetSpellInfo(m_shotSpell);
    bool const magic = spell && GetFirstSchoolInMask(spell->GetSchoolMask()) != SPELL_SCHOOL_NORMAL;
    me->HandleEmoteCommand(magic ? EMOTE_ONESHOT_SPELL_CAST : EMOTE_ONESHOT_ATTACK_THROWN);
    HdSendSpellGo(me, pTarget, m_shotSpell);
    float const speed = spell ? spell->Speed : 0.0f;
    m_shotTarget = pTarget->GetGUID();
    m_shotDamage = damage;
    m_shotMs = speed > 0.0f ? uint32(me->GetDistance2d(pTarget) / speed * 1000.0f) : 0;
    if (!m_shotMs)
        LandShot();
}

void hd_enemyAI::LandShot()
{
    Unit* pTarget = HdMapUnit(me->GetMap(), m_shotTarget);
    m_shotTarget.Clear();
    m_shotMs = 0;
    if (pTarget && pTarget->IsAlive() && !(pTarget->IsCreature() && HdUnitIsDown(pTarget->ToCreature())))
        HdDealMelee(me, pTarget, m_shotDamage, m_shotSpell);
}

// V siti (Murlok, HD_AB_NET): z mista se nehne. Bije soucasny cil, kdyz je na dosah rany, jinak
// nejblizsi jednotku nebo hrdinu na dosah; kdyz na dosah nikdo neni, ceka. Cil boje (m_fightTarget)
// se nemeni: po siti jde dal za tim, za kym sel.
void hd_enemyAI::FightNetted(uint32 diff)
{
    m_swingTimer = m_swingTimer > diff ? m_swingTimer - diff : 0;
    float const reach = Reach();
    Unit* pTarget = m_fightTarget.IsEmpty() ? nullptr : HdMapUnit(me->GetMap(), m_fightTarget);
    if (pTarget && (!pTarget->IsAlive() || !pTarget->IsInWorld()
        || (pTarget->IsCreature() && HdUnitIsDown(pTarget->ToCreature()))
        || FightDist(pTarget) > reach))
        pTarget = nullptr;
    if (!pTarget)
    {
        if (m_scanTimer > diff)
        {
            m_scanTimer -= diff;
            return;
        }
        m_scanTimer = 250;
        pTarget = FindTarget(reach);
        if (!pTarget)
            return;
    }
    SwingAt(pTarget);
}

// ---- vlastnosti nepratel (traits) ---------------------------------------------------------------

void hd_enemyAI::InitTraits(uint32 traits, char role)
{
    m_traits = traits;
    m_role = role;
    m_waveSpeed = me->GetSpeedRate(MOVE_RUN);
    // Lecitel a stitonos zacnou chvili po vyvolani (az dojdou k ostatnim), ne vsichni naraz.
    m_traitTimer = urand(1500, 3000);
    // Oslabovac a schopnosti minibossu stejne: casovace bezi az v boji, kazdy zacina jinde.
    m_weakenTimer = urand(1000, 3000);
    m_stunTimer = urand(3000, 6000);
    m_blastTimer = urand(4000, 8000);
    HdGame* pGame = GetGame();
    m_shotSpell = 0;
    if (traits & HD_TRAIT_RANGED)
        m_shotSpell = pGame ? pGame->EnemyShot(me->GetEntry()) : uint32(HD_SPELL_ENEMY_SHOT);
    if (pGame)
        pGame->QueueRole(me->GetGUID(), role, (traits & HD_TRAIT_CHAMPION) != 0);
}

// Stit se neobnovuje, dokud drzi, a po jeho konci (vyprsel nebo ho hraci rozbili) dalsi az za
// HD_SHIELD_LOCKOUT_MS. Driv ho dva stitonosi stridave obnovovali, takze drzel skoro porad (test 17. 11.).
void hd_enemyAI::GiveShield(uint32 amount, uint32 ms)
{
    if (!me->IsAlive() || m_atCastle || m_shieldMs || m_shieldLockMs)
        return;
    m_shieldAbsorb = amount;
    m_shieldMs = ms;
    HdShowAura(me, HD_VISUAL_ENEMY_SHIELD, m_shieldMs);
}

void hd_enemyAI::EndShield()
{
    m_shieldMs = 0;
    m_shieldAbsorb = 0;
    m_shieldLockMs = HD_SHIELD_LOCKOUT_MS;
    me->RemoveAurasDueToSpell(HD_VISUAL_ENEMY_SHIELD);
}

void hd_enemyAI::UpdateTraits(uint32 diff)
{
    m_sinceHitMs += diff;
    if (m_shieldMs)
    {
        if (m_shieldMs <= diff)
            EndShield();
        else
            m_shieldMs -= diff;
    }
    else if (m_shieldLockMs)
        m_shieldLockMs = m_shieldLockMs > diff ? m_shieldLockMs - diff : 0;
    if (!m_traits)
        return;
    HdGame* pGame = GetGame();

    // Lecitel: kazdych HD_HEALER_INTERVAL_MS nejvic zranene nepratele kolem sebe (i sebe).
    // Stitonos: stit vsem kolem sebe (i sobe).
    if (m_traits & (HD_TRAIT_HEALER | HD_TRAIT_SHIELD))
    {
        if (m_traitTimer <= diff)
        {
            bool const healer = m_traits & HD_TRAIT_HEALER;
            m_traitTimer = healer ? HD_HEALER_INTERVAL_MS : HD_SHIELD_INTERVAL_MS;
            std::vector<Creature*> around = pGame ? pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(),
                me->GetPositionX(), me->GetPositionY(), healer ? HD_HEALER_RADIUS : HD_SHIELD_RADIUS) : std::vector<Creature*>();
            if (std::find(around.begin(), around.end(), me) == around.end())
                around.push_back(me);
            if (healer)
            {
                // Nejvic zranene (podil zivotu), plne zive ne.
                std::sort(around.begin(), around.end(), [](Creature* a, Creature* b)
                {
                    return uint64(a->GetHealth()) * b->GetMaxHealth() < uint64(b->GetHealth()) * a->GetMaxHealth();
                });
                uint32 healed = 0;
                for (Creature* pOther : around)
                {
                    if (healed >= HD_HEALER_TARGETS || !pOther->IsAlive() || pOther->GetHealth() >= pOther->GetMaxHealth())
                        break;
                    uint32 const amount = std::max<uint32>(1, pOther->GetMaxHealth() * HD_HEALER_PCT / 100);
                    HdSendSpellGo(me, pOther, HD_SPELL_ENEMY_HEAL);
                    HdDealHeal(me, pOther, amount, sSpellMgr->GetSpellInfo(HD_SPELL_ENEMY_HEAL));
                    ++healed;
                }
            }
            else
                for (Creature* pOther : around)
                    if (hd_enemyAI* pAI = pOther->IsAlive() ? dynamic_cast<hd_enemyAI*>(pOther->AI()) : nullptr)
                        if (!pAI->IsBoss())
                            pAI->GiveShield(pOther->GetMaxHealth() * HD_SHIELD_PCT / 100, HD_SHIELD_MS);
        }
        else
            m_traitTimer -= diff;
    }

    if (m_traits & (HD_TRAIT_WEAKEN | HD_TRAIT_STUN | HD_TRAIT_BLAST))
        UpdateCasts(diff);

    // Regenerace: po HD_REGEN_DELAY_MS bez zasahu kazdou sekundu HD_REGEN_PCT % zivotu.
    if ((m_traits & HD_TRAIT_REGEN) && m_sinceHitMs >= HD_REGEN_DELAY_MS && me->GetHealth() < me->GetMaxHealth())
    {
        if (m_regenTick <= diff)
        {
            m_regenTick = IN_MILLISECONDS;
            me->ModifyHealth(int32(std::max<uint32>(1, me->GetMaxHealth() * HD_REGEN_PCT / 100)));
            HdShowAura(me, HD_VISUAL_ENEMY_REGEN, 1500);
        }
        else
            m_regenTick -= diff;
    }
    else
        m_regenTick = 0;

    // Zurivost: pod HD_ENRAGE_HEALTH_PCT % zivotu rychlejsi a silnejsi (do smrti).
    if ((m_traits & HD_TRAIT_ENRAGE) && !m_enraged
        && uint64(me->GetHealth()) * 100 < uint64(me->GetMaxHealth()) * HD_ENRAGE_HEALTH_PCT)
    {
        m_enraged = true;
        HdShowAura(me, HD_VISUAL_ENEMY_ENRAGE, 600000);
        UpdateSpeed();
    }
}

// Oslabovac a plosne schopnosti minibosse (backlog 75). Casovace bezi jen v boji (ma cil): cestou
// arenou ani k hradu nic nesesila.
void hd_enemyAI::UpdateCasts(uint32 diff)
{
    HdGame* pGame = GetGame();
    if (!pGame)
        return;

    // Chystana schopnost dobehne, i kdyz cil mezitim padl: kruh uz hraci vidi.
    if (m_castTrait)
    {
        if (m_castMs > diff)
        {
            m_castMs -= diff;
            return;
        }
        uint32 const trait = m_castTrait;
        m_castTrait = 0;
        m_castId = 0;
        EliteCast(trait);
        return;
    }
    if (m_fightTarget.IsEmpty() || m_holdMs || IsFeared())
        return;

    // Oslabovac: jednotkam hracu kolem sebe mensi poskozeni (vyvolanym vojakum a hrdinovi ne).
    if (m_traits & HD_TRAIT_WEAKEN)
    {
        if (m_weakenTimer <= diff)
        {
            m_weakenTimer = HD_WEAKEN_INTERVAL_MS;
            std::vector<Creature*> hit;
            for (Unit* pFoe : FoesAround(me->GetPositionX(), me->GetPositionY(), HD_WEAKEN_RADIUS))
                if (Creature* pUnit = pFoe->ToCreature())
                    if (HdIsTower(pUnit->GetEntry()))
                    {
                        HdUnitWeaken(pUnit, HD_WEAKEN_PCT, HD_WEAKEN_MS);
                        hit.push_back(pUnit);
                    }
            if (!hit.empty())
            {
                me->HandleEmoteCommand(EMOTE_ONESHOT_SPELL_CAST);
                HdSendSpellGoArea(me, HD_SPELL_ENEMY_WEAKEN, hit);
                pGame->NoteEnemyCast(HD_TRAIT_WEAKEN, uint32(hit.size()), 0);
            }
        }
        else
            m_weakenTimer -= diff;
    }

    // Miniboss: omraceni a vybuch, kazde na svem casovaci, najednou jen jedno.
    uint32 start = 0;
    if (m_traits & HD_TRAIT_STUN)
    {
        m_stunTimer = m_stunTimer > diff ? m_stunTimer - diff : 0;
        if (!m_stunTimer)
            start = HD_TRAIT_STUN;
    }
    if (m_traits & HD_TRAIT_BLAST)
    {
        m_blastTimer = m_blastTimer > diff ? m_blastTimer - diff : 0;
        if (!m_blastTimer && !start)
            start = HD_TRAIT_BLAST;
    }
    if (!start)
        return;

    bool const stun = start == HD_TRAIT_STUN;
    float const radius = stun ? HD_ELITE_STUN_RADIUS : HD_ELITE_BLAST_RADIUS;
    // Bez cile v dosahu se ceka dal (casovac zustava na nule): strelba do prazdna nema smysl.
    if (FoesAround(me->GetPositionX(), me->GetPositionY(), radius).empty())
        return;

    (stun ? m_stunTimer : m_blastTimer) = stun ? HD_ELITE_STUN_COOLDOWN_MS : HD_ELITE_BLAST_COOLDOWN_MS;
    m_castTrait = start;
    m_castMs = HD_ELITE_CAST_WARN_MS;
    m_castX = me->GetPositionX();
    m_castY = me->GetPositionY();
    HdTelegraph circle;
    circle.x = m_castX;
    circle.y = m_castY;
    circle.z = me->GetPositionZ();
    circle.radius = radius;
    circle.ms = HD_ELITE_CAST_WARN_MS;
    circle.fill = true;
    circle.color = 'R';
    // Efekt klienta pri naplneni: omraceni uder do zeme, vybuch ohen (nemrtvi led).
    circle.fx = stun ? 'S' : me->GetCreatureType() == CREATURE_TYPE_UNDEAD ? 'I' : 'D';
    m_castId = pGame->Telegraph(circle);
}

// Kruh se naplnil: ucinek na jednotky hracu, jejich vojaky a hrdiny, kteri v nem stoji.
void hd_enemyAI::EliteCast(uint32 trait)
{
    bool const stun = trait == HD_TRAIT_STUN;
    HdSendSpellGo(me, me, HD_SPELL_BOSS_SLAM);
    uint32 const damage = std::max<uint32>(1, m_damage * HD_ELITE_BLAST_PCT / 100);
    uint32 units = 0, heroes = 0;   // kolik jich schopnost zasahla (do logu vlny)
    for (Unit* pFoe : FoesAround(m_castX, m_castY, stun ? HD_ELITE_STUN_RADIUS : HD_ELITE_BLAST_RADIUS))
    {
        if (!stun)
        {
            HdDealMelee(me, pFoe, damage);
            if (pFoe->IsPlayer())
                ++heroes;
            else
                ++units;

            continue;
        }
        // Po omraceni chvili imunita, i od jineho minibosse.
        if (!HdAuraTick(pFoe->GetGUID(), HD_TICK_ELITE_STUN, HD_ELITE_STUN_MS + HD_STUN_GRACE_MS))
            continue;

        if (Creature* pUnit = pFoe->ToCreature())
        {
            if (HdUnitStun(pUnit, HD_ELITE_STUN_MS))
                ++units;
        }
        else if (Aura* pAura = me->AddAura(HD_SPELL_BOSS_SLAM, pFoe))
        {
            // War Stomp omracuje 2 s, tady HD_ELITE_STUN_MS.
            pAura->SetMaxDuration(int32(HD_ELITE_STUN_MS));
            pAura->SetDuration(int32(HD_ELITE_STUN_MS));
            ++heroes;
        }
    }
    if (HdGame* pGame = GetGame())
        pGame->NoteEnemyCast(trait, units, heroes);
}

// ---- poskozeni, smrt a hlavni smycka ------------------------------------------------------------

void hd_enemyAI::DamageTaken(Unit* pDoneBy, uint32& damage, DamageEffectType, SpellSchoolMask)
{
    if (!pDoneBy || pDoneBy == me)
        return;
    if (HdGame* pGame = GetGame())
    {
        if (!pGame->CanDamage(m_arenaIndex, IsInArena(), pDoneBy))
        {
            damage = 0;
            return;
        }
        // Zranitelnost (Disease Totem, Dark Spirit Tower) a aura Enhancement Spire pro hrdinu.
        // + legendary itemy (oznaceni Hunter's Mark, zmrazeni Frost Novou).
        // + talent Brittle ice (nepritel ve Frost Trap).
        uint32 const pct = 100 + GetVulnPct() + pGame->DamageBonusPct(pDoneBy) + HdItems::VulnPct(me) + m_trapVulnPct;
        if (pct != 100)
            damage = uint32(uint64(damage) * pct / 100);
        // Jednotka oslabena nepritelem (HD_TRAIT_WEAKEN) dava mene, po vsech bonusech.
        if (uint32 const weak = HdUnitWeakenPct(pDoneBy))
            damage = uint32(uint64(damage) * (100 - std::min<uint32>(weak, 90)) / 100);
        // Stit od stitonose pohlti cast poskozeni (obou typu).
        if (m_shieldAbsorb && damage)
        {
            uint32 const absorbed = std::min(m_shieldAbsorb, damage);
            m_shieldAbsorb -= absorbed;
            damage -= absorbed;
            if (!m_shieldAbsorb)
                EndShield();
        }
        if (damage)
            m_sinceHitMs = 0;   // regenerace znovu az po chvili bez zasahu
        pGame->CreditDamage(pDoneBy, std::min(damage, me->GetHealth()));
        // Lifesteal z aury Undead Bishopa: utocnik (jednotka nebo hrdina) si vyleci cast poskozeni.
        if (uint32 const steal = damage ? HdLifestealPct(pDoneBy) : 0)
        {
            bool const down = pDoneBy->ToCreature() && HdUnitIsDown(pDoneBy->ToCreature());
            if (pDoneBy->IsAlive() && !down && pDoneBy->GetHealth() < pDoneBy->GetMaxHealth())
            {
                uint32 const heal = std::min(std::max<uint32>(1, std::min(damage, me->GetHealth()) * steal / 100),
                    pDoneBy->GetMaxHealth() - pDoneBy->GetHealth());
                pDoneBy->SetHealth(pDoneBy->GetHealth() + heal);
                HdSendHealLog(pDoneBy, pDoneBy, HD_SPELL_LIFESTEAL, heal);
            }
        }
        // Trinkety hrdiny pri zasahu (Upiri tesak, Mrazivy krystal; Amulet boure jen primy zasah schopnosti,
        // HdItems::OnSpellDamage).
        if (Player* pHero = pDoneBy->ToPlayer())
            HdItems::OnHeroHit(pHero, me, std::min(damage, me->GetHealth()), pGame);
        // Smrtelna rana: aury jeste jsou, po smrti uz ne (legendary: znacka a Corruption preskoci).
        if (damage >= me->GetHealth())
        {
            HdItems::DeathCarry(me, m_deathCarry);
            CollectMarkCarry();     // talent Inherited mark
            CollectDeathTalents();  // talenty Death's echo a Soul harvest
        }
    }
}

void hd_enemyAI::JustDied(Unit* pKiller)
{
    HdKeepDeathHeight(me);
    // Miniboss padl driv, nez se jeho varovny kruh naplnil: kruh pryc, ucinek nebude.
    if (m_castId)
        if (HdGame* pGame = GetGame())
            pGame->ClearTelegraph(m_castId);
    // Vybuch u hradu (zabije sam sebe) se nepocita.
    if (pKiller && pKiller != me)
    {
        if (HdGame* pGame = GetGame())
        {
            // Nepritel, ktery uz opustil arenu (finalni cesta u hradu): goldy dostane hrac areny, ze
            // ktere utekl, zabijak jen XP, a nepadne z nej predmet (CreditKill, backlog 67 a 71).
            bool const leaking = m_arenaIndex != HD_ARENA_BOSS && !IsInArena();
            pGame->CreditKill(pKiller, me, m_bounty, m_xp, leaking ? m_arenaIndex : uint8(HD_ARENA_NONE));
            // Rozpad: mensi nepratele na jeho miste, jdou dal po jeho ceste.
            if ((m_traits & HD_TRAIT_SPLIT) && !(m_traits & HD_TRAIT_CHILD) && !m_atCastle)
                if (HdArena* pArena = pGame->GetArena(m_arenaIndex))
                    pArena->SpawnSplit(me);
            // Legendary itemy: Hunter's Mark a Corruption preskoci na nepratele kolem.
            if (!m_deathCarry.empty())
                HdItems::Carry(me, m_deathCarry, pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(), me->GetPositionX(), me->GetPositionY(), 20.0f));
            // Talent Inherited mark: Hunter's Mark preskoci se zbytkem trvani.
            if (!m_markCarry.empty())
                CarryMarks(pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(), me->GetPositionX(), me->GetPositionY(), HD_TALENT_MARK_JUMP_YD));
            // Talenty Warlocka: vybuch Corruption a leceni jednotek.
            if (!m_deathEcho.empty() || !m_soulHarvest.empty())
                DeathTalents();
            // Talenty Warriora za vlastni zabiti (Blood craze, Rampage).
            if (Player* pHero = pKiller->ToPlayer())
                HdTalents::OnHeroKill(pHero);
            // Prsten zhaveho jadra (Shaman): zbytek zapaleni Fiery Weapon preskoci na nepratele okolo.
            for (Dot const& dot : m_dots)
                if (dot.spell == HD_SPELL_FIERY_WEAPON && dot.ticksLeft && dot.perTick)
                    if (Player* pShaman = HdMapPlayer(me->GetMap(), dot.source))
                        if (HdItems::HasLegendary(pShaman, HD_LG_CORE))
                        {
                            uint32 jumps = 0;
                            for (Creature* pOther : pGame->EnemiesAroundEnemy(m_arenaIndex, IsInArena(), me->GetPositionX(), me->GetPositionY(), HD_LG_CORE_JUMP_YD))
                            {
                                if (pOther == me || !pOther->IsAlive())
                                    continue;
                                if (hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pOther->AI()))
                                    pAI->ApplyDot(pShaman, dot.spell, dot.perTick * dot.ticksLeft, dot.ticksLeft * IN_MILLISECONDS, nullptr, true);
                                if (++jumps >= HD_LG_CORE_JUMPS)
                                    break;
                            }
                        }
        }
        VenomBurst();
    }
    if (m_mechanics)
        m_mechanics->Stop();
    m_dots.clear();
    m_deathCarry.clear();
    m_markCarry.clear();
    m_deathEcho.clear();
    m_soulHarvest.clear();
}

void hd_enemyAI::UpdateAI(uint32 const uiDiff)
{
    if (!me->IsAlive() || m_path.empty())
        return;
    // Pauza (HdGame::SetPaused zastavil pohyb): nic, po pauze pohyb obnovi pojistka a boj.
    if (HdGamePaused(me))
        return;

    if (m_atCastle)
        return;

    // Past hrdiny (Frost Trap): aura z pasti jen ukazuje ikonu, zpomaleni je nase (rychlost z vlny).
    if (m_trapTimer <= uiDiff)
    {
        m_trapTimer = 250;
        bool inTrap = false;
        for (HdHeroSpellEffect const& e : HD_HERO_EFFECTS)
            if (e.kind == HD_HE_TRAP_SLOW && me->HasAura(e.spell))
            {
                ApplySlow(e.a, 1000, 0);
                inTrap = true;
            }
        // Talenty Huntera ve Frost Trap (Brittle ice, Entrapment).
        if (inTrap)
            UpdateTrapTalents(!m_inTrap);
        else
            m_trapVulnPct = 0;
        m_inTrap = inTrap;
        // Talenty Warlocka na proklete nepratele (Exhaustion, Weakened resolve).
        UpdateCurseTalents();
    }
    else
        m_trapTimer -= uiDiff;

    UpdateEffects(uiDiff);
    UpdateTraits(uiDiff);
    if (!me->IsAlive())
        return;
    // Strela strelce v letu.
    if (m_shotMs)
    {
        if (m_shotMs <= uiDiff)
            LandShot();
        else
            m_shotMs -= uiDiff;
    }
    ReportAuraTimes(uiDiff);
    // Provokace bosse hrdinou (backlog 70) bezi i behem jeho mechanik.
    m_bossTauntMs = m_bossTauntMs > uiDiff ? m_bossTauntMs - uiDiff : 0;
    // Boss: probihajici mechanika (charge, slam, kameny), behem ni nejde ani nebije.
    if (m_mechanics && me->IsAlive() && !m_atCastle && m_mechanics->Update(uiDiff))
        return;
    if (!me->IsAlive() || m_atCastle || m_holdMs)
        return;

    // Zmrazeni a omraceni z kouzla WoW (Frost Nova hrdiny): pohyb ridi skript, ktery by ho jinak
    // hned poslal dal (aura sama pohyb nezastavi). Stoji a nebije, dokud aura trva.
    if (me->HasAuraType(SPELL_AURA_MOD_ROOT) || me->HasAuraType(SPELL_AURA_MOD_STUN))
    {
        if (!me->movespline->Finalized())
        {
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
        }
        m_chasing = false;
        m_auraRooted = true;
        return;
    }
    if (m_auraRooted)
    {
        // Rozmrzl: dal za cilem, nebo po ceste k hradu.
        m_auraRooted = false;
        m_chaseTimer = 0;
        if (m_fightTarget.IsEmpty() && m_next < m_path.size())
            ResumePath();
    }

    // Sit (Murlok): z mista se nehne, ale bije toho, kdo je na dosah rany; jinak ceka.
    if (m_netMs)
    {
        if (!me->movespline->Finalized())
        {
            me->GetMotionMaster()->MoveIdle();
            me->StopMoving();
        }
        m_chasing = false;
        if (m_damage)
            FightNetted(uiDiff);
        return;
    }

    // Strach (talent Terror): utika zpet po ceste, nebojuje.
    if (m_fearMs)
    {
        UpdateFear(uiDiff);
        return;
    }

    // Jednotka nebo hrdina v dosahu aggra: jde na nej a bije ho, jinak dal k hradu (HERO_DEFENSE_UNITS.md).
    if (m_damage && UpdateFight(uiDiff))
        return;

    if (m_arrived)
    {
        m_arrived = false;
        ++m_next;
        // Dosel na vychod areny a jde do oblasti hradu: hrac te areny prisel o truhlu za vlnu.
        if (m_next == m_arenaPoints && m_arenaIndex != HD_ARENA_BOSS)
            if (HdGame* pGame = GetGame())
                pGame->OnArenaBreached(m_arenaIndex);
        if (m_next >= m_path.size())
        {
            ExplodeAtCastle();
            return;
        }
        MoveToNext();
        return;
    }

    // Pojistka: kdyz jednotka stoji (napr. po omraceni nebo zpomaleni), posli ji znovu.
    if (m_watchdogTimer <= uiDiff)
    {
        m_watchdogTimer = 500;
        if (me->movespline->Finalized() && !me->HasUnitState(UNIT_STATE_NOT_MOVE))
        {
            HdPoint const p = PathPoint(m_next);
            if (me->GetExactDist2d(p.x, p.y) <= HD_ARRIVE_TOLERANCE)
                m_arrived = true;
            else
                MoveToNext();
        }
    }
    else
        m_watchdogTimer -= uiDiff;
}

CreatureAI* GetAI_hd_enemy(Creature* pCreature)
{
    return new hd_enemyAI(pCreature);
}
