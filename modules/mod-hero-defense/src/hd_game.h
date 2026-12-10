/*
 * Hero Defense - stav cele hry.
 *
 * HdGame vlastni AI hradu: hrad je aktivni objekt (jeho okoli zustava
 * nactene) a dostava udalosti o vyvolanych nepratelich, takze je prirozenym
 * domovem hry. Hra drzi areny, ridi vlnu a hlida HP hradu.
 *
 * Areny lezi v kruhu kolem hradu (viz HERO_DEFENSE_PLAN.md, cast Mapa).
 * Aktivnich je jen tolik, kolik je potreba. Obsazuji se naproti ceste bosse:
 * nejdriv areny 4 a 5, pak 3 a 6, 2 a 7, nakonec 1 a 8.
 *
 * Hraci: v lobby se pripojuji u Game mastera. Spusteni hry jim pridali areny v poradi
 * obsazovani (prvni pripojeny dostane arenu 4) a zapne tolik aren, kolik je hracu. Hrac,
 * ktery behem hry vypadne, si arenu drzi; dokud neni online, vlny do ni nechodi.
 * Vysledky her a hracu se zapisuji do databaze characters (zebricek).
 *
 * Kde je co (trida HdGame je rozdelena do souboru podle temat, refactoring 19. 11. 2026):
 *   hd_game.cpp             konstrukce, hlavni smycka (Update), hrad, hraci, start a konec hry, areny
 *   hd_game_data.cpp        nacitani tabulek z databaze (vlny, jednotky, nastaveni, loot)
 *   hd_game_wave.cpp        prubeh vlny a boss kola, cheaty vln, zatezovy test, souhrn a log vlny
 *   hd_game_loot.cpp        loot z nepratel a bosse, truhla po vlne, Cerny trh
 *   hd_game_hero.cpp        dovednosti a bonusy class, vybava, reset hrdiny, smrt a oziveni, bonus poskozeni
 *   hd_game_pause.cpp       pauza s hlasovanim
 *   hd_game_client.cpp      zpravy klientovi a addonu: HUD, oznameni, debuffy, role, varovani na zemi, prikazy
 *   hd_game_combat.cpp      pravidla boje, pripsani poskozeni a zabiti, meric, hledani jednotek a nepratel
 *   hd_game_spell_text.cpp  rozpis poskozeni kouzel hrdiny (popis kouzla v klientu)
 *   hd_game_tower.cpp       jednotky hrace: stavba, vylepseni, prodej
 *   hd_game_autofight.cpp   Auto boj hrdiny
 *   hd_game_internal.h      pomocne funkce sdilene mezi temito soubory
 */

#ifndef HERO_DEFENSE_GAME_H
#define HERO_DEFENSE_GAME_H

#include "hd_arena.h"
#include "hd_items.h"
#include <set>

namespace HeroDefense
{
    enum HdPhase
    {
        HD_PHASE_LOBBY      = 0,    // hraci se pripojuji, ladeni (vlna, boss, zed) jde i tak
        HD_PHASE_RUNNING    = 1     // hra bezi: plati pravidla aren a pocitaji se vysledky
    };

    // Kus ve spolecne bance (hd_game_bank.cpp): sablona, modifikatory (jako HdItems::IdsOf) a kdo ho vlozil.
    struct HdBankItem
    {
        uint32 id;
        uint32 entry;
        std::vector<uint32> ids;
        std::string from;
    };

    // Hrac ve hre. Statistiky jsou za aktualni hru a na konci se zapisou do zebricku.
    struct HdPlayerSlot
    {
        ObjectGuid guid;
        std::string name;
        uint8 arena;            // index do aren, HD_ARENA_NONE v lobby
        uint32 kills;           // zabiti nepratele (hrdinou, mazlickem nebo vezi)
        uint32 leaks;           // nepratele z jeho areny, kteri dosli k hradu
        uint32 heroDamage = 0;  // poskozeni nepratel hrdinou (a mazlickem)
        uint32 towerDamage = 0; // poskozeni nepratel jeho vezemi
        uint32 goldEarned = 0;  // goldy za zabiti (copper)
        uint32 goldSpent = 0;   // goldy za veze (copper)
        // Prijem (changelog 104): koupene urovne Pokladnice, zaplaceno za ne a vyplaceny prijem (copper).
        uint8 incomeLevel = 0;
        uint32 incomeInvested = 0;
        uint32 incomeEarned = 0;
        uint8 marketSlots = 0;  // koupene sloty nabidky Cerneho trhu, navic k HD_MARKET_SLOTS_START
        bool autoFight = false; // Auto boj (tlacitko na spodni liste, UpdateAutoFight)
        bool autoAttacking = false; // auto utok zapnul Auto boj (vypne ho, kdyz neni cil)
        // Mereni balancu (LogWave): hodnoty po minule vlne, do tabulky jde jen rozdil za vlnu.
        uint32 loggedHero = 0, loggedTower = 0, loggedKills = 0, loggedLeaks = 0;
        // Okno Poskozeni (addon Meter.lua): hrdina a jednotky hrace podle jmena, za vlnu a za hru.
        struct MeterEntry
        {
            std::string name;
            uint32 wave = 0;
            uint32 game = 0;
            bool hero = false;
        };
        std::vector<MeterEntry> meter;
        std::string meterSent;  // posledni poslany obsah (posila se jen pri zmene)
    };

    // Role jednotky do popisu (lista, panel): "Lecitel: ... " / "Tank: ... " / "".
    // Odolnost vlny do oznameni: ", odolnost fyzicka 30 %, magicka 0 %" nebo "" (zadna).
    inline std::string HdResistText(HdWaveInfo const& wave)
    {
        if (!wave.armorPct && !wave.resistPct)
            return "";
        return ", odolnost fyzicka " + std::to_string(wave.armorPct) + " %, magicka " + std::to_string(wave.resistPct) + " %";
    }

    // Vlastnosti nepratel do oznameni a nahledu vlny: "regenerace, zurivost" nebo "".
    inline std::string HdTraitText(uint32 traits)
    {
        static struct { uint32 bit; char const* name; } const names[] = {
            { HD_TRAIT_SPLIT, "rozpad" }, { HD_TRAIT_REGEN, "regenerace" }, { HD_TRAIT_ENRAGE, "zurivost" },
            { HD_TRAIT_HEALER, "lecitele" }, { HD_TRAIT_SHIELD, "stitonosi" }, { HD_TRAIT_ASSASSIN, "assassini" },
            { HD_TRAIT_ELITE, "minibossove" }, { HD_TRAIT_RANGED, "strelci" }, { HD_TRAIT_WEAKEN, "oslabovaci" },
            { HD_TRAIT_STUN, "omraceni" }, { HD_TRAIT_BLAST, "vybuchy" } };
        std::string text;
        for (auto const& n : names)
            if (traits & n.bit)
                text += (text.empty() ? "" : ", ") + std::string(n.name);
        return text;
    }

