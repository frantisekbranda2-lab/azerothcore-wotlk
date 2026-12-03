/*
 * Hero Defense - tridy jednotky hrace (hd_towerAI) a vyvolane jednotky (hd_minionAI) a pomocne funkce
 * sdilene mezi hd_tower.cpp, hd_tower_attack.cpp, hd_tower_ability.cpp a hd_minion.cpp. Jen pro tyto
 * soubory; ostatni skripty pouzivaji funkce HdUnit* z hd_enemy.h.
 */

#ifndef HERO_DEFENSE_TOWER_INTERNAL_H
#define HERO_DEFENSE_TOWER_INTERNAL_H

#include "hd_game.h"
#include "hd_enemy.h"

using namespace HeroDefense;    // jen pro soubory jednotek (viz vyse)

// Pomocne funkce jednotek (hd_tower.cpp).
namespace HeroDefense
{
    // AI ziveho nepritele, jinak nullptr.
    hd_enemyAI* EnemyAI(Creature* pEnemy);
    uint32 HdRoll(uint32 min, uint32 max);
    // Vizual kouzla do mista (plocha, sud, hurikan).
    void SpellGoAt(Unit* pCaster, float x, float y, float z, uint32 spellId);
    // Vizual plosneho kouzla se vsemi zasazenymi.
    void SpellGoArea(Unit* pCaster, uint32 spellId, std::vector<Creature*> const& hits);
    float AngleDiff(float a, float b);
}

/*######
## hd_minion - vojak, Kodo nebo Ent vyvolany vezi
######*/

struct hd_minionAI : public ScriptedAI
{
    explicit hd_minionAI(Creature* pCreature) : ScriptedAI(pCreature) {}

    bool m_setup = false;
    ObjectGuid m_castleGuid;
    uint8 m_arena = HD_ARENA_NONE;
    float m_homeX = 0.0f, m_homeY = 0.0f, m_leash = 30.0f;  // hleda nepratele do dosahu sve veze
    uint32 m_damageMin = 0, m_damageMax = 0;
    ObjectGuid m_target;
    uint32 m_swingTimer = 0;
    uint32 m_thinkTimer = 0;
    // Shield Soldier (Tank Academy): provokace.
    float m_tauntRadius = 0.0f;
    uint32 m_tauntMs = 0, m_tauntTimer = 0;
    // Kodo: charge na nepritele.
    uint32 m_chargeCooldown = 0, m_chargeTimer = 0;
    bool m_charging = false;
    float m_moveX = 0.0f, m_moveY = 0.0f;   // kam naposled bezel
    uint32 m_flashMs = 0;                   // za jak dlouho zablesk vyvolani (0 = uz byl)
    // Nemrtvi (changelog 75): kostenny strelec strili z dalky, Infernal pali okoli (Immolation).
    bool m_ranged = false;
    uint32 m_armorPct = 0;
    uint32 m_immolateDamage = 0, m_immolateTimer = 0;
    float m_immolateRadius = 0.0f;

    void Reset() override {}
    void AttackStart(Unit*) override {}
    void MoveInLineOfSight(Unit*) override {}
    void JustEngagedWith(Unit*) override {}
    void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}
    void JustDied(Unit*) override { HdKeepDeathHeight(me); }

    void Setup(ObjectGuid castle, uint8 arena, Creature* pTower, HdTowerStats const& stats);

    // Brneni vyvolane jednotky (Infernal): o % mene poskozeni, aspon 1.
    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override;

    // Immolation (Infernal): kazdou sekundu magicke poskozeni nepratelum kolem, nestackuje se.
    void UpdateImmolation(HdArena& arena, uint32 diff);

    HdArena* GetArena() const;

    Creature* PickTarget(HdArena& arena);

    void UpdateAI(uint32 const uiDiff) override;
};

/*######
## hd_tower
######*/

struct hd_towerAI : public ScriptedAI
{
    explicit hd_towerAI(Creature* pCreature) : ScriptedAI(pCreature) {}

