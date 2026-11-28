/*
 * Hero Defense - pomocne funkce sdilene mezi soubory hd_game*.cpp (casti tridy HdGame).
 * Jen pro tyto soubory; ostatni skripty pouzivaji hd_game.h.
 */

#ifndef HERO_DEFENSE_GAME_INTERNAL_H
#define HERO_DEFENSE_GAME_INTERNAL_H

#include "hd_game.h"

namespace HeroDefense
{
    // hd_game_client.cpp: zprava addonu hraci (bez kontroly hrace, viz HdSendAddonTo).
    void HdSendAddon(Player* pPlayer, std::string const& message);
    // hd_game_hero.cpp: itemy jen na jednu hru, hrdina dostane startovni vybavu.
    void HdResetGear(Player* pPlayer, bool keepBooks);
    // hd_game_wave.cpp: model a role nepratel vlny pro oznameni.
    void HdWaveVisual(HdWaveInfo const& wave, uint32& display, std::string& roles);
}

#endif
