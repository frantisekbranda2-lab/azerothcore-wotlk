/*
 * Hero Defense - vstupni bod modulu. AzerothCore vola `Add<jmeno slozky>Scripts()` (pomlcky jako
 * podtrzitka) pri startu serveru.
 */

void AddSC_hero_defense();      // hero_defense.cpp: skripty NPC a nastaveni hacku hry
void AddSC_hd_core_bridge();    // hd_core_bridge.cpp: napojeni hacku na udalosti AzerothCore
void AddSC_hd_raceway();        // hd_raceway.cpp: tank na zavodisti v lobby
void AddSC_hd_spells();         // hd_spells.cpp: upravy kouzel klienta (stavba jednotek, vizualni aury)

void Addmod_hero_defenseScripts()
{
    AddSC_hero_defense();
    AddSC_hd_core_bridge();
    AddSC_hd_spells();
    AddSC_hd_raceway();
}