    // Strela v letu: poskozeni prijde, az doleti.
    struct PendingHit
    {
        ObjectGuid target;
        int32 timeLeft;
        uint32 damage;
        bool crit;
    };

    // Plocha na zemi (vir, bourka, hurikan, rotujici gleva, jedovata zem).
    struct Zone
    {
        float x, y, z, radius;
        int32 msLeft;
        uint32 tickTimer;
        uint32 damageMin, damageMax, dotPct, dotMs, slowPct, spell;
        ObjectGuid helper;  // neviditelna jednotka s vizualni aurou (tornado, bourka)
    };

    // Sud TNT.
    struct Barrel
    {
        ObjectGuid prop;
        float x, y, z;
        uint32 armMs;       // do odjisteni
        int32 lifeMs;
        float trigger, radius;
        uint32 damageMin, damageMax, stunMs, spell;
    };

    struct Beam
    {
        ObjectGuid target;
        uint32 ms;          // jak dlouho paprsek drzi stejny cil
    };

    bool m_placed = false;
    ObjectGuid m_castleGuid;
    uint8 m_arena = HD_ARENA_NONE;
    uint32 m_entry = 0;             // varianta, pro kterou plati stav schopnosti nize
    uint32 m_rank = 0;              // hodnost, pro kterou jsou nastavene zivoty (HdGame::GetUnitStats)
    bool m_dotRolling = true;       // hd_config.unit_dot_rolling (DoT ze zasahu se scita se zbytkem)
    uint32 m_aoeCap = 6;            // hd_config.unit_aoe_max_targets (0 = bez stropu)
    // Plosny ucinek: nejvys m_aoeCap nejblizsich (seznam z HdArena::EnemiesInRange je podle vzdalenosti).
    std::vector<Creature*> AoeTargets(std::vector<Creature*> list, uint32 keep = 0) const
    {
        uint32 const cap = m_aoeCap ? std::max(m_aoeCap, keep) : 0;
        if (cap && list.size() > cap)
            list.resize(cap);
        return list;
    }
    uint32 m_attackTimer = 0;
    uint32 m_abilityTimer = 0;
    uint32 m_pulseTimer = 0;
    uint32 m_shots = 0;             // Starfall: kazdy n-ty vystrel
    uint32 m_overStacks = 0;        // Arcane Overcharger
    uint32 m_overMs = 0;
    uint32 m_hastePct = 0;          // Bloodlust od totemu
    uint32 m_hasteMs = 0;
    // Shaman (hd_shaman.h): rychlost utoku a kratsi cooldown schopnosti od Windfury Totemu [0] a
    // Bloodlustu [1], do vyprseni. Oba zdroje se scitaji; s Bloodlustem jednotky (m_hastePct) plati vyssi.
    uint32 m_shamanHastePct[2] = { 0, 0 }, m_shamanCdPct[2] = { 0, 0 }, m_shamanMs[2] = { 0, 0 };
    uint32 m_shamanDamagePct = 0, m_shamanDamageMs = 0;     // Bloodlust s Legendary kartou: + % poskozeni
    uint32 ShamanHastePct() const { return (m_shamanMs[0] ? m_shamanHastePct[0] : 0) + (m_shamanMs[1] ? m_shamanHastePct[1] : 0); }
    uint32 ShamanCdPct() const { return std::min<uint32>(60, (m_shamanMs[0] ? m_shamanCdPct[0] : 0) + (m_shamanMs[1] ? m_shamanCdPct[1] : 0)); }
    std::vector<PendingHit> m_pending;
    std::vector<Zone> m_zones;
    std::vector<Barrel> m_barrels;
    std::vector<Beam> m_beams;

