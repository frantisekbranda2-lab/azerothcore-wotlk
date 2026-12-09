/*
 * Hero Defense - vez postavena hracem (skript hd_tower) a jednotky, ktere vez vyvolava
 * (skript hd_minion: vojaci z Barracks, Kodo, Enti).
 *
 * Vez vznika kouzlem hrace (hero_defense_towers.sql): server ji vyvola na misto, kam hrac
 * klikl. Pri prvnim tiku si vez najde hrad, necha se hrou postavit na pole mrizky (presune se
 * do jeho stredu a pole zablokuje), nebo zmizi a hrac dostane duvod.
 *
 * Vez cte svou variantu z tabulek hd_tower a hd_tower_ability kazdy tik (HdGame::GetTowerStats),
 * takze vylepseni (UpdateEntry, HdGame::UpgradeTower) plati hned. Mechaniky a sloupce jsou
 * popsane v HERO_DEFENSE_TOWERS.md:
 *  - utok: na nejblizsi nepratele v arene v dosahu (targets najednou), strela je jen vizual
 *    kouzla klienta, poskozeni prijde po doletu. Splash, preskoky (chain), kriticke zasahy,
 *    utok zblizka.
 *  - ucinky zasahu: poskozeni v case, zpomaleni, zranitelnost (hd_enemyAI).
 *  - schopnosti: aury, plochy (zone), sudy TNT, korinky, nova, paprsek, Starfall, kuzel,
 *    Bloodlust a vyvolavani jednotek.
 * Pravidla aren (vez jen ve sve arene) hlida nepritel sam (hd_enemyAI::DamageTaken), poskozeni
 * jde vzdy pres HdDealDamage.
 *
 * Soubory jednotek (tridy jsou v hd_tower_internal.h):
 *  - hd_tower.cpp          zivot jednotky: postaveni, pohyb, pad a navrat, hlavni smycka (UpdateAI)
 *  - hd_tower_attack.cpp   utok: strela, dopad, splash a preskoky, paprsek, plochy na zemi, sudy
 *  - hd_tower_ability.cpp  schopnosti, leceni, provokace a aury jednotek
 *  - hd_minion.cpp         jednotky vyvolane jednotkou (hd_minion)
 */

#include "hd_compat.h"
#include "MoveSpline.h"
#include "hd_game.h"
#include "hd_enemy.h"
#include "hd_slots.h"
#include "hd_tower_internal.h"

using namespace HeroDefense;

// Pomocne funkce jednotek (deklarace v hd_tower_internal.h).
namespace HeroDefense
{
    hd_enemyAI* EnemyAI(Creature* pEnemy)
    {
        return pEnemy && pEnemy->IsAlive() ? dynamic_cast<hd_enemyAI*>(pEnemy->AI()) : nullptr;
    }

    uint32 HdRoll(uint32 min, uint32 max)
    {
        return max > min ? urand(min, max) : min;
    }

    // Vizual kouzla do mista (plocha, sud, hurikan). Jako Unit::SendSpellGo, jen s cilem na zem.
    void SpellGoAt(Unit* pCaster, float x, float y, float z, uint32 spellId)
    {
        HdSendSpellGoAt(pCaster, x, y, z, spellId);     // paket sklada hd_compat.cpp
    }

    // Plosne kouzlo (Arcane Explosion, Frost Nova): jedno SMSG_SPELL_GO s cilem na sesilateli a
    // vsemi zasazenymi, jako skutecne seslani. Klient prehraje cast kit na sesilateli a dopad
    // na kazdem zasazenem.
    void SpellGoArea(Unit* pCaster, uint32 spellId, std::vector<Creature*> const& hits)
    {
        HdSendSpellGoArea(pCaster, spellId, hits);      // paket sklada hd_compat.cpp
    }

    float AngleDiff(float a, float b)
    {
        float d = std::fmod(a - b, 2.0f * float(M_PI));
        if (d > float(M_PI))
            d -= 2.0f * float(M_PI);
        else if (d < -float(M_PI))
            d += 2.0f * float(M_PI);
        return std::fabs(d);
    }
}

