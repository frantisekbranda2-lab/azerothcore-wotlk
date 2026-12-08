/*
 * Hero Defense - zpravy klientovi a addonu: HUD, oznameni, doby debuffu, role jednotek,
 * varovani na zemi, prikazy z addonu. Cast tridy HdGame (hd_game.h) a volne funkce HeroDefense.
 */

#include "hd_compat.h"
#include "Chat.h"
#include "Bag.h"
#include "Corpse.h"
#include "Group.h"
#include "hd_game.h"
#include "hd_game_internal.h"
#include "hd_talent.h"
#include "hd_spellbook.h"
#include "hd_items.h"
#include "hd_enemy.h"
#include "hd_boss.h"
#include "hd_log.h"
#include "ObjectAccessor.h"
#include <algorithm>
#include <shared_mutex>

using namespace HeroDefense;

// ---- zpravy addonu a oznameni -------------------------------------------------------------------

// Zprava addonu: radek chatu v jazyce LANG_ADDON ve tvaru "prefix<TAB>zprava" (stejne v 1.12
// i 3.3.5a). Odesilatel je sam prijemce (klient pred udalosti CHAT_MSG_ADDON zjistuje jmeno
// odesilatele, sve zna hned).
void HeroDefense::HdSendAddon(Player* pPlayer, std::string const& message)
{
    std::string const text = std::string("HD\t") + message;
    WorldPacket data;
    ChatHandler::BuildChatPacket(data, CHAT_MSG_PARTY, LANG_ADDON, pPlayer, pPlayer, text);
    pPlayer->GetSession()->SendPacket(&data);
}

void HeroDefense::HdSendAddonTo(Player* pPlayer, std::string const& message)
{
    if (pPlayer && pPlayer->GetSession())
        HdSendAddon(pPlayer, message);
}

void HeroDefense::HdNotice(Player* pPlayer, std::string const& text, char kind, char const* chat)
{
    if (!pPlayer || !pPlayer->GetSession())
        return;
    HdSendAddon(pPlayer, std::string("N;") + kind + ";" + text);
    // Do chatu systemovou zpravou (historie a log), barvou jako banner. Systemova zprava se
    // v chatu neformatuje, "%" muze zustat.
    std::string const line = chat ? std::string(chat) : text;
    if (line.empty())
        return;
    char const* color = "ffd100";
    if (kind == 'A' || kind == 'B' || kind == 'X')
        color = "ff4d4d";
    else if (kind == 'E')
        color = "ffffff";
    HdSysText(pPlayer, (std::string("|cff") + color + line + "|r").c_str());
}

void HdGame::Notify(Player* pPlayer, std::string const& text, char kind, char const* chat)
{
    HdNotice(pPlayer, text, kind, chat);
}

void HdGame::Sound(char const* name)
{
    std::string const message = std::string("SND;") + name;
    for (HdPlayerSlot const& slot : m_players)
        HdSendAddonTo(FindPlayer(slot.guid), message);
}

// Notifikace hracum ve hre: banner pod listou hradu, kresli ho addon. Zprava N;druh;text, u ohlaseni
// vlny NW;druh;display;role;text (model nepritele a ikony roli v banneru).
void HdGame::Announce(std::string const& text, char kind, uint32 display, std::string const& roles)
{
    std::string const message = (display || !roles.empty())
        ? std::string("NW;") + kind + ";" + std::to_string(display) + ";" + roles + ";" + text
        : std::string("N;") + kind + ";" + text;
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            HdSendAddon(pPlayer, message);
    // Chat 1.12 pripoji text zakriceni k formatovacimu retezci (ChatFrame.lua, format): "%" v textu
    // ("odolnost 30 %") by skoncil chybou "invalid option in format", "%%" se ukaze jako "%".
    std::string yell;
    for (char c : text)
    {
        yell += c;
        if (c == '%')
            yell += '%';
    }
    m_castle->Yell(yell.c_str(), LANG_UNIVERSAL);
}

void HdGame::TellPlayers(std::string const& text)
{
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
            HdSysText(pPlayer, ("|cffffd100Pauza:|r " + text).c_str());
}

// ---- READY: dalsi vlna hned, kdyz jsou pripraveni vsichni (backlog 69) ---------------------------

