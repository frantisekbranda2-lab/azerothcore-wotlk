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
| `hd verejna zapnout`, `vypnout` | stránka pro všechny adresy (chrání ji přihlášení herním účtem), nebo zpět jen pro povolené |
| `hd povolit <adresa>` | pustí ke stránce další adresu, `hd zakazat <adresa>` ji odebere; platí, když stránka není otevřená všem |
| `hd zkouska stav`, `zaloz`, `uklid` | zkušební účet správce hry pro regresní zkoušku klienta v prohlížeči (níže, Zkouška po nasazení) |
| `hd zaloha` | záloha účtů a postav do `/srv/hd/zalohy` (sama běží každý den v 5:15) |
| `hd log [web\|hra\|hd]` | poslední řádky výpisu stránky, herního serveru nebo hry |

Po restartu počítače se všechno pustí samo. Když herní server spadne, služba ho pustí znovu.
Když služby neběží a hráči se nemůžou přihlásit, postup je níže v části Když se nejde přihlásit.

`hd verejna`, `hd povolit`, `hd zakazat` a `hd restart vse` pouštějí znovu server stránky a ten
při tom odpojí hráče, kteří právě hrají v prohlížeči.

`hd ucet` vypíše jméno a heslo, jen když účet opravdu vznikl; jinak napíše proč (účet už
existuje, jméno má jiné znaky než písmena a číslice nebo víc než 16 znaků, herní server neběží).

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
| `ucty` | žádosti o účet a správa účtů: databáze, pošta, správci (vzor: `ucty.vzor`); bez něj je registrace vypnutá |
| `web_stav/posta` | e-maily o žádostech, dokud není nastavená pošta |
| `zalohy` | zálohy účtů a postav, 14 dní zpět |

Služby: `hd-auth` (přihlašovací server), `hd-world` (herní server, běží v `tmux` kvůli konzoli)
a `hd-web` (stránka). Databáze je systémová služba `mysql`.

## Síť a bezpečnost

- Z internetu je otevřené jen SSH (port 22, přihlášení jen klíčem) a port stránky (výchozí 8443,
  s certifikátem k doméně 443). Port stránky je otevřený buď jen adresám přidaným přes
  `hd povolit`, nebo po `hd verejna zapnout` všem. Stará se o to firewall `ufw`. Port 80 se
  otevírá sám jen na chvíli, když se vydává nebo obnovuje certifikát. Porty hry se otevírají jen
  kvůli hráčům s klientem pro Windows (níže).
- Bez domény má stránka vlastní certifikát a prohlížeč před ní poprvé varuje. S doménou
  (`certifikat.sh <doména>`, viz níže) jí prohlížeč věří a adresa je `https://<doména>/`.
  Certifikát se obnovuje sám.
- Stránka vydává data hry, takže je nesmí dostat nikdo bez účtu: bez přihlášení herním účtem
  server stránky nevydá nic než přihlašovací stránku. Kdo se smí aspoň připojit, má dva režimy:
  - **Jen povolené adresy** (výchozí): kromě firewallu pouští jen adresy z `hd povolit` i sám
    server stránky. Bezpečnější, ale hráč s proměnlivou adresou se po její změně nepřipojí.
  - **Otevřená všem** (`hd verejna zapnout`): připojí se kdokoli a data chrání jen přihlášení.
    Zpět `hd verejna vypnout`; seznam povolených adres při tom zůstává.
- **Špatná hesla.** Každý třetí špatný pokus z jedné adresy ji zamkne: poprvé na 2 minuty, pak
  pokaždé na 15 minut. Počítadlo smaže správné přihlášení nebo půl hodiny bez špatného pokusu.
  Pravidlo platí dvakrát a každé místo počítá zvlášť: na stránce (server stránky, v paměti, po
  jeho restartu začíná od nuly) a u přihlašovacího serveru pro klienty pro Windows (počítadlo
  v paměti, zámek jako řádek v tabulce `acore_auth.ip_banned`, který po vypršení sám zmizí).
  Zamčená adresa se během zámku nepřihlásí ani správným heslem. Stránka navíc ze všech adres
  dohromady pustí nejvýš 40 špatných pokusů za 5 minut, potom přihlašování na chvíli odmítá všem.
  Odemknout adresu ručně: u stránky `systemctl restart hd-web` (odpojí hráče v prohlížeči),
  u klientů pro Windows `mysql -e "DELETE FROM acore_auth.ip_banned WHERE ip='<adresa>'"`.
