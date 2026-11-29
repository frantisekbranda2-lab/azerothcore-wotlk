# Hero Defense na WotLK – změny

Nejnovější záznam nahoře. Navazuje na `HERO_DEFENSE_CHANGELOG.md` verze 1.12 (poslední převzatý
záznam je 127), čísluje se ale od 1: je to jiný repozitář a jiný server.

## 29. 11. 2026 (5) – František: pravidla hry z jádra 1.12 (háčky, výbava, tvorba hrdinů), přechody v rozhraní

### Co se změnilo

Verze 1.12 měla velkou část pravidel přímo v upraveném jádře serveru. Při převodu se přenesly jen
ty, pro které má AzerothCore skriptovou událost. Tenhle záznam doplňuje zbytek.

**Hrdina a jeho kouzla**

- **Kritické zásahy hrdiny** podle hry: jedna základní šance pro všechny schopnosti (i poškození
  v čase a kouzla, která ve WoW kriticky nezasahují), kritický zásah 1,5× (i střely a údery
  zbraní), bonusy z karet a Aspect of the Eagle. Dřív platila pravidla WoW (šance z obratnosti
  a intelektu, střely 2×).
- **Modul nepoznal kouzlo hrdiny.** Test „má kouzlo vlastní bit rodiny 32 až 63“ byl převzatý
  z vmangos jako `SpellFamilyFlags >> 32`. Maska je v AzerothCore 96bitová s převodem na ano/ne,
  takže se výraz přeložil, ale posouval jen hodnotu ano/ne. Kvůli tomu neplatily kritické zásahy
  hrdiny, koeficient síly kouzel ani trinket Storm. Na první zkoušce to bylo 72 střel bez jediného
  kritického zásahu. Opraveno funkcí `HdHasHeroSpellBit`.
- **Síla kouzel** u Spell, DoT a Shamana jde přes koeficient hry, bez postihu za nízký rank kouzla.
  Kouzla Ranged a Melee už nedostávají bonus z attack power, který jim dávala tabulka 3.3.5a.
- **Útok na nepřítele hry nemine:** kouzla ani schopnosti zbraní neminou, nepřítel je neodrazí,
  nevykryje a neodolá jim ani zčásti (dřív to platilo jen pro obyčejné rány zbraní).
- **Talenty a legendární itemy navázané na zásah kouzlem** (úprava zásahu podle cíle, odraz Shadow
  Boltu, výbuch kritického Pyroblastu, zkracování cooldownů) a očarování zbraní Shamana se teď
  spouštějí; háčky pro ně nebyly napojené.
- **Ranged střílí bez munice a bez půlvteřinového natažení.** Bez munice server střelbu odmítal.
- **Hrdina nemusí být otočený k cíli**, kouzla sesílá i za běhu kamkoli.
- **Rage jen ze hry** (za útoky nepřátel na hrdinu), ne podle vzorce WoW, a mimo boj neubývá.
- **Zkrácení cooldownu** schopnosti hrdiny má i na serveru strop 80 % (klient ho už měl).

**Výbava a kořist**

- **Hrdina po startu hry neměl žádnou výbavu** (Melee jen štít, Ranged ani zbraň). Modul bere
  startovní výbavu z tabulky, která je v AzerothCore prázdná. Tabulka teď obsahuje výbavu z verze
  1.12, stejnou pro všechny rasy: kalhoty a boty, u Spell a DoT róbu, a zbraň (Melee meč, Ranged
  pušku, Spell a DoT hůl; Shaman dostane zbraň podle stromu talentů).
- **Sloty výbavy** jako v 1.12: helma, hrudník, nohy, boty, jeden prsten, jeden trinket a jedna
  zbraň (Melee navíc štít, Shaman druhou sekeru). Do ostatních slotů nejde nic nasadit.
- **Kořist jen pro jednoho hráče** patří jemu, i když je ve skupině hry (jádro ji hráči ve skupině
  jinak neukáže jako lootovatelnou). **Truhlu po vlně** otevře jen její vlastník.

**Nová postava**

- Začíná jen se startovním kouzlem class na prvním tlačítku lišty. Původní kouzla class z WoW
  (Heroic Strike, postoje, Auto Shot…) už nedostává; jádro je navíc dřív vracelo při každém přihlášení.
- **Rasa je jen vzhled:** žádné schopnosti rasy (starším postavám je hra odebere, jazyky zůstávají)
  a stejné staty pro všechny rasy.