void HdGame::ToggleReady(Player* pPlayer)
{
    ObjectGuid const guid = pPlayer->GetGUID();
    if (!FindSlot(guid) || !Counting())
    {
        Notify(pPlayer, "READY jde zmacknout jen ve hre ve stavebni fazi.", 'X');
        SendReady(pPlayer);
        return;
    }
    bool const ready = !m_ready.count(guid);
    if (ready)
        m_ready.insert(guid);
    else
        m_ready.erase(guid);
    uint32 count = 0, online = 0;
    for (HdPlayerSlot const& slot : m_players)
        if (FindPlayer(slot.guid))
        {
            ++online;
            count += uint32(m_ready.count(slot.guid));
        }
    // Ostatnim do chatu, kdo je pripraven; tlacitko s poctem hned vsem (jinak az s HUD za sekundu).
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pOther = FindPlayer(slot.guid))
        {
            if (ready && pOther != pPlayer)
                HdSysText(pOther, "|cffffd100READY:|r " + std::string(pPlayer->GetName().c_str()) + " je pripraven ("
                    + std::to_string(count) + "/" + std::to_string(online) + ").");
            SendReady(pOther);
        }
}

bool HdGame::AllReady() const
{
    bool any = false;
    for (HdPlayerSlot const& slot : m_players)
        if (FindPlayer(slot.guid))
        {
            if (!m_ready.count(slot.guid))
                return false;
            any = true;
        }
    return any;
}

void HdGame::SendReady(Player* pPlayer) const
{
    // RD;ukazat 0/1;pripraveno;hracu online ve hre;ja 0/1. Ukazat = hrac je ve hre a bezi odpocet stavby.
    ObjectGuid const guid = pPlayer->GetGUID();
    bool joined = false;
    uint32 count = 0, online = 0;
    for (HdPlayerSlot const& slot : m_players)
    {
        joined = joined || slot.guid == guid;
        if (FindPlayer(slot.guid))
        {
            ++online;
            count += uint32(m_ready.count(slot.guid));
        }
    }
    char buf[64];
    snprintf(buf, sizeof(buf), "RD;%u;%u;%u;%u", joined && Counting() ? 1u : 0u, count, online,
        m_ready.count(guid) ? 1u : 0u);
    HdSendAddon(pPlayer, buf);
}

// ---- HUD a prikazy z addonu ---------------------------------------------------------------------

// Zpravy (pole oddelena strednikem, cte je addon/HeroDefense/HeroDefense.lua):
//   S;faze;vlna;vln;odpocet;nepratel;hp;maxhp;boss;hracu;moje arena;vysledek
//     faze L lobby, R hra, E konec hry; odpocet v s do dalsi vlny, -1 = neodpocitava se;
//     moje arena 0 = hrac neni ve hre
//   P;poradi;jmeno;arena;dmg hrdiny;dmg vezi;goldy ziskane;goldy utracene;goldy ted;zabiti;pruniky;online
//   B;pocet;rasa   a za nim pocet radku
//   T;poradi;jmeno (= jmeno kouzla stavby);cena;dmg min;dmg max;interval ms;dosah;splash radius;splash %;popis
//     veze, ktere hrac umi stavet (kouzla jeho rasy stavby), pro listu vezi
//   V;... panel vybrane veze (SendTowerInfo), posila se i na pozadani addonu (HandleAddon)
//   IN;prijem;uroven;nejvyssi;cena;zisk;zbyva vyplat;zaklad;odmena za cistou vlnu;propadla
//     prijem hrace, Pokladnice a odmena za pristi vlnu (SendIncome, jen ve hre)
//   OL;celkem;od;jmeno:class;jmeno:class;...
//     jen v lobby: hraci, kteri jsou na serveru online, ale do lobby se nepripojili (karta Hraci
//     v addonu je ukazuje zvlast pod pripojenymi). Seznam muze prijit ve vice zpravach; "od" je
//     poradi prvniho jmena zpravy (od 1), zprava s od = 1 zacina novy seznam. Bez nikoho OL;0;1.
//     Ne "O": tak zacina radek moznosti vylepseni jednotky (SendTowerInfo) a addon by je spletl.
// Dalsi zpravy mimo SendHud: N;druh;text (notifikace, Announce), L;hp (prunik z hracovy areny).