- Když je stránka otevřená všem, stojí všechno na heslech: účty zakládat jen s náhodným heslem
  (`hd ucet <jméno>` bez hesla) a zvlášť účty správců hry musí mít heslo silné.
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
Kdo zná jméno účtu, může z internetu zkoušet hesla: po každém třetím špatném pokusu přihlašovací
server adresu zamkne (výše, Špatná hesla) a klient pro Windows pak do konce zámku dostává stejnou
odpověď jako zablokovaná adresa. Účty zakládat s náhodným heslem (`hd ucet <jméno>` bez hesla).
Zavřít zase: `BindIP = "127.0.0.1"`, `ufw delete allow 3724/tcp`,
`ufw delete allow 8085/tcp` a `hd restart vse`.

### Přístup dalšího člověka (nebo jeho agenta)

Kdo má na serveru klíč, je na něm `root` a může všechno, včetně smazání databáze. Přístup dostane
jen ten, kdo server spravuje spolu s majitelem.

1. **Nový člověk si u sebe vyrobí klíč** a pošle jen jeho veřejnou půlku (soubor `.pub`, jeden
   řádek začínající `ssh-ed25519`). Soukromý klíč jeho počítač neopouští a do gitu nepatří:

   ```
   ssh-keygen -t ed25519 -f %USERPROFILE%\.ssh\hd-hosting
   ```

2. **Ten, kdo přístup už má, přidá řádek z `.pub` na server** na konec souboru
   `/root/.ssh/authorized_keys` (každý klíč na vlastním řádku). Z příkazového řádku Windows:

   ```
   type hd-hosting.pub | ssh root@<server> "cat >> /root/.ssh/authorized_keys"
   ```

   Odebrání přístupu je smazání toho řádku. Přihlášení heslem je na serveru vypnuté.
3. **Nový člověk se poprvé připojí sám, ne agent:**

   ```
   ssh -i %USERPROFILE%\.ssh\hd-hosting root@<server> "hd stav"
   ```

   SSH se při prvním spojení zeptá, jestli serveru věřit (otisk klíče serveru vypíše na serveru
   `ssh-keygen -lf /etc/ssh/ssh_host_ed25519_key.pub`); po potvrzení si ho zapamatuje. Adresu
   serveru řekne majitel, v gitu není.

Aby se uměl připojit i agent (Claude Code a podobné), musí platit tři věci. Když jedna chybí,
agent se nepřipojí, i když člověk ve vlastním okně ano:

- **Cesta po síti.** Odchozí spojení na port 22 serveru z prostředí, ve kterém agent pouští
  příkazy. Agent v izolovaném prostředí (sandbox, cloud, kontejner) ho mít nemusí. Zkouška
  v PowerShellu: `Test-NetConnection <server> -Port 22` má vypsat `TcpTestSucceeded : True`.
- **Klíč, který jde použít bez psaní.** Agent neumí napsat heslo ke klíči. Buď klíč bez hesla
  (pak ho chrání jen účet ve Windows), nebo klíč s heslem odemčený ve službě `ssh-agent` Windows:

  ```
  Get-Service ssh-agent | Set-Service -StartupType Automatic
  Start-Service ssh-agent
  ssh-add $env:USERPROFILE\.ssh\hd-hosting
  ```

  Takto uložený klíč vidí jen `C:\Windows\System32\OpenSSH\ssh.exe`, ne `ssh` z Git Bash.
- **Svolení ten klíč použít.** Agent smí sahat jen na to, co mu jeho člověk dovolil: klíč mimo
  pracovní složku nebo příkaz `ssh` mu musí povolit (u Claude Code oprávnění k příkazu, případně
  výjimka ze sandboxu).