    // Skupiny vlny navic do oznameni a nahledu: "2 Gnoll Assassin, 2 Centaur Mystic" nebo "".
    inline std::string HdGroupsText(HdWaveInfo const& wave)
    {
        std::string text;
        for (HdWaveGroup const& g : wave.groups)
            text += (text.empty() ? "" : ", ") + std::to_string(g.count) + " " + g.name;
        return text;
    }

    // Pred roli typ utoku (HERO_DEFENSE_BALANCE.md), u jednotek, ktere utoci.
    inline std::string HdUnitRoleText(HdTowerStats const& stats)
    {
        std::string text;
        if (stats.damageMax || stats.abDamageMax)
            text = stats.magic ? "Magicky utok. " : "Fyzicky utok. ";
        if (stats.healHp)
            return text + "Lecitel: kazdych " + std::to_string(stats.healMs / 1000) + " s leci " + std::to_string(stats.healHp)
                + (stats.tier >= 2 ? " HP dvema nejvic zranenym jednotkam. " : " HP nejvic zranene jednotce. ");
        if (stats.tank)
            return text + "Tank: jde do prvni linie a provokuje nepratele. ";
        return text;
    }

    class HdGame
    {
    public:
        explicit HdGame(Creature* pCastle);
        ~HdGame();

        void Update(uint32 const diff);

        // ---- hraci a hra -------------------------------------------------

        // Vraci nullptr pri uspechu, jinak duvod pro hrace.
        char const* Join(Player* pPlayer);
        char const* Leave(Player* pPlayer);
        char const* StartGame();
        // Start hry z lobby a ukonceni rozehrane hry: jediny hrac online rozhoduje sam, vice hracu
        // hlasuje stejne jako o pauze (HD_PAUSE_VOTE_PCT, HD_PAUSE_VOTE_MS).
        char const* ProposeStart(Player* pPlayer);
        char const* ProposeEnd(Player* pPlayer);
        // Konec hry: zapise vysledek do zebricku a vrati se do lobby.
        // save = false: bez zapisu do zebricku a do exportu balancu (vyvojarsky prikaz DEV;end).
        void EndGame(char const* result, bool save = true);

        bool IsRunning() const { return m_phase == HD_PHASE_RUNNING; }
        bool IsJoined(ObjectGuid guid) const { return FindSlot(guid) != nullptr; }
        uint8 GetPlayerArena(ObjectGuid guid) const;
        std::vector<HdPlayerSlot> const& GetPlayers() const { return m_players; }
        uint32 GetWaves() const { return m_waves; }

        // Pravidla poskozeni: v arene smi nepritele zranit jen hrac te areny (hrdina, mazlicek)
        // a jeho veze, mimo areny (perimetr u hradu, cesta bosse) kterykoli hrac, ale zadna vez.
        // V lobby plati vse (ladeni).
        bool CanDamage(uint8 enemyArena, bool enemyInArena, Unit* pAttacker) const;
        // Jednotka hrace (i vyvolana jednotkou) utoci magicky (typ utoku linie), jinak false.
        bool AttackIsMagic(Unit* pAttacker);
        // Typ poskozeni jednotky hrace (i vyvolane): fyzicky, magicky nebo neredukovatelny (nemrtvi).
        HdDamageType AttackType(Unit* pAttacker);
        // Arena, ve ktere vez stoji, nebo HD_ARENA_NONE.
        uint8 GetTowerArena(ObjectGuid tower) const;
        // Varianta veze z tabulek hd_tower a hd_tower_ability (nacte se pri prvnim pouziti a pri
        // spusteni hry), nullptr, kdyz v tabulce neni.
        HdTowerStats const* GetTowerStats(uint32 entry);
        // Role linie (HdUnitRole) podle jeji zakladni jednotky, HD_UR_NONE, kdyz linie v tabulce neni.
        uint8 LineRole(uint8 line)
        {
            HdTowerStats const* stats = GetTowerStats(HdLineBase(line));
            return stats ? stats->role : uint8(HD_UR_NONE);
        }
        // Mozna vylepseni varianty (radky s parent = entry), v poradi cisel.
        std::vector<HdTowerStats const*> GetUpgrades(uint32 entry);
        // Staty konkretni jednotky: jeji varianta vcetne hodnosti (poskozeni, zivoty, leceni). Kde jde
        // o boj jednotky, pouzivat tohle misto GetTowerStats(GetTowerVariant(...)).
        HdTowerStats const* GetUnitStats(Creature* pTower);
        HdConfig const& Config() const { return m_config; }
        // Encyklopedie (hd_wiki.cpp): tabulky hry do objektu bez hradu (jen data, zadna hra) a vlny z nich.
        void LoadWikiData() { LoadConfig(); LoadWaves(); LoadTowerStats(); }
        std::vector<HdWaveInfo> const& WaveTable() const { return m_waveTable; }
        // Hodnost jednotky (0 = zadna), cena dalsi hodnosti a jestli ji jde koupit (hd_config.unit_rank_*).
        uint32 GetTowerRank(ObjectGuid tower) const;
        uint32 RankCost(HdTowerStats const& stats) const;
        bool CanRankUp(Creature* pTower);
        // Arena veze nebo jednotky vyvolane vezi (vojak, Kodo, Ent), jinak HD_ARENA_NONE.
        uint8 GetUnitTowerArena(Creature* pCreature) const;