// Radky O: vsichni hraci ve svete (na cele mape i mimo ni), kteri nejsou pripojeni do lobby.
// Zprava addonu ma nejvys 255 znaku, proto po HD_ONLINE_PER_LINE jmenech (jmeno ma nejvys 12 znaku).
std::vector<std::string> HdGame::HudOnlineLines() const
{
    static constexpr size_t HD_ONLINE_PER_LINE = 12;
    static constexpr size_t HD_ONLINE_MAX = 60;

    std::vector<std::pair<std::string, uint32>> online;
    {
        std::shared_lock<std::shared_mutex> lock(*HashMapHolder<Player>::GetLock());
        for (auto const& item : ObjectAccessor::GetPlayers())
        {
            Player* pPlayer = item.second;
            if (!pPlayer || !pPlayer->IsInWorld() || IsJoined(pPlayer->GetGUID()))
                continue;
            online.emplace_back(pPlayer->GetName(), uint32(pPlayer->getClass()));
        }
    }
    std::sort(online.begin(), online.end());
    size_t const total = online.size();
    if (online.size() > HD_ONLINE_MAX)
        online.resize(HD_ONLINE_MAX);

    std::vector<std::string> lines;
    for (size_t from = 0; from < online.size() || lines.empty(); from += HD_ONLINE_PER_LINE)
    {
        std::string line = "OL;" + std::to_string(total) + ";" + std::to_string(from + 1);
        for (size_t i = from; i < online.size() && i < from + HD_ONLINE_PER_LINE; ++i)
            line += ";" + online[i].first + ":" + std::to_string(online[i].second);
        lines.push_back(line);
    }
    return lines;
}

void HdGame::SendHud(char const* result)
{
    Map* map = m_castle->GetMap();
    bool const counting = Counting();
    int32 const timer = counting ? (m_nextWaveTimer + 999) / 1000 : -1;
    char const phase = result ? 'E' : (IsRunning() ? 'R' : 'L');

    std::vector<std::string> playerLines;
    char buf[512];
    for (size_t i = 0; i < m_players.size(); ++i)
    {
        HdPlayerSlot const& slot = m_players[i];
        Player* pPlayer = HdMapPlayer(map, slot.guid);
        // Po prihlaseni nemaji kouzla modifikatory vylepseni z knizek: nastavit znovu.
        if (pPlayer && IsRunning())
            HdSpellbook::Update(pPlayer, IsFighting());     // vylepseni na hraci, vybery za level
        if (pPlayer)
            HdItems::Update(pPlayer, WaveNo(), this);       // modifikatory novych kusu, staty z itemu, trinkety
        // Posledni pole: class hrace (1 Melee, 3 Ranged, 7 Shaman, 8 Spell, 9 DoT), 0 offline; lobby v addonu.
        snprintf(buf, sizeof(buf), "P;%u;%s;%u;%u;%u;%u;%u;%u;%u;%u;%u;%u", uint32(i + 1), slot.name.c_str(),
            slot.arena == HD_ARENA_NONE ? 0u : uint32(slot.arena + 1), slot.heroDamage, slot.towerDamage,
            slot.goldEarned, slot.goldSpent, pPlayer ? pPlayer->GetMoney() : 0u, slot.kills, slot.leaks,
            pPlayer ? 1u : 0u, pPlayer ? uint32(pPlayer->getClass()) : 0u);
        playerLines.push_back(buf);
    }

    // Radky stejne pro vsechny: nahled dalsi vlny, minimapa aren, boss.
    int32 bossDist = -1;
    std::vector<std::string> sharedLines = HudSharedLines(counting, bossDist);
    if (phase == 'L')
        for (std::string const& line : HudOnlineLines())
            sharedLines.push_back(line);

    for (auto const& ref : map->GetPlayers())
    {
        Player* pPlayer = ref.GetSource();
        if (!pPlayer || !pPlayer->IsInWorld())
            continue;
        HdEnsureClassBonus(pPlayer);    // Melee (warrior) tank: +HD_WARRIOR_HEALTH_PCT % zivotu
        SendHeroBonus(pPlayer);         // bonus k poskozeni do popisu kouzel (klient)
        SendSpellDamage(pPlayer);       // rozpis poskozeni kouzel do popisu (klient)
        if (HudEnforceRules(pPlayer))
            continue;
        bool const joined = IsJoined(pPlayer->GetGUID());
        if (!joined && !pPlayer->IsWithinDist2d(m_castle->GetPositionX(), m_castle->GetPositionY(), HD_HUD_RANGE))
            continue;
        uint8 const arena = GetPlayerArena(pPlayer->GetGUID());
        // Predposledni pole: 1 = tento hrac je v lobby nebo ve hre (tlacitka lobby v addonu).
        // Posledni: 1 = ted jde stavet a vylepsovat (stavebni faze nebo build_during_wave), 0 = bezi vlna.
        bool const buildNow = !m_paused && (!IsRunning() || m_config.buildDuringWave || !IsFighting());
        snprintf(buf, sizeof(buf), "S;%c;%u;%u;%d;%u;%u;%u;%u;%u;%u;%s;%u;%u", phase, m_waves, uint32(m_waveTable.size()),
            timer, CountEnemies(), m_castle->GetHealth(), m_castle->GetMaxHealth(), m_boss.IsEmpty() ? 0u : 1u,
            uint32(m_players.size()), arena == HD_ARENA_NONE ? 0u : uint32(arena + 1), result ? result : "",
            joined ? 1u : 0u, buildNow ? 1u : 0u);
        HdSendAddon(pPlayer, buf);
        for (std::string const& line : playerLines)
            HdSendAddon(pPlayer, line);
        for (std::string const& line : sharedLines)
            HdSendAddon(pPlayer, line);
        SendHudPosition(pPlayer, bossDist);
        // Stav Auto boje (tlacitko na spodni liste): F;1 zapnuto, F;0 vypnuto.
        if (HdPlayerSlot* slot = FindSlot(pPlayer->GetGUID()))
        {
            SendAutoFight(pPlayer, *slot);
            SendMeter(pPlayer, *slot);      // okno Poskozeni (Meter.lua)
            SendIncome(pPlayer, *slot);     // prijem a Pokladnice (okenko s goldy)
        }
        else
            HdSendAddon(pPlayer, "F;0");
        SendReady(pPlayer);                 // tlacitko READY (Ready.lua)

        SendBuildList(pPlayer);

        // Panel veze: vez, kterou ma hrac v cili (prubezne obnoveni ceny prodeje a moznosti).
        Unit* pTarget = pPlayer->GetTarget().IsCreature() ? map->GetCreature(pPlayer->GetTarget()) : nullptr;
        if (pTarget && HdIsTower(pTarget->GetEntry()))
            SendTowerInfo(pPlayer, pTarget->ToCreature());
    }
}

