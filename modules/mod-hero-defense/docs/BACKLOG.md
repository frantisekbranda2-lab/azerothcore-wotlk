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
9. 12. 2026 přibyl bod 40 (úvodní stránka). 8. 12. 2026 přibyl bod 31 ze zkoušky po nasazení na hosting (changelog 37), body 32 a 33 (zvuk
při načítací obrazovce, propady snímků v prohlížeči) a bod 34 z výpadku hry na hostingu
(changelog 38). Bod 32 je uzavřený a z bodu 33 zbývá ověření u hráče (changelog 39); z téže práce
jsou body 35 a 36 a 8. 12. přibyl bod 37 (tětiva luků). Další nové číslo bodu je 38.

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
- **33 – Klient v prohlížeči: propady snímků až na 40, ověřit u hráče** (František 8. 12. 2026).
  Dvě příčiny, které našla zkouška s během a rozhlížením za boje, jsou opravené a nasazené
  (changelog 39): ukazatele života jednotek přepisovaly při každé změně pohledu všechny sítě
  rozhraní a klient při běhání přes hranici dlaždic uvolňoval a znovu načítal řadu terénu.
  Zbývá:
  - **ověřit ve skutečné hře.** Zkouška běží ve skrytém Chrome bez omezení obnovovací frekvencí
    a s lehčí scénou (šest jednotek, vlny po 12 s), kde dělá 106 až 142 snímků za sekundu.
    Hlášený stav (34 fps při vlně 5 s 18 nepřáteli, otevřená okna Poškození a Statistiky, okno na
    monitoru) se v ní napodobit nepovedlo. Když propady zůstanou, poznamenat si vlnu, počet
    postavených jednotek, velikost okna a jestli na počítači běží jiná hra; adresa s
    `?ui_mesh_stat=1` píše do konzole prohlížeče každých 5 s, kolik sítí rozhraní se přepsalo;
  - **co v propadech zbývá** (z profilu zkoušky): skripty rozhraní při událostech hry (Lua,
    rozložení oken) a přepis všech sítí rozhraní, když se změní stálá část rozhraní (850 až 1550
    sítí najednou, při boji zhruba jednou za sekundu);
  - **těžká scéna** (`DEV;stress`, 896 věží a 280 nepřátel) dělá 19,7 snímku za sekundu a čas
    je rozložený mezi částice, animace a přepočet poloh; rozhraní v ní bere pár procent.
- **34 – Výpadek herních služeb nikdo nehlásí.** 8. 12. 2026 hra na hostingu devět hodin
  neběžela (changelog 38) a přišlo se na to, až když se hráč nemohl přihlásit: dohled
  poskytovatele hlídá jen to, že počítač běží, a stránka se otevřela. Příčina je opravená, jiný
  důvod (chyba při startu po aktualizaci, plný disk) by ale dopadl stejně. Zvážit:
  - časovač na hostingu, který jednou za pár minut zkontroluje služby a porty 3724 a 8085, co
    neběží, pustí, a dá vědět. Kam má dát vědět (e-mail, Discord), je potřeba rozhodnout;
  - stav herního serveru na přihlašovací stránce ještě před přihlášením;
  - jestli nechat automatické aktualizace systému sahat na databázi kdykoli mezi 6. a 7. hodinou
    ráno. Dnes ano; servery to od changelogu 38 přečkají, za rozehrané hry to vyzkoušené není.
- **35 – Zásoba souborů zmizela ze zkušebního profilu prohlížeče, příčina neznámá.** Mezi
  8. 12. 2026 0:23 a 17:05 přišel profil skrytého Chrome (`%TEMP%\hd-web-zkouska-profil`)
  o IndexedDB i Cache Storage obou adres (místní i hostingu) a první běhy po tom stáhly celou
  zásobu znovu (810 až 840 MB). Výměna klienta na stejné adrese to nedělá (zkoušeno oběma
  směry, zásoba zůstala: `mel 45755`). Možná úklid úložiště prohlížečem (neověřeno); u hráče by
  to znamenalo stahovat 800 MB znovu. Zvážit `navigator.storage.persist()` na stránce a hlášku,
  když se zásoba stahuje celá podruhé. Kdyby se to stalo hráči, je to vidět na dlouhém prvním
  načítání po delší době.
- **36 – Hudba menu se zadrhne těsně před načítací obrazovkou.** Ve zkoušce (přihlášení adresou,
  menu se jen mihne) hlásí klient `audio: glue music stream starved` 290 až 510 ms v jedné až
  dvou sekundách před vstupem do světa, kdy stránka ještě startuje. Načítací obrazovka sama je
  od changelogu 39 bez výpadku. Jestli je to slyšet u hráče, který v menu chvíli stojí, se
  nezkoušelo.