Agent pak volá `ssh` vždy s `-o BatchMode=yes`: když něco chybí, příkaz hned skončí chybou,
místo aby čekal na odpověď, kterou nemá kdo napsat.

```
C:\Windows\System32\OpenSSH\ssh.exe -o BatchMode=yes -o ConnectTimeout=15 root@<server> "hd stav"
```

Skript o víc řádcích se posílá na vstup (`ssh … "bash -s" < skript.sh`); v Git Bash před takový
příkaz patří `MSYS_NO_PATHCONV=1`. Adresu serveru si agent drží mimo git (třeba jako `Host
hd-hosting` v `%USERPROFILE%\.ssh\config`) a do souborů v repozitářích píše `<server>`.

Pravidla pro každého, kdo na serveru něco dělá, člověka i agenta:

- Restart, `hd aktualizovat`, `hd verejna`, `hd povolit` a `hd zakazat` jen když nikdo nehraje (`hd zkouska
  stav` vypíše `ve svete: 0`) a po domluvě; hra je jedna společná a restart ji všem ukončí.
- Nic nemazat bez domluvy (účty, hrdiny, zálohy, složky `dist-hraci.stare*`).
- Hesla nevypisovat a neukládat: heslo databáze je jen v `/srv/hd/.db_heslo` a v konfiguraci
  serveru, hesla hráčů zná jen hráč.
- Změny hry nejdou na server ručně, ale přes git a `hd aktualizovat` (Aktualizace níže).

## Žádosti o účet a správa účtů

Přihlašovací stránka umí přijímat žádosti o účet. Zapíná to soubor `/srv/hd/ucty`; bez něj
stránka registraci nenabízí a všechno funguje jako dřív (`hd ucet`).

**Jak to chodí.** Hráč na přihlašovací stránce klikne na *Požádej o něj* a vyplní jméno účtu,
heslo a e-mail. Server stránky žádost uloží a správcům pošle e-mail s odkazem. Odkaz otevře
stránku se žádostí a tlačítky *Schválit* a *Zamítnout*; schválením vznikne herní účet a žadateli
přijde e-mail, že může hrát. Samotné otevření odkazu nic nerozhodne, protože poštovní servery
odkazy z e-mailů samy otvírají. Heslo se nikam neukládá: u žádosti je jen sůl a ověřovač, ze
kterých se pak založí účet (stejně hesla ukládá hra).

**Omezení.** Jeden e-mail smí mít jednu žádost a jeden účet. Žádostí smí přijít nejvýš 10 za
hodinu celkem a 2 za den z jedné adresy; obojí se mění na stránce správy. Tam se také zadávají
adresy (IP nebo síť) a e-maily (adresa nebo doména), ze kterých formulář žádost nepřijme, a
registrace se tam dá zavřít úplně. Jedna adresa navíc smí formulář odeslat nejvýš osmkrát za
deset minut.

**Správa** je na adrese `https://<adresa hry>/sprava.html`. Přihlašuje se herním účtem a pustí
jen účet s právy správce hry (úroveň 3, `account set gmlevel <jméno> 3 -1` v konzoli serveru).
Je tam:

- seznam žádostí se schválením, zamítnutím a smazáním (smazaná žádost uvolní e-mail pro novou),
- seznam účtů: e-mail, poslední přihlášení a adresa, počet her a výher, průměrná úroveň hrdiny
  na konci hry, průměrná a nejvyšší dosažená vlna, čas na serveru (přihlášení do hry) a čas ve
  hře (rozehrané hry); účet jde zablokovat a odblokovat,
- feedback hráčů z beta testování (níže),
- filtr nad seznamy podle jména, e-mailu nebo adresy (u feedbacku i podle textu a poznámky),
- odmítané adresy a e-maily a limity žádostí.

