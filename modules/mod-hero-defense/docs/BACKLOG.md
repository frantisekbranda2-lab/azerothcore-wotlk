# Hero Defense na WotLK: backlog

Otevřené úkoly a nahlášené chyby verze pro WotLK (AzerothCore 3.3.5a, klient `benilla-wotlk`). Hotové
věci se odsud mažou a zapisují do [CHANGELOG.md](CHANGELOG.md). Čísla bodů zůstávají stejná, i když se
jiné body smažou. Co zbývá z převodu samotného, je v [PREVOD.md](PREVOD.md) (Další kroky).

Backlog hry společný s verzí 1.12 (nové funkce, balance) je dál v `HERO_DEFENSE_BACKLOG.md` verze 1.12.

Stav k 2. 12. 2026: body 3 až 18 jsou uzavřené a vyzkoušené (body 3, 7 a 8 changelog 7, body 5 a 9
až 18 changelog 8). Otevřený je bod 22 (vzhled a zvuk z dat 3.3.5a, Adam 2. 12.; bod 19, efekty
kouzel, je changelog 15, bod 20, modely jednotek, changelog 16, bod 21, nepřátelé a bossové, changelog
17, první část bodu 22 changelog 18).

Stav k 7. 12. 2026: přibyly body 23 až 27 z provozu na hostingu a klienta v prohlížeči (changelog
33 až 35) a body 28 až 30 z hledání záseků v prohlížeči a z regresní zkoušky (changelog 36).
8. 12. 2026 přibyl bod 31 ze zkoušky po nasazení na hosting (changelog 37) a body 32 a 33 (zvuk
při načítací obrazovce, propady snímků v prohlížeči), které jsou na řadě jako první, a bod 34
z výpadku hry na hostingu (changelog 38). Další nové číslo bodu je 35.

---

## Vzhled a zvuk z dat 3.3.5a

Zadání (Adam, 2. 12.): když už hra běží na klientovi 3.3.5a, využít hezčí efekty kouzel, modely
a zvuky z TBC a WotLK. Dělá se po fázích: zvuky, hudba bossů a Healing Wave jako Chain Heal jsou
changelog 14, efekty kouzel changelog 15, modely jednotek changelog 16, nepřátelé podle datadisků
a bossové Fel Reaver a Sindragosa changelog 17, seznam vzhledů a zmenšený klient changelog 18.

- **22 – Balíček pro hráče s novými daty.** Seznam vzhledů (`tools/klient/pouziva_hra.json`)
  a zmenšený klient v `klient\WoW` jsou hotové (changelog 18). Zbývá, až bude přeložený server
  a hráčský klient a změny 14 až 17 vyzkoušené ve hře: spustit hru nad zmenšeným klientem a ověřit
  záznamem čtení (`WOW_READ_TRACE`, `zmensit_klienta.js --chybi`), že nic nechybí, a vyrobit balíček
  (`Pripravit balicek.bat`). Když se po zkoušce změní některý model, zvuk nebo hudba, nejdřív znovu
  `pouziva_hra.js` a `Zmensit klienta.bat`.

## Hosting a klient v prohlížeči

- **26 – Zásoba: značka po souborech místo po archivech.** Po novém zmenšení klienta si hráč
  v prohlížeči stáhne znovu všechny soubory zásoby z každého archivu, který se změnil, i když
  přibyl jediný model (`common.MPQ` je čtvrtina zásoby; rozpis v `tools/klient/CTI_ME.md`). Kdyby
  server stránky (`zasoba.rs` v repozitáři klienta) dával značku každému souboru zvlášť, stahovaly
  by se jen soubory, které se opravdu změnily.
- **27 – Zátěž serveru v klidu a plná lobby.** Herní server bere na hostingu 50 až 60 % jednoho
  jádra, i když nikdo nehraje (okolí hradu drží svět nahraný a mapa se přepočítává stokrát za
  sekundu; `tools/prostredi/linux/CTI_ME.md`, část Zátěž). Zatím se neřeší (rozhodnutí 7. 12.).
  Osm skutečně připojených hráčů a celá hra klientem pro Windows proti hostingu změřené nejsou.
