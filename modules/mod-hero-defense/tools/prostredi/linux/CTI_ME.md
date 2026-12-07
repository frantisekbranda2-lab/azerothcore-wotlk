# Hero Defense na Linuxu (hosting)

Herní server, přihlašovací server a stránka s klientem v prohlížeči na pronajatém počítači
s Ubuntu 24.04 LTS. Na Windows se všechno pouští soubory `.bat` o složku výš; tady je místo nich
příkaz `hd` a tři služby. Vyzkoušeno na VPS se 2 jádry a 8 GB paměti.

Adresu serveru, hesla ani soukromé klíče sem ani jinam do gitu nepiš.

## Obsluha

Přihlášení přes SSH jako `root` (jen klíčem). Všechno dělá příkaz `hd`:

| Příkaz | Co udělá |
|---|---|
| `hd stav` | co běží, verze, paměť a disk |
| `hd spustit`, `hd zastavit` | všechny tři služby (databáze běží dál) |
| `hd restart` | jen herní server; `hd restart vse` i přihlašovací server a stránku |
| `hd aktualizovat` | stáhne novinky z gitu, přeloží a pustí znovu |
| `hd konzole` | okno herního serveru; odejít bez vypnutí: Ctrl+B a pak D |
| `hd prikaz <řádek>` | pošle řádek na konzoli, třeba `hd prikaz server info` |
| `hd ucet <jméno> [heslo]` | založí herní účet; bez hesla vymyslí náhodné a vypíše ho |
| `hd prikaz account set gmlevel <jméno> 3 -1` | udělá z účtu správce hry (příkazy `DEV;…` a příkazy GM) |
| `hd prikaz account delete <jméno>` | smaže účet i s hrdiny |
| `hd povolit <adresa>` | pustí ke stránce další adresu, `hd zakazat <adresa>` ji odebere |
| `hd zaloha` | záloha účtů a postav do `/srv/hd/zalohy` (sama běží každý den v 5:15) |
| `hd log [web\|hra\|hd]` | poslední řádky výpisu stránky, herního serveru nebo hry |

Po restartu počítače se všechno pustí samo. Když herní server spadne, služba ho pustí znovu.

`hd povolit`, `hd zakazat` a `hd restart vse` pouštějí znovu server stránky a ten při tom odpojí
hráče, kteří právě hrají v prohlížeči.

Nový účet nemá hrdinu: hráč si ho po přihlášení založí v menu (Hrdinové, Nový hrdina).

## Co kde je

Všechno je ve složce `/srv/hd` a patří uživateli `hd`, pod kterým servery běží:

| Složka nebo soubor | Co v ní je |
|---|---|
| `azerothcore` | zdrojáky serveru s modulem (větev `hero-defense`) |
| `benilla-wotlk-web` | zdrojáky klienta, kvůli serveru stránky (větev `web_client`) |
| `build` | mezivýsledky překladu serveru |
| `server/bin`, `server/etc` | přeložený server a jeho konfigurace (jsou v ní hesla databáze) |
| `server/data` | mapy (`dbc`, `maps`, `Cameras`, `vmaps`, `mmaps`), nahrané z Windows |
| `server/logs` | výpisy serveru |
| `hra/Data` | data hry pro klienta v prohlížeči (zmenšený klient z `Zmensit klienta.bat`) |
| `web/dist-hraci` | sestavený klient pro prohlížeč, nahraný z Windows |
| `web_stav` | certifikát stránky se soukromým klíčem (vlastní, nebo kopie certifikátu k doméně ve složce `cert`) |
| `nastaveni` | port stránky, povolené adresy a certifikát (vzor: `nastaveni.vzor`) |
| `zalohy` | zálohy účtů a postav, 14 dní zpět |

Služby: `hd-auth` (přihlašovací server), `hd-world` (herní server, běží v `tmux` kvůli konzoli)
a `hd-web` (stránka). Databáze je systémová služba `mysql`.

## Síť a bezpečnost