// Radky HUD stejne pro vsechny hrace: nahled dalsi vlny (W), minimapa aren (A), boss (BH).
// bossDist: vzdalenost bosse od hradu v yd, -1 = boss neni.
std::vector<std::string> HdGame::HudSharedLines(bool counting, int32& bossDist)
{
    // Nahled dalsi vlny (addon Hud.lua): ve stavebni fazi, W;0 = neni co ukazat.
    // W;vlna;nazev;pocet;HP;rychlost x100;poskozeni hradu;odmena (copper);boss;fyzicka odolnost %;magicka odolnost %
    std::vector<std::string> sharedLines;
    char buf[512];
    if (counting && m_nextWave < m_waveTable.size())
    {
        HdWaveInfo const& w = m_waveTable[m_nextWave];
        uint32 const health = EnemyHealth(w.health) * (w.boss ? uint32(std::max<size_t>(1, m_players.size())) : 1u);  // jako ve vlne
        // 12. pole: skupiny navic a vlastnosti ("2 Gnoll Assassin; regenerace"), bez stredniku.
        std::string extra = HdGroupsText(w);
        std::string const traits = HdTraitText(w.traits);
        if (!traits.empty())
            extra += (extra.empty() ? "" : ", ") + traits;
        snprintf(buf, sizeof(buf), "W;%u;%s;%u;%u;%u;%u;%u;%u;%u;%u;%s", w.wave, w.name.c_str(), w.TotalCount(), health,
            uint32(w.speed * 100.0f + 0.5f), w.castleDamage, w.bounty, w.boss ? 1u : 0u, w.armorPct, w.resistPct, extra.c_str());
        sharedLines.push_back(buf);
    }
    else
        sharedLines.push_back("W;0");

    // Minimapa aren (addon Hud.lua): A;arena;smer ve stupnich od cesty bosse;nepratel;aktivni;prunik
    float const castleO = m_castle->GetOrientation();
    for (uint8 i = 0; i < m_arenas.size(); ++i)
    {
        bool active = false;
        if (IsRunning())
            for (uint8 a = 0; a < m_activeCount && a < m_order.size(); ++a)
                if (m_order[a] == i)
                    active = true;
        HdArena const& arena = m_arenas[i];
        float const deg = HdNormalizeAngle(arena.GetDirection() - castleO) * 180.0f / M_PI_F;
        snprintf(buf, sizeof(buf), "A;%u;%.0f;%u;%u;%u", uint32(i + 1), deg, arena.EnemyCount(), active ? 1u : 0u,
            (i < m_breached.size() && m_breached[i]) ? 1u : 0u);
        sharedLines.push_back(buf);
    }
    // Boss na sve ceste: vzdalenost od hradu (yd), -1 = neni.
    bossDist = -1;
    // HP bosse (addon: docasny panel pod HP hradu): BH;hp;maxhp;jmeno, BH;0 = boss neni.
    std::string bossLine = "BH;0";
    if (!m_boss.IsEmpty())
        if (Creature* pBoss = FindCreature(m_boss))
        {
            bossDist = int32(pBoss->GetDistance2d(m_castle->GetPositionX(), m_castle->GetPositionY()));
            if (pBoss->IsAlive())
            {
                snprintf(buf, sizeof(buf), "BH;%u;%u;%s", pBoss->GetHealth(), pBoss->GetMaxHealth(), pBoss->GetName().c_str());
                bossLine = buf;
            }
        }
    sharedLines.push_back(bossLine);
    return sharedLines;
}