        // Statistiky: kdo zabil nepritele (hrac, jeho mazlicek nebo vez) a z ci areny dosel
        // nepritel k hradu.
        // Zabiti take vyplati odmenu nepritele: goldy (copper) a XP.
        // fromArena: nepritel uz utekl z te areny k hradu: goldy dostane cele hrac te areny, zabijak
        // jen XP (backlog 71; driv napul), a nepadne z nej zadny predmet (backlog 67).
        void CreditKill(Unit* pKiller, Creature* pVictim, uint32 bounty, uint32 xp, uint8 fromArena = HD_ARENA_NONE);
        // Poskozeni nepritele (uz po pravidlech aren), do statistik hrace: hrdina nebo veze.
        void CreditDamage(Unit* pAttacker, uint32 damage);
        // Nepritel z areny dosel k hradu a ubere mu damage HP (hrac areny dostane notifikaci).
        void CreditLeak(uint8 arena, uint32 damage);
        // O kolik % vic poskozeni dava jednotka: hrdina v aure sve Enhancement Spire.
        uint32 DamageBonusPct(Unit* pAttacker);
        // Casti bonusu hrdiny: level (hd_config.hero_damage_level_pct) a zbran/hul (za bod DPS).
        uint32 HeroLevelBonusPct(Player* pPlayer) const;
        uint32 HeroWeaponBonusPct(Player* pPlayer) const;
        // Bonus hrdiny k poskozeni (% ve hd_enemyAI::DamageTaken) po castech: rozpis v popisu kouzla.
        struct HeroBonus
        {
            uint32 level = 0, weapon = 0, talent = 0, aura = 0, horn = 0;
            uint32 Total() const { return level + weapon + talent + aura + horn; }
        };
        HeroBonus HeroBonusParts(Player* pPlayer);
        // Kouzla hrdinu z knizek (hd_spellbook.cpp): zive jednotky hrace do r yd od bodu (ve hre jen z jeho
        // areny, ne padle) a nepratele, na ktere hrdina smi (jeho arena, v boss kole i linka bosse).
        std::vector<Creature*> PlayerUnitsNear(ObjectGuid owner, float x, float y, float r);
        // Nepratele hrdiny podle pravidel poskozeni (CanDamage): jeho arena, nepratele vsech aren na
        // finalni ceste k hradu (ty smi kdokoli) a v boss kole linka bosse. Nejblizsi prvni.
        std::vector<Creature*> HeroEnemiesNear(Player* pPlayer, float x, float y, float r);
        // Nepratele kolem nepritele (sireni DoTu, vybuch jedu): v arene jen z te areny, na finalni
        // ceste nepratele vsech aren na finalni ceste, na lince bosse jeji. Nejblizsi prvni.
        std::vector<Creature*> EnemiesAroundEnemy(uint8 arena, bool inArena, float x, float y, float r);
        // Strela strelce (HD_TRAIT_RANGED): kouzlo pro vizual podle nepritele (tabulka hd_enemy_shot),
        // jinak sip HD_SPELL_ENEMY_SHOT.
        uint32 EnemyShot(uint32 entry) const;
        // Schopnost nepritele (HD_TRAIT_STUN, HD_TRAIT_BLAST, HD_TRAIT_WEAKEN) zasahla tolik jednotek
        // a hrdinu: soucet za vlnu jde do centralniho logu (LogWave), at je videt, co schopnosti delaji.
        void NoteEnemyCast(uint32 trait, uint32 units, uint32 heroes);
        // Vsichni zivi nepratele do r od bodu (vsechny areny, finalni cesty i linka bosse), nejblizsi prvni.
        std::vector<Creature*> EnemiesNear(float x, float y, float r);
        // Hrac, ktery jednotku postavil (verejne pro hd_enemy: trinket Kamen strazce).
        static ObjectGuid UnitOwner(Creature* pUnit);

        // ---- vlna --------------------------------------------------------

        // Ve hre spusti dalsi vlnu hned (bez odpoctu), v lobby vlnu 1 (ladeni).
        void StartWave();
        void StopWave();
        // Cheaty pro testy (Tester): zabije (odstrani) nepratele bezici vlny bez odmen,
        // vlna pak skonci normalne (ve hre pak stavebni faze). Boss se zabije,
        // ve hre je to tedy vyhra.
        void CheatKillWave();
        // Radek dat Hero Defense (SMSG_DBLOOKUP) vsem hracum na mape (efekty klienta: varovani, HFX).
        static void SendData(Map* pMap, std::string const& text);
        // Ukonci bezici vlnu a hned spusti dalsi (ve hre dalsi v poradi, v lobby vlnu 1).
        void CheatNextWave();
        // Ukonci bezici vlnu (i bosse) a hned spusti vlnu cislo wave (hd_wave.wave), ve hre i v lobby.
        // Hra pak pokracuje dalsi vlnou v poradi. Level a goldy doplni ostatni cheaty.
        void CheatJumpToWave(uint32 wave);
        // Hrad na 1 HP: prvni nepritel, ktery k nemu dojde, ho znici (test prohry).
        void CheatCastleLow() { m_castle->SetHealth(1); }
        // Zatezovy test: HD_STRESS_COUNT nepratel vlny 1 v kazde arene (v lobby se zapne
        // vsech 8 aren), bez poskozeni hradu a bez odmen. Do Server.log jde kazdych 5 s pocet
        // nepratel a delka ticku mapy (prumer a maximum), na konci souhrn.
        void CheatStressTest();
        // Nepritel z areny dosel na jeji vychod (do oblasti hradu): hrac te areny za tuto
        // vlnu truhlu nedostane. Hlasi hd_enemyAI.
        void OnArenaBreached(uint8 arena);
        // Nepritel zemrel nebo zmizel.
        void OnEnemyGone(Creature* pCreature);

        // ---- boss --------------------------------------------------------

        // Boss jde po sve ceste od zavodiste k hradu. Neni build faze, jednotky vsech aren bojuji
        // na jeho lince. Mechaniky z hd_boss_ability (hd_boss.h). Posledni vlna hry: zabiti je vyhra,
        // prichod k hradu prohra. Boss uprostred hry (vlna 10, 20): po zabiti dalsi vlny, u hradu
        // ubere castle_damage (0 = polovinu zivotu hradu). Bez vlny (ladeni u strazce) vychozi hodnoty.
        void StartBossRun(HdWaveInfo const* wave = nullptr);
        // Bezici boss je posledni vlna hry (jeho zabiti je vyhra).
        bool IsFinalBoss() const { return !IsRunning() || m_nextWave >= m_waveTable.size(); }

        // ---- hrad --------------------------------------------------------

        void InitCastle();
        // Vola nepritel, ktery dosel k hradu a vybuchl.
        void CastleHit(uint32 damage);

        // ---- areny -------------------------------------------------------

        // Zmeni pocet aktivnich aren (0 az HD_ARENA_COUNT). Bezici vlnu zrusi.
        void SetActiveArenas(uint8 count);
        uint8 GetActiveArenas() const { return m_activeCount; }
        // HD_ARENA_BOSS = linka bosse (boss kolo: jednotky vsech aren bojuji tam).
        HdArena* GetArena(uint8 index)
        {
            if (index == HD_ARENA_BOSS)
                return &m_bossLane;
            return index < m_arenas.size() ? &m_arenas[index] : nullptr;
        }

        // ---- jednotky (HERO_DEFENSE_UNITS.md) ------------------------------------------------