- **40 – Úvodní stránka s popisem hry a přihlášením** (František 9. 12. 2026). Místo holé
  přihlašovací stránky veřejná úvodní stránka po vzoru stránek jiných her v prohlížeči: popis
  hry, hrdinové, průběh hry, časté otázky a vedle toho přihlášení a žádost o účet. Návrh
  (klikací maketa, 9. 12. 2026) je na plátně u Františka
  (soukromé, vidí ho jen František): hlavička, úvod s kartou Přihlášení / Nový účet, čísla
  (8 hráčů, 30 vln, 5 hrdinů, 6 ras), čtyři karty o hře, místa na snímky, hrdinové se stromy
  talentů, pět kroků hry, co je potřeba, otázky, patička. Před stavbou rozhodnout:
  - snímky ze hry (kdo je dodá; budou vidět bez přihlášení a jsou to data hry),
  - kontaktní e-mail v patičce, nebo bez něj,
  - texty, které jsou v maketě domyšlené: popisy hrdinů, odpovědi v otázkách (zdarma, hra pro
    jednoho, prohlížeče), titulek.
  Stránka nahradí `web/index.html`; hra se dál spustí až po přihlášení a server nepřihlášenému
  nevydá nic dalšího (případné obrázky stránky by musely přibýt do volných cest v `auth.rs`).
- **41 – Odstranit NPC Game master od hradu** (František 10. 12. 2026). Postava „Game master“
  u hradu má zmizet. Před odstraněním ověřit, co přes ni dnes jde udělat, a jestli to má náhradu
  v panelech hry.
- **42 – Tlačítko na ukončení hry** (František 10. 12. 2026). Hráč má mít tlačítko, kterým
  rozehranou hru ukončí. Rozhodnout: kde bude (lišta hradu, nabídka Esc), kdo ho smí použít
  a jestli ukončení projde přes hlasování z bodu 43.
- **43 – Hlasování o startu a ukončení hry** (František 10. 12. 2026). Start hry i její ukončení
  mají jít přes hlasování hráčů; dnes hru spustí kdokoli z připojených. Rozhodnout: potřebná
  většina, čas na hlasování, co s hráčem, který nehlasuje, a jak se hlasuje ve hře jednoho hráče.
- **44 – Lobby „pub“** (František 10. 12. 2026, zadáno jen heslem „přidat lobby pub“). Nejspíš
  veřejné lobby, do kterého se může přidat kdokoli bez pozvání; upřesnit s Františkem, co přesně
  má umět a jak se liší od dnešních lobby v menu.

### Revize rozhraní 10. 12. 2026

Z revize UX/UI celé hry (František 10. 12. 2026) zůstává to, co changelog 62 nevyřešil. Boj,
obchod, konec hry a klient v prohlížeči v revizi nebyly.

- **54 – Názvy tříd.** Melee, Ranged, Spell, DoT jsou role, pátá třída se jmenuje Shaman
  (třída z WoW). Sjednotit znamená přejmenovat jednu, nebo druhou skupinu na serveru, v addonu,
  v menu i v encyklopedii. **Rozhodnout:** jak se má pátá třída jmenovat (nebo jestli se mají
  přejmenovat první čtyři).
- **57 – Hrdina v menu je bez vybavení.** Stojí v menu jen v kalhotách; hrdina dostává vybavu až
  ve hře. Rozhodnout, co má mít na sobě v menu (výchozí sadu třídy?). Vykukování hlavy nad okna
  řeší od changelogu 62 silnější ztmavení pod okny.
- **65 – Lišta akcí: větší ikony.** Tlačítka Postava, Kniha kouzel, Talenty, Encyklopedie a Menu
  jsou původní drobná tlačítka WoW (28 px). Popisky po najetí myší mají česky (changelog 62),
  velikost zůstala. Nápis „AUTO“ zůstal (běžné slovo, popisek tlačítka vysvětluje).
- **72 – Diakritika ve hře potřebuje vlastní písmo.** Písma hry (`FRIZQT__`, `MORPHEUS`, `SKURRI`)
  nemají ř, č, ě, ů, ť, ň a ď (ověřeno snímkem 10. 12. 2026), umí je jen `ARIALN` (chat). Hra je
  proto celá bez diakritiky (changelog 62), web s ní. Kdyby měla diakritiku mít i hra, musí
  dostat vlastní písmo s českými znaky pro nadpisy i text a všechny texty se přepíší.
- **73 – Anglické názvy z dat hry.** Kouzla a rasy z dat WoW zůstávají anglicky (Auto Attack,
  Block, „Passive“ v knize kouzel, Cleave; Human, Night Elf, Undead). Přeložit by šlo jen na
  serveru (názvy kouzel v datech) a u ras v tabulkách hry; zatím se neřeší.

### Jazyk hry (changelog 63)

- **74 – Jména nad hlavami anglicky.** Jmenovky jednotek a nepřátel kreslí klient mimo Lua,
  překlad z `Lang.lua` se k nim nedostane. Chce to překlad v klientu (Rust) nebo jména podle
  jazyka ze serveru.
- **75 – Stránky webu anglicky.** Přihlášení a žádost o účet (`web/index.html`, `zadost.html`)
  jsou jen česky; přepínač CZ/EN a předání jazyka klientovi v prohlížeči.
- **76 – Korektura angličtiny.** Slovník `tools/preklad/en.tsv` je strojový překlad; projít ho
  ve hře (hlavně věty skládané z kousků kolem čísel) a sjednotit jména jednotek.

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
- **37 – Tětiva luků má špatnou texturu** (František 8. 12. 2026). U luků je tětiva vykreslená
  se špatnou texturou; opravit. Zatím nezjištěno: ve kterém klientovi (prohlížeč, Windows),
  u kterých luků (hrdina, jednotky, nepřátelé) a jestli jde o všechny modely luků, nebo jen
  některé.