// Pravidla hlidana se zpravou HUD: hrdina ve hre bez nesmrtelnosti GM, postava hrace v oblasti hry.
// true = hrac se vraci k hradu (HUD mu ted nejde).
bool HdGame::HudEnforceRules(Player* pPlayer)
{
    // Hrdina ve hre muze padnout i na GM uctu: GM.CheatGod ho drzi na 1 HP a vmangos ho zapina
    // pri kazdem prihlaseni (StartGame ho vypne jen jednou). Hrac znovu pripojeny do bezici hry.
    if (IsRunning() && pPlayer->GetCommandStatus(CHEAT_GOD) && IsJoined(pPlayer->GetGUID()))
        HdSetCheatGod(pPlayer, false);
    // Hranice hry: ziva postava hrace (ne GM ucet) mimo oblast hry se vrati k hradu.
    if (pPlayer->GetSession()->GetSecurity() == SEC_PLAYER && pPlayer->IsAlive() && !pPlayer->IsBeingTeleported()
        && !pPlayer->IsWithinDist2d(m_castle->GetPositionX(), m_castle->GetPositionY(), HD_LEASH_RANGE))
    {
        HdPoint const p = SpiritPoint(HD_SPIRIT_RESPAWN_DIST);
        pPlayer->NearTeleportTo(p.x, p.y, p.z + 0.5f, HdNormalizeAngle(m_castle->GetOrientation() + HD_SPIRIT_ANGLE + M_PI_F));
        Notify(pPlayer, "Oblast hry je kolem hradu, vracis se k nemu.", 'X');
        return true;
    }
    return false;
}

// Minimapa: poloha hrace (M) a ostatnich hrdinu (MO).
void HdGame::SendHudPosition(Player* pPlayer, int32 bossDist)
{
    float const castleO = m_castle->GetOrientation();
    char buf[512];
    // Poloha hrace v souradnicich hradu (dopredu = smer cesty bosse, doleva), natoceni ve
    // stupnich od smeru hradu a vzdalenost bosse: M;dopredu;doleva;natoceni;boss
    {
        float const dx = pPlayer->GetPositionX() - m_castle->GetPositionX();
        float const dy = pPlayer->GetPositionY() - m_castle->GetPositionY();
        float const fwd = dx * cos(castleO) + dy * sin(castleO);
        float const left = -dx * sin(castleO) + dy * cos(castleO);
        float const facing = HdNormalizeAngle(pPlayer->GetOrientation() - castleO) * 180.0f / M_PI_F;
        snprintf(buf, sizeof(buf), "M;%.0f;%.0f;%.0f;%d", fwd, left, facing, bossDist);
        HdSendAddon(pPlayer, buf);
    }
    // Ostatni hrdinove v lobby nebo ve hre na minimape: MO;dopredu,doleva,class;... (jen MO = nikdo)
    {
        std::string others = "MO";
        for (HdPlayerSlot const& other : m_players)
        {
            if (other.guid == pPlayer->GetGUID())
                continue;
            Player* pOther = FindPlayer(other.guid);
            if (!pOther || !pOther->IsInWorld())
                continue;
            float const dx = pOther->GetPositionX() - m_castle->GetPositionX();
            float const dy = pOther->GetPositionY() - m_castle->GetPositionY();
            snprintf(buf, sizeof(buf), ";%.0f,%.0f,%u", dx * cos(castleO) + dy * sin(castleO),
                -dx * sin(castleO) + dy * cos(castleO), uint32(pOther->getClass()));
            others += buf;
        }
        HdSendAddon(pPlayer, others);
    }
}