        // Bezi vlna nebo boss kolo: jednotky jdou naproti nepratelum a bojuji.
        bool IsFighting() const { return m_waveRunning || !m_boss.IsEmpty(); }
        // Pauza (hlasovani hracu, hd_game_pause.cpp): stoji vlny, nepratele, veze, jednotky.
        bool IsPaused() const { return m_paused; }
        bool IsBossFight() const { return !m_boss.IsEmpty(); }
        // Konec kola: vsechny jednotky (i padle) zpet na sve pole s plnymi zivoty.
        void ResetUnits();
        // Boss kolo: jednotky ze vsech aktivnich aren do formace na linku bosse.
        void SendUnitsToBoss();
        // Zivoty nepratele z vlny po uprave hd_config.enemy_health_pct a podle prumerneho levelu
        // hrdinu ve hre (enemy_health_level_pct za kazdy level nad 1).
        uint32 EnemyHealth(uint32 base) const;
        // Rana nepritele podle hd_config.enemy_damage_pct (0 zustava 0 = nebojuje).
        uint32 EnemyDamage(uint32 base) const;
        uint32 AverageHeroLevel() const;
        // Smi nepritel dane areny (HD_ARENA_BOSS = boss) utocit na hrace? V arene jen jeji hrac,
        // boss a nepritel, ktery z areny prosel (finalni cesta, inArena false): kazdy hrac ve hre
        // (backlog 37: jinak sel slepe k hradu kolem hrdinu, kteri ho zastavovali). Mimo hru kdokoli.
        bool CanEnemyAttackPlayer(uint8 enemyArena, Player* pPlayer, bool inArena = true) const;
        // Prvni obsazovana arena (4), kterou dostane hrac, ktery hraje sam.
        HdArena& GetFirstArena() { return m_arenas[m_order[0]]; }

        // ---- veze --------------------------------------------------------

        // Postavi vez na pole aktivni areny, nad kterym stoji. Vrati nullptr, kdyz se
        // povedlo, jinak duvod pro hrace. Kdyz hra bezi, jen ve vlastni arene stavitele.
        char const* PlaceTower(Creature* pTower, Player* pBuilder);
        void OnTowerGone(Creature* pTower);
        void DemolishTowers();
        // Vylepseni a prodej veze (panel veze v addonu). Vraci nullptr pri uspechu, jinak duvod.
        // Ve hre jen vlastni vez ve vlastni arene, ve stavebni fazi (jako stavba, hd_config).
        char const* UpgradeTower(Player* pPlayer, Creature* pTower, uint32 toEntry);
        char const* SellTower(Player* pPlayer, Creature* pTower);
        // Kolik hrac za vez zaplatil (stavba a vylepseni) a kolik dostane za prodej.
        uint32 GetTowerInvested(ObjectGuid tower) const;
        // Varianta veze (hd_tower.entry): zaznam veze se pri vylepseni nemeni, jen tahle.
        uint32 GetTowerVariant(Creature* pTower) const;
        uint32 GetTowerSellValue(ObjectGuid tower) const;

        // Zprava addonu od hrace ("HD<TAB>..." z SendAddonMessage): I info o vybrane vezi,
        // U;entry vylepseni, X prodej. Vez je cil hrace (1.12 nema v Lua guid jednotky).
        void HandleAddon(Player* pPlayer, std::string const& message);
        // Pokladnice (prikaz addonu "invest", tlacitko pod goldy): koupi hraci dalsi uroven prijmu.
        // Jen ve hre a kdyz jde stavet (stavebni faze). Vraci chybu, nebo nullptr.
        char const* Invest(Player* pPlayer);

        // Doba debuffu na nepratelich pro ukazatele zivotu v klientu (benilla hero_defense/bars.rs):
        // nepritel hlasi novou nebo obnovenou auru, hra posle davku vsem hracum (FlushAuraTimes).
        void QueueAuraTime(ObjectGuid guid, uint8 slot, uint32 spellId, int32 remainMs, int32 maxMs);
        // Role nepritele pro ikonu u ukazatele zivotu (radek ER;guid,role;..., HdEnemyRole). Posila
        // se pri vyvolani a kazdych HD_ROLE_RESEND_MS znovu pro vsechny zive (pozdni prihlaseni).
        // champion = elita na zavolani (HD_TRAIT_CHAMPION): za roli jde znak E, klient ji da zlaty ramecek.
        void QueueRole(ObjectGuid guid, char role, bool champion = false);
        // Pomocnici bosse na jeho lince (draci: draceta assassin): count nepratel entry kolem bodu,
        // jdou po hrdinech (traits), pak dal k hradu. Konci se smrti bosse.
        void SpawnBossAdds(uint32 entry, uint32 count, uint32 traits, uint32 health, uint32 damage, float x, float y, float z);

        // ---- varovani na zemi (krok 2) a znacky nad jednotkami --------------
        // Posle obrazec vsem hracum na mape (radek TG v SMSG_DBLOOKUP), vrati jeho id. id != 0
        // nahradi drivejsi obrazec se stejnym id (napr. pruh charge, ktery sleduje hrdinu).
        uint32 Telegraph(HdTelegraph const& t, uint32 id = 0);
        // Zrusi obrazec (id 0 = vsechny).
        void ClearTelegraph(uint32 id);
        // Velka cervena sipka nad jednotkou (cil mechaniky bosse) na ms; 0 = pryc.
        void MarkUnit(ObjectGuid guid, uint32 ms);
        // Hlaska do banneru pod listou hradu jen jednomu hraci (kind jako Announce, HdNotice), i do
        // jeho chatu (chat nullptr = stejny text, "" = do chatu nic).
        void Notify(Player* pPlayer, std::string const& text, char kind = 'W', char const* chat = nullptr);
        // Tester: vsechny tvary kolem hrace (kruh, plnici se kruh, pruh, vysec, sipka nad nim).
        void CheatTelegraphDemo(Player* pPlayer);

        // ---- testovaci zed a ladeni --------------------------------------

#if HD_TOWER_MAZE  // testovaci zed statickych vezi (hd_defs.h)
        void ToggleWall();
#endif
        void ToggleBounds();