    // ---- jednotka (HERO_DEFENSE_UNITS.md) ---------------------------------------------------
    // Misto v mrizce (kam se po kazdem kole vrati), padnuti a pohyb ve vlne.
    bool m_homeSet = false;
    float m_homeX = 0.0f, m_homeY = 0.0f, m_homeZ = 0.0f, m_homeO = 0.0f;
    int m_homeCol = HD_COLS / 2;
    bool m_down = false;            // padla: lezi do konce kola
    uint32 m_moveTimer = 0;
    bool m_hasGoal = false;         // kam prave bezi (at se stejny pohyb neposila znovu)
    float m_goalX = 0.0f, m_goalY = 0.0f;
    float m_bossLeft = 0.0f;        // boss kolo: pruh napric linkou bosse
    uint32 m_healTimer = 0;         // lecitel
    uint32 m_armorPct = 0;          // brneni varianty (DamageTaken nema staty)
    // Aury spojencu (Svetice, Strazce haje): plati nejsilnejsi, do vyprseni.
    uint32 m_buffDamagePct = 0, m_buffDamageMs = 0;
    uint32 m_buffArmorPct = 0, m_buffArmorMs = 0;
    uint32 m_tauntTimer = 0;        // tank
    // Od nepratel (backlog 75): oslabeni (dava o m_weakPct % mene, plati nejsilnejsi) a omraceni
    // minibossem (stoji a nebojuje).
    uint32 m_weakPct = 0, m_weakMs = 0;
    uint32 m_stunMs = 0;
    // Nemrtvi (changelog 75): Skeletal resurrection (jednou za vlnu) a Enrage.
    bool m_revived = false;         // v teto vlne uz jednou vstal
    uint32 m_reviveTimer = 0;       // za jak dlouho vstane (0 = nevstava)
    uint32 m_enrageMs = 0, m_enrageIcdMs = 0;

