/*
 * Hero Defense - hlaseni stavu herniho serveru do databaze postav (tabulka hd_server_status)
 * pro stranku spravy: pripojene ucty, hraci ve svete, lobby a rozehrane hry. Jediny radek se
 * prepisuje kazdych 10 s; stranka podle jeho stari pozna, jestli server bezi.
 */

#ifndef HD_STATUS_H
#define HD_STATUS_H

#include "Define.h"

namespace HeroDefense
{
    class HdGame;
}

namespace HdStatus
{
    // Hra vznikla / zanikla (konstruktor a destruktor HdGame); z evidence se pocitaji rozehrane hry.
    void Register(HeroDefense::HdGame const* pGame);
    void Unregister(HeroDefense::HdGame const* pGame);
    // Z OnUpdate sveta: jednou za 10 s zapise radek stavu.
    void Update(uint32 diff);
}

#endif