// Jednotky, ktere hrac umi stavet (B a radky T).
void HdGame::SendBuildList(Player* pPlayer)
{
    char buf[512];
    // Veze, ktere hrac umi stavet (kouzla jeho rasy stavby).
    std::vector<std::string> towerLines;
    char const* race = "";
    for (uint8 i = 0; i < HD_LINE_COUNT; ++i)
    {
        HdTowerLine const& line = HD_LINES[i];
        if (!pPlayer->HasSpell(line.spell))
            continue;
        race = HD_RACE_NAMES[i / HD_LINES_PER_RACE];
        HdTowerStats const* stats = GetTowerStats(HdLineBase(i));
        // Popis s roli a zivoty jednotky (HERO_DEFENSE_UNITS.md).
        std::string desc;
        if (stats)
            desc = HdUnitRoleText(*stats) + std::to_string(stats->health) + " HP. " + stats->description;
        snprintf(buf, sizeof(buf), "T;%u;%s;%u;%u;%u;%u;%.0f;%.0f;%u;%s", uint32(towerLines.size() + 1), line.name,
            stats ? stats->cost : 0u, stats ? stats->damageMin : 0u, stats ? stats->damageMax : 0u,
            stats ? stats->intervalMs : 0u, stats ? stats->range : 0.0f, stats ? stats->splashRadius : 0.0f,
            stats ? stats->splashPct : 0u, desc.c_str());
        towerLines.push_back(buf);
    }
    snprintf(buf, sizeof(buf), "B;%u;%s", uint32(towerLines.size()), race);
    HdSendAddon(pPlayer, buf);
    for (std::string const& line : towerLines)
        HdSendAddon(pPlayer, line);
}

void HdGame::HandleAddon(Player* pPlayer, std::string const& message)
{
    ObjectGuid const target = pPlayer->GetTarget();
    Creature* pTower = target.IsCreature() ? FindCreature(target) : nullptr;
    if (pTower && !HdIsTower(pTower->GetEntry()))
        pTower = nullptr;

    // Pauza (Pause.lua): navrh pauzy nebo pokracovani, hlas pro / proti.
    if (message == "PZ")
    {
        if (char const* error = ProposePause(pPlayer))
            Notify(pPlayer, error, 'X');
        return;
    }
    if (message == "PV;1" || message == "PV;0")
    {
        if (!m_vote.active)
            Notify(pPlayer, "Zadne hlasovani nebezi.", 'X');
        CastPauseVote(pPlayer, message[3] == '1');
        return;
    }

    // READY: hrac je pripraven na dalsi vlnu (Ready.lua), druhy stisk to vezme zpet.
    if (message == "RD")
    {
        ToggleReady(pPlayer);
        return;
    }

    // Auto boj: prepinac z tlacitka na spodni liste (Layout.lua).
    if (message == "F")
    {
        HdPlayerSlot* slot = FindSlot(pPlayer->GetGUID());
        if (!slot)
        {
            Notify(pPlayer, "Auto boj jde zapnout jen ve hre.", 'X');
            HdSendAddon(pPlayer, "F;0");
            return;
        }
        slot->autoFight = !slot->autoFight;
        if (!slot->autoFight)
            AutoFight(pPlayer, *slot);  // vypne auto utok, ktery zapnul
        SendAutoFight(pPlayer, *slot);
        return;
    }

    char const* reason = nullptr;
    if (message.size() > 2 && message[0] == 'U' && message[1] == ';')
        reason = UpgradeTower(pPlayer, pTower, uint32(std::strtoul(message.c_str() + 2, nullptr, 10)));
    else if (message == "X")
    {
        reason = SellTower(pPlayer, pTower);
        if (!reason)
            pTower = nullptr;
    }
    else if (message.size() > 2 && message[0] == 'Z' && message[1] == ';')
    {
        // Test vizualu kouzla (/hdvis v addonu, jen v lobby): nejblizsi vez hrace "vystreli"
        // kouzlo na jeho cil (nebo na nej), at jde rychle zkusit, co klient ukaze.
        if (IsRunning())
            return;
        char const* rest = message.c_str() + 2;
        char* end = nullptr;
        uint32 const spellId = uint32(std::strtoul(rest, &end, 10));
        bool const start = end && *end == ';' && end[1] == '1';
        Creature* pCaster = nullptr;
        float best = 40.0f;
        for (HdArena const& arena : m_arenas)
            for (auto const& tower : arena.GetTowers())
                if (Creature* pTower = FindCreature(tower.first))
                    if (pTower->GetDistance2d(pPlayer) < best)
                    {
                        best = pTower->GetDistance2d(pPlayer);
                        pCaster = pTower;
                    }
        Unit* pTarget = target.IsEmpty() ? nullptr : HdMapUnit(m_castle->GetMap(), target);
        if (!pTarget || pTarget == pCaster)
            pTarget = pPlayer;
        if (!pCaster)
        {
            Notify(pPlayer, "Zadna vez do 40 yd.", 'X');
            return;
        }
        HdVisualTest(pCaster, pTarget, spellId, start);
        return;
    }
    else if (message != "I")
        return;

    if (reason)
        Notify(pPlayer, reason, 'X');
    SendTowerInfo(pPlayer, pTower);
}

