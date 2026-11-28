# Hero Defense na WotLK – změny

Nejnovější záznam nahoře. Navazuje na `HERO_DEFENSE_CHANGELOG.md` verze 1.12 (poslední převzatý
záznam je 127), čísluje se ale od 1: je to jiný repozitář a jiný server.

## 28. 11. 2026 (4) – František: lišta hrdiny bez kouzel stavby, banner vlny

### Co se změnilo

- **Na liště hrdiny byla kouzla stavby jednotek** (a kouzla hrdiny dvakrát). Klient 3.3.5a postavě
  do levelu 10 každé nové kouzlo sám položí na první volné tlačítko. Klient `benilla-wotlk` to už
  nedělá: lištu skládá hra jako ve verzi 1.12 (server na začátku hry, nová kouzla z karet addon na
  pokyn serveru). Server navíc na začátku hry z lišty odstraní kouzla stavby, která tam mají starší
  postavy uložená.
- **Banner vlny:** bílé obdélníky po stranách jsou pryč (přechod do ztracena se na barevné textuře
  nekreslil, banner teď používá bílou texturu ze souboru) a text je zase uprostřed (banner nechával
  vlevo místo pro model nepřítele, který klient zatím neumí nakreslit).

**Nevyzkoušeno ve hře:** obě opravy jsou jen přeložené a sestavené, na obrazovce je ještě nikdo
neviděl. Model nepřítele v banneru je v `docs/BACKLOG.md`.

### Co udělat po stažení

Znovu sestavit klienta i server, restartovat herní server a zkopírovat nový addon do složky addonů
klienta. Kouzla stavby z lišty stávajících postav zmizí na začátku příští hry.

## 28. 11. 2026 (3) – František: záseky klienta, tlačítka rozhraní bez skupiny, jednotky pod terénem arény

### Co se změnilo

Opravy po první hře rukou.

- **Klient se zasekával („lagy“).** Addon obaluje schování tooltipu (`Compare.lua`) a původní obsluhu
  volal bez tooltipu; ve 3.3.5a ho potřebuje. Při každém schování tooltipu, tedy při každém přejetí
  myší přes tlačítko, předmět nebo jednotku, tak vznikla chyba Lua a klient se na ní zasekl (poprvé
  až na 2 s, potom kolem půl vteřiny). Obal teď tooltip předává.
- **Tlačítka rozhraní nereagovala** (Připojit se, Start hry, panel jednotky, karty, talenty). Addon
  posílá příkazy serveru kanálem skupiny a klient 3.3.5a je bez skupiny vůbec neodešle (klient 1.12
  je posílal vždy). Klient `benilla-wotlk` teď zprávy `HD<TAB>…` na kanál skupiny odešle i mimo
  skupinu; server si je bere sám a nikomu je nepřeposílá.
- **Jednotky a nepřátelé byli pod terénem arény.** Aréna stojí na plošině 5 yardů nad mapou serveru
  (plošinu kreslí jen klient). AzerothCore u pohybu „do bodu“ hledal cestu po své navigační síti
  i tehdy, když o to volající nestál, a výšku bral ze své mapy. **Úprava jádra ve forku**
  (`PointMovementGenerator.cpp`): pohyb bez hledání cesty jde rovně do zadaného bodu. Mrtvoly
  jádro nechávalo „spadnout“ na svou mapu; modul je vrací do výšky, kde jednotka padla
  (`HdKeepDeathHeight`).
- Nový soubor `docs/BACKLOG.md`: chyby a úkoly verze pro WotLK (první bod: bílé obdélníky po
  stranách bannerů).

**Vyzkoušeno:** tooltip se ukáže a schová bez chyby a bez záseku; kliknutí na Připojit se a Start
hry (server zapsal připojení i start); výška hrdiny, postavené jednotky a nepřátel na serveru je
stejná (−53,7), dřív byli nepřátelé a jednotky na −58,7.

**Server sám nelagoval:** příkaz `.server info` ukázal krok světa 9 až 17 ms, při vlně kolem 30 ms,
vytížení jednoho jádra do 10 %.

### Co udělat po stažení