    private:
        // Radek dat Hero Defense (SMSG_DBLOOKUP) vsem hracum na mape hradu.
        void SendDataToMap(std::string const& text);
        uint32 m_telegraphId = 0;
        void FlushAuraTimes();
        std::string m_auraTimes;
        // Bonus k poskozeni hrdiny do popisu kouzel v klientu (radek HB), posledni poslany.
        void SendHeroBonus(Player* pPlayer);
        // Rozpis poskozeni kouzel hrdiny do popisu kouzla (klient spell_text.rs): radek SD;kouzlo;text,
        // jen zmenene (a kazdych 30 s znovu, novy klient po prihlaseni).
        void SendSpellDamage(Player* pPlayer);
        std::map<ObjectGuid, std::map<uint32, std::pair<std::string, uint32>>> m_spellDamageSent;
        std::map<ObjectGuid, std::pair<std::string, uint32>> m_heroBonusSent;  // radek, cas odeslani
        // Po bossovi uprostred hry: zivi hrdinove k vychodu sve areny (jednotky ResetUnits).
        // outsideOnly: po obycejne vlne jen ti, kteri ve sve arene nejsou (dobijeli uprchliky u hradu,
        // backlog 68); padly hrdina ozije ve sve arene sam (UpdateDeadHeroes).
        void ReturnHeroes(bool outsideOnly = false);
        void FlushRoles();
        void ResendRoles(uint32 diff);
        std::string m_roles;
        uint32 m_roleTimer = 0;
        // Nepratele bezici vlny k vyvolani v kazde arene (hlavni a skupiny promichane).
        std::vector<HdSpawnSpec> m_spawnList;
        void BuildSpawnList(HdWaveInfo const& wave);

        // i-ta aktivni arena v poradi obsazovani
        HdArena& ActiveArena(uint8 i) { return m_arenas[m_order[i]]; }
        HdPlayerSlot* FindSlot(ObjectGuid guid);
        HdPlayerSlot const* FindSlot(ObjectGuid guid) const;
        // Hrac, kteremu arena patri, je online (jinak do ni vlny nechodi).
        bool ArenaHasOnlinePlayer(uint8 arena) const;
        bool AnyPlayerOnline() const;
        void SaveResult(char const* result);
        // Hrac, kteremu se pocita cin jednotky (hrac, jeho mazlicek nebo jeho vez); tower = true
        // pro vez. Prazdne guid, kdyz jednotka zadnemu hraci nepatri.
        ObjectGuid ResolveOwner(Unit* pUnit, bool& tower) const;
        // Stav pro addon HeroDefense (horni lista, statistiky): hracum ve hre a hracum u hradu.
        // result = konec hry (vyhra, prohra, ukonceno), posila se jeste se seznamem hracu.
        void SendHud(char const* result = nullptr);
        // Casti SendHud (hd_game_client.cpp).
        std::vector<std::string> HudSharedLines(bool counting, int32& bossDist);
        // Radky O: hraci online na serveru, kteri nejsou v lobby (jen ve fazi lobby).
        std::vector<std::string> HudOnlineLines() const;
        bool HudEnforceRules(Player* pPlayer);
        void SendHudPosition(Player* pPlayer, int32 bossDist);
        void SendBuildList(Player* pPlayer);
        uint32 CountEnemies() const;

        // Nacte vlny z tabulky hd_wave; false, kdyz je prazdna nebo chybi.
        bool LoadWaves();
        // Nacte varianty vezi z tabulek hd_tower a hd_tower_ability.
        void LoadTowerStats();
        // Casti LoadTowerStats (hd_game_data.cpp), v tomto poradi.
        bool LoadTowerRows();
        void ComputeTowerTiers();
        void LoadUnitRoles();
        void LoadUnitStats();
        // Panel veze v addonu (zprava V a moznosti O), V;0 = cil neni vez.
        void SendTowerInfo(Player* pPlayer, Creature* pTower);
        // Muze hrac s vezi zachazet (vylepseni, prodej)? nullptr = ano, jinak duvod.
        char const* CanManageTower(Player* pPlayer, Creature* pTower);
        // Hrac, ktery vez postavil (prazdne guid u vezi zatezoveho testu).
        static ObjectGuid GetTowerOwner(Creature* pTower);
        // Veze hrace s danou schopnosti (ve vsech arenach).
        std::vector<std::pair<Creature*, HdTowerStats const*>> PlayerTowersWith(ObjectGuid owner, HdAbility ability);
        // Nacte nastaveni z tabulky hd_config (chybejici hodnoty zustanou vychozi).
        void LoadConfig();
        // Spusti vlnu m_nextWave (normalni nebo boss) a posune se na dalsi.
        void StartWaveAt(size_t index);
        // Oznameni vsem hracum ve hre do banneru pod listou hradu (yell hradu na areny nedoleti,
        // v chatu zustane jako yell hradu). kind pro addon: W vlna a info, A assassini, B boss,
        // E konec hry (barva a doba banneru). display (model nepritele v banneru) a roles (ikony
        // roli, znaky HdEnemyRole) jen u ohlaseni vlny.
        void Announce(std::string const& text, char kind = 'W', uint32 display = 0, std::string const& roles = "");
        // Zvuk vsem hracum hry: addon zahraje soubor podle jmena (Sounds.lua, zprava SND;jmeno).
        void Sound(char const* name);

        // Hrdina na zacatku hry od zacatku: level 1, XP 0, bez kouzel od Spell mastera (zustanou
        // zakladni kouzla class), plne HP a mana. Gear zustava. HERO_DEFENSE_HEROES.md, faze 2.
        static void ResetHero(Player* pPlayer);

        // ---- truhla po vlne (hero_defense_loot.sql) ------------------------

        // Kazdy hrac ve hre (online), z jehoz areny ve vlne zadny nepritel neprosel, dostane
        // u vychodu sve areny truhlu: goldy podle vlny (hd_wave.chest_gold), svitek zkusenosti
        // a kus gearu. Obsah se losuje hned, pro nej. Kazdemu hraci posle oznameni konce vlny
        // (s truhlou nebo bez), `tail` je konec zpravy (stavebni faze).
        void SpawnChests(HdWaveInfo const& wave, std::string const& tail);
        // Nevybrane truhly pryc (konec dalsiho kola nebo hry). Vybrana truhla zmizi sama.
        void DespawnChests();
        std::vector<ObjectGuid> m_chests;

        // ---- prijem (changelog 104, hd_game_loot.cpp) ------------------------
        // Po kazde vlne (krome posledni) dostane kazdy hrac ve hre prijem, i kdyz mu nepritel prosel:
        // zaklad podle vlny (hd_config income_base, income_step_waves) + koupene urovne Pokladnice.

        // Zakladni prijem po vlne `wave` a prijem hrace po ni (copper, cele goldy).
        uint32 BaseIncome(uint32 wave) const;
        uint32 IncomeOf(HdPlayerSlot const& slot, uint32 wave) const;
        // Vlna, po ktere prijde pristi vyplata (bezici, jinak dalsi), a kolik vyplat do konce hry zbyva.
        uint32 IncomeWave() const;
        uint32 IncomePayoutsLeft() const;
        // Vyplati hraci prijem po vlne a vrati castku (0 = hrac bez areny). PayIncomeAll: vsem online
        // s hlaskou do chatu (konec boss kola, tam neni osobni oznameni konce vlny).
        uint32 PayIncome(Player* pPlayer, HdPlayerSlot& slot, uint32 wave);
        void PayIncomeAll(uint32 wave);
        // Radek IN pro addon (okenko s goldy): prijem, uroven Pokladnice, cena a zisk dalsi urovne.
        void SendIncome(Player* pPlayer, HdPlayerSlot const& slot) const;
        void LoadIncome();
        std::vector<HdIncomeLevel> m_incomeLevels;  // z hd_income, nacteno pri spusteni hry

