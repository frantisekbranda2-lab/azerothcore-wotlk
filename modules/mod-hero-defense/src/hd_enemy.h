/*
 * Hero Defense - nepritel jdouci k hradu (skript hd_enemy).
 *
 * Nepritel jde po bodech trasy, kterou mu da arena: nejdriv bludistem areny
 * k vychodu, potom po rovne finalni ceste k hradu. U hradu vybuchne a ubere
 * mu HP.
 */

#ifndef HERO_DEFENSE_ENEMY_H
#define HERO_DEFENSE_ENEMY_H

#include "hd_defs.h"
#include "hd_hero_spells.h"

namespace HeroDefense { class HdBossMechanics; }

// Poskozeni od veze, jeji jednotky nebo jejiho DoT: pravidla aren a vsechny nasobky (zranitelnost)
// probehnou v hd_enemyAI::DamageTaken (pres DealDamageMods), cislo nad nepritelem uz je konecne.
// spellId = kouzlo, jehoz skola se pouzije (0 = fyzicke). Vraci skutecne poskozeni.
// type: typ poskozeni (HD_DMG_AUTO = podle zdroje; nemrtvi: Death Coil a Rot neredukovatelne).
uint32 HdDealDamage(Unit* pSource, Creature* pVictim, uint32 damage, uint32 spellId, bool crit = false, bool periodic = false,
    HeroDefense::HdDamageType type = HeroDefense::HD_DMG_AUTO);
// Jako HdDealDamage, ale jako uder zblizka (SMSG_ATTACKERSTATEUPDATE): klient prehraje animaci
// utoku utocnika (vez Ironhoof, vojaci, Kodo, Enti). shotSpell = zasah strelou nepritele (strelec,
// HD_TRAIT_RANGED): stejny vypocet, ale do logu jde jako zasah timto kouzlem, bez animace uderu.
uint32 HdDealMelee(Unit* pSource, Unit* pVictim, uint32 damage, uint32 shotSpell = 0);
// Rage hrdinovi s rage (Warrior), v celych bodech (plna je 100). Jediny zdroj rage v Hero Defense:
// utoky nepratel (HdDealMelee) a mechaniky bosse (HdBossMechanics::HitHero).
void HdHeroRage(Player* pHero, uint32 rage);
// Fyzicka a magicka odolnost nepratel (HERO_DEFENSE_BALANCE.md): nasobek poskozeni, ktere nepritel
// dostane od pSource. Hrac (i mazlicek): magicke = kouzlo jine skoly nez fyzicke (spellId), jednotka
// hrace: typ utoku jeji linie. Neni-li obet nepritel Hero Defense, 1.
float HdEnemyDamageTaken(Unit const* pVictim, Unit* pSource, uint32 spellId,
    HeroDefense::HdDamageType type = HeroDefense::HD_DMG_AUTO);