HdGame* hd_towerAI::GetGame() const
{
    Creature* pCastle = m_castleGuid.IsEmpty() ? nullptr : me->GetMap()->GetCreature(m_castleGuid);
    return pCastle ? GetCastleGame(pCastle) : nullptr;
}

Player* hd_towerAI::GetBuilder() const
{
    if (!me->IsSummon())
        return nullptr;
    return HdMapPlayer(me->GetMap(), me->ToTempSummon()->GetSummonerGUID());
}

HdTowerStats const* hd_towerAI::CurrentStats() const
{
    HdGame* pGame = GetGame();
    return pGame ? pGame->GetUnitStats(me) : nullptr;
}

void hd_towerAI::Place()
{
    m_placed = true;

    Creature* pCastle = GetClosestCreatureWithEntry(me, NPC_HD_CASTLE, 400.0f);
    HdGame* pGame = pCastle ? GetCastleGame(pCastle) : nullptr;
    // Vez postavena primo arenou (zatezovy test): uz stoji na svem poli.
    uint8 const placedArena = pGame ? pGame->GetTowerArena(me->GetGUID()) : uint8(HD_ARENA_NONE);
    if (placedArena != HD_ARENA_NONE)
    {
        m_castleGuid = pCastle->GetGUID();
        m_arena = placedArena;
        HdSetTowerHealth(me);
        HdApplyUnitEquipment(me, me->GetEntry());
        return;
    }
    char const* reason = pGame ? pGame->PlaceTower(me, GetBuilder()) : "Veze se stavi jen v arenach u hradu.";
    if (!reason)
    {
        m_castleGuid = pCastle->GetGUID();
        m_arena = pGame->GetTowerArena(me->GetGUID());
        // Stavitel jako tvurce: klient kresli poskozeni veze jako od mazlicka (plovouci cisla).
        if (Player* pBuilder = GetBuilder())
            me->SetCreatorGUID(pBuilder->GetGUID());
        HdSetTowerHealth(me);
        HdApplyUnitEquipment(me, me->GetEntry());
        HdLogInfo("HeroDefense: jednotka %u postavena v arene %u.", me->GetEntry(), uint32(m_arena));
        return;
    }

    HdLogInfo("HeroDefense: stavba jednotky %u odmitnuta: %s", me->GetEntry(), reason);
    if (Player* pBuilder = GetBuilder())
        HdNotice(pBuilder, reason, 'X');
    me->DespawnOrUnsummon();
}

void hd_towerAI::JustDied(Unit*)
{
    HdKeepDeathHeight(me);
    if (HdGame* pGame = GetGame())
        pGame->OnTowerGone(me);
    CleanupBarrels();
}

void hd_towerAI::ApplyHealth(HdTowerStats const& stats, bool full)
{
    uint32 const max = std::max<uint32>(1, stats.health);
    uint32 health = max;
    if (!full && me->GetMaxHealth())
        health = std::max<uint32>(1, uint32(uint64(max) * me->GetHealth() / me->GetMaxHealth()));
    me->SetMaxHealth(max);
    me->SetHealth(m_down ? 1 : health);
}

void hd_towerAI::SetHome(HdArena& arena)
{
    HdCell cell;
    if (!arena.GetTowerCell(me->GetGUID(), cell))
        cell = arena.WorldToCell(me->GetPositionX(), me->GetPositionY());
    HdPoint const p = arena.CellToWorld(cell);
    m_homeX = p.x;
    m_homeY = p.y;
    m_homeZ = p.z;
    m_homeO = arena.GetDirection();
    m_homeCol = cell.col;
    m_homeSet = true;
}

void hd_towerAI::StopHere()
{
    m_hasGoal = false;
    me->GetMotionMaster()->MoveIdle();
    me->StopMoving();
}

void hd_towerAI::GoTo(float x, float y, float z)
{
    // Stejny cil, a jeste bezi: nic noveho.
    if (m_hasGoal && std::fabs(x - m_goalX) < 1.5f && std::fabs(y - m_goalY) < 1.5f && !me->movespline->Finalized())
        return;
    m_hasGoal = true;
    m_goalX = x;
    m_goalY = y;
    HdMovePoint(me, 1, x, y, z);
}