- **28 – Klient v prohlížeči: synchronní čtení uvnitř snímku.** Modely a textury se od changelogu
  36 čtou tak, že snímek běží dál. První přehrání každého zvuku (`SoundKits::sfx`), skládání
  vzhledu postavy z textur a dalších asi 60 míst ale čtou soubor synchronně uprostřed snímku. Ze
  zásoby to trvá pár milisekund a v měřených hrách to zásek nad 50 ms neudělalo (tři dlouhá čtení,
  89 až 317 ms, způsobilo focení zkoušky, ne hra). Soubor mimo zásobu ale znamená dotaz na server
  a zásek podle odezvy. Zvuky by šly načítat stejně jako modely: spustit čtení a přehrát, až
  dorazí.
- **29 – Klient v prohlížeči: varianty shaderů, které předehřátí nezná.** Asi deset variant se
  překládá až ve hře (v logu `pipeline compiled LIVE`), například průhledné modely se stínem
  a efekty s přičítáním barev. Od changelogu 36 hru nezaseknou čekáním na prohlížeč, jen se věc
  ukáže o pár snímků později. Složení shaderu pro novou variantu (`naga_oil`) ale zůstává prací
  uvnitř snímku, 30 až 40 ms; na zatíženém počítači z toho byl snímek 56 ms. Doplnit varianty do
  předehřátí (`pipe_warm/menagerie.rs` v repozitáři klienta); předehřátí navíc končí časovým
  limitem 10 s, když ještě asi 280 variant není hotových.
- **30 – Klient v prohlížeči: tlačítko Konec v menu nechá stránku stát.** Po kliknutí klient
  skončí (`login: QuitGame`), na stránce zůstane poslední snímek a konzole hlásí výjimky
  `closure invoked recursively or after being dropped` (doznívající zvuk volá už zrušeného
  klienta). Hráč musí stránku načíst znovu. V prohlížeči by tlačítko mělo vrátit na přihlašovací
  formulář, nebo tam nebýt. Našla to regresní zkouška, když kliknutím minula pole jména.
- **31 – Odpojení za hry bez známé příčiny.** První regresní zkoušce po `hd aktualizovat` na
  hostingu (7. 12. 2026 23:58) se 22 s po startu hry zavřelo spojení s herním serverem (`net:
  world stream closed: websocket closed`); klient se vrátil na přihlašovací obrazovku a hra na
  serveru zůstala rozehraná bez hráče. Dva další běhy prošly a v bězích na vlastním počítači se
  to nestalo. Příčinu nejde zpětně zjistit, protože ji nikdo nezapisuje:
  - klient píše jen `websocket closed`. Má zapsat kód a čistotu zavření (`CloseEvent.code`,
    `wasClean` v `crates/benilla-app/src/net`), aby šlo rozlišit odpojení serverem (1005, čistě)
    od spojení, které spadlo po cestě (1006); řádek se pak dostane i do `HeroDefense.log` na
    serveru. Zkouška to od changelogu 37 zapisuje sama, hráčům to nepomůže;
  - herní server zapisuje důvod vyhození hráče (`network.kick`, AntiDOS) na úrovni info, výpis
    bere jen chyby. Zvážit `Logger.network=4,Server` v `worldserver.conf`;
  - server stránky konec spojení nezapisuje vůbec (`ws.rs`).

  Hra bez hráče pak běžela dál, nejméně 9 minut, než ji ukončil restart herního serveru. Zvážit,
  aby se hra bez připojených hráčů ukončila sama; dnes to musí udělat správce hry (`DEV;end`)
  nebo restart.
- **32 – Klient v prohlížeči: při načítací obrazovce se seká zvuk** (František 8. 12. 2026; na
  řadě při další práci spolu s bodem 33). Klient to do logu píše sám, ve všech třech bězích
  regresní zkoušky, kde se to počítalo (dva proti hostingu, jeden místně): za 13 s načítací
  obrazovky světa hlásí `audio: glue music stream starved` dohromady 2,6 až 3,0 s
  vloženého ticha v hudbě a `audio: N output underrun(s)` dalších asi 300 ms ticha. Podobné
  řádky jsou i při načítání menu a pak jednotlivě za hry. Míchání samo je levné (`render ≤
  0.47 ms per 23.2 ms chunk`), ale v prohlížeči běží na hlavním vlákně a řadí zvuk do Web Audio
  jen 80 ms dopředu (`sound/output/web.rs`, `SoundBufferSize`): když načítání podrží hlavní
  vlákno déle, není co hrát. Kde začít (nevyzkoušeno): větší předstih po dobu načítací
  obrazovky, hudbu načítání pouštět přehrávačem prohlížeče mimo hlavní vlákno, nebo míchat
  v `AudioWorklet`. Klient pro Windows míchá ve vlastním vlákně a hlášený není. Měřit jde počtem
  a součtem těchto řádků v logu zkoušky (`web/zkousky/hra.mjs`); bod zkoušky na to zatím není.
