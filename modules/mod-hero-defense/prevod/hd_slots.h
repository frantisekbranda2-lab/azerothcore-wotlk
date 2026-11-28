/*
 * Hero Defense: mista utocniku kolem cile (rozestupy, jadro kolize jednotek nema).
 *
 * Kazdy cil (hrdina, jednotka, nepritel) si vede seznam utocniku a jejich mist. Novy utocnik
 * dostane volne misto nejbliz smeru, odkud prisel, v nejblizsim kruhu kolem cile: zblizka dva
 * kruhy v dosahu rany a treti tesne za nim (tam ceka, az se misto uvolni), na dalku kruh na hranici
 * dosahu. Misto je volne, kdyz je aspon HD_SLOT_SPACING od mist ostatnich utocniku (i jinych
 * dosahu: nepratele u hrdiny, vojaci a strelci u nepritele). Misto je vuci cili, jde s nim.
 *
 * Utocnik misto drzi, dokud si ho obnovuje (HdClaimSlot pri kazdem premysleni); kdo ho
 * HD_SLOT_FORGET_MS neobnovi (padl, ma jiny cil), o nej prijde. Implementace v hd_slots.cpp.
 */

#ifndef HD_SLOTS_H
#define HD_SLOTS_H

#include "hd_defs.h"

class Unit;

namespace HeroDefense
{
    static float const  HD_SLOT_SPACING   = 1.7f;   // nejmensi vzdalenost mist dvou utocniku (yd)
    static uint32 const HD_SLOT_FORGET_MS = 1500;   // misto bez obnoveni se uvolni

    // Misto utocnika pWho u cile pTarget (souradnice sveta). reach = dosah utoku, melee = boj
    // zblizka (kruhy uvnitr dosahu), jinak strelec (kruh na hranici dosahu).
    HdPoint HdClaimSlot(Unit* pTarget, Unit* pWho, float reach, bool melee);
}

#endif
