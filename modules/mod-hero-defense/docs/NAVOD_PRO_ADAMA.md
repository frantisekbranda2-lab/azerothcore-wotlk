# Hero Defense na WotLK – návod pro Adama

Hero Defense má vedle verze 1.12 i verzi pro WoW 3.3.5a (WotLK). Server je AzerothCore s modulem
`mod-hero-defense`, klient je `benilla-wotlk`. Obojí jsou forky na GitHubu, pracuje se ve větvi
`hero-defense`:

- server: <https://github.com/frantisekbranda2-lab/azerothcore-wotlk> (modul je ve složce
  `modules/mod-hero-defense`),
- klient: <https://github.com/frantisekbranda2-lab/benilla-wotlk>.

Verze 1.12 zůstává beze změny a spouští se jako dřív. Obě verze ale nemůžou mít server spuštěný
najednou, používají stejné porty (3724 a 8085).

Co se v té verzi změnilo, je v [CHANGELOG.md](CHANGELOG.md) (nejnovější záznam nahoře, u každého
„Co udělat po stažení“). Stav převodu je v [PREVOD.md](PREVOD.md), otevřené chyby
v [BACKLOG.md](BACKLOG.md).

Jsou dvě cesty:

- **Jen hrát s Františkem** po síti: stačí klient, server běží u něj (část A).
- **Vlastní server** na vývoj a zkoušení: klient i server (část A a B).

---

## A. Klient

### Co je potřeba

- **WoW 3.3.5a, build 12340, anglický (enUS).** Klient z instalace jen čte, nic do ní nezapisuje.
  Data hry nejsou v gitu a nesmí se do něj dávat. Místo plné instalace (17 GB) stačí **zmenšený
  klient** od Františka: složka `WoW` (asi 1,5 GB) jen s daty, která hra používá
  ([tools/klient/CTI_ME.md](../tools/klient/CTI_ME.md)). Předává se mimo git, kopií složky.