- **33 – Klient v prohlížeči: propady snímků až na 40** (František 8. 12. 2026; na řadě při
  další práci spolu s bodem 32). Po changelogu 36 běží hra lépe, ale ukazatel v rohu občas
  spadne až na 40 fps. Ukazatel průměruje půl sekundy, takže 40 znamená půlsekundový úsek se
  snímky kolem 25 ms, ne jeden dlouhý snímek (ten by od 100 ms ukázal `zásek N ms`). Děje se
  to při pohybu a změnách pohledu za boje: hrdina bojuje s vlnou, běhá kolem a rozhlíží se
  (František 8. 12.). Regresní zkouška je nevidí: počítá jen snímky nad 50 ms
  a průměr za celou hru (ve skrytém Chrome bez jiné zátěže 99 až 128 fps, nejvýš jeden snímek
  nad 50 ms). Kde začít:
  - napodobit to ve zkoušce: za běžící vlny hrdinu vodit a otáčet delší dobu (dnešní zkouška
    drží klávesu jen čtyřikrát po 1,2 až 2 s a myší pohled nemění vůbec) a ověřit, jestli se
    propady ukážou i ve skrytém Chrome, nebo jen v okně na monitoru 180 Hz;
  - změřit `web/zkouska.mjs --zaseky od,do,20` (práh 20 ms místo 50) a z profilu
    (`.zaseky.cpuprofile`) vyčíst, co hlavní vlákno v těch snímcích dělá;
  - doplnit do zkoušky nejnižší půlsekundu (totéž, co ukazuje ukazatel), `--fps` dnes dává jen
    průměr, medián a nejdelší snímek.

  Známí kandidáti: skládání shaderů 30 až 40 ms u variant, které předehřátí nezná (bod 29),
  synchronní čtení uvnitř snímku (bod 28) a jiná zátěž grafické karty na témže počítači (při
  zkouškách srazila průměr ze 119 na 74 až 89 fps).
- **34 – Výpadek herních služeb nikdo nehlásí.** 8. 12. 2026 hra na hostingu devět hodin
  neběžela (changelog 38) a přišlo se na to, až když se hráč nemohl přihlásit: dohled
  poskytovatele hlídá jen to, že počítač běží, a stránka se otevřela. Příčina je opravená, jiný
  důvod (chyba při startu po aktualizaci, plný disk) by ale dopadl stejně. Zvážit:
  - časovač na hostingu, který jednou za pár minut zkontroluje služby a porty 3724 a 8085, co
    neběží, pustí, a dá vědět. Kam má dát vědět (e-mail, Discord), je potřeba rozhodnout;
  - stav herního serveru na přihlašovací stránce ještě před přihlášením;
  - jestli nechat automatické aktualizace systému sahat na databázi kdykoli mezi 6. a 7. hodinou
    ráno. Dnes ano; servery to od changelogu 38 přečkají, za rozehrané hry to vyzkoušené není.

## Chyby

- **23 – Účet bez hrdiny vidí v menu původní scénu WoW.** Výběr hrdiny má jako pozadí obrázek
  menu. Účtu, který ještě žádného hrdinu nemá, se místo něj kreslí krajina původní scény (klient
  v prohlížeči na hostingu, 7. 12.; v klientovi pro Windows nezkoušeno). Nový hráč tak menu poprvé
  uvidí jinak než ostatní.
- **24 – Načítací obrazovka se v klientovi pro Windows ořezává.** Úprava z changelogu 35 (obrázek
  se vejde do každého okna) je jen ve větvi `web_client` klienta. Větev `hero-defense` obrázek dál
  roztahuje přes okno a v okně jiného poměru než 16:9 ořízne hlavu rytíře nebo ukazatel průběhu.
  Přenést `crates/benilla-app/src/hero_defense/loading.rs`.
- **25 – Návrat ke staršímu klientovi v prohlížeči může skončit nefunkční stránkou.** Server
  stránky odpoví „nezměněno“ (304) i prohlížeči, který má v mezipaměti novější soubor, než jaký
  server vydává. Po návratu ke staršímu sestavení na téže adrese tak prohlížeč spojí novější
  `benilla_web.js` se starším klientem a hra nenaběhne („… is not a function“). Do opravy se po
  návratu dává souborům stránky nový čas (`tools/prostredi/linux/CTI_ME.md`, část Nahrání nového
  klienta pro prohlížeč).