// Aura, ktera se nestackuje (Rot, Immolation, regenerace Commandera): true = cil ji od kind jeste
// nedostal v poslednich gapMs (a ted se zapise), false = uz ji dostal od jineho zdroje.
bool HdAuraTick(ObjectGuid target, uint8 kind, uint32 gapMs);
enum HdAuraTickKind : uint8 { HD_TICK_ROT = 1, HD_TICK_IMMOLATION = 2, HD_TICK_REGEN = 3, HD_TICK_ELITE_STUN = 4 };
// Lifesteal (Undead Bishop): spojenec (jednotka nebo hrdina) si ms vyleci pct % poskozeni, ktere da
// nepratelum (hd_enemyAI::DamageTaken). Plati nejsilnejsi.
void HdGiveLifesteal(Unit* pAlly, uint32 pct, uint32 ms);
// Lifesteal utocnika z aury HdGiveLifesteal v % (0 = zadny).
uint32 HdLifestealPct(Unit const* pAttacker);
// Hook jadra HeroDefense_DamageTaken: poskozeni od hrace (i mazlicka) spocitane WoW (kouzla, zbran,
// DoTy) podle skoly. Jednotky hracu jdou pres HdDealDamage, tady 1.
float HdEnemyDamageTakenHook(Unit const* pVictim, Unit const* pCaster, uint32 schoolMask);
// Hook jadra HeroDefense_SureHit (backlog 25): utok na nepritele Hero Defense od kohokoli jineho nez
// nepritele (hrdina, mazlicek, vez, jednotka) se netrefi vedle. Zadny resist kouzla ani jeho casti, miss,
// dodge, parry, block ani glancing; crit zustava.
bool HdEnemySureHit(Unit const* pCaster, Unit const* pVictim);
// Otoci jednotku k cili, jen kdyz se k nemu nediva (odchylka nad ~20 stupnu) a stoji. Kazde otoceni
// je pro klienta novy pohyb (monster move) a prerusi rozbehnutou animaci utoku: volat ho kazdy tik
// (SetFacingToObject) animace rozbijelo.
void HdFaceTarget(Unit* pUnit, WorldObject const* pTarget);
// Test vizualu (/hdvis v addonu): SMSG_SPELL_GO kouzla od sesilatele na cil, se start = 1 pred
// nim jeste SMSG_SPELL_START (jako skutecne seslani).
void HdVisualTest(Unit* pCaster, Unit* pTarget, uint32 spellId, bool start);
// Vizualni aura (HdVisual) na jednotce na ms: prida ji, nebo prodlouzi. 0 = nic.
void HdShowAura(Unit* pUnit, uint32 visual, uint32 ms);
// Vizualni aura poskozeni v case podle skoly kouzla (jed, ohen, stin), 0 = zadna.
uint32 HdDotVisual(uint32 spellId);
// Vizualni aura zpomaleni podle skoly kouzla (mraz, jinak Earthbind).
uint32 HdSlowVisual(uint32 spellId);

// Jednotky hracu (hd_tower.cpp, HERO_DEFENSE_UNITS.md).
// Padla jednotka: lezi do konce kola, nebojuje a nepratele ji nechavaji byt.
bool HdUnitIsDown(Creature* pUnit);
// Padla jednotka vstane s pct % zivotu (Raise dead Kel'Thuzada, hd_tower.cpp).
void HdUnitRaise(Creature* pUnit, uint32 pct);
// Konec kola: zpet na sve pole v mrizce s plnymi zivoty.
void HdUnitResetToHome(Creature* pUnit);
// Boss kolo: presun na linku bosse (left = pruh napric linkou, kam se drzi).
void HdUnitSendTo(Creature* pUnit, float x, float y, float z, float o, float left);
// Aura Svetice na jednotce: o kolik % vic poskozeni dava (0 = zadna).
uint32 HdUnitDamageBuff(Creature* pUnit);
// Oslabeni od nepritele (HD_TRAIT_WEAKEN): jednotka dava o pct % mene poskozeni po ms; plati nejsilnejsi.
// HdUnitWeakenPct: o kolik % mene ted jednotka dava (0 = neni oslabena, nebo to jednotka neni).
void HdUnitWeaken(Creature* pUnit, uint32 pct, uint32 ms);
uint32 HdUnitWeakenPct(Unit* pAttacker);
// Omraceni od minibosse (HD_TRAIT_STUN): jednotka ms stoji a nebojuje. false = neni to jednotka
// hrace (vyvolany vojak) nebo uz lezi.
bool HdUnitStun(Creature* pUnit, uint32 ms);
// Kouzlo podpory hrdiny (knizky): jednotka dava o pct % vic poskozeni (armor = false) nebo dostava
// o pct % mene (armor = true) po ms. Plati nejsilnejsi aura, jako aury jednotek.
void HdUnitHeroBuff(Creature* pUnit, bool armor, uint32 pct, uint32 ms);
// Shaman (hd_shaman.h): rychlost utoku a kratsi cooldown schopnosti jednotky na ms. slot 0 Windfury Totem,
// 1 Bloodlust (scitaji se). HdUnitShamanDamage: + % poskozeni (Bloodlust s Legendary kartou).
void HdUnitShamanHaste(Creature* pUnit, uint8 slot, uint32 hastePct, uint32 cdPct, uint32 ms);
void HdUnitShamanDamage(Creature* pUnit, uint32 pct, uint32 ms);
// Jednotka hrace padla (hd_towerAI::GoDown): talent Reincarnation (hd_shaman.cpp).
void HdShamanUnitDown(Creature* pUnit);
// Provokace tanku: nepritel jde na nej (hd_enemy_effects.cpp).
void HdEnemyTaunt(Creature* pEnemy, Unit* pTank);
// Hook jadra HeroDefense_PeriodicTick: tik poskozeni v case od hrdiny na nepriteli (talent Dangerous poison).
void HdEnemyPeriodicTick(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 damage);