void hd_towerAI::ClearCombat()
{
    m_pending.clear();
    m_beams.clear();
    m_attackTimer = 0;
}

void hd_towerAI::GoDown()
{
    m_down = true;
    StopHere();
    ClearCombat();
    me->SetHealth(1);
    me->SetStandState(UNIT_STAND_STATE_DEAD);
    // Talent Reincarnation (Shaman): prvni jednotka, ktera ve vlne padne u totemu, vstane.
    HdShamanUnitDown(me);
    // Enrage s padem konci, i jeho vizual (Bloodlust od totemu bezi dal). Omraceni a oslabeni od
    // nepratel take.
    m_enrageMs = 0;
    m_stunMs = 0;
    m_weakMs = 0;
    if (!m_hasteMs)
        me->RemoveAurasDueToSpell(HD_VISUAL_HASTE);
    HdTowerStats const* stats = CurrentStats();
    HdGame* pGame = GetGame();
    HdArena* pArena = pGame ? pGame->GetArena(m_arena) : nullptr;
    if (!stats || !pArena)
        return;
    // Flesh explosion (abominace): pri padu poskozeni nepratelum kolem.
    if (stats->explodeDamageMax && stats->explodeRadius > 0.0f)
    {
        HdSendSpellGo(me, me, HD_SPELL_UNIT_EXPLODE);
        for (Creature* pEnemy : AoeTargets(pArena->EnemiesInRange(me->GetPositionX(), me->GetPositionY(), stats->explodeRadius)))
            HdDealDamage(me, pEnemy, HdRoll(stats->explodeDamageMin, stats->explodeDamageMax), HD_SPELL_UNIT_EXPLODE);
    }
    // Skeletal resurrection: jednou za vlnu po reviveMs vstane s plnymi zivoty.
    if (stats->reviveMs && !m_revived && pGame->IsFighting())
    {
        m_revived = true;
        m_reviveTimer = stats->reviveMs;
    }
}

void hd_towerAI::Revive(uint32 pct)
{
    if (!m_down)
        return;
    m_down = false;
    m_reviveTimer = 0;
    m_hasGoal = false;
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->SetHealth(std::max<uint32>(1, uint32(uint64(me->GetMaxHealth()) * std::min<uint32>(pct, 100) / 100)));
    HdSendSpellGo(me, me, HD_SPELL_UNIT_REVIVE);
}

void hd_towerAI::TeleportUnit(float x, float y, float z, float o)
{
    me->NearTeleportTo(x, y, z, o);
    me->StopMoving();
}

void hd_towerAI::ResetToHome()
{
    m_down = false;
    m_revived = false;
    m_reviveTimer = 0;
    m_enrageMs = 0;
    m_weakMs = 0;
    m_stunMs = 0;
    if (!m_hasteMs)
        me->RemoveAurasDueToSpell(HD_VISUAL_HASTE);
    StopHere();
    ClearCombat();
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->SetHealth(me->GetMaxHealth());
    if (m_homeSet)
        TeleportUnit(m_homeX, m_homeY, m_homeZ, m_homeO);
}

void hd_towerAI::SendTo(float x, float y, float z, float o, float left)
{
    m_down = false;
    m_revived = false;
    m_reviveTimer = 0;
    StopHere();
    ClearCombat();
    me->SetStandState(UNIT_STAND_STATE_STAND);
    me->SetHealth(me->GetMaxHealth());
    m_bossLeft = left;
    TeleportUnit(x, y, z, o);
}

void hd_towerAI::DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask)
{
    if (m_down)
    {
        damage = 0;
        return;
    }
    // Brneni (varianta + aura Strazce haje): o % mene poskozeni (aspon 1), nejvys 90 %.
    uint32 const armor = std::min<uint32>(90, m_armorPct + (m_buffArmorMs ? m_buffArmorPct : 0));
    if (armor && damage)
        damage = std::max<uint32>(1, uint32(uint64(damage) * (100 - armor) / 100));
    if (damage >= me->GetHealth())
    {
        damage = 0;
        GoDown();
    }
}

