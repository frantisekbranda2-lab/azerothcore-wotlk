/*
 * Hero Defense: zavodiste v lobby (changelog 51).
 *
 * Dokud v instanci nebezi hra, jezdi na Mirage Raceway zavod aut tak, jak ho ma svet (spawny a
 * skripty z databaze, data/sql/db-world/hd_30_zavodiste.sql), a na draze stoji dva tanky, do
 * kterych jde nastoupit a ridit je. Se startem hry zavod i tanky zmizi, s jejim koncem se vrati.
 */

#ifndef HD_RACEWAY_H
#define HD_RACEWAY_H

#include "Define.h"

class Creature;
class Map;

namespace HdRaceway
{
    // Start hry: jezdci z tanku ven, zavod i tanky pryc.
    void Hide(Map* pMap);
    // Konec hry: zavod zacina znovu, tanky stoji na svych mistech.
    void Show(Map* pMap);
    // Patri tvor k zavodisti (zavod nebo tank)? Hrad takove ze sve zony nevyhazuje.
    bool IsOurs(Creature const* pCreature);
}

#endif