**Feedback.** Hráč ho pošle tlačítkem Feedback u chatu ve hře nebo v hlavním menu; herní server
ho uloží do tabulky `hd_feedback` databáze postav i s účtem, hrdinou, místem (hra a vlna, svět
mimo hru, menu) a verzí klienta. Ve správě jsou nové první. Správce nastaví stav (nový,
přečtený, v backlogu, vyřízený, zamítnutý) a poznámku, třeba číslo bodu v backlogu, a uloží;
*Kopírovat* dá text i s údaji do schránky pro vložení do backlogu, *Smazat* feedback smaže
nadobro. Účet smí poslat jeden feedback za 30 sekund a deset za hodinu. Každý přijatý feedback
je i ve výpisu hry (`hd log hd`, řádek `Feedback (druh, místo) od …`). Tabulku zakládá herní
server; `hd zaloha` ji zálohuje s databází postav. E-mail o novém feedbacku se neposílá.

Úroveň hrdiny a účet se k výsledku hry zapisují od changelogu 53; u starších her se účet dohledá
přes hrdinu a úroveň chybí.

**E-mail správce.** Každý účet správce musí mít e-mail. Kdo ho nemá, toho stránka po přihlášení
(do hry i do správy) nepustí dál, dokud ho nezadá. Na e-maily účtů správců chodí zprávy o
žádostech; `spravci` v souboru `/srv/hd/ucty` jsou jen adresy navíc a můžou zůstat prázdné.

**Zapnutí** (jako root):

```
install -m 600 -o hd -g hd /srv/hd/azerothcore/modules/mod-hero-defense/tools/prostredi/linux/ucty.vzor /srv/hd/ucty
nano /srv/hd/ucty                      # pošta, správci, adresa stránky
install -m 600 -o hd -g hd /dev/null /srv/hd/.smtp_heslo && nano /srv/hd/.smtp_heslo   # heslo schránky
systemctl restart hd-web               # odpojí hráče, kteří právě hrají v prohlížeči
journalctl -u hd-web -n 20             # řádek "zadosti o ucet a sprava uctu"
```

Pošta jde přes SMTP libovolné schránky (port 465 nebo 587). Dokud `smtp_server` v souboru není,
e-maily se jen ukládají do `/srv/hd/web_stav/posta` a žádosti se schvalují na stránce správy.
Když se server stránky s `/srv/hd/ucty` nepustí, řekne proč ve výpisu služby (nejčastěji chybí
soubor s heslem nebo je špatně adresa v `posta_od` či `spravci`).

Tabulky `hd_web_zadost`, `hd_web_filtr` a `hd_web_nastaveni` si server stránky založí sám
v databázi účtů; `hd zaloha` je zálohuje s ní.

## Aktualizace

| Co se změnilo | Co udělat |
|---|---|
| Hra (server, addon, menu, data jednotek) | po pushnutí na git na serveru `hd aktualizovat` |
| Program klienta | navíc na Windows sestavit klienta pro prohlížeč (`web/build.sh play web/dist-hraci`) a nahrát `web/dist-hraci` do `/srv/hd/web/dist-hraci` (postup níže) |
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

### Zkouška po nasazení

Po `hd aktualizovat` a po nahrání nového klienta patří regresní zkouška klienta v prohlížeči:
odehraje bez okna celou hru proti hostingu a řekne, jestli prošla. Postup, co je k ní potřeba
a jak číst výsledek, je v `docs/WEB_ZKOUSKA.md` v repozitáři klienta. Na serveru k ní patří:

```
hd zkouska stav     # ve svete: 0 = nikdo nehraje, jde zkoušet
hd zkouska zaloz    # založí účet "zkouska" s právy správce hry a vypíše jen jeho heslo
hd zkouska uklid    # po zkoušce smaže hrdiny účtu i účet
```

Účet má práva správce hry a herní porty jsou otevřené do internetu, proto existuje jen po dobu
zkoušky. `zaloz` odmítne, když někdo hraje nebo účet už existuje; `uklid` počká, až hrdina odejde
ze světa (minutu po zavření prohlížeče).

### Nahrání nového klienta pro prohlížeč

Na Windows v Git Bash, ve složce `benilla-wotlk-web/web` po `web/build.sh play web/dist-hraci`
(`<server>` je adresa hostingu). Nahrává se vedle běžící stránky; po zabalení je to asi 100 MB,
na lince s odesíláním 13 Mbit/s minuta:

```
tar -cf - dist-hraci | gzip -1 | ssh root@<server> 'rm -rf /srv/hd/web/nove && mkdir -p /srv/hd/web/nove && tar -xz -C /srv/hd/web/nove && chown -R hd:hd /srv/hd/web/nove'
sha256sum dist-hraci/benilla_web_bg.wasm
```

Na serveru jako root, když zrovna nikdo stránku nenačítá:

```
cd /srv/hd/web
sha256sum nove/dist-hraci/benilla_web_bg.wasm     # stejný součet jako na Windows
rm -rf dist-hraci.stare
mv dist-hraci dist-hraci.stare && mv nove/dist-hraci dist-hraci && rmdir nove
```

Server stránky se pouštět znovu nemusí a nikoho to neodpojí: soubory stránky čte z disku při
každém dotazu. Hráč dostane nového klienta při příštím otevření stránky (stáhne 19 MB), rozehraná
hra běží dál se starým. Když nový klient nefunguje, vrátí se starý:

```
mv dist-hraci dist-hraci.spatne && mv dist-hraci.stare dist-hraci
find dist-hraci -type f -exec touch {} +
```

Druhý řádek dá souborům stránky nový čas. Bez něj má vrácený klient starší čas než ten, který si
prohlížeče mezitím stáhly, server stránky jim na dotaz odpoví „nezměněno“ a prohlížeč spojí nový
`benilla_web.js` se starým klientem: hra nenaběhne (backlog 25). Samotný návrat se 7. 12. 2026
nezkoušel, postup vychází z toho, jak server na dotaz s časem odpovídá.

Když je klíč SSH uložený ve správci klíčů Windows, vidí ho jen `ssh.exe` z
`C:\Windows\System32\OpenSSH`, ne `ssh` z Git Bash. Před takový příkaz v Git Bash patří
`MSYS_NO_PATHCONV=1`, jinak Git Bash přepíše cesty, které začínají lomítkem.

### Co si hráč v prohlížeči stahuje znovu

Soubory hry zůstávají uložené v prohlížeči. Při každém otevření stránky se porovnají se seznamem
serveru a stáhne se jen to, co chybí nebo se změnilo:

| Co se stalo | Co prohlížeč stáhne |
|---|---|
| restart serverů, `hd aktualizovat` beze změny dat | nic |
| změna hry z gitu (addon, menu, modely Hero Defense) | jen změněné soubory |
| nový klient ve `web/dist-hraci` | klienta, 19 MB |
| nové soubory v seznamu zásoby | jen ty nové |
| nový zmenšený klient v `hra/Data` | všechny soubory z archivů, které se změnily (`tools/klient/CTI_ME.md`) |
| jiný prohlížeč nebo profil, anonymní okno, smazaná data stránek | všechno, 830 MB |

Zásoba patří k prohlížeči, ne k účtu. Co se stáhlo, je vidět v `hd log web`
(`zasoba: … z … souboru, … MB`).

## Když se nejde přihlásit

Stránka se otevře, ale přihlášení skončí hláškou „Herní server neodpovídá. Zkus to za chvíli.“:
server stránky běží a nedovolal se přihlašovacího serveru (v `hd log web` řádek
`prihlasovaci server … neodpovida`). Dohled poskytovatele v tu chvíli ukazuje, že je vše
v pořádku, hlídá jen to, že počítač běží.

```
hd stav       # u každé služby má být active
hd spustit    # pustí, co neběží; běžících služeb se nedotkne
```

Tak hra 8. 12. 2026 devět hodin neběžela (changelog 38): automatická aktualizace systému
zastavila na 9 s databázi a systemd s ní zastavil i herní a přihlašovací server, které ji měly
jako `Requires`. Od té doby ji mají jen jako `Wants`: krátký výpadek databáze servery přečkají,
po delším (od půl minuty) se ukončí a služba je pustí znovu, hra rozehraná v tu chvíli tím končí.

Automatické aktualizace systému (`unattended-upgrades`) běží každý den mezi 6. a 7. hodinou
ráno. Co udělaly, je v `/var/log/apt/history.log`; co se v tu dobu dělo se službami, ukáže
`journalctl --since "6:00" --until "7:10" | grep -E "mysql|hd-"`. Že výpadek služeb nikdo
nehlásí, je bod 34 v backlogu.

