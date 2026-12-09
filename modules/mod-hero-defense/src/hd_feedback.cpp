/*
 * Hero Defense: feedback hracu z beta testovani (popis a protokol v hd_feedback.h).
 *
 * Rozepsane feedbacky a casy tech ulozenych jsou jen v pameti serveru. Prikazy z menu a ze hry
 * mohou prijit z ruznych vlaken, proto je stav pod zamkem; zapis do databaze je asynchronni.
 */

#include "hd_compat.h"
#include "hd_feedback.h"
#include "hd_game.h"
#include "hd_log.h"

#include "AccountMgr.h"

#include <cstdlib>
#include <ctime>
#include <deque>
#include <iterator>
#include <map>
#include <mutex>

using namespace HeroDefense;

namespace
{
    // Text jednoho feedbacku v bajtech (UTF-8) a nejvic radku.
    size_t const FEEDBACK_MIN_BYTES = 10;
    size_t const FEEDBACK_MAX_BYTES = 4000;
    size_t const FEEDBACK_MAX_LINES = 60;
    // Nejdelsi prikaz (kus textu s hlavickou); delsi klient neposila.
    size_t const FEEDBACK_MAX_COMMAND = 250;
    // Rozepsany feedback, ktery klient nedokoncil, po teto dobe propadne.
    time_t const FEEDBACK_DRAFT_SECONDS = 120;
    size_t const FEEDBACK_DRAFTS_MAX = 500;
    // Na ucet nejvys jeden feedback za FEEDBACK_GAP_SECONDS a FEEDBACK_PER_HOUR za hodinu.
    time_t const FEEDBACK_GAP_SECONDS = 30;
    size_t const FEEDBACK_PER_HOUR = 10;
    // Sirka sloupce `client` tabulky hd_feedback.
    size_t const FEEDBACK_CLIENT_BYTES = 80;

    // Druhy podle cisla v prikazu B (1 az 4); hodnoty sloupce `kind`.
    char const* const KINDS[] = { "chyba", "napad", "balanc", "jine" };
    uint32 const KIND_OTHER = 3;

    struct Draft
    {
        time_t started = 0;
        uint32 kind = KIND_OTHER;
        std::string text;
        size_t lines = 1;
        bool tooLong = false;
    };

    enum class Outcome
    {
        None,       // prikaz prijat, bez odpovedi
        Stored,     // E: feedback je v poradku, ulozit
        Refused     // E: neulozit, duvod pro hrace
    };

    std::mutex g_mutex;
    std::map<uint32, Draft> g_drafts;               // ucet -> rozepsany feedback
    std::map<uint32, std::deque<time_t>> g_stored;  // ucet -> casy feedbacku ulozenych za posledni hodinu

    // Kus textu od klienta bez ridicich znaku a jen v platnem UTF-8 (sloupec utf8mb4 by jinak
    // odmitl cely radek). Neplatny bajt nahradi otaznik.
    std::string Clean(std::string const& in)
    {
        std::string out;
        out.reserve(in.size());
        for (size_t i = 0; i < in.size();)
        {
            unsigned char const c = static_cast<unsigned char>(in[i]);
            unsigned char const next = i + 1 < in.size() ? static_cast<unsigned char>(in[i + 1]) : 0;
            size_t len = 0;
            if (c < 0x80)
                len = 1;
            else if (c >= 0xC2 && c <= 0xDF)
                len = 2;
            else if (c >= 0xE0 && c <= 0xEF)
                len = (c == 0xE0 && next < 0xA0) || (c == 0xED && next > 0x9F) ? 0 : 3;
            else if (c >= 0xF0 && c <= 0xF4)
                len = (c == 0xF0 && next < 0x90) || (c == 0xF4 && next > 0x8F) ? 0 : 4;

            bool valid = len > 0 && i + len <= in.size();
            for (size_t k = 1; valid && k < len; ++k)
                valid = (static_cast<unsigned char>(in[i + k]) & 0xC0) == 0x80;

            if (!valid)
            {
                out += '?';
                ++i;
                continue;
            }

            if (len > 1 || (c >= 32 && c != 127))
                out.append(in, i, len);

            i += len;
        }
        return out;
    }