        // ---- Cerny trh (changelog 77, hero_defense_market.sql) -------------
        // Obchodnik v kazde arene hrace ve hre (od startu do konce hry), obchoduje jen s hracem sve
        // areny. Nabidka (HdItems::RollMarket) pro kazdeho hrace na kazdou stavebni fazi (start hry,
        // konec vlny i bosse), uroven podle nasledujici vlny (MarketWave). Koupene kusy z nabidky zmizi.
        // Kusu je tolik, kolik ma hrac slotu nabidky (MarketSlots): dalsi slot si kupuje u obchodnika jako
        // posledni polozku seznamu (ITEM_HD_MARKET_SLOT za MarketSlotPrice, hd_items.h HD_MARKET_SLOT*).
        // Vedle nej stoji Vyvolavac elit (m_championCallers), vznika a mizi s nim.
        void SpawnMerchants();
        void DespawnMerchants();
        void RefreshMarket(uint32 wave);
        uint32 MarketWave() const;
        uint32 MarketSlots(ObjectGuid player) const;
        uint32 MarketSlotPrice(ObjectGuid player) const;    // dalsi slot v copperech
        void BuyMarketSlot(Player* pPlayer, Creature* pVendor);
        std::map<ObjectGuid, ObjectGuid> m_merchants;                   // obchodnik -> hrac areny
        std::map<ObjectGuid, std::vector<HdMarketOffer>> m_market;      // hrac -> nabidka
    public:
        // Hooky jadra (hd_hooks.cpp HdMarketList, HdMarketBuy): okno obchodu a nakup.
        void MarketList(Player* pPlayer, Creature* pVendor);
        void MarketBuy(Player* pPlayer, Creature* pVendor, uint32 item, uint8 bag, uint8 slot);
        // Nova nabidka obchodnika hracovy areny za HD_MARKET_REFRESH_GOLD (addon "MF", tlacitko v okne
        // obchodu). Vraci chybu pro hrace, nullptr = hotovo (okno obchodu dostane novy seznam).
        char const* MarketRefresh(Player* pPlayer);
        // Spolecna banka (backlog 73, hd_game_bank.cpp): prikazy addonu BK (cely seznam), BD;taska;slot
        // (vlozit kus z batohu) a BW;id (vybrat). Vraci chybu pro hrace, nullptr = hotovo.
        char const* BankCommand(Player* pPlayer, std::string const& text);
    private:
        char const* BankDeposit(Player* pPlayer, uint8 bag, uint8 slot);
        char const* BankWithdraw(Player* pPlayer, uint32 id);
        void SendBank(Player* pPlayer) const;
        // Radek addonu a (kdyz neni prazdna) zprava do chatu vsem hracum hry.
        void BankTell(std::string const& line, std::string const& chat = "") const;
        // Start a konec hry: banka prazdna.
        void ClearBank();
        std::vector<HdBankItem> m_bank;
        uint32 m_bankNextId = 1;

        // ---- elita na zavolani (changelog 30, hd_game_champion.cpp) ----------
        // Vyvolavac elit stoji v kazde arene hrace vedle Cerneho trhu (SpawnMerchants). Hrac si u nej ve
        // stavebni fazi zavola elitu do pristi vlny: jeden nahodny nepritel jeho areny (i miniboss vlny,
        // boss ne) ma hd_config champion_health_pct zivotu a champion_damage_pct rany, da
        // champion_reward_pct goldu a XP a po smrti v arene vzdy kus vybavy s lepsi raritou
        // (HD_DROP_CHAMPION). Zavolani plati na jednu vlnu a nejde vzit zpet. Jde az do vlny
        // champion_from_wave a pozdejsich (11: po prvnim bossovi).
    public:
        // Rozhovor Vyvolavace elit (hd_gossip.cpp): proc si hrac elitu u tohoto NPC zavolat nemuze
        // (prazdne = muze), a zavolani samo (prazdne = hotovo; oznameni a zvuk vsem hracum hry).
        std::string CanCallChampion(Player* pPlayer, Creature* pCaller) const;
        std::string CallChampion(Player* pPlayer, Creature* pCaller);
        // Vlna, do ktere by elita prisla (dalsi v poradi); nullptr = zadna uz neprijde.
        HdWaveInfo const* ChampionWave() const;
    private:
        // Zacatek vlny (po BuildSpawnList): kazdemu hraci, ktery si elitu zavolal, vylosuje nepritele
        // z vlny. SpawnSpecFor: nepritel k vyvolani v arene, elita uz se svymi nasobky.
        void PickChampions();
        HdSpawnSpec SpawnSpecFor(uint8 arena, uint32 index) const;
        std::set<ObjectGuid> m_championCalls;                   // hraci s elitou zavolanou na pristi vlnu
        std::vector<int32> m_championPick;                      // po arenach: poradi nepritele ve vlne, -1 = zadna
        std::map<ObjectGuid, ObjectGuid> m_championCallers;     // Vyvolavac elit -> hrac areny