## Když se hra zadrhává

Hráč v prohlížeči má vpravo dole ukazatel, například `168 fps · 42 ms`: snímky za sekundu
a odezvu herního serveru (čas posledního pingu tam a zpět; měří se jednou za 30 s). Po snímku
delším než 100 ms k tomu na 6 s přibude `zásek 167 ms`. Nízké snímky při dobré odezvě ukazují na
počítač hráče, vysoká odezva na síť nebo server.

Zadrhávat se může server, síť, nebo klient v prohlížeči. Každé jde změřit zvlášť:

| Kde | Jak změřit | V pořádku je |
|---|---|---|
| Herní server | `hd prikaz server info` a v `hd konzole` řádek `Update time diff`; za hry řádky „tick mapy“ v `hd log hd`; `vmstat 1 5` | krok světa do 10 ms, tick mapy kolem 10 ms, sloupec `st` nula a nic v odkládacím souboru (`si`, `so`) |
| Síť | z počítače hráče `ping <server>`; na serveru `hd prikaz pinfo <hrdina>` (latence, v `hd konzole`) | odezva do 100 ms beze ztrát |
| Klient v prohlížeči | za hry `wc -l /srv/hd/web_stav/hd-web-nauceno.txt`; u hráče v konzoli prohlížeče (F12) `window.__benilla_zasoba_stav.mimo` | soubor neroste, `mimo` zůstává u nuly |

Sloupec `st` říká, kolik času procesoru bere počítači hostitel VPS. Poslední řádek tabulky hlídá
soubory mimo zásobu: klient je čte po jednom a u každého hra na okamžik stojí. Tak se zadrhávala
první hra na hostingu 7. 12. 2026 (464 souborů za sedm minut při kroku světa 1 ms a odezvě
40 ms); opravil to seznam zásoby ze zmenšeného klienta (changelog 34). Snímky za sekundu
v prohlížeči hráče odsud změřit nejdou; hráč je vidí na ukazateli v rohu a ve zkoušce je měří
`web/zkouska.mjs --fps`.

Krátké záseky při dobrých snímcích i odezvě (začátek vlny, přesun mezi hradem a arénou, rychlé
otočení) byly do changelogu 36 chyba klienta: shadery se překládaly a modely četly uvnitř snímku
a v seznamu zásoby chyběly modely některých nepřátel a vzhled hrdinů. Jak se hledají
(`web/zkouska.mjs --zaseky`) a co zůstává, je v `docs/WEB_KLIENT.md` klienta, část Záseky ve hře.

### Když hráče za hry odpojí

Hráč, kterého hra vrátí na přihlašovací obrazovku, přišel o spojení s herním serverem. Proč, se
při běžné úrovni výpisu nikde nezapíše (backlog 31): herní server píše důvod vyhození na úrovni
info a do výpisu jdou jen chyby. Do restartu herního serveru zapne podrobnější výpis

```
hd prikaz server set loglevel 1 root 4
```

a zpět ho vrátí `hd prikaz server set loglevel 1 root 2`. V `hd log hra` je pak vidět přihlášení
hrdinů (vyzkoušeno); jestli i důvod vyhození, vyzkoušené není. Regresní zkouška si konec spojení
zapisuje sama (`zkouska: websocket /ws/8085 zavren: kod …`, popis v `docs/WEB_ZKOUSKA.md`
klienta).

Hra, ve které nezůstal žádný hráč, běží dál. Ukončí ji správce hry příkazem `DEV;end`
z vývojářského okna addonu, nebo `hd restart`, když nikdo nehraje.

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
   `hd povolit`, nebo stránku otevřít všem přes `hd verejna zapnout`.
9. `hd spustit`. Při prvním startu si herní server naplní databáze, trvá to asi dvě minuty.
   Potom `hd ucet <jméno>` pro každého hráče.
10. S doménou (záznam A vede na tento počítač) jako root `bash certifikat.sh <doména>`: vydá
    certifikát Let's Encrypt, zařídí jeho obnovu a přesune stránku na port 443.