struct hd_enemyAI : public ScriptedAI
{
    explicit hd_enemyAI(Creature* pCreature);
    ~hd_enemyAI() override;

    // Boss: mechaniky (hd_boss.h), jinak prazdne.
    std::unique_ptr<HeroDefense::HdBossMechanics> m_mechanics;

    ObjectGuid m_castleGuid;
    uint8 m_arenaIndex;     // ze ktere areny nepritel prisel (HD_ARENA_BOSS = boss)
    uint32 m_castleDamage;  // kolik HP ubere hradu, kdyz k nemu dojde
    uint32 m_bounty;        // goldy za zabiti (copper) podle vlny; na finalni ceste polovina
    uint32 m_xp;            // XP za zabiti podle vlny
    std::vector<HeroDefense::HdPoint> m_path;
    size_t m_arenaPoints;   // kolik bodu na zacatku m_path lezi v arene (zbytek je finalni cesta)
    size_t m_next;          // index bodu, ke kteremu prave jde
    uint32 m_moveId;        // cislo posledniho vydaneho pohyboveho prikazu
    bool m_arrived;
    bool m_atCastle;        // true = dosel k hradu (nebo nema cestu) a uz se nehybe
    uint32 m_watchdogTimer;

    // ---- ucinky vezi (HERO_DEFENSE_TOWERS.md) --------------------------------------------
    // Poskozeni v case: tik kazdou sekundu. Stejna vez se stejnym kouzlem DoT obnovi (nescita).
    struct Dot
    {
        ObjectGuid source;  // vez nebo jednotka; kdyz zmizi, poskozeni dava nepritel sam sobe (bez odmeny)
        uint32 spell;       // skola poskozeni a cislo v logu
        uint32 perTick;
        uint32 ticksLeft;
        uint32 timer;
        uint32 venomDamageMin;  // Venomancer: pri smrti vybuch a sireni jedu (0 = ne)
        uint32 venomDamageMax;
        float venomRadius;
        uint32 venomSpell;
        uint32 totalTicks;      // pro sireni: plna delka
    };
    std::vector<Dot> m_dots;
    // Legendary itemy: (hrdina, kouzlo), ktere po smrti preskoci (hd_items, DeathCarry).
    std::vector<std::pair<ObjectGuid, uint32>> m_deathCarry;
    // Sireni DoTu (SpreadDots): kouzla, ktera sem prave nekdo rozsiril z jineho nepritele. Zasah takovou
    // kopii uz dal nesiri (TakeSpreadMark), jinak se sireni retezi bez konce (changelog 108).
    struct SpreadMark { ObjectGuid caster; uint32 spell; uint32 at; };
    std::vector<SpreadMark> m_spreadMarks;
    // Talenty Huntera (hd_talent.h, hd_enemy_effects.cpp):
    // hrdinove, jejichz Serpent Sting je tu jen kopie ze sireni (Dangerous poison siri jen z puvodniho),
    std::vector<ObjectGuid> m_stingCopies;
    // (hrdina, zbytek znacky v ms), ktere po smrti preskoci (Inherited mark),
    std::vector<std::pair<ObjectGuid, uint32>> m_markCarry;
    // stoji ve Frost Trap a o kolik % vic tam dostava (Brittle ice).
    bool m_inTrap = false;
    uint32 m_trapVulnPct = 0;
    // Talenty Warlocka:
    // o kolik procentnich bodu ma s kletbou hrdiny nizsi brneni i magickou odolnost (Weakened resolve),
    uint32 m_curseShredPct = 0;
    // jak dlouho jeste plati "u hradu ubere mene" z Curse of Weakness, kterou dal Twin curse bez aury,
    uint32 m_castleCurseMs = 0;
    // (hrdina, poskozeni vybuchu) po smrti s Corruption (Death's echo) a hrdinove, jejichz jednotky
    // smrt prokleteho leci, s % zivotu (Soul harvest),
    std::vector<std::pair<ObjectGuid, uint32>> m_deathEcho;
    std::vector<std::pair<ObjectGuid, uint32>> m_soulHarvest;
    // strach (Terror): utika zpet po ceste, nebojuje; m_fearResume = bod cesty, ke kteremu sel.
    uint32 m_fearMs = 0;
    size_t m_fearResume = 0;
    // Utece ve strachu na ms: bezi zpet po sve ceste a nebojuje, poskozeni ho neprobere. Boss ne.
    void Fear(uint32 ms);
    bool IsFeared() const { return m_fearMs > 0; }
    // Zpomaleni a zranitelnost: plati nejsilnejsi aktivni (nescitaji se).
    struct Timed { uint32 pct; uint32 msLeft; };
    std::vector<Timed> m_slows;
    std::vector<Timed> m_vulns;
    std::vector<Timed> m_weakens;   // oslabeni (kouzla hrdinu): o pct % mene poskozeni
    std::vector<Timed> m_curses;    // kletba (Cursed Spirit): s pct % sanci mine svuj utok
    std::vector<Timed> m_attackSlows; // zpomaleni utoku (ledovy drak): utoci o pct % pomaleji
    float m_baseSpeed;      // rychlost behu z vlny (zjisti se pri prvnim zpomaleni)
    uint32 m_appliedSlow;   // aktualne pouzite zpomaleni %
    bool m_chaseHero = false;       // honi hrdinu: aspon HD_ENEMY_CHASE_RATE (UpdateSpeed)
    bool m_auraRooted = false;      // stoji kvuli korinkum nebo omraceni z aury WoW (Frost Nova)
    bool m_appliedChase = false;
    uint32 m_holdMs;        // stoji na miste (korinky, omraceni, provokace)
    uint32 m_netMs = 0;     // v siti (Murlok): nehne se, ale bije toho, kdo je na dosah rany