        // ---- drop z nepratel (hero_defense_loot.sql, hd_loot_item) ----------
        // Zabiti nepritele (hrdinou i vezi) muze dat kus gearu do mrtvoly: sance je XP za zabiti /
        // hd_config.loot_xp (v prumeru jeden kus za loot_xp XP) x stesti (HD_LUCK_DROP_DIV), u bezneho
        // nepritele jeste x hd_config.loot_normal_pct (miniboss vlny ma sanci celou, changelog 30). Elita
        // na zavolani (traits s HD_TRAIT_CHAMPION, ne jeji mensi kusy po rozpadu) da kus vzdy. Kus vybere
        // HdItems::Pick (hd_items.h, HERO_DEFENSE_ITEMS.md): slot, ktery hrdina nosi, uroven podle vlny a
        // stesti, rarita podle stesti a vlny. Lootuje hrac, kteremu zabiti patri. Mrtvola s lootem zustane
        // v arene, dokud neni vylootena nebo nezacne dalsi vlna (konec hry). Nacita se pri spusteni hry.
        void LoadLoot();
        void RollLoot(Player* pPlayer, Creature* pVictim, uint32 xp, uint32 traits);
        void UpdateLootCorpses();       // vylootene mrtvoly pryc (kazdou sekundu)
        void DespawnLootCorpses();      // vsechny pryc (nova vlna, konec hry)
        std::vector<ObjectGuid> m_lootCorpses;
        // Boss: zabity boss dropne vzdy 1 az 2 kusy (HdItems::Pick s vahami bosse, kazdy pro classu
        // nahodneho hrace). O kazdy kus se hraci ve hre automaticky hodi kostkou 1-100 (jako /roll,
        // vysledky do chatu vsem), hazi jen ti, jejichz classa kus unese. Vyherce ho dostane do batohu.
        void BossLoot(Creature* pBoss);
        // Cislo vlny pro uroven itemu (bezici nebo posledni vlna, v lobby posledni spustena).
        uint32 WaveNo() const;
        // Padli hrdinove: jak dlouho uz lezi (ozivi se po HD_HERO_RESPAWN_MS u vychodu sve areny).
        std::map<ObjectGuid, uint32> m_heroDeadMs;
        // Padli hrdinove: ve ktere vlne (m_waves) padli; jina vlna = hned ozivit (i po prihlaseni).
        std::map<ObjectGuid, uint32> m_heroDeathWave;
        void UpdateDeadHeroes(uint32 diff);
    public:
        // Misto u hrbitova za hradem (Spirit Healer): dist od hradu ve smeru HD_SPIRIT_ANGLE.
        HdPoint SpiritPoint(float dist) const;
    private:
        // Auto boj: hrdina sam utoci a sesila na nepratele kolem sebe v sve arene (HERO_DEFENSE_HEROES.md).
        void UpdateAutoFight();
        void AutoFight(Player* pPlayer, HdPlayerSlot& slot);
        void SendAutoFight(Player* pPlayer, HdPlayerSlot const& slot) const;
        // Okno Poskozeni (addon Meter.lua): poskozeni hrdiny a jednotek hrace za vlnu a za hru.
        void SendMeter(Player* pPlayer, HdPlayerSlot& slot);
        std::string UnitMeterName(Creature* pUnit);
        // Zacatek vlny i bosse: cas vlny, radek Exportu balancu, okno Poskozeni za vlnu od nuly.
        void BeginWaveStats();
        // Skupina hracu hry (party, nad MAXGROUPSIZE raid): kvuli hodu o loot bosse (Need / Greed /
        // Pass). Vznikne pri startu hry, drzi i po konci (dobihajici hody), dalsi start ji postavi znovu.
        void FormGroup();
        Group* GetGameGroup() const;
        uint32 m_groupId = 0;
        uint32 m_autoTimer = 0;
        std::vector<bool> m_breached;   // podle areny: ve vlne nekdo prosel na vychod (bez truhly)
        std::vector<bool> m_cleared;    // podle areny: ve vlne uz vycistena (rychlost hrdiny, backlog 21)
        // Arena bez nepratel v ni, nepratele jinde jeste jsou: jeji hrdina dostane na chvili rychlost.
        void CheckClearedArenas();
        // Konec vlny (i bosse): rychlost i hrdinum, jejichz arena byla posledni (sam hrac ji jinak nedostal,
        // changelog 78), at dobehnou k Cernemu trhu.
        // gameStart: i v prvni stavebni fazi po startu hry (changelog 123), jen s jinou hlaskou.
        void WaveEndSpeed(bool gameStart = false);
        // Rychlost po konci vlny (WaveEndSpeed): nasadit hrdinovi, kazdou sekundu doplnit tem, kdo ji nemaji
        // (ozivli, po pauze), a vypnout vsem (odpocet na 5 s, zacatek vlny, konec hry).
        void ApplyWaveEndSpeed(Player* pPlayer);
        void UpdateWaveEndSpeed();
        void StopWaveEndSpeed();
        bool m_waveEndSpeed = false;
        // Goldy za uprchliky zabite spoluhraci (CreditKill), hlaska se posila souhrnne se SendHud:
        // hrac -> (goldy copper, pocet).
        std::map<ObjectGuid, std::pair<uint32, uint32>> m_leakShare;
        void FlushLeakShare();
        // READY (backlog 69): hraci, kteri ve stavebni fazi zmackli tlacitko READY (addon "RD", druhy stisk
        // to vezme zpet). Kdyz jsou pripraveni vsichni hraci online ve hre, dalsi vlna zacne hned (Update).
        // Stav posila addonu SendReady ("RD;ukazat;pripraveno;hracu;ja"), se zacatkem vlny se nuluje.
        std::set<ObjectGuid> m_ready;
        bool Counting() const { return IsRunning() && !m_waveRunning && m_boss.IsEmpty() && m_nextWaveTimer >= 0; }
        void ToggleReady(Player* pPlayer);
        bool AllReady() const;
        void SendReady(Player* pPlayer) const;