// ---- doba debuffu pro klienta -------------------------------------------------
// 1.12 posila dobu aury jen vlastnim auram hrace (SMSG_UPDATE_AURA_DURATION), u nepratel ji klient
// nezna. Klient Benilla ji kresli jako hodiny na ikone debuffu nad ukazatelem zivotu
// (hero_defense/bars.rs). Radek v SMSG_DBLOOKUP (stejny kanal jako data menu, HdCharEnum):
//   AD;guid,slot,kouzlo,zbyva ms,celkem ms;guid,slot,...      guid hexadecimalne
// Posila se jen nova nebo obnovena aura (hd_enemyAI::ReportAuraTimes), zbytek dopocita klient.

void HdGame::QueueAuraTime(ObjectGuid guid, uint8 slot, uint32 spellId, int32 remainMs, int32 maxMs)
{
    char buf[96];
    snprintf(buf, sizeof(buf), ";%llx,%u,%u,%d,%d", (unsigned long long)guid.GetRawValue(), uint32(slot),
             spellId, remainMs, maxMs);
    m_auraTimes += buf;
    if (m_auraTimes.size() > 900)
        FlushAuraTimes();
}

void HdGame::QueueRole(ObjectGuid guid, char role, bool champion)
{
    char buf[48];
    snprintf(buf, sizeof(buf), ";%llx,%c%s", (unsigned long long)guid.GetRawValue(), role, champion ? "E" : "");
    m_roles += buf;
    if (m_roles.size() > 900)
        FlushRoles();
}

void HdGame::FlushRoles()
{
    if (m_roles.empty())
        return;
    SendDataToMap("ER" + m_roles);
    m_roles.clear();
}

void HdGame::ResendRoles(uint32 diff)
{
    if (m_roleTimer > diff)
    {
        m_roleTimer -= diff;
        return;
    }
    m_roleTimer = HD_ROLE_RESEND_MS;
    Map* map = m_castle->GetMap();
    auto queue = [&](ObjectGuid const& guid)
    {
        if (Creature* pEnemy = map->GetCreature(guid))
            if (pEnemy->IsAlive())
                if (hd_enemyAI* pAI = dynamic_cast<hd_enemyAI*>(pEnemy->AI()))
                    QueueRole(guid, pAI->m_role, (pAI->m_traits & HD_TRAIT_CHAMPION) != 0);
    };
    for (HdArena const& arena : m_arenas)
        for (ObjectGuid const& guid : arena.GetEnemies())
            queue(guid);
    for (ObjectGuid const& guid : m_bossLane.GetEnemies())
        queue(guid);
}