    void Reset() override {}
    void AttackStart(Unit*) override {}
    void MoveInLineOfSight(Unit*) override {}
    void JustEngagedWith(Unit*) override {}
    void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}

    HdGame* GetGame() const;

    // Hrac, ktery vez postavil (vyvolal ji svym kouzlem).
    Player* GetBuilder() const;

    // Varianta, kterou jednotka prave je (staty z tabulek), nebo nullptr.
    HdTowerStats const* CurrentStats() const;

    void Place();

    void JustDied(Unit*) override;

    void CleanupBarrels();

    // ---- jednotka: zivoty, padnuti, navrat, pohyb ---------------------------------------------

    // Zivoty varianty; full = plne (postaveni), jinak se zachova podil (vylepseni).
    void ApplyHealth(HdTowerStats const& stats, bool full);

    void SetHome(HdArena& arena);

    void StopHere();

    void GoTo(float x, float y, float z);

    void ClearCombat();

    void GoDown();

    // Vstane z padu s pct % zivotu (Skeletal resurrection 100, Raise dead Kel'Thuzada).
    void Revive(uint32 pct);

    // Konec kola: zpet na sve pole, plne zivoty, i padla jednotka.
    // Teleport jednotky (navrat domu, formace bosse). Po teleportu jeste "zastav na miste" (monster
    // move) uz na novem miste: StopHere pred teleportem posle zastaveni na starem miste a klient
    // ho zpracoval az po teleportu, takze jednotku kreslil na stare pozici (vypadalo to jako klon),
    // dokud ji dalsi vlna nepohnula.
    void TeleportUnit(float x, float y, float z, float o);

    void ResetToHome();

    // Boss kolo: presun do formace na linku bosse.
    void SendTo(float x, float y, float z, float o, float left);

    // Padnout misto smrti: zemrela jednotka by zmizela (a s ni misto v mrizce a vylepseni).
    void DamageTaken(Unit*, uint32& damage, DamageEffectType, SpellSchoolMask) override;

    // Jak blizko k nepriteli jednotka jde: na dosah utoku (zblizka az k nemu), jednotka bez
    // utoku (aury, Barracks, Bloodlust) se drzi kousek za bojem.
    static float EngageDistance(HdTowerStats const& stats);

    // Vlna: k nejblizsimu nepriteli na dosah, jinak dal po lince proti nepratelum az na jeji konec.
    void UpdateMovement(HdTowerStats const& stats, HdArena& fight, bool boss, uint32 diff);

    // ---- role: lecitel a tank (hd_unit_role) -------------------------------------------------

    // Jednotky, ktere spolu bojuji: ve sve arene jeji jednotky, v boss kole jednotky vsech aren.
    std::vector<Creature*> Allies(HdGame& game, bool boss, float radius);

    // Lecitel: nejvic zranene jednotky v okruhu (vcetne sebe), kazdych healMs.
    void UpdateHeal(HdTowerStats const& stats, HdGame& game, bool boss, uint32 diff);

    void ChainHeal(std::vector<Unit*> const& hurt, HdTowerStats const& stats);

    // Hrdinove teto areny (v boss kole kazdy) do radius, zivi.
    std::vector<Player*> ArenaHeroes(HdGame& game, float radius);

    // Tank: kazdych tauntMs nepratele do tauntRadius jdou na nej.
    void UpdateTaunt(HdTowerStats const& stats, HdArena& fight, uint32 diff);

    // Aury spojencu: obnovuji se pulzem, plati nejsilnejsi.
    void ApplyAllyBuff(HdAbility kind, uint32 pct, uint32 ms);

    // Bloodlust od totemu: rychlejsi utok.
    void ApplyHaste(uint32 pct, uint32 ms);

    // Nova varianta (vylepseni): stav schopnosti od zacatku.
    void OnEntryChanged(uint32 variant);

    // ---- zasah ------------------------------------------------------------------------------

    // Poskozeni jednomu nepriteli a ucinky zasahu (DoT, zpomaleni, zranitelnost).
    void HitUnit(Creature* pTarget, uint32 damage, bool crit, HdTowerStats const& stats);

    // Strela doletela: zasah cile, splash, preskoky a plocha v miste dopadu.
    void Impact(PendingHit const& hit, HdTowerStats const& stats, HdArena& arena);

    // Jeden vystrel na cil (strela, nebo zasah hned u utoku zblizka).
    void Fire(Creature* pTarget, HdTowerStats const& stats, HdArena& arena);

    // Paprsek: na stejnem cili kazdou sekundu +abValue % poskozeni, novy cil od nuly.
    void BeamTick(std::vector<Creature*> const& inRange, HdTowerStats const& stats, uint32 interval);

    void Starfall(std::vector<Creature*> const& inRange, HdTowerStats const& stats);

    void Attack(HdTowerStats const& stats, HdArena& arena, uint32 diff);

    // ---- plochy a sudy ----------------------------------------------------------------------

    void AddZone(float x, float y, float z, HdTowerStats const& stats);

    void UpdateZones(HdArena& arena, uint32 diff);

    void UpdateBarrels(HdArena& arena, uint32 diff);

    // ---- schopnosti -------------------------------------------------------------------------

    // Nepritel s nejvic dalsimi nepratel do radius (hurikan na nejvetsi skupinu).
    static Creature* Densest(std::vector<Creature*> const& inRange, HdArena& arena, float radius);

    // Aury: kazdy puls ucinek na vsechny nepratele v okruhu.
    void Pulse(HdTowerStats const& stats, HdArena& arena);

    // Vrati true, kdyz se schopnost pouzila (pak bezi cooldown), false = zkusit brzy znovu.
    bool UseAbility(HdTowerStats const& stats, HdArena& arena, HdGame& game);

    // Aury nemrtvych kazdou sekundu: Commander (poskozeni a regenerace), Bishop (lifesteal), Rot.
    void PulseUndead(HdTowerStats const& stats, HdArena& arena, HdGame& game);

    void UpdateAbility(HdTowerStats const& stats, HdArena& arena, HdGame& game, uint32 diff);

    void UpdateAI(uint32 const uiDiff) override;
};

#endif
