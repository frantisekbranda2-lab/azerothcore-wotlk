/*
 * Hero Defense: centralni log serveru a klientu.
 *
 * Jeden soubor HeroDefense.log ve slozce logu serveru (LogsDir v mangosd.conf, jinak vedle
 * mangosd.exe, tam kde Server.log). Radek: "datum cas [druh] kdo: text".
 *
 * Druhy:
 *   S  udalost serveru (start a konec hry, vlna, hrac v lobby)
 *   I  klient: verze po vstupu do hry
 *   C  klient: pad z minuleho behu (crash report)
 *   E  klient: chyba v logu klienta (uroven ERROR)
 *   L  klient: chyba Lua (addon, UI)
 *
 * Klient posila prikaz addonu LOG;druh;text (HdAddonCommand, hd_hooks.cpp; klient
 * benilla hero_defense/remote_log.rs, addon HeroDefense.lua seterrorhandler).
 */

#ifndef HD_LOG_H
#define HD_LOG_H

#include "Define.h"

#include <string>

class Player;

/// Radek do HeroDefense.log. who: jmeno hrace, nebo "server".
void HdLog(char kind, std::string const& who, std::string const& text);

/// Udalost serveru (druh S) ve stylu printf.
void HdLogEvent(char const* fmt, ...);

/// Prikaz addonu "LOG;druh;text" od hrace: druh jen I, C, E, L; nejvys 30 radku za minutu na hrace.
void HdLogFromClient(Player* pPlayer, std::string const& rest);

/// Verze klienta, kterou ucet naposled ohlasil radkem druhu I (prazdna, kdyz zadnou neohlasil
/// od startu serveru). Priklada se k feedbacku (hd_feedback.cpp).
std::string HdLogClientVersion(uint32 accountId);

#endif