1. Stáhnout obě větve `hero-defense` a znovu sestavit server (změnilo se i jádro) a klienta.
2. Restartovat herní server a zkopírovat nový addon do složky addonů klienta.

## 28. 11. 2026 (2) – František: klient, menu, addon, stavba jednotek a kouzla hrdinů na WotLK

### Co se změnilo

Hra na WotLK už vypadá jako Hero Defense, jdou v ní stavět jednotky a hrdina má svá kouzla.

- **Klient** (fork `benilla-wotlk`, větev `hero-defense`): terén oblasti hry, model hradu, načítací
  obrazovka, datový kanál ze serveru, kamera (oddálení na 100 yardů, válečný pohled, režim diváka),
  ukazatele životů nad jednotkami, varování na zemi, mřížka arén, karty knížek kouzel, přepis názvů
  a ikon kouzel, názvy class (Melee, Ranged, Spell, DoT, Shaman).
- **Menu** (`glue/HeroDefenseGlue/`): přihlašovací obrazovka s naším obrázkem, hlavní menu s výběrem
  hrdiny a tvorba hrdiny s kartami class, převedené na rozhraní 3.3.5a. Na přihlášení přibylo
  tlačítko Nastavení (původní okno nastavení hry).
- **Addon** (`addon/HeroDefense/`): rozhraní ve hře převedené na Lua 5.1 a API 3.3.5a. Klient ho
  načítá jako součást rozhraní, jinak by mu verze 3.3.5a nedovolila sesílat kouzla (stavba z panelu
  jednotek, míření, automatický boj).
- **Stavba jednotek** (`src/hd_spells.cpp`): server při startu upraví kouzla klienta v paměti (36
  kouzel stavby, 24 vizuálních aur, 2 rychlosti střel, svitek zkušenosti). Deset kouzel z verze 1.12
  ve verzi 3.3.5a neexistuje a má jiná čísla, tabulka je v `docs/PREVOD.md`.
- **Kouzla hrdinů** (`src/hd_hero_spell_patches.cpp`, generuje `tools/prevod/gen_hero_spells.js`):
  63 kouzel z knížek s hodnotami a stavbou efektů podle verze 1.12.
- **Jistý zásah zbraní:** rána hrdiny ani jednotky do nepřítele hry nemine (háček `SureHit`, zatím
  jen pro rány zbraní, ne pro kouzla).
- Vývojářský příkaz `DEV;build;<linie>` postaví jednotku linie 5 yardů před vývojářem (zkouška bez
  klikání).

**Vyzkoušeno** (se snímky a zkušebními běhy): přihlašovací obrazovka, hlavní menu, tvorba hrdiny,
terén, hrad, rozhraní ve hře, mřížka arény, ukazatele životů, válečný pohled; hra do třetí vlny;
stavba jednotek všech 36 linií příkazem `DEV;build`; výběr startovního kouzla kartou a zásah
kouzlem Cleave.

**Nevyzkoušeno:** stavba kliknutím v klientovi, ostatních 62 kouzel hrdinů a vylepšení z knížek,
boss a konec hry, varování na zemi, režim diváka a jednotlivá okna addonu.

**Chybí:** 6 háčků do jádra (kritické zásahy a koeficienty kouzel hrdinů, zásah kouzlem), střely
Ranged bez munice a bez 0,5 s sesílání, tooltip předmětů s modifikátory. Podrobně `docs/PREVOD.md`.

### Co udělat po stažení

1. Stáhnout obě větve `hero-defense` (server `azerothcore-wotlk`, klient `benilla-wotlk`).
2. Server: znovu `cmake -S azerothcore -B build` (přibyl soubor `hd_spells.cpp`), sestavit a
   nainstalovat. V `Server.log` má po startu být řádek „HeroDefense: upraveno 126 kouzel“.
3. Klient: sestavit hráčskou verzi (`cargo build --profile play -p benilla --no-default-features`).
4. Klienta pouštět s proměnnou `HD_ASSETS` na složku `modules\mod-hero-defense\assets` a addon
   `addon\HeroDefense` mít zkopírovaný ve složce addonů klienta (`Interface\AddOns\HeroDefense`);
   bez toho zůstane původní menu a rozhraní. V pracovním prostředí to dělá `Spustit klienta.bat`.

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
