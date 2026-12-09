/*
 * Hero Defense: encyklopedie (changelog 50).
 *
 * Prehled vseho, co ve hre je: jednotky (ceny, staty, schopnosti, stromy vylepseni), predmety
 * (staty, modifikatory, trinkety, legendarni), hrdinove (kouzla, vylepseni z karet, talenty) a vlny
 * (nepratele, vlastnosti, bossove a jejich schopnosti). Texty sklada server z tabulek, ze kterych
 * pocita hra (stejne nacitani jako HdGame), a obe okna (addon ve hre Wiki.lua, menu HdWiki.lua)
 * je jen kresli.
 *
 * Prikazy (text za "W;"), z menu v CMSG_DBLOOKUP, ze hry prikazem addonu "W;...":
 *   L;zalozka         seznam zalozky (1 jednotky, 2 predmety, 3 hrdinove, 4 vlny)
 *   D;zalozka;id      detail polozky
 *
 * Odpoved, radky SMSG_DBLOOKUP (menu, za nimi vzdy LE) nebo zpravy addonu (hra):
 *   WB;zalozka                              zacatek seznamu
 *   WG;klic;nazev                           skupina pro filtr (rasa, druh predmetu, class)
 *   WE;id;skupina;odsazeni;barva;nazev;poznamka   radek seznamu (prazdne id = nadpis, neklika se;
 *                                           prazdna skupina = ve vsech skupinach)
 *   WX;zalozka                              konec seznamu
 *   WDB;zalozka;id;barva;nazev              zacatek detailu
 *   WD;styl;text                            radek detailu: h nadpis, t text, s udaj ("Nazev: hodnota"),
 *                                           e mezera
 *   WDL;id;odsazeni;znak;text;poznamka      odkaz na jinou polozku teze zalozky (znak 1 = tato polozka)
 *   WDX;zalozka;id                          konec detailu
 * Barvy: w bila, y zlata, r cervena, d seda, 2 Uncommon, 3 Rare, 4 Epic, 5 Legendary.
 * Texty jsou bez diakritiky, stredniku a svislitka; radek ma nejvys 240 znaku (zprava addonu) a text
 * detailu je zalomeny uz na serveru (HD_WIKI_WRAP znaku), at ho obe okna kresli po radcich.
 */

#ifndef HD_WIKI_H
#define HD_WIKI_H

#include <string>

class Player;
class WorldSession;

namespace HdWiki
{
    // Prikaz z menu (CMSG_DBLOOKUP, cely text vcetne "W;"); odpoved konci radkem LE.
    void HandleMenu(WorldSession* pSession, std::string const& text);
    // Prikaz ze hry (prikaz addonu, text za "W;").
    void HandleGame(Player* pPlayer, std::string const& command);
}

#endif