    // ---- boj s jednotkami hracu (HERO_DEFENSE_UNITS.md) ------------------------------------
    uint32 m_damage = 0;        // za ranu, 0 = nebojuje (jen jde k hradu)
    uint32 m_attackMs = 1500;
    // Odolnost podle vlny (HdWaveInfo): % mene poskozeni od fyzickeho a magickeho utoku.
    uint32 m_armorPct = 0;
    uint32 m_resistPct = 0;
    uint32 m_swingTimer = 0;
    uint32 m_scanTimer = 0;
    ObjectGuid m_fightTarget;   // jednotka nebo hrdina, se kterym bojuje (nebo za kterym jde)
    float m_leashX = 0.0f, m_leashY = 0.0f; // kde zacal honit
    bool m_chasing = false;
    uint32 m_chaseTimer = 0;
    bool m_inSlot = false;      // uz doslo na sve misto u cile (HdClaimSlot, hd_slots.h)
    float m_slotX = 0.0f, m_slotY = 0.0f;  // kde bylo misto, kdyz na nem stanul
    float m_laneOffset = 0.0f;  // posun od stredu trasy do strany (rozestup na ceste, PathPoint)
    // Bod trasy k posunuty o m_laneOffset kolmo na smer trasy.
    HeroDefense::HdPoint PathPoint(size_t k) const;

