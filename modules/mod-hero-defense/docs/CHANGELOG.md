# Hero Defense na WotLK – změny

Nejnovější záznam nahoře. Navazuje na `HERO_DEFENSE_CHANGELOG.md` verze 1.12 (poslední převzatý
záznam je 127), čísluje se ale od 1: je to jiný repozitář a jiný server.

## 28. 11. 2026 (1) – František: začátek převodu na WotLK (AzerothCore 3.3.5a)

### Co se změnilo

Hero Defense je nově modul AzerothCore `modules/mod-hero-defense` v našem forku
`frantisekbranda2-lab/azerothcore-wotlk`, větev `hero-defense`. Verze 1.12 zůstává beze změny ve
svých repozitářích a jde na ní pokračovat.

- **Serverové skripty hry** (`src/`, 19 800 řádků): přeložené z rozhraní vmangos na AzerothCore.
  Rozdíly mezi jádry řeší `hd_compat.h`.
- **Napojení na jádro** (`hd_core_bridge.cpp`): 16 z 23 háčků `HeroDefense_*` jde přes skriptové
  události AzerothCore, jádro se měnit nemuselo. Zbylých 7 (kritické zásahy a koeficienty kouzel
  hrdinů, jistý zásah, zásah kouzlem a zbraní) napojených není.
- **Databáze** (`data/sql/`): 14 tabulek hry, 256 šablon NPC, 191 předmětů, 4 objekty, hrad, start
  nových postav před hradem. Převedeno skriptem `tools/prevod/export_db.js` z databáze verze 1.12
  (changelog 124) a doplněno o změny 125 až 127. Server si soubory nahraje sám při startu.
- **Vyzkoušeno:** hrad se po startu serveru postaví s Game masterem a Spirit Healerem; připojení do
  lobby, start hry, přesun hrdiny do arény, odpočet a první vlna, nepřátelé útočí na hrdinu.

**Nepřevedeno:** klient (terén, mřížka, ukazatele, karty, varování na zemi, datový kanál
`SMSG_DBLOOKUP`), addon, úpravy kouzel hrdinů a kouzla stavby jednotek, zbytek tvorby postav,
generátory dat a nástroje. Stavět jednotky proto zatím nejde.

Podrobný stav, seznam věcí, které se chovají jinak než ve verzi 1.12, a další kroky: `docs/PREVOD.md`.

### Co udělat po stažení

Tohle není aktualizace stávající hry, ale nové prostředí vedle ní. `Aktualizovat.bat` verze 1.12 se
ho netýká.

1. Sestavit AzerothCore podle jeho návodu pro Windows (Visual Studio, CMake, Boost 1.87, OpenSSL 3,
   MySQL 8.4). Modul se sestaví s ním, nic dalšího nepotřebuje.
2. Server potřebuje data vytěžená z vlastní instalace WoW 3.3.5a (build 12340): `map_extractor`,
   `vmap4_extractor`, `vmap4_assembler`, `mmaps_generator`.
3. Databázi si server vytvoří a naplní sám při prvním startu, včetně SQL modulu.
4. Klient: `benilla-wotlk` (náš fork `frantisekbranda2-lab/benilla-wotlk`), zatím bez úprav pro
   Hero Defense.
5. Účet se zakládá v okně herního serveru: `account create JMENO HESLO`, pak
   `account set gmlevel JMENO 3 -1`. Nová postava začíná před hradem.
