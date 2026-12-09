/*
 * Hero Defense: centralni log serveru a klientu (popis v hd_log.h).
 */

#include "hd_compat.h"
#include "hd_log.h"

#include <cstdarg>
#include <cstdio>
#include <ctime>
#include <map>
#include <mutex>

namespace
{
    std::mutex g_hdLogMutex;
    FILE* g_hdLogFile = nullptr;
    bool g_hdLogTried = false;

    // Hrac -> (zacatek minuty, pocet radku v ni).
    std::map<uint32, std::pair<time_t, uint32>> g_hdLogRate;

    // Ucet -> posledni radek druhu I (verze klienta po vstupu do hry); priklada se k feedbacku.
    std::map<uint32, std::string> g_hdClientVersion;
    size_t const HD_VERSION_MAX_TEXT = 200;

    uint32 const HD_LOG_PER_MINUTE = 30;
    size_t const HD_LOG_MAX_TEXT = 400;

    FILE* OpenHdLog()
    {
        if (g_hdLogTried)
            return g_hdLogFile;
        g_hdLogTried = true;
        std::string dir = sConfigMgr->GetOption<std::string>("LogsDir", "");
        if (!dir.empty() && dir.back() != '/' && dir.back() != '\\')
            dir += '/';
        g_hdLogFile = fopen((dir + "HeroDefense.log").c_str(), "a");
        return g_hdLogFile;
    }

    // Jeden radek: bez ridicich znaku (konec radku z klienta by rozbil soubor), zkraceny.
    std::string Clean(std::string const& text)
    {
        std::string out;
        out.reserve(text.size());
        for (char c : text)
            out += (static_cast<unsigned char>(c) < 32) ? ' ' : c;
        if (out.size() > HD_LOG_MAX_TEXT)
            out.resize(HD_LOG_MAX_TEXT);
        return out;
    }
}

void HdLog(char kind, std::string const& who, std::string const& text)
{
    std::lock_guard<std::mutex> lock(g_hdLogMutex);
    FILE* f = OpenHdLog();
    if (!f)
        return;
    time_t now = time(nullptr);
    char stamp[32];
    tm local;
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &local);
    fprintf(f, "%s [%c] %s: %s\n", stamp, kind, Clean(who).c_str(), Clean(text).c_str());
    fflush(f);
}

void HdLogEvent(char const* fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    HdLog('S', "server", buf);
}

void HdLogFromClient(Player* pPlayer, std::string const& rest)
{
    // rest = "druh;text"
    if (!pPlayer || rest.size() < 2 || rest[1] != ';')
        return;
    char kind = rest[0];
    if (kind != 'I' && kind != 'C' && kind != 'E' && kind != 'L')
        return;

    {
        std::lock_guard<std::mutex> lock(g_hdLogMutex);
        if (kind == 'I')
            g_hdClientVersion[pPlayer->GetSession()->GetAccountId()] = rest.substr(2, HD_VERSION_MAX_TEXT);

        time_t now = time(nullptr);
        auto& rate = g_hdLogRate[pPlayer->GetGUID().GetCounter()];
        if (now - rate.first >= 60)
            rate = { now, 0 };
        if (rate.second >= HD_LOG_PER_MINUTE)
            return;
        ++rate.second;
    }

    char who[64];
    snprintf(who, sizeof(who), "%s (ucet %u)", pPlayer->GetName().c_str(), pPlayer->GetSession()->GetAccountId());
    HdLog(kind, who, rest.substr(2));
}

std::string HdLogClientVersion(uint32 accountId)
{
    std::lock_guard<std::mutex> lock(g_hdLogMutex);
    auto it = g_hdClientVersion.find(accountId);
    return it != g_hdClientVersion.end() ? it->second : std::string();
}