    // Zpomali o pct % na ms (plati nejsilnejsi).
    void ApplySlow(uint32 pct, uint32 ms, uint32 visual = HeroDefense::HD_VISUAL_SLOW);
    // Dostava o pct % vic poskozeni po ms (plati nejsilnejsi).
    void ApplyVuln(uint32 pct, uint32 ms, uint32 visual = HeroDefense::HD_VISUAL_DISEASE);
    // Dava o pct % mene poskozeni (jednotkam, hrdinum, hradu) po ms (plati nejsilnejsi).
    void ApplyWeaken(uint32 pct, uint32 ms);
    // Kletba: po ms mine svuj utok s pct % sanci (plati nejsilnejsi).
    void ApplyCurse(uint32 pct, uint32 ms);
    // Utoci o pct % pomaleji po ms (plati nejsilnejsi).
    void ApplyAttackSlow(uint32 pct, uint32 ms);
    uint32 GetWeakenPct() const;
    // Zastavi se na ms (prodlouzi, kdyz uz stoji). pFace = otoci se k nemu (provokace).
    void Hold(uint32 ms, Unit* pFace = nullptr, uint32 visual = 0);
    // Doba kontroly (Hold, Net, Fear) na tomto nepriteli: miniboss (HD_TRAIT_ELITE) jen HD_ELITE_CC_PCT %.
    uint32 ControlMs(uint32 ms) const;
    // Sit (Murlok, HD_AB_NET): ms se nehne z mista, ale dal bije toho, kdo je na dosah rany; kdyz na
    // dosah nikdo neni, ceka. Boss ne. Delsi sit kratsi neprepise.
    void Net(uint32 ms, uint32 visual = HeroDefense::HD_VISUAL_NET);
    // Poskozeni v case: total behem ms (tik 1 s). Venom = vybuch pri smrti (Venomancer).
    // Vizualni aura podle skoly kouzla (HdDotVisual).
    // rolling: novy DoT od stejneho zdroje se stejnym kouzlem se secte se zbytkem stareho (jinak ho nahradi).
    void ApplyDot(Unit* pSource, uint32 spell, uint32 total, uint32 ms, Dot const* venom = nullptr, bool rolling = false);
    // Provokace: od ted bojuje s timto (tank), dokud nepadne nebo neutece. Bosse provokuje jen hrdina
    // a jen na bossMs (backlog 70); jednotky a vojaci (bossMs 0) ho neprovokuji.
    void Taunt(Unit* pTank, uint32 bossMs = 0);
    bool IsHeld() const { return m_holdMs > 0; }
    bool IsNetted() const { return m_netMs > 0; }
    uint32 GetVulnPct() const;
    // Nasobek poskozeni podle odolnosti nepritele (1 = plne, 0,6 = odolnost 40 %).
    float ResistMultiplier(bool magic) const;
    static uint32 MaxTimed(std::vector<Timed> const& list);
    bool HasDotFrom(ObjectGuid source) const;

    void Reset() override {}

    // Nepritel si nikoho nevsima: nebojuje, nepronasleduje, nevraci se "domu".
    void AttackStart(Unit*) override {}
    void MoveInLineOfSight(Unit*) override {}
    void JustEngagedWith(Unit*) override {}
    void EnterEvadeMode(EvadeReason = EVADE_REASON_OTHER) override {}

    bool IsInArena() const { return !m_atCastle && m_next < m_arenaPoints; }

    // Strela strelce (HD_TRAIT_RANGED): kouzlo jen pro vizual, 0 = bije zblizka. Nastavi InitTraits.
    uint32 m_shotSpell = 0;

    // start = index bodu, ke kteremu jde (rozpad: mensi pokracuji po ceste padleho).
    void SetPath(ObjectGuid castleGuid, uint8 arenaIndex, std::vector<HeroDefense::HdPoint> const& path, size_t arenaPoints, size_t start = 0);

    // ---- vlastnosti (HdEnemyTrait, HERO_DEFENSE_BALANCE.md krok 4) ---------------------------
    uint32 m_traits = 0;
    char m_role = 'S';          // ikona u ukazatele zivotu v klientu (HdEnemyRole)
    bool m_add = false;         // pomocnik bosse na jeho lince (draceta): neni boss, ale lini se po ni
    // Boss s radkem v tabulce hd_boss: dosah rany v yd od jeho stredu ke stredu cile. 0 = jako ostatni
    // nepratele mezi okraji (HD_BOSS_REACH). Nastavuje HdGame::SpawnBoss.
    float m_centerReach = 0.0f;
    float m_waveSpeed = 1.0f;   // rychlost z vlny pri vyvolani (rozpad ji preda mensim)
    // Po vyvolani a SetPath: vlastnosti a role, role jde hned klientum (HdGame::QueueRole).
    void InitTraits(uint32 traits, char role);
    // Boss (ne pomocnik na jeho lince).
    bool IsBoss() const { return m_arenaIndex == HeroDefense::HD_ARENA_BOSS && !m_add; }
    // Stit od stitonose (pohlti poskozeni obou typu): obnovi na amount, kdyz je vetsi.
    void EndShield();           // konec stitu (vyprsel, rozbity): HD_SHIELD_LOCKOUT_MS bez noveho
    void GiveShield(uint32 amount, uint32 ms);
    void MoveToNext();
    void MovementInform(uint32 type, uint32 id) override;
    void ExplodeAtCastle();
    void UpdateAI(uint32 const uiDiff) override;