- **Rust** přes [rustup](https://rustup.rs). Verzi (1.98.1) si vezme sám podle `rust-toolchain.toml`
  klienta. Na Windows potřebuje linker z Visual Studia (C++), stačí Build Tools.
- **Git.**

### Založení

1. Pracovní složka, třeba `C:\HeroDefenseWotlk`. V ní oba forky:

   ```
   git clone -b hero-defense https://github.com/frantisekbranda2-lab/azerothcore-wotlk.git azerothcore
   git clone -b hero-defense https://github.com/frantisekbranda2-lab/benilla-wotlk.git benilla-wotlk
   ```

   Fork serveru je potřeba i pro samotného klienta: klient z modulu bere menu, modely (hrad)
   a addon.

2. Spouštěcí soubory: zkopíruj obsah `azerothcore\modules\mod-hero-defense\tools\prostredi\` do
   kořene pracovní složky (vedle `azerothcore` a `benilla-wotlk`). `nastaveni.vzor.bat` přejmenuj na
   `nastaveni.bat` a doplň do něj:
   - `WOW_INSTALL` = složka instalace 3.3.5a (ta, ve které je `Wow.exe` a `Data`), nebo složka
     zmenšeného klienta,
   - `WOW_HOST` = adresa serveru: `localhost:3724` pro vlastní server, nebo adresa Františkova
     počítače v síti, třeba `192.168.1.20:3724`.

3. Zvuky addonu nejsou ve veřejném forku. Zkopíruj `addon\HeroDefense\Sounds\*.wav` z repozitáře
   verze 1.12 (`core\addon\HeroDefense\Sounds`) do
   `azerothcore\modules\mod-hero-defense\addon\HeroDefense\Sounds\`. Bez nich hra běží, jen bez
   těch zvuků. Git je ignoruje.

4. Sestavení klienta (ve složce `benilla-wotlk`, první sestavení trvá desítky minut):

   ```
   cargo build --profile play -p benilla --no-default-features --target x86_64-pc-windows-msvc
   ```

   Výsledek je `benilla-wotlk\target\x86_64-pc-windows-msvc\play\benilla.exe`. Kdyby si sestavení
   stěžovalo na příznaky překladače z jiného projektu, pomůže prázdná proměnná
   `CARGO_ENCODED_RUSTFLAGS`.

### Spuštění

`Spustit klienta.bat`. Nastaví klientovi cestu k modulu (`HD_ASSETS`) a pokaždé zkopíruje aktuální
addon do složky addonů klienta. Menu (přihlášení, výběr a tvorba hrdiny) čte klient přímo z modulu.

Účet ti založí ten, u koho server běží: v okně herního serveru `account create JMENO HESLO`, pro
vývojářské okno addonu ještě `account set gmlevel JMENO 3 -1` (zvlášť, až po založení účtu).

---

## B. Vlastní server

### Co je potřeba navíc

- **Visual Studio 2026** s vývojem desktopových aplikací v C++ a **CMake** 4.x.
- **Boost 1.87.0** (rozbalený třeba v `C:\local\boost_1_87_0`) a **OpenSSL 3.5** pro Windows
  (`C:\Program Files\OpenSSL-Win64`).
- **MySQL 8.4** jako zip (bez instalace), rozbalený do `nastroje\mysql-8.4.9-winx64` v pracovní
  složce. AzerothCore potřebuje MySQL 8, s MariaDB (na které běží verze 1.12) nepočítá. Při jiné
  verzi uprav cestu ve spouštěcích souborech.

### Databáze

1. Zkopíruj `tools\prostredi\my.ini.vzor` jako `databaze\my.ini` a nahraď v něm
   `C:/cesta/HeroDefenseWotlk` svou pracovní složkou (lomítka dopředu). Databáze poběží na portu
   3307 jen pro tento počítač, s MariaDB verze 1.12 na portu 3306 se nepotká.
2. Založení dat (správce `root` bez hesla, databáze je dostupná jen z tohoto počítače):

   ```
   nastroje\mysql-8.4.9-winx64\bin\mysqld --defaults-file=databaze\my.ini --initialize-insecure
   ```

3. `Spustit databazi.bat` a pak uživatel `acore` (heslo `acore`) a tři databáze:

   ```
   nastroje\mysql-8.4.9-winx64\bin\mysql --defaults-file=databaze\my.ini -uroot < azerothcore\data\sql\create\create_mysql.sql
   ```

### Sestavení a instalace serveru

```
cmake -S azerothcore -B build -G "Visual Studio 18 2026" -A x64 ^
  -DCMAKE_INSTALL_PREFIX=C:/cesta/HeroDefenseWotlk/server ^
  -DBOOST_ROOT=C:/local/boost_1_87_0 ^
  -DMYSQL_ROOT_DIR=C:/cesta/HeroDefenseWotlk/nastroje/mysql-8.4.9-winx64 ^
  -DOPENSSL_ROOT_DIR="C:/Program Files/OpenSSL-Win64" ^
  -DTOOLS_BUILD=all -DSCRIPTS=static -DMODULES=static
cmake --build build --config RelWithDebInfo --parallel
cmake --install build --config RelWithDebInfo
```

Instalace dá do `server\` `authserver.exe`, `worldserver.exe`, nástroje na mapy a `configs\*.conf.dist`.

### Nastavení serveru

V `server\configs` vytvoř z `authserver.conf.dist` a `worldserver.conf.dist` soubory `.conf`
a změň v nich:

- databáze na portu 3307: `LoginDatabaseInfo = "127.0.0.1;3307;acore;acore;acore_auth"`, ve
  `worldserver.conf` ještě `WorldDatabaseInfo` (`acore_world`) a `CharacterDatabaseInfo`
  (`acore_characters`),
- `DataDir` (jen `worldserver.conf`) a `LogsDir` na složky `server\data` a `server\logs`,
- `MySQLExecutable` na `nastroje\mysql-8.4.9-winx64\bin\mysql.exe`,
- `Updates.EnableDatabases = 7` ve `worldserver.conf` (v `authserver.conf` 1),
  `Updates.AutoSetup = 1`.

Cesty piš celé a s lomítky dopředu. `Updates.Redundancy = 1` (výchozí) zařídí, že server při
startu znovu nahraje i změněné SQL soubory modulu.

### Data map

Nástroje jsou po instalaci v `server\`. Zkopíruj `map_extractor.exe`, `vmap4_extractor.exe`,
`vmap4_assembler.exe` a `mmaps_generator.exe` do složky instalace 3.3.5a, tam postupně spusť
`map_extractor`, `vmap4_extractor`, `vmap4_assembler Buildings vmaps` a `mmaps_generator` (to
poslední trvá hodiny) a vzniklé složky `dbc`, `maps`, `Cameras`, `vmaps` a `mmaps` přesuň do
`server\data`. Nástroje z instalace hry jen čtou; v ní pak zbylé `Buildings` a nástroje smaž.

### První spuštění

`Spustit server.bat`: pustí databázi, přihlašovací a herní server. Při prvním startu si server
naplní databáze (tabulky AzerothCore i Hero Defense), trvá to několik minut. Pak v okně herního
serveru založ účet (viz část A) a pusť klienta s `WOW_HOST=localhost:3724`.

Vypnutí: v okně herního serveru `server shutdown 1`, nebo `Zastavit server.bat` (vypne všechno
natvrdo, včetně databáze). `Restart serveru.bat` herní server ukončí natvrdo a pustí znovu.

### Hra po síti

Server poslouchá jen na tomto počítači. Pro hru s dalším hráčem v síti:

- v `authserver.conf` i `worldserver.conf` `BindIP = "0.0.0.0"` (platí po restartu serveru),
- adresy v tabulce realmů: `address` dostanou hráči odjinud (adresa Radmin VPN, nebo adresa
  počítače v síti), `localAddress` s maskou `localSubnetMask` hráči z domácí sítě:
  `UPDATE acore_auth.realmlist SET address = '26.1.2.3', localAddress = '192.168.1.20', localSubnetMask = '255.255.255.0' WHERE id = 1;`
  (s `localAddress` 127.0.0.1 dostane hráč z domácí sítě taky `address`). `localAddress` dostane
  i klient na tomto počítači; když router počítači přidělí jinou adresu, je potřeba ji tu opravit,
  jinak se do světa nedostane ani on,
- ve firewallu povolit TCP 3724 a 8085 (pravidla „Hero Defense - …“ z verze 1.12 platí i tady),
- druhý hráč má v `nastaveni.bat` `WOW_HOST` na tuto adresu (nebo ji zadá v menu, LAN hra).

Hráč, který jen hraje, nepotřebuje pracovní složku ani sestavení: dostane **balíček**.
`Pripravit balicek.bat ADRESA` (z `tools\prostredi`, v kořeni pracovní složky) vezme hráčského
klienta, modely, menu a addon z modulu a zmenšeného klienta z `klient\WoW` a v `balicek\` udělá
`HeroDefense_WotLK.exe` (vše, asi 1,5 GB) a `HeroDefense_WotLK_aktualizace.exe` (bez dat hry,
na další verze). Zmenšeného klienta vyrobí z plné instalace `Zmensit klienta.bat` (taky
z `tools\prostredi`, potřebuje Node.js); je potřeba ho vyrobit znovu, kdykoli hra přidá nový model,
zvuk nebo hudbu. Hráč ho rozbalí a spouští `Hrat.bat`, návod má v `CTI_ME.txt` v balíčku. `ADRESA`
je adresa, na kterou se hra připojí (třeba adresa Radmin VPN hostitele); bez ní ji hráč zadá
v menu, LAN hra. V balíčku jsou data Blizzardu: jen pro kamarády, nikam veřejně.

---

## Po každém stažení novinek

1. V obou forcích `git pull` (větev `hero-defense`).
2. Přečti v [CHANGELOG.md](CHANGELOG.md) „Co udělat po stažení“ u nových záznamů.
3. Server (jen u vlastního serveru): vypnout herní server, pak

   ```
   cmake --build build --config RelWithDebInfo --target worldserver --parallel
   cmake --install build --config RelWithDebInfo
   ```

   Když přibyl nový soubor `.cpp`, nejdřív znovu `cmake -S azerothcore -B build`. Změněné SQL si
   server nahraje sám při startu.
4. Klient: stejný příkaz jako při založení (`cargo build --profile play …`).
5. Se zmenšeným klientem: když záznam v changelogu píše, že je nový zmenšený klient (hra přidala
   modely), vyrob si ho znovu (`Zmensit klienta.bat`), nebo si vezmi od Františka novou kopii
   složky `WoW`.
6. Spustit server a klienta přes `Spustit klienta.bat` (nakopíruje aktuální addon).

## Nástroje na zkoušení

Zkoušky bez ručního hraní (klient se skrytým oknem, snímky, nástroj na addon bez okna) jsou popsané
v `tools/vyvoj/CTI_ME.md`. Potřebují Node.js a Git Bash a vývojové sestavení klienta
(`cargo build -p benilla`). Počítají s účtem `hdtest` (heslo `hdtest`, práva 3) se zkušebními
postavami `Hdvalecnik`, `Hdlovec`, `Hdmag`, `Hdcarodej` a `Hdsaman`; na vlastním serveru si účet
i postavy založ (postavy v menu, Nový hrdina).

**Regresní zkouška klienta v prohlížeči** odehraje bez okna celou hru (přihlášení, lobby, rasa,
jednotka, devět vln, pohyb, přesun do arény a zpět) a řekne, jestli prošla. Je v repozitáři
klienta ve větvi `web_client`: `node web/zkousky/hra.mjs`, postup, kroky a vyhodnocení popisuje
`docs/WEB_ZKOUSKA.md` tamtéž. Potřebuje jen Node.js a Chrome, na vlastním počítači k tomu běžící
server a server stránky (`docs/WEB_KLIENT.md`). Stejná zkouška jde pustit proti hostingu.

## Hosting

Hra běží i na pronajatém serveru s Linuxem: herní server a stránka s klientem v prohlížeči.
Obsluhu, aktualizaci a to, jak se na server dostane další člověk nebo jeho agent (klíč SSH, co
musí platit, aby se agent uměl připojit, a pravidla, co se na serveru smí), popisuje
[tools/prostredi/linux/CTI_ME.md](../tools/prostredi/linux/CTI_ME.md). Adresa serveru v gitu
není, řekne ji František.

### Poznámka ze 7. 12. 2026: regresní zkouška, přístup agenta na hosting, stav hostingu

Shrnutí k changelogu 36 a 37 pro tebe a tvého agenta.

**Co máš v gitu**

- **Postup zkoušky:** `docs/WEB_ZKOUSKA.md` v repozitáři klienta (větev `web_client`) popisuje, co
  je potřeba, kroky po sekundách, 13 vyhodnocovaných bodů a kde hledat příčinu, když některý
  neprojde. Je tam i postup proti hostingu.
- **Spuštění:** `node web/zkousky/hra.mjs` odehraje ve skrytém Chrome celou hru (přihlášení,
  lobby, rasa, jednotka, devět vln, pohyb, aréna a zpět, konec) a vypíše `PROSLA`, nebo
  `NEPROSLA`. Potřebuje jen Node.js a Chrome.
- **Přístup na hosting pro člověka i agenta:**
  [tools/prostredi/linux/CTI_ME.md](../tools/prostredi/linux/CTI_ME.md), část Přístup dalšího
  člověka.
- **Zkušební účet na hostingu:** příkaz `hd zkouska stav | zaloz | uklid` založí účet správce hry
  jen na dobu zkoušky a pak ho smaže.

**Proč se tvůj agent na hosting nepřipojil**

Na serveru nic nechybí: tvůj veřejný klíč tam od 7. 12. 2026 je, port 22 je otevřený odkudkoli
a přihlášení heslem je vypnuté. Do půlnoci 7. 12. se tím klíčem ale nikdo nepřihlásil. Chybí tři
věci na tvém počítači; příkazy k nim jsou v `CTI_ME.md`:

1. **Cesta po síti.** Prostředí, ve kterém agent pouští příkazy, musí umět odchozí spojení na
   port 22 serveru. Agent v izolovaném prostředí (sandbox, cloud) ho mít nemusí.
2. **Klíč použitelný bez psaní hesla.** Agent heslo ke klíči napsat neumí: buď klíč bez hesla,
   nebo klíč odemčený ve službě `ssh-agent` ve Windows.
3. **Svolení.** Použití klíče a příkazu `ssh` musíš agentovi povolit.

Poprvé se připoj sám, ne přes agenta (SSH se zeptá, jestli serveru věřit). Agent pak volá `ssh`
vždy s `-o BatchMode=yes`. Adresu serveru ti řekne František; do souborů v gitu ji nepiš.

**Záseky v prohlížeči a ukazatel**

- V měřené hře (devět vln, 160 s) bylo dřív 8 snímků delších než 50 ms, nejdelší 167 ms; teď
  žádný, na vlastním počítači i proti hostingu. Shadery se překládaly a modely četly uvnitř
  snímku a v seznamu zásoby chyběly modely některých nepřátel a vzhled hrdinů.
- Vpravo dole je ukazatel `… fps · … ms` (snímky za sekundu a odezva herního serveru); `?mereni=0`
  v adrese ho schová. Kdyby se hra zasekla, napíše na 6 s `zásek N ms`.

**Co je dobré vědět**

- Zkoušku pouštěj na počítači, který zrovna nedělá nic náročného na grafickou kartu. Když při ní
  na Františkově počítači běžela hra, klesl průměr ze 119 na 74 až 89 snímků za sekundu a jeden
  běh neprošel bodem záseků, i když klient v pořádku byl.
- Dlouhé snímky „při prvním přehrání zvuku“ (89 až 317 ms), které se ukázaly při měření,
  způsobovalo focení obrazovky samotnou zkouškou, ne hra. Měření je od changelogu 36 vyřazuje.
- Nevyzkoušeno: Edge, jiné grafické karty než NVIDIA a víc hráčů najednou.
- V backlogu zůstává (body 28 až 30): krátké skládání shaderů u variant, které předehřátí nezná
  (30 až 40 ms), synchronní čtení zvuků (pár ms) a tlačítko Konec v menu, po kterém stránka
  v prohlížeči zůstane stát.
- Na hostingu platí pravidla z `CTI_ME.md`: restart, `hd aktualizovat` a `hd povolit` jen když
  nikdo nehraje (`hd zkouska stav` vypíše `ve svete: 0`) a po domluvě, nic nemazat bez domluvy,
  hesla nevypisovat.

**Stav hostingu k 8. 12. 2026**

- 7. 12. 2026 ve 23:46 proběhl `hd aktualizovat`: na hostingu je herní server, menu, seznam
  zásoby i klient z changelogu 36 a příkaz `hd zkouska` je nainstalovaný. Dvě starší kopie
  klienta (`dist-hraci.stare` a `.stare2`) jsou smazané.
- Regresní zkouška po nasazení běžela třikrát. Prvnímu běhu se 22 s po startu hry zavřelo
  spojení s herním serverem a příčina se nenašla (backlog 31); dva další prošly všemi 13 body
  (odezva 42 a 49 ms, 1 a 0 snímků nad 50 ms).
- Když zkouška skončí dřív, než hru ukončí (`DEV;end`), zůstane na serveru rozehraná hra a další
  zkouška neprojde bodem „lobby a start hry“. Uklidí ji `hd restart`, jen když nikdo nehraje.
- Zkouška od changelogu 37 píše do logu, jak skončilo spojení se serverem (`zkouska: websocket
  /ws/8085 zavren: kod …`): kód 1006 je spojení, které spadlo po cestě, čisté zavření bez volání
  stránky znamená, že ho ukončil server.