- Z internetu je otevřené jen SSH (port 22, přihlášení jen klíčem) a port stránky (výchozí 8443,
  s certifikátem k doméně 443), a ten jen pro adresy přidané přes `hd povolit`. Stará se o to
  firewall `ufw`. Port 80 se otevírá sám jen na chvíli, když se vydává nebo obnovuje certifikát.
  Porty hry se otevírají jen kvůli hráčům s klientem pro Windows (níže).
- Bez domény má stránka vlastní certifikát a prohlížeč před ní poprvé varuje. S doménou
  (`certifikat.sh <doména>`, viz níže) jí prohlížeč věří a adresa je `https://<doména>/`.
  Certifikát se obnovuje sám.
- Stránka vydává data hry, takže nesmí být otevřená všem: kromě firewallu pouští jen povolené
  adresy sám server stránky a bez přihlášení herním účtem nevydá nic než přihlašovací stránku.
- Herní a přihlašovací server po instalaci poslouchají jen uvnitř počítače
  (`BindIP = "127.0.0.1"`). Hráči v prohlížeči se k nim dostanou přes server stránky.
- Databáze poslouchá jen uvnitř počítače a z internetu se neotvírá nikdy.

### Hráči s klientem pro Windows

Klient pro Windows se připojuje přímo k přihlašovacímu (port 3724) a hernímu serveru (8085),
takže oba porty musí být otevřené z internetu. Jednou jako root:

```
sed -i 's|^BindIP *=.*|BindIP = "0.0.0.0"|' /srv/hd/server/etc/authserver.conf /srv/hd/server/etc/worldserver.conf
mysql -e "UPDATE acore_auth.realmlist SET address='<veřejná adresa serveru>', localAddress='127.0.0.1' WHERE id=1"
ufw allow 3724/tcp
ufw allow 8085/tcp
hd restart vse
```

Hráč pak nastaví adresu nebo doménu serveru: v pracovní složce `set "WOW_HOST=<adresa>:3724"`
v `nastaveni.bat`, v balíčku pro hráče soubor `adresa_serveru.txt` vedle `Hrat.bat`. Stránku
tyhle porty nezpřístupní, hráčů v prohlížeči se změna netýká a `hd aktualizovat` ji nepřepíše.
Kdo zná jméno účtu, může z internetu zkoušet hesla: účty zakládat s náhodným heslem
(`hd ucet <jméno>` bez hesla). Zavřít zase: `BindIP = "127.0.0.1"`, `ufw delete allow 3724/tcp`,
`ufw delete allow 8085/tcp` a `hd restart vse`.

## Aktualizace

| Co se změnilo | Co udělat |
|---|---|
| Hra (server, addon, menu, data jednotek) | po pushnutí na git na serveru `hd aktualizovat` |
| Program klienta | navíc na Windows sestavit klienta pro prohlížeč (`web/build.sh play web/dist-hraci`) a nahrát `web/dist-hraci` do `/srv/hd/web/dist-hraci` |
| Nový model nebo zvuk z původní hry | na Windows `Zmensit klienta.bat`, nahrát `klient\WoW\Data` do `/srv/hd/hra/Data`, v modulu `node tools/klient/zasoba_webu.js` a změněný `web/zasoba.txt` (repozitář klienta) pushnout; pak `hd aktualizovat` |

`hd aktualizovat` stáhne oba repozitáře, přeloží herní server a server stránky a teprve potom
servery na chvíli zastaví a pustí znovu. Když se překlad nepovede, běží dál stará verze. Změněné
SQL si herní server nahraje sám při startu. Změna modulu se překládá minuty, první překlad na
dvou jádrech čtvrt hodiny (server stránky 2 minuty).

Seznam souborů, které si klient v prohlížeči stahuje předem (`web/zasoba.txt` v repozitáři
klienta), zkopíruje `hd aktualizovat` ke stránce sám. Co v něm chybí, čte klient za hry po jednom
a hra se přitom zadrhává; server stránky si takové soubory zapisuje do
`/srv/hd/web_stav/hd-web-nauceno.txt` a dalším hráčům je posílá předem. Když tenhle soubor za hry
roste, je to důvod seznam doplnit (`tools/klient/CTI_ME.md` v modulu).