float hd_towerAI::EngageDistance(HdTowerStats const& stats)
{
    if (stats.tank)
        return 3.0f;    // tank jde do prvni linie, i kdyz strili nebo neutoci
    if (!stats.targets)
        return HD_UNIT_SUPPORT_DIST;
    if (stats.melee)
        return std::min(std::max(stats.range, 2.5f), 3.0f);
    return std::max(3.0f, stats.range - 2.0f);
}

void hd_towerAI::UpdateMovement(HdTowerStats const& stats, HdArena& fight, bool boss, uint32 diff)
{
    if (m_moveTimer > diff)
    {
        m_moveTimer -= diff;
        return;
    }
    m_moveTimer = HD_UNIT_THINK_MS;

    float const engage = EngageDistance(stats);
    float const x = me->GetPositionX(), y = me->GetPositionY();
    // V boss kole jdou za bossem kamkoli (charge ho odnese daleko od formace).
    std::vector<Creature*> const nearby = fight.EnemiesInRange(x, y,
        boss ? HD_UNIT_BOSS_AGGRO : std::max(HD_UNIT_AGGRO, engage + 4.0f));
    if (!nearby.empty())
    {
        Creature* pTarget = nearby.front();
        float const d = me->GetDistance2d(pTarget);
        // Vlastni misto u cile (hd_slots.h): volne, nejbliz strane, odkud jednotka jde, at se na
        // jednom nepriteli neslepi. Zblizka kruhy v dosahu rany, strelci na hranici dosahu.
        bool const closeIn = stats.melee || stats.tank;
        HdPoint const slot = HdClaimSlot(pTarget, me, engage, closeIn);
        float const toSlot = me->GetExactDist2d(slot.x, slot.y);
        // Bojuje: na dosah a na svem miste, nebo stoji (dobehla, kam to slo). Strelec na dosah stoji
        // a strili hned: misto na hranici dosahu se posouva s nepritelem, ktery jde na nej, a jednotka
        // by pred nim couvala (rovne, i skrz zed areny).
        if (d <= engage && (!closeIn || toSlot <= HD_SLOT_ARRIVE + 0.5f || !m_hasGoal || me->movespline->Finalized()))
        {
            if (m_hasGoal || !me->movespline->Finalized())
                StopHere();
            HdFaceTarget(me, pTarget);
            return;
        }
        GoTo(slot.x, slot.y, pTarget->GetPositionZ());
        return;
    }

    HdPoint const goal = boss ? fight.LocalToWorld(HD_BOSS_START_DIST - HD_UNIT_BOSS_STOP, m_bossLeft)
                              : fight.CellToWorld(HdCell(m_homeCol, HD_ROWS - 1));
    if (me->GetExactDist2d(goal.x, goal.y) > 2.0f)
        GoTo(goal.x, goal.y, goal.z);
    else if (m_hasGoal)
        StopHere();
}

void hd_towerAI::OnEntryChanged(uint32 variant)
{
    m_entry = variant;
    m_abilityTimer = 0;
    m_pulseTimer = 0;
    m_shots = 0;
    m_overStacks = 0;
    m_overMs = 0;
    m_beams.clear();
}