- Jiná než 5 class hry nejde založit ani upraveným klientem. Úvodní film rasy a návody WoW
  (vykřičníky nad lištou) jsou vypnuté.

**Klient a rozhraní**

- **Chyba Lua pár vteřin po vstupu do světa** (`GetMessageInfo`) je pryč. Posílal ji serverový
  Warden (ochrana proti cheatům původního klienta), který je teď vypnutý: s naším klientem nedává smysl.
- **Přechody barev v rozhraní** (`SetGradientAlpha`) klient opravdu kreslí. Dřív z nich byl plochý
  pruh: bannery měly po stranách šedé obdélníky místo přechodu do ztracena a pozadí oken bylo
  jednobarevné.
- **Popisek předmětu ukazuje úroveň kusu a modifikátory** (úroveň modře, modifikátory zeleně).
  Server je posílá jako čísla enchantů, která klient neznal, a ve slotech, kde 3.3.5a čeká drahokamy.
- **Model nepřítele v banneru vlny:** klient dostal metodu `SetDisplayInfo`, kterou addon model kreslí.
- Kvalita předmětu 6 je červená (žeton na nový výběr karet). Čísla poškození nad nepřítelem létají
  jen od hrdiny, ne od postavených jednotek (ty má měřič poškození).

**Oblast hry**

- **Cizí NPC v oblasti hry jsou vypnutá** (škorpioni, bazilišci, goblini ze závodiště; 373 spawnů)
  a s nimi 11 objektů do 270 yardů od hradu, které by visely nad srovnaným terénem.
- Zkušební obchodníci (`DEV;vendor;<druh>`) mají nabídku.

**Zkoušení**

- Zkušební běhy klienta mají skryté okno (dřív se otevíralo na druhém monitoru).
- Nová zkouška `tools/vyvoj/zkouska_hrdina.sh` a zkušební postavy `Hdlovec` (Ranged) a `Hdmag` (Spell).
- Nový vývojářský příkaz `DEV;end`: ukončí rozehranou hru bez zápisu do žebříčku. Hra bez hráčů
  sama neskončí a jiná postava se do ní nepřipojí.

Úpravy jádra jsou vypsané v `docs/PREVOD.md` (Úpravy jádra ve forku) a zapsané v dávkách
`tools/vyvoj/j1.js` až `j3.js`.

**Vyzkoušeno:** server se sestaví a spustí, při startu upraví 126 kouzel a nahraje nové soubory SQL.
Po přihlášení už není chyba Lua. Ranged: Arcane Shot bez munice a bez začátku sesílání; 60 střel
po sobě dalo 60 zásahů, žádné minutí ani resist a 4 kritické zásahy, součet poškození sedí na násobek
1,5× (56 × 17,6 + 4 × 26,4 = 1091).
Spell: Fireball zasáhne a nechá hořet; nová postava mága má na liště jen Fireball, na sobě róbu,
kalhoty, boty a hůl a hra jí při startu neodebírá žádná kouzla. Bannery vlny, konce vlny a bosse
mají přechod do ztracena a banner vlny ukazuje model nepřítele (snímky). Zkušební obchodník prodal
meč a jeho popisek má modrý řádek „Uroven predmetu 1“ a zelený „+10 % Kriticke poskozeni“. Server
po startu vypnul 373 cizích NPC a 11 objektů.

**Nevyzkoušeno:** koeficient síly kouzel s předměty, talenty a legendární itemy na zásah, kořist ve
skupině a truhla vlastníka, strop cooldownu, odmítnutí jiné class, odebrání schopností rasy starším
postavám, výbava DoT a Shamana, červená kvalita 6, čísla poškození bez jednotek.

### Co udělat po stažení

1. Stáhnout obě větve `hero-defense`. V serveru přibyl soubor jádra, proto znovu pustit `cmake`
   a pak sestavit server (změnilo se jádro, sestavení trvá déle) i klienta.
2. Restartovat herní server; nové soubory SQL (`hd_11` až `hd_15`) si nahraje sám.
3. Zkopírovat nový addon do složky addonů klienta (`Spustit klienta.bat` to dělá sám).
4. Starší postavy: výbavu a kouzla jim hra srovná při startu další hry. Co měly nasazené ve slotech,
   které hra nemá (košile, plášť…), jim server při přihlášení pošle poštou.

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