## Zátěž

Změřeno na VPS se 2 jádry (AMD EPYC) a 8 GB paměti, klient v prohlížeči přes internet:

| Stav | Herní server (z jednoho jádra) | Tick mapy |
|---|---|---|
| nikdo nehraje | 50–60 % | – |
| hra jednoho hráče, vlny 15 a 25 | 50–65 % | průměr 10 ms, nejvíc 17 ms |
| `DEV;stress`: 8 arén, 896 věží, 280 nepřátel | 70–78 % | průměr 10 ms, nejvíc 23 ms |

Databáze, přihlašovací server a server stránky berou dohromady do 3 % jádra. Paměti je obsazeno
3,2 GB z 8 (herní server 2,0 GB, databáze 0,7 GB, server stránky 0,1 GB). Herní server počítá
na jednom jádru i tehdy, když nikdo nehraje: okolí hradu drží svět nahraný (hrad je aktivní
objekt) a mapa se přepočítává stokrát za sekundu. Osm skutečně připojených hráčů změřeno není.

## Založení na novém počítači

1. Ubuntu 24.04 LTS, balíky: `git cmake make gcc g++ clang lld libmysqlclient-dev libssl-dev
   libbz2-dev libreadline-dev libncurses-dev libboost-all-dev mysql-server tmux curl ufw`.
2. Uživatel `hd` (bez hesla), složka `/srv/hd` (patří mu) a odkládací soubor aspoň 4 GB.
   SSH jen klíčem (`PasswordAuthentication no`, `PermitRootLogin prohibit-password`).
3. Databáze: uživatel `acore` a databáze `acore_auth`, `acore_characters` a `acore_world` jako
   v `data/sql/create/create_mysql.sql`, jen s vlastním heslem; heslo uložit do `/srv/hd/.db_heslo`
   (práva 600, vlastník `hd`).
4. Jako `hd` naklonovat do `/srv/hd` oba forky (`azerothcore` z větve `hero-defense`,
   `benilla-wotlk-web` z větve `web_client`) a nainstalovat Rust (`rustup`).
5. Přeložit:

   ```
   cd /srv/hd/benilla-wotlk-web && cargo build --release -p benilla-web-host
   cd /srv/hd && cmake -S azerothcore -B build -DCMAKE_INSTALL_PREFIX=/srv/hd/server \
     -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=RelWithDebInfo \
     -DCMAKE_C_FLAGS_RELWITHDEBINFO="-O2 -g1 -DNDEBUG" -DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O2 -g1 -DNDEBUG" \
     -DCMAKE_EXE_LINKER_FLAGS=-fuse-ld=lld -DCMAKE_SHARED_LINKER_FLAGS=-fuse-ld=lld \
     -DWITH_WARNINGS=0 -DTOOLS_BUILD=none -DSCRIPTS=static -DMODULES=static
   make -C build -j2 && make -C build install
   ```

6. Z Windows nahrát mapy do `server/data`, klienta pro prohlížeč do `web/dist-hraci`, data hry do
   `hra/Data` a zvuky addonu (`addon/HeroDefense/Sounds/*.wav`, nejsou v gitu) do
   `/srv/hd/zvuky_addonu`.
7. Jako root `bash azerothcore/modules/mod-hero-defense/tools/prostredi/linux/instalace.sh`:
   nainstaluje příkaz `hd`, služby, výchozí nastavení a konfiguraci serveru.
8. Firewall: `ufw default deny incoming`, `ufw allow 22/tcp`, `ufw enable`; adresy hráčů pak přes
   `hd povolit`.
9. `hd spustit`. Při prvním startu si herní server naplní databáze, trvá to asi dvě minuty.
   Potom `hd ucet <jméno>` pro každého hráče.
10. S doménou (záznam A vede na tento počítač) jako root `bash certifikat.sh <doména>`: vydá
    certifikát Let's Encrypt, zařídí jeho obnovu a přesune stránku na port 443.