        Creature* m_castle;
    public:
        // Hrac a jednotka na mape hradu podle GUID (nullptr = hrac neni online, jednotka neexistuje).
        // Verejne pro hd_shaman (totemy, stity).
        Player* FindPlayer(ObjectGuid guid) const { return HdMapPlayer(m_castle->GetMap(), guid); }
        Creature* FindCreature(ObjectGuid guid) const { return m_castle->GetMap()->GetCreature(guid); }
        // Hraci hry, kteri jsou online (hlasovani o pauze; boss: hra jednoho hrace, HD_BOSS_SOLO_PCT).
        uint32 OnlinePlayerCount() const;
    private:
        HdPhase m_phase;
        std::vector<HdPlayerSlot> m_players;    // poradi pripojeni
        time_t m_startedAt;
        uint32 m_waves;                         // spustene vlny v aktualni hre
        std::vector<HdWaveInfo> m_waveTable;    // z hd_wave, nacteno pri spusteni hry
        std::map<uint32, uint32> m_enemyShots;  // nepritel -> strela, z hd_enemy_shot (s vlnami)
        size_t m_nextWave;                      // index dalsi vlny do m_waveTable
        int32 m_nextWaveTimer;                  // ms do dalsi vlny; -1 = neodpocitava se
        HdWaveInfo m_current;                   // prave bezici vlna
        std::map<uint32, HdTowerStats> m_towerStats;    // z hd_tower podle entry veze
        std::map<ObjectGuid, uint32> m_towerInvested;   // goldy zaplacene za vez (ve hre)
        std::map<ObjectGuid, uint32> m_towerVariant;    // vylepsena vez: jeji varianta (hd_tower.entry)
        std::map<ObjectGuid, uint32> m_towerRank;       // hodnost jednotky (jen kdyz nejakou ma)
        std::map<std::pair<uint32, uint32>, HdTowerStats> m_rankedStats;    // (varianta, hodnost) -> staty s hodnosti
        bool m_towerStatsLoaded;
        std::vector<HdArena> m_arenas;   // index 0 = arena 1
        std::vector<uint8> m_order;      // poradi obsazovani (indexy do m_arenas)
        HdArena m_bossLane;              // pozice 0 kruhu, slouzi jen ke geometrii cesty bosse
        ObjectGuid m_boss;
        uint8 m_activeCount;
        uint32 m_toSpawn;
        uint32 m_spawnTimer;
        bool m_waveRunning;
        // Zatezovy test (CheatStressTest): mereni ticku mapy.
        struct StressStats
        {
            bool on = false;
            uint32 elapsed = 0;     // ms od startu testu
            uint32 window = 0;      // ms v aktualnim 5s okne
            uint32 ticks = 0, sum = 0, max = 0;             // okno
            uint32 totalTicks = 0, totalSum = 0, totalMax = 0, peakEnemies = 0;
        } m_stress;
        void UpdateStress(uint32 diff);
        // Souhrn kola do chatu hracum (HERO_DEFENSE_UNITS.md, ladeni): delka, zabiti, pruniky, padle jednotky.
        uint32 m_waveStartedAt = 0;     // getMSTime() startu vlny
        bool m_waveLogged = true;       // radek Exportu balancu za tuto vlnu uz je (LogWave jen jednou)
        // Vykon serveru za vlnu (refactoring krok 4): delka ticku mapy behem boje a nejvic nepratel
        // najednou, na konci vlny radek do HeroDefense.log (LogWave). Tick vyrazne nad intervalem mapy
        // (MapUpdateInterval v mangosd.conf) = server nestiha.
        struct WaveTicks
        {
            uint32 ticks = 0, sum = 0, max = 0, peakEnemies = 0;
        } m_waveTicks;
        // Schopnosti nepratel za vlnu (NoteEnemyCast): kolikrat je seslali a kolik cilu zasahli.
        struct WaveCasts
        {
            uint32 stuns = 0, stunUnits = 0, stunHeroes = 0;
            uint32 blasts = 0, blastUnits = 0, blastHeroes = 0;
            uint32 weakens = 0, weakenUnits = 0;
        } m_waveCasts;
        uint32 m_waveGone = 0;          // nepratel, kteri ve vlne zmizeli (zabiti i pruniky)
        uint32 m_waveLeaks = 0;
        void SendWaveSummary();
        // Mereni balancu (HERO_DEFENSE_BALANCE.md, krok 0): po kazde vlne radek za kazdeho hrace do
        // tabulky hd_balance_wave v databazi characters.
        void LogWave();
        bool m_wallOn;
        bool m_boundsOn;
        uint32 m_hudTimer = 0;
        HdConfig m_config;

        // ---- pauza s hlasovanim --------------------------------------------------------------
        // Pauzu i pokracovani navrhne kterykoli hrac ve hre (addon "PZ"), ostatni hlasuji ("PV;1"
        // nebo "PV;0") HD_PAUSE_VOTE_MS. Projde, kdyz pro je aspon HD_PAUSE_VOTE_PCT % hracu online ve
        // hre (nahoru). Pauza stoji nejvys HD_PAUSE_MAX_MS, pak (nebo po odhlasovani) odpocet
        // HD_PAUSE_RESUME_MS a hra pokracuje. Behem souboje s bossem pauza nejde. Pri pauze stoji
        // odpocet stavby, vlny, nepratele, veze a jednotky (jejich AI), oziveni a regenerace many;
        // hrdinove chodi, ale nebojuji (nepratele jsou pro hrace nenapadnutelni, poskozeni krome
        // duelu hracu je 0), stavet se neda. Stav posila addonu SendPause ("PZ").
        struct PauseVote
        {
            bool active = false;
            bool pause = true;          // true = navrh pauzy, false = navrh pokracovat
            // O cem se hlasuje: P pauza, R pokracovani, S start hry (v lobby), E ukonceni hry
            // (changelog 70). U S a E se `pause` nepouziva.
            char kind = 'P';
            std::string initiator;
            std::set<ObjectGuid> yes, no;
            uint32 msLeft = 0;
        };
        PauseVote m_vote;
        bool m_paused = false;
        uint32 m_pauseMs = 0;           // jak dlouho pauza trva
        uint32 m_resumeMs = 0;          // odpocet do pokracovani (0 = neodpocitava)
        std::map<ObjectGuid, uint32> m_voteCooldown;    // hrac -> ms do dalsiho navrhu
        std::vector<ObjectGuid> m_pauseImmune;          // nepratele, kterym pauza dala IMMUNE_TO_PLAYER
        uint32 m_voteSendMs = 0;        // hlasovani o startu: do dalsiho odeslani stavu (v lobby HUD pauzu neposila)
        char const* ProposePause(Player* pPlayer);
        char const* BeginVote(Player* pPlayer, char kind, char const* what);
        void CastPauseVote(Player* pPlayer, bool yes);
        void CheckPauseVote();
        void UpdatePause(uint32 diff);
        void SetPaused(bool on);
        void SendPause(bool force = false);
        void TellPlayers(std::string const& text);
    };

    // Bezi pauza hry v instanci, ve ktere objekt je (pro AI nepratel, vezi a jednotek a hooky
    // jadra). Kazda instance ma vlastni hru a vlastni pauzu (changelog 45).
    bool HdGamePaused(WorldObject const* pObject);
    // Bonus class hrdiny na statech (Melee tank: vic zivotu), jednou na objekt hrace.
    void HdEnsureClassSkills(Player* pPlayer);
    void HdEnsureClassBonus(Player* pPlayer);

    // Hlaska hraci do banneru pod listou hradu (addon HeroDefense, zprava N) a do jeho chatu,
    // misto maleho cerveneho textu SendNotification. kind: W info (zlute), X chyba (cervene,
    // kratce), A assassini, B boss, E konec hry. chat: nullptr = do chatu stejny text, "" = nic.
    void HdNotice(Player* pPlayer, std::string const& text, char kind = 'W', char const* chat = nullptr);
    // Radek pro addon HeroDefense (CHAT_MSG_ADDON s prefixem HD) jednomu hraci.
    void HdSendAddonTo(Player* pPlayer, std::string const& message);

    // Hra, kterou ridi dany hrad, nebo nullptr (definovano v hero_defense.cpp).
    HdGame* GetCastleGame(Creature* pCastle);
    // Hra hradu do HD_HUD_RANGE od objektu (hrac, obchodnik), nebo nullptr (hero_defense.cpp).
    HdGame* HdGameNear(WorldObject* pObject);
}

#endif