void hd_towerAI::UpdateAI(uint32 const uiDiff)
{
    if (!m_placed)
    {
        Place();
        return;
    }
    if (HdGamePaused(me))     // pauza: vez a jednotka stoji a nebojuje
        return;

    HdGame* pGame = GetGame();
    HdArena* pHome = pGame ? pGame->GetArena(m_arena) : nullptr;
    uint32 const variant = pGame ? pGame->GetTowerVariant(me) : 0;
    HdTowerStats const* stats = pGame ? pGame->GetUnitStats(me) : nullptr;
    uint32 const rank = pGame ? pGame->GetTowerRank(me->GetGUID()) : 0;
    if (pGame)
    {
        m_dotRolling = pGame->Config().unitDotRolling;
        m_aoeCap = pGame->Config().unitAoeMaxTargets;
    }
    if (!pHome || !stats)
        return;
    if (!m_homeSet)
        SetHome(*pHome);
    if (m_entry != variant)
    {
        bool const built = m_entry == 0;
        OnEntryChanged(variant);
        m_rank = rank;
        ApplyHealth(*stats, built);
        m_armorPct = stats->armorPct;
        // Rychlost pohybu varianty (sablona ma beh 1.14286 = normalni postava).
        me->SetSpeed(MOVE_RUN, 1.14286f * float(stats->speedPct) / 100.0f);
    }
    if (m_rank != rank)
    {
        // Nova hodnost: jen zivoty (stav schopnosti zustava, varianta se nemenila).
        m_rank = rank;
        ApplyHealth(*stats, false);
    }
    if (m_down)
    {
        // Skeletal resurrection: vstane po case (jen ve vlne; konec kola vstava vsechny).
        if (m_reviveTimer)
        {
            if (!pGame->IsFighting())
                m_reviveTimer = 0;
            else if (m_reviveTimer <= uiDiff)
                Revive(100);
            else
                m_reviveTimer -= uiDiff;
        }
        return;
    }
    m_enrageMs = m_enrageMs > uiDiff ? m_enrageMs - uiDiff : 0;
    m_enrageIcdMs = m_enrageIcdMs > uiDiff ? m_enrageIcdMs - uiDiff : 0;
    // Mimo boj (stavebni faze, lobby): stojici jednotka ma plne zivoty. ResetToHome na konci kola je
    // nastavi, ale zivym jednotkam to ve hre nezustavalo (17. 11.: obnovily se jen padle).
    if (!pGame->IsFighting() && me->GetHealth() < me->GetMaxHealth())
        me->SetHealth(me->GetMaxHealth());

    // Boss jen s hrdiny (changelog 62): jednotky i v boss kole zustavaji a bojuji jen ve sve arene.
    // Drive bojovaly na lince bosse, takze se v boss kole rozbehly z aren za nim (test 17. 11.).
    bool const boss = false;
    HdArena* pArena = pHome;
    if (!pArena)
        return;

    if (m_hasteMs)
    {
        if (m_hasteMs <= uiDiff)
        {
            m_hasteMs = 0;
            m_hastePct = 0;
        }
        else
            m_hasteMs -= uiDiff;
    }
    m_buffDamageMs = m_buffDamageMs > uiDiff ? m_buffDamageMs - uiDiff : 0;
    m_buffArmorMs = m_buffArmorMs > uiDiff ? m_buffArmorMs - uiDiff : 0;
    for (uint32& ms : m_shamanMs)
        ms = ms > uiDiff ? ms - uiDiff : 0;
    m_shamanDamageMs = m_shamanDamageMs > uiDiff ? m_shamanDamageMs - uiDiff : 0;
    m_weakMs = m_weakMs > uiDiff ? m_weakMs - uiDiff : 0;

    // Strely v letu.
    for (size_t i = 0; i < m_pending.size();)
    {
        m_pending[i].timeLeft -= int32(uiDiff);
        if (m_pending[i].timeLeft > 0)
        {
            ++i;
            continue;
        }
        PendingHit const hit = m_pending[i];
        m_pending.erase(m_pending.begin() + i);
        Impact(hit, *stats, *pArena);
    }

    UpdateZones(*pArena, uiDiff);
    UpdateBarrels(*pArena, uiDiff);
    // Omracena minibossem (HdUnitStun): stoji a nebojuje. Strely v letu, plochy a sudy dobihaji vyse.
    if (m_stunMs)
    {
        m_stunMs = m_stunMs > uiDiff ? m_stunMs - uiDiff : 0;
        return;
    }
    if (pGame->IsFighting())
    {
        UpdateMovement(*stats, *pArena, boss, uiDiff);
        UpdateHeal(*stats, *pGame, boss, uiDiff);
        UpdateTaunt(*stats, *pArena, uiDiff);
    }
    UpdateAbility(*stats, *pArena, *pGame, uiDiff);
    Attack(*stats, *pArena, uiDiff);
}

CreatureAI* GetAI_hd_tower(Creature* pCreature)
{
    return new hd_towerAI(pCreature);
}