    // Zkrati text na nejvys max bajtu, aniz rozpuli znak UTF-8.
    std::string Shorten(std::string text, size_t max)
    {
        if (text.size() <= max)
            return text;

        size_t cut = max;
        while (cut > 0 && (static_cast<unsigned char>(text[cut]) & 0xC0) == 0x80)
            --cut;

        text.resize(cut);
        return text;
    }

    std::string Trim(std::string const& text)
    {
        char const* const space = " \t\r\n";
        size_t const first = text.find_first_not_of(space);
        if (first == std::string::npos)
            return std::string();

        return text.substr(first, text.find_last_not_of(space) - first + 1);
    }

    // Jeden prikaz (text za "FB;"). Pri Stored je v draft hotovy feedback, pri Refused v refusal
    // duvod pro hrace.
    Outcome Handle(uint32 accountId, std::string const& command, Draft& draft, std::string& refusal)
    {
        std::lock_guard<std::mutex> guard(g_mutex);
        time_t const now = time(nullptr);

        if (command.compare(0, 2, "B;") == 0)
        {
            if (g_drafts.size() >= FEEDBACK_DRAFTS_MAX)
                for (auto it = g_drafts.begin(); it != g_drafts.end();)
                    it = now - it->second.started > FEEDBACK_DRAFT_SECONDS ? g_drafts.erase(it) : std::next(it);

            // Plna pamet rozepsanych feedbacku: novy se nezalozi a prikaz E skonci odmitnutim.
            if (g_drafts.size() >= FEEDBACK_DRAFTS_MAX && !g_drafts.count(accountId))
                return Outcome::None;

            uint32 const kind = uint32(std::strtoul(command.c_str() + 2, nullptr, 10));
            Draft& fresh = g_drafts[accountId];
            fresh = Draft();
            fresh.started = now;
            fresh.kind = kind >= 1 && kind <= 4 ? kind - 1 : KIND_OTHER;
            return Outcome::None;
        }

        auto it = g_drafts.find(accountId);
        if (it == g_drafts.end() || now - it->second.started > FEEDBACK_DRAFT_SECONDS)
        {
            if (it != g_drafts.end())
                g_drafts.erase(it);

            if (command != "E")
                return Outcome::None;

            refusal = "Feedback se nepodarilo prenest. Zkus ho poslat znovu.";
            return Outcome::Refused;
        }

        Draft& current = it->second;
        if (command.compare(0, 2, "T;") == 0)
        {
            std::string const piece = Clean(command.substr(2));
            if (current.text.size() + piece.size() > FEEDBACK_MAX_BYTES)
                current.tooLong = true;
            else
                current.text += piece;

            return Outcome::None;
        }

        if (command == "N")
        {
            if (current.lines >= FEEDBACK_MAX_LINES || current.text.size() >= FEEDBACK_MAX_BYTES)
                current.tooLong = true;
            else
            {
                current.text += '\n';
                ++current.lines;
            }

            return Outcome::None;
        }

        if (command != "E")
            return Outcome::None;

        draft = current;
        g_drafts.erase(it);
        draft.text = Trim(draft.text);
        if (draft.tooLong)
        {
            refusal = "Feedback je moc dlouhy. Zkrat ho, nebo ho posli nadvakrat.";
            return Outcome::Refused;
        }

        if (draft.text.size() < FEEDBACK_MIN_BYTES)
        {
            refusal = "Napis prosim aspon par slov.";
            return Outcome::Refused;
        }

        std::deque<time_t>& stored = g_stored[accountId];
        while (!stored.empty() && now - stored.front() >= HOUR)
            stored.pop_front();

        if (!stored.empty() && now - stored.back() < FEEDBACK_GAP_SECONDS)
        {
            refusal = "Dalsi feedback jde poslat za chvili (jeden za pul minuty).";
            return Outcome::Refused;
        }

        if (stored.size() >= FEEDBACK_PER_HOUR)
        {
            refusal = "Za posledni hodinu jsi poslal hodne feedbacku. Zkus to pozdeji.";
            return Outcome::Refused;
        }

        stored.push_back(now);
        return Outcome::Stored;
    }

