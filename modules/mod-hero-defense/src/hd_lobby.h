/*
 * Hero Defense: lobby v menu a instance her (changelog 45).
 *
 * Lobby je skupina uctu s pristupem do jedne instance mapy HD_INSTANCE_MAP. Zaklada ho kdokoli,
 * neni kapacitne omezene a zije, dokud je aspon jeden clen online; vedeni prechazi na dalsiho
 * clena, s poslednim odchodem zanika lobby i jeho instance. Do sveta se vstupuje jen pres lobby:
 * pred prihlasenim postavy ji server svaze s instanci lobby (kdo lobby nema, dostane vlastni
 * o jednom hraci) a jadro ji pak do te instance posadi samo.
 *
 * Prikazy (text za "LB;"), z menu v CMSG_DBLOOKUP, ze hry prikazem addonu "LB;...":
 *   S              jen stav
 *   N              zalozit lobby
 *   I;ucet         pozvat ucet do sveho lobby (bez lobby ho zalozi)
 *   A;lobby        prijmout pozvanku (opusti dosavadni lobby; ze hry odejde do menu)
 *   D;lobby        odmitnout pozvanku
 *   J;lobby        pozadat o vstup do lobby
 *   Y;ucet         vlastnik: prijmout zadost
 *   X;ucet         vlastnik: zamitnout zadost
 *   K;ucet         vlastnik: vyradit clena
 *   L              odejit z lobby
 *   H;jmeno        hrdina vybrany v menu (ukazuje se ostatnim)
 *   F;ucet         pridat ucet do pratel (changelog 47; pratelstvi je jednostranne, tabulka hd_friends)
 *   U;ucet         odebrat ucet z pratel
 *
 * Stav pro menu, radky SMSG_DBLOOKUP (udalost Lua HD_GLUE_DATA), posila se jako odpoved na kazdy
 * prikaz z menu; menu se pta prikazem S, protoze klient v menu sam ze site necte:
 *   LB                                       zacatek
 *   LS;lobby;vlastnik;jsem vlastnik;ve hre   moje lobby (lobby 0 = zadne)
 *   LM;ucet;hrdina;class;stav                clen meho lobby (stav 0 odpojen, 1 menu, 2 ve hre)
 *   LI;lobby;vlastnik;clenu                  pozvanka pro me
 *   LQ;ucet;hrdina;class                     zadost o vstup do meho lobby (jen vlastnikovi)
 *   LL;lobby;vlastnik;clenu;znak             lobby na serveru (znak 1 = zadam o vstup, 2 = mam pozvanku)
 *   LO;ucet;hrdina;class;lobby;stav;znak;pritel   hrac online (znak 1 = pozvan do meho lobby, pritel 0/1)
 *   LN;text                                  hlaska (jednou)
 *   LE                                       konec
 *
 * Hraci ve hre prijdou jen udalosti, radky addonu:
 *   LBI;lobby;vlastnik       pozvanka
 *   LBQ;ucet;hrdina          zadost o vstup do meho lobby
 *
 * Okno Hraci ve hre (addon Social.lua) se pta prikazem S; na prikazy S, I, F a U ze hry prijde:
 *   LBB;moje lobby                                zacatek
 *   LBO;ucet;hrdina;class;lobby;stav;znak;pritel  hrac online (jako LO)
 *   LBF;ucet;hrdina;class;lobby;stav;znak         pritel, i odpojeny (stav 0, bez hrdiny)
 *   LBE                                           konec
 */

#ifndef HD_LOBBY_H
#define HD_LOBBY_H

#include <string>

class Player;
class WorldSession;

namespace HdLobby
{
    // Prikaz z menu (CMSG_DBLOOKUP, cely text vcetne "LB;"); odpovi stavem.
    void HandleMenu(WorldSession* pSession, std::string const& text);
    // Prikaz ze hry (prikaz addonu, text za "LB;").
    void HandleGame(Player* pPlayer, std::string const& command);
    // Pred CMSG_PLAYER_LOGIN: lobby uctu (pripadne nove) a vazba postavy na jeho instanci.
    void BeforeEnterWorld(WorldSession* pSession, uint64 rawGuid);
    void OnPlayerLogin(Player* pPlayer);
    // Jednou za cas ze smycky sveta: odpojeni clenove, zanik lobby.
    void Update(uint32 diff);
    // Pocet lobby (pro hlaseni stavu serveru, hd_status.cpp).
    uint32 Count();
}

#endif