// ---- jednotky pro hru a nepratele (hd_enemy.h) ------------------------------------------------

static hd_towerAI* UnitAI(Creature* pUnit)
{
    return pUnit ? dynamic_cast<hd_towerAI*>(pUnit->AI()) : nullptr;
}

uint32 HdUnitDamageBuff(Creature* pUnit)
{
    hd_towerAI* pAI = UnitAI(pUnit);
    if (!pAI)
        return 0;
    // + Bloodlust Shamana s Legendary kartou (scita se, je jen na jedne jednotce).
    return (pAI->m_buffDamageMs ? pAI->m_buffDamagePct : 0) + (pAI->m_shamanDamageMs ? pAI->m_shamanDamagePct : 0);
}

void HdUnitWeaken(Creature* pUnit, uint32 pct, uint32 ms)
{
    hd_towerAI* pAI = UnitAI(pUnit);
    if (!pAI || pAI->m_down)
        return;

    // Plati nejsilnejsi: slabsi oslabeni bezici silnejsi neprepise ani neprodlouzi.
    if (pAI->m_weakMs && pct < pAI->m_weakPct)
        return;

    pAI->m_weakPct = pct;
    pAI->m_weakMs = ms;
    HdShowAura(pUnit, HD_SPELL_ENEMY_WEAKEN, ms);
}

uint32 HdUnitWeakenPct(Unit* pAttacker)
{
    hd_towerAI* pAI = pAttacker ? UnitAI(pAttacker->ToCreature()) : nullptr;
    return pAI && pAI->m_weakMs ? pAI->m_weakPct : 0;
}

bool HdUnitStun(Creature* pUnit, uint32 ms)
{
    hd_towerAI* pAI = UnitAI(pUnit);
    if (!pAI || pAI->m_down)
        return false;

    pAI->m_stunMs = std::max(pAI->m_stunMs, ms);
    pAI->StopHere();
    HdShowAura(pUnit, HD_VISUAL_UNIT_STUN, ms);
    return true;
}

void HdUnitShamanHaste(Creature* pUnit, uint8 slot, uint32 hastePct, uint32 cdPct, uint32 ms)
{
    hd_towerAI* pAI = UnitAI(pUnit);
    if (!pAI || slot > 1)
        return;
    pAI->m_shamanHastePct[slot] = hastePct;
    pAI->m_shamanCdPct[slot] = cdPct;
    pAI->m_shamanMs[slot] = ms;
}

void HdUnitShamanDamage(Creature* pUnit, uint32 pct, uint32 ms)
{
    if (hd_towerAI* pAI = UnitAI(pUnit))
    {
        pAI->m_shamanDamagePct = pct;
        pAI->m_shamanDamageMs = ms;
    }
}

void HdUnitHeroBuff(Creature* pUnit, bool armor, uint32 pct, uint32 ms)
{
    if (hd_towerAI* pAI = UnitAI(pUnit))
    {
        pAI->ApplyAllyBuff(armor ? HD_AB_ALLY_ARMOR : HD_AB_ALLY_DAMAGE, pct, ms);
        // Ikona buffu nad jednotkou (ukazatel zivotu v benille): stejne dlouho jako ucinek.
        HdShowAura(pUnit, armor ? HD_VISUAL_HERO_ARMOR : HD_VISUAL_HERO_DAMAGE, ms);
    }
}

bool HdUnitIsDown(Creature* pUnit)
{
    hd_towerAI* pAI = UnitAI(pUnit);
    return pAI && pAI->m_down;
}

void HdUnitRaise(Creature* pUnit, uint32 pct)
{
    if (hd_towerAI* pAI = UnitAI(pUnit))
        pAI->Revive(pct);
}

void HdUnitResetToHome(Creature* pUnit)
{
    if (hd_towerAI* pAI = UnitAI(pUnit))
        pAI->ResetToHome();
}

void HdUnitSendTo(Creature* pUnit, float x, float y, float z, float o, float left)
{
    if (hd_towerAI* pAI = UnitAI(pUnit))
        pAI->SendTo(x, y, z, o, left);
}