    // Pravidla poskozeni (HdGame::CanDamage): v arene jen jeji hrac a jeho veze, mimo areny
    // kterykoli hrac, ale zadna vez.
    void DamageTaken(Unit* pDoneBy, uint32& damage, DamageEffectType, SpellSchoolMask) override;
    // Kouzla hrdinu s vlastni mechanikou (hd_hero_spells.h): zpomaleni, znacka, odhozeni, sireni DoTu.
    // Kouzlo hrdiny, ktery tu nesmi utocit (cizi arena), na nepriteli nezustane (omraceni, DoT).
    void SpellHit(Unit* pCaster, SpellInfo const* pSpell) override;
    // Zabiti se pocita hraci (i za jeho mazlicka nebo vez) do zebricku.
    void JustDied(Unit* pKiller) override;
    // Nepritel se nikdy neozivuje: mrtvola po vylootovani prejde do stavu DEAD, ktery
    // TEMPSUMMON_CORPSE_TIMED_DESPAWN neuklidi, a jadro by ho po case ozivilo (boss se 130 HP na trase
    // bosse ve vlne 11, test 17. 11.). Ozivly hned zmizi.
    void JustRespawned() override { me->DespawnOrUnsummon(); }

    HeroDefense::HdGame* GetGame() const;

private:
    friend class HeroDefense::HdBossMechanics;
    void UpdateEffects(uint32 diff);
    void UpdateSpeed();
    void VenomBurst();
    // Jeden ucinek kouzla hrdiny (hd_hero_spells.h): sila a trvani podle vylepseni z knizek.
    // Jedova strela: spotrebuje Serpent Sting hrdiny a da poskozeni zbylych tiku + jed navic.
    void Envenom(Player* pHero, uint32 spellId);
    void ApplyHeroEffect(Unit* pHero, uint32 spellId, HeroDefense::HdHeroSpellEffect const& e, bool legend);
    // Odhozeni o dist yd zpet po ceste (Blast Wave). Boss ne.
    void KnockBack(float dist);
    // Epidemic a Legendary DoTu: DoTy sesilatele z tohoto nepritele na nejvic count nepratel do radius yd,
    // kteri je od nej jeste nemaji. only = jen toto kouzlo (talent Dangerous poison: Serpent Sting).
    void SpreadDots(Unit* pCaster, float radius, uint32 count, uint32 only = 0);
    // Talenty Huntera. Tik Serpent Sting hrdiny (Dangerous poison), stav ve Frost Trap (Brittle ice,
    // Entrapment; entered = prave do ni vstoupil), znacka pred smrti a po ni (Inherited mark).
    friend void HdEnemyPeriodicTick(Unit* pCaster, Unit* pTarget, SpellInfo const* pSpell, uint32 damage);
    void StingTick(Player* pHero);
    void UpdateTrapTalents(bool entered);
    void CollectMarkCarry();
    void CarryMarks(std::vector<Creature*> nearby);
    // Talenty Warlocka. Tik DoTu hrdiny (Mana feed, Nightfall, Terror, Pyroclasm), kletby na nepriteli
    // (Exhaustion, Weakened resolve), druha kletba z Twin curse, smrt (Death's echo, Soul harvest).
    void WarlockTick(Player* pHero, uint32 spellId);
    void UpdateCurseTalents();
    void TwinCurse(Player* pHero, uint32 spellId);
    void CollectDeathTalents();
    void DeathTalents();
    // Beh ve strachu (UpdateAI): zpet po bodech cesty.
    void UpdateFear(uint32 diff);
    uint32 VulnLeft(uint32 pct) const;
    void SetVulnLeft(uint32 pct, uint32 ms);
    // Je zasah kouzlem kopie ze SpreadDots? Znacku spotrebuje.
    bool TakeSpreadMark(ObjectGuid caster, uint32 spell);
    // Boj (aggro): v arene nejblizsi jednotka sve areny nebo jeji hrdina (je-li v arene) kdekoli
    // v arene; na finalni ceste do HD_ENEMY_AGGRO (boss: jen hrdinove, BossTarget) -> jde na nej
    // a bije ho. true = boji se (dal po ceste nejde). V arene nikdo, nebo (mimo arenu) moc daleko
    // od mista, kde zacal honit: dal k hradu.
    bool UpdateFight(uint32 diff);
    // maxDist > 0: jen cile do teto vzdalenosti (v siti: na dosah rany).
    Unit* FindTarget(float maxDist = 0.0f) const;
    // Boss (backlog 70): hrdina, se kterym ma ted bojovat. Hrdina, ktery ho vyprovokoval (m_bossTauntMs),
    // jinak nejblizsi do HD_BOSS_AGGRO; soucasny cil pCurrent pusti, az kdyz je jiny aspon
    // o HD_BOSS_SWITCH bliz. Hrdinu v arene (plosina, rampa) necha byt. nullptr = nikdo, dal k hradu.
    Unit* BossTarget(Unit* pCurrent, float maxDist = 0.0f) const;
    ObjectGuid m_bossTaunter;
    uint32 m_bossTauntMs = 0;
    // Rana na cil, ktery je na dosah (kdyz dobehl casovac rany): zpomaleni utoku, kletba, oslabeni.
    void SwingAt(Unit* pTarget);
    // Dosah utoku: boss, strelec (HD_RANGED_REACH), jinak rana zblizka. FightDist: vzdalenost k cili ve
    // stejne mire, mezi okraji jako v jadru, u bosse s vlastnim dosahem mezi stredy.
    float Reach() const;
    float FightDist(Unit* pTarget) const;
    // Strelec: vystreli (rana prijde, az strela doleti) a dopad strely.
    void Shoot(Unit* pTarget, uint32 damage);
    void LandShot();
    ObjectGuid m_shotTarget;
    uint32 m_shotMs = 0, m_shotDamage = 0;
    // Vsichni, na ktere smi utocit (jednotky hracu, jejich vojaci a hrdinove), a ti z nich do radius od bodu.
    template <typename Visit>
    void EachFoe(Visit&& visit) const;
    std::vector<Unit*> FoesAround(float x, float y, float radius) const;
    // Oslabovac (HD_TRAIT_WEAKEN) a plosne schopnosti minibosse (HD_TRAIT_STUN, HD_TRAIT_BLAST): varovny
    // kruh na miste, kde zacal (m_castX, m_castY), po m_castMs ucinek. m_castTrait = co prave chysta.
    void UpdateCasts(uint32 diff);
    void EliteCast(uint32 trait);
    uint32 m_weakenTimer = 0;
    uint32 m_stunTimer = 0, m_blastTimer = 0;
    uint32 m_castTrait = 0, m_castMs = 0, m_castId = 0;
    float m_castX = 0.0f, m_castY = 0.0f;
    // V siti: bije soucasny cil nebo nejblizsiho na dosah rany, z mista se nehne.
    void FightNetted(uint32 diff);
    // V arene (ne boss): nejblizsi cil v cele arene a bez voditka; k hradu, az kdyz nikdo nezbyl.
    bool Hunting() const;
    // Hrdina je v oblasti areny (HdArena::InArea): na mrizce, na okraji plosiny nebo na rampe.
    static bool HeroInArena(HeroDefense::HdArena const* pArena, Unit const* pUnit);
    // Po boji dal k hradu od nejblizsiho bodu cesty pred sebou.
    void ResumePath();
    uint32 m_trapTimer = 0;

    // Vlastnosti: lecitel a stitonos (casovac), regenerace (doba bez zasahu), zurivost, stit.
    void UpdateTraits(uint32 diff);
    uint32 m_traitTimer = 0;
    uint32 m_sinceHitMs = 0;
    uint32 m_regenTick = 0;
    uint32 m_shieldAbsorb = 0;
    uint32 m_shieldMs = 0;
    uint32 m_shieldLockMs = 0;  // po konci stitu (vyprsel, rozbity) novy az za HD_SHIELD_LOCKOUT_MS
    bool m_enraged = false;
    bool m_appliedEnrage = false;
    bool m_taunted = false;     // cil dala provokace tanku (assassin ho nemeni)
    uint32 m_tauntLeft = 0;     // assassina provokace drzi jen HD_ASSASSIN_TAUNT_MS, pak zas hrdina
    uint32 m_assassinTimer = 0;

    // Doba debuffu pro klienta (HdGame::QueueAuraTime): po slotech kouzlo a cas konce (ms hry).
    void ReportAuraTimes(uint32 diff);
    uint32 m_auraTimer = 0;
    std::map<uint8, std::pair<uint32, uint32>> m_auraEnds;
};

#endif