    // Zapise feedback i s tim, kdo a odkud ho poslal (place: hra, lobby, menu).
    void Store(uint32 accountId, std::string hero, uint32 heroClass, uint32 heroLevel, char const* place, uint32 wave,
        Draft const& draft)
    {
        std::string account;
        AccountMgr::GetName(accountId, account);
        std::string client = Shorten(Clean(HdLogClientVersion(accountId)), FEEDBACK_CLIENT_BYTES);
        std::string text = draft.text;

        HdLogEvent("Feedback (%s, %s) od %s, ucet %s: %u bajtu", KINDS[draft.kind], place,
            hero.empty() ? "-" : hero.c_str(), account.c_str(), uint32(text.size()));

        CharacterDatabase.EscapeString(account);
        CharacterDatabase.EscapeString(hero);
        CharacterDatabase.EscapeString(client);
        CharacterDatabase.EscapeString(text);
        CharacterDatabase.Execute("INSERT INTO `hd_feedback` (`created`, `account`, `account_name`, `hero`, "
            "`hero_class`, `hero_level`, `kind`, `place`, `wave`, `client`, `text`) "
            "VALUES (NOW(), {}, '{}', '{}', {}, {}, '{}', '{}', {}, '{}', '{}')",
            accountId, account, hero, heroClass, heroLevel, KINDS[draft.kind], place, wave, client, text);
    }

    void Line(WorldSession* pSession, std::string const& text)
    {
        WorldPacket data(SMSG_DBLOOKUP, text.size() + 1);
        data << text;
        pSession->SendPacket(&data);
    }
}

void HdFeedback::HandleMenu(WorldSession* pSession, std::string const& text)
{
    if (!pSession)
        return;

    if (text.size() > 3 && text.size() <= FEEDBACK_MAX_COMMAND)
    {
        uint32 const accountId = pSession->GetAccountId();
        Draft draft;
        std::string refusal;
        switch (Handle(accountId, text.substr(3), draft, refusal))
        {
            case Outcome::Stored:
                // V menu neni hrdina ve svete: feedback je jen k uctu.
                Store(accountId, std::string(), 0, 0, "menu", 0, draft);
                Line(pSession, "FB;OK");
                break;
            case Outcome::Refused:
                Line(pSession, "FB;X;" + refusal);
                break;
            case Outcome::None:
                break;
        }
    }
    // Klient v menu ceka na radek LE za kazdym prikazem.
    Line(pSession, "LE");
}

void HdFeedback::HandleGame(Player* pPlayer, std::string const& command)
{
    if (!pPlayer || command.empty() || command.size() > FEEDBACK_MAX_COMMAND)
        return;

    uint32 const accountId = pPlayer->GetSession()->GetAccountId();
    Draft draft;
    std::string refusal;
    switch (Handle(accountId, command, draft, refusal))
    {
        case Outcome::Stored:
        {
            HdGame* pGame = HdGameNear(pPlayer);
            bool const playing = pGame && pGame->IsRunning() && pGame->IsJoined(pPlayer->GetGUID());
            Store(accountId, pPlayer->GetName(), pPlayer->getClass(), pPlayer->GetLevel(), playing ? "hra" : "lobby",
                playing ? pGame->GetWaves() : 0, draft);
            HdSendAddonTo(pPlayer, "FB;OK");
            break;
        }
        case Outcome::Refused:
            HdSendAddonTo(pPlayer, "FB;X;" + refusal);
            break;
        case Outcome::None:
            break;
    }
}