void HdGame::FlushAuraTimes()
{
    if (m_auraTimes.empty())
        return;
    std::string const text = "AD" + m_auraTimes;
    m_auraTimes.clear();
    for (HdPlayerSlot const& slot : m_players)
        if (Player* pPlayer = FindPlayer(slot.guid))
        {
            WorldPacket data(SMSG_DBLOOKUP, text.size() + 1);
            data << text;
            pPlayer->GetSession()->SendPacket(&data);
        }
}

// ---- varovani na zemi (klient benilla hero defense/telegraphs.rs) -------------------------------

void HdGame::SendDataToMap(std::string const& text)
{
    SendData(m_castle->GetMap(), text);
}

void HdGame::SendData(Map* pMap, std::string const& text)
{
    for (auto const& ref : pMap->GetPlayers())
        if (Player* pPlayer = ref.GetSource())
            if (pPlayer->IsInWorld())
            {
                WorldPacket data(SMSG_DBLOOKUP, text.size() + 1);
                data << text;
                pPlayer->GetSession()->SendPacket(&data);
            }
}

// TG;id;tvar;x;y;z;tx;ty;polomer;sirka;uhel;ms;plni;barva;efekt (- zadny)
uint32 HdGame::Telegraph(HdTelegraph const& t, uint32 id)
{
    if (!id)
    {
        if (++m_telegraphId == 0)
            ++m_telegraphId;
        id = m_telegraphId;
    }
    char buf[192];
    snprintf(buf, sizeof(buf), "TG;%u;%c;%.1f;%.1f;%.1f;%.1f;%.1f;%.1f;%.1f;%.0f;%u;%u;%c;%c", id, t.shape,
             t.x, t.y, t.z, t.tx, t.ty, t.radius, t.width, t.arc, t.ms, t.fill ? 1u : 0u, t.color, t.fx ? t.fx : '-');
    SendDataToMap(buf);
    return id;
}

void HdGame::ClearTelegraph(uint32 id)
{
    SendDataToMap("TGX;" + std::to_string(id));
}

void HdGame::MarkUnit(ObjectGuid guid, uint32 ms)
{
    char buf[64];
    snprintf(buf, sizeof(buf), "TM;%llx;%u", (unsigned long long)guid.GetRawValue(), ms);
    SendDataToMap(buf);
}

void HdGame::CheatTelegraphDemo(Player* pPlayer)
{
    float const x = pPlayer->GetPositionX(), y = pPlayer->GetPositionY(), z = pPlayer->GetPositionZ();
    float const o = pPlayer->GetOrientation();
    auto at = [&](float dist, float angle) { return HdPoint(x + dist * std::cos(o + angle), y + dist * std::sin(o + angle), z); };
    HdTelegraph t;
    // Vpredu plnici se kruh (dopad za 3 s), vlevo staticky oranzovy kruh, vpravo cerveny.
    HdPoint p = at(12.0f, 0.0f);
    t.x = p.x; t.y = p.y; t.z = z; t.radius = 6.0f; t.ms = 3000; t.fill = true; t.color = 'R'; t.fx = 'B';
    Telegraph(t);
    t.fx = 0;
    p = at(12.0f, M_PI_F / 2.0f);
    t.x = p.x; t.y = p.y; t.radius = 5.0f; t.ms = 6000; t.fill = false; t.color = 'O';
    Telegraph(t);
    p = at(12.0f, -M_PI_F / 2.0f);
    t.x = p.x; t.y = p.y; t.color = 'R';
    Telegraph(t);
    // Pruh dozadu (charge), plni se 3 s.
    HdTelegraph lane;
    lane.shape = HD_TG_LANE;
    lane.x = x; lane.y = y; lane.z = z;
    p = at(30.0f, M_PI_F);
    lane.tx = p.x; lane.ty = p.y; lane.radius = 30.0f; lane.width = 6.0f; lane.ms = 3000; lane.fill = true; lane.color = 'R';
    Telegraph(lane);
    // Vysec 60 stupnu dopredu az do 25 yd, plni se 4 s.
    HdTelegraph cone;
    cone.shape = HD_TG_CONE;
    cone.x = x; cone.y = y; cone.z = z;
    p = at(25.0f, 0.0f);
    cone.tx = p.x; cone.ty = p.y; cone.radius = 25.0f; cone.arc = 60.0f; cone.ms = 4000; cone.fill = true; cone.color = 'O';
    Telegraph(cone);
    MarkUnit(pPlayer->GetGUID(), 4000);
}
