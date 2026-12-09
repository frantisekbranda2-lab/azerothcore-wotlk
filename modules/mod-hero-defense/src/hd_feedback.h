/*
 * Hero Defense: feedback hracu z beta testovani (changelog 58).
 *
 * Hrac napise text v okne Feedback ve hre (addon Feedback.lua) nebo v hlavnim menu (glue
 * HdFeedback.lua). Server ho ulozi do tabulky hd_feedback databaze postav (hd_05_feedback.sql)
 * i s tim, kdo a odkud ho poslal. Spravci ho ctou a hodnoti na strance spravy (server stranky,
 * ucty.rs a sprava.html v repozitari klienta); ta jedina meni stav a poznamku.
 *
 * Prikaz addonu i radek CMSG_DBLOOKUP unesou jen kratky text, proto jde feedback po kusech.
 * Prikazy (text za "FB;"), ze hry prikazem addonu, z menu v CMSG_DBLOOKUP:
 *   B;druh     zacatek (druh 1 chyba, 2 napad, 3 balanc, 4 jine); rozepsany feedback zahodi
 *   T;text     dalsi kus textu
 *   N          konec radku
 *   E          konec: zkontrolovat a ulozit
 *
 * Odpoved prijde jen na E, ve hre jako radek addonu, v menu jako radek SMSG_DBLOOKUP; v menu
 * jde za kazdym prikazem navic radek LE, na ktery klient ceka:
 *   FB;OK          ulozeno
 *   FB;X;duvod     neulozeno, duvod je text pro hrace
 *
 * Omezeni: text 10 az 4000 bajtu a nejvys 60 radku; na ucet jeden feedback za 30 s a 10 za hodinu.
 */

#ifndef HD_FEEDBACK_H
#define HD_FEEDBACK_H

#include <string>

class Player;
class WorldSession;

namespace HdFeedback
{
    // Prikaz z menu (CMSG_DBLOOKUP, cely text vcetne "FB;"); odpoved konci radkem LE.
    void HandleMenu(WorldSession* pSession, std::string const& text);
    // Prikaz ze hry (prikaz addonu, text za "FB;").
    void HandleGame(Player* pPlayer, std::string const& command);
}

#endif
