# Hero Defense na WotLK – změny

Nejnovější záznam nahoře. Navazuje na `HERO_DEFENSE_CHANGELOG.md` verze 1.12 (poslední převzatý
záznam je 127), čísluje se ale od 1: je to jiný repozitář a jiný server.

## 10. 12. 2026 (70) – František: hlasování o startu a ukončení hry, tlačítko Ukončit hru, pryč Game master

Backlog 41, 42 a 43.

**Hlasování o startu a ukončení (43)**

- Start hry z lobby a ukončení rozehrané hry jdou stejným hlasováním jako pauza: projde, když je
  pro aspoň 60 % hráčů online ve hře (nahoru), hlasuje se 30 s, navrhovatel hlasuje pro. Kdo
  nehlasuje, nepočítá se pro; po 30 s bez potřebných hlasů návrh padá.
- Jediný hráč online rozhoduje sám: spustí i ukončí hru hned, bez hlasování.
- Najednou běží jen jedno hlasování. Návrh ukončení má stejný odstup jako návrh pauzy (60 s
  na hráče); start odstup nemá.
- Server: `HdGame::ProposeStart`, `ProposeEnd`, `BeginVote` (`hd_game_pause.cpp`), druh hlasování
  `PauseVote::kind` (P pauza, R pokračování, S start, E ukončení). Příkaz addonu `start` teď
  navrhuje start, nový příkaz `end` navrhuje ukončení (`hd_hooks.cpp`). Zpráva `PZ` má nové druhy
  hlasování S a E a dvanácté pole „hra běží“; při hlasování o startu ji server posílá i v lobby.
- Addon: okno hlasování ukazuje i „… navrhuje spustit hru“ a „… navrhuje ukoncit hru“
  (`Pause.lua`); nápis v lobby říká, že o startu se hlasuje (`Lobby.lua`).

**Tlačítko Ukončit hru (42)**

- Na liště hradu vlevo od Pauzy, jen v rozehrané hře, pro každého hráče ve hře. Kliknutí se
  potvrzuje dotazem; pak jde návrh na server (sám hráč končí hned, víc hráčů hlasuje). Totéž
  `/hdkonec`. Výsledek hry se zapíše jako „ukonceno“ (jako dřív u Game mastera).

**Game master u hradu (41)**

- Hrad už NPC Game master nestaví (`hero_defense_internal.h`). Co uměl: připojení, odchod a start
  hry (má okno Statistiky), ukončení hry (nové tlačítko), žebříček (je v hlavním menu) a změnu
  rasy stavby během hry. Změna rasy během hry náhradu nemá: rasa se vybírá na kartách po startu
  a platí pro celou hru. Texty, které na Game mastera odkazovaly, jsou přepsané (lišta jednotek,
  hláška konce hry, encyklopedie).
- Šablona NPC, jeho skript a NPC Tester (jen pro vývoj) zůstaly.

### Zkoušeno a nezkoušeno

Sonda bez grafiky `hd_lobby_probe hlasovani` (klient, nový režim) na místním serveru, 12 kontrol
bez chyby: dva hráči v lobby (start až po hlasu druhého, ukončení neprojde s hlasem proti a projde
s hlasem pro) a hráč sám (start i ukončení bez hlasování). Zkouška addonu bez okna: 262 kroků bez
chyby, okno hlasování a tlačítka podle stavu. **Nezkoušeno:** vzhled tlačítka na liště hradu
a okna hlasování v klientovi (grafická karta byla obsazená), vypršení času hlasování, hlasování
ve třech a více hráčích, že u hradu Game master opravdu nestojí (jen podle kódu).

## 10. 12. 2026 (69) – František: štítky panelů v menu bez číslování

Štítky panelů hlavního menu už nezačínají číslem: „Hrdina“, „Lobby“, „Tvoje lobby (N)“,
„Lobby hrace X (N)“ (dřív „1 - Hrdina“, „2 - Lobby“…; `HdSelect.lua`, `HdLobby.lua`). V angličtině
je „Lobby hrace“ všude „Lobby of“ (dřív v seznamu „Player's lobby“). Nezkoušeno v klientovi.
## 10. 12. 2026 (68) – Adam: rámeček elity v prohlížeči, anglická jména nad hlavou, vlastní názvy míst

**Co se změnilo**

- **Zlatý rámeček elity na zavolání** (changelog 30) se kreslí i v klientovi pro prohlížeč. Commit
  `02ba8ae` byl jen ve větvi `hero-defense` klienta (Windows); větev `web_client`, ze které se
  staví klient pro hosting, se oddělila dřív a nikdy ho nedostala.
- **Jména nad hlavou** NPC a jednotek jsou v angličtině anglicky, včetně podtitulu v lomených
  závorkách (dřív česky, i když tooltip téže jednotky už anglicky byl).
- **Názvy míst**: místo oblastí WoW (The Shimmering Flats, Mirage Raceway) ukazuje hra vlastní.
  Zóna je „Argent Stand“, místo „Okolí hradu“ (anglicky Castle Area) nebo „Arena 1“ až „Arena 8“
  podle toho, kde hrdina stojí. Hláška o objevení oblasti („Discovered: The Shimmering Flats“) se
  už neukazuje.

**Jak to funguje**

- Rámeček: přenesený commit (cherry-pick do `web_client`). V `bars.rs` byla kolize, protože se ve
  `web_client` mezitím přejmenoval seznam obdélníků (`quads` → `plain`).
- Jména: mezipaměť za to nemohla. Jména nad hlavou kreslí klient v Rustu (`nameplates.rs`) přímo
  z odpovědi serveru, kde jsou česky, a slovník addonu se k nim nedostal (changelog 63 to uváděl
  jako známou mez). Nový `hero_defense/lang.rs` si z VM jednou za sezení načte tabulku
  `HeroDefense_LangEN` (syrově, žádný kód Lua se nespouští) a `drive_nameplates` v ní při
  `hdLanguage = en` hledá celé jméno a celý podtitul. Jména hráčů se nepřekládají. Když jméno ve
  slovníku není, přeloží se aspoň začátek před číslicí, znakem `+` nebo závorkou („Puskar +2“).
- Místa: `hero_defense/place.rs` má polohu hradu a tvar arén stejně jako server (`hd_defs.h`,
  `HdArenaInArea`; aréna k leží na pozici k kruhu o devíti pozicích). `area.rs`
  (`feed_zone_events`) do 400 yd od hradu přepíše text zóny a oblasti. Texty jsou česky bez
  diakritiky jako ostatní texty hry a do angličtiny je přeloží addon při `SetText`; do slovníku
  přibylo „Okoli hradu“ = „Castle Area“. Nádvoří, rampy pod arénami a cesta bosse jsou „Okolí
  hradu“.
- Události zóny: číslo zóny pro jejich volbu je na herní ploše jedno, takže hranice oblastí WoW
  uprostřed plochy nic neohlásí. Přechod mezi hradem a arénou ohlásí `ZONE_CHANGED` (malý text,
  jako u podoblasti ve WoW), příchod do světa `ZONE_CHANGED_NEW_AREA` (velký „Argent Stand“
  a pod ním místo).
- U hradu terén pod hrdinou číslo oblasti nemá, takže se tam dřív neukázalo nic a `GetZoneText()`
  vracel prázdný text. Na herní ploše se teď v tom případě bere zóna 400 (Thousand Needles).
- Objevení oblastí 400, 439 a 2240 klient neohlašuje (`combat_log/progress.rs`): žádná hláška,
  řádek v chatu ani zvuk. Zkušenosti za objevení server dává dál.

**Co udělat po stažení**

- Klient: nové sestavení pro prohlížeč i pro Windows (všechny tři změny jsou v klientovi).
- Server: `hd aktualizovat` kvůli slovníku (`LangEN.lua`, `HdLangEN.lua`), herní server se nemění.

**Co zkoušet**

- Elita zavolaná u Vyvolávače elit má větší ukazatel životů ve zlatém rámečku a vždy s čísly.
- Anglicky označit Černý trh, Vyvolávače elit a vlastní jednotku: jméno nad hlavou je anglicky.
  Česky beze změny. Po přepnutí jazyka se jména přepíšou.
- Po příchodu do lobby „Argent Stand“ a „Castle Area“, po startu hry „Arena N“, u hradu znovu
  „Castle Area“. Nikde „The Shimmering Flats“ ani „Mirage Raceway“. Nový hrdina nevidí žádné
  „Discovered: …“.
- Vyzkoušeno: jednotkové zkoušky klienta (tvar arén a názvy míst, slovník, původní zkoušky textu
  zóny) a vývojový klient pro Windows proti místnímu serveru: elita zavolaná rozhovorem má zlatý
  rámeček (snímek), v angličtině klient skládá jména „Black Market <Offer every wave>“ a „Elite
  Summoner <Elite for next wave>“ (v češtině původní), v lobby ohlásí „Argent Stand / Okoli
  hradu“ a po startu „Arena 4“, hláška o objevení nepřišla. V prohlížeči vyzkoušeno není.
- Zkouška klienta `every_holder_of_the_vm_lends_the_world` selhává na `hero_defense.rs`,
  `fn on_hd_data`. Selhávala už před touto změnou (funkce je v klientovi od 28. 11.).

## 10. 12. 2026 (67) – Adam: tutoriál pro nové hráče

**Co se změnilo**

- Nový hráč po vstupu do lobby uvidí okno **Tutorial**: devět stránek, vlevo krátké vysvětlení,
  vpravo obrázek ze hry se zlatě zvýrazněnými místy. Dole se listuje (Zpět / Další, i kolečkem
  myši), tlačítko Přeskočit okno zavře a zaškrtávátko „Příště už neukazovat“ ho vypne natrvalo.
- Stránky: Cíl hry, Lobby a start hry, Stavba jednotek, Vlny, Tvůj hrdina, Levely, kouzla
  a talenty, Goldy, Předměty, Kde co najdeš (přehled obrazovky s čísly).
- Znovu ho otevře příkaz `/tutorial` (nebo `/navod`) a tlačítko Tutorial vpravo nahoře
  v Encyklopedii.
- Česky i anglicky.

**Jak to funguje**

- Addon `Tutorial.lua`. Otevře se sám při prvním řádku stavu hry (`S;…`) v sezení, když je hráč
  v lobby. Do rozehrané hry (návrat po odpojení) se neplete a jen napíše do chatu, kde ho hráč
  najde. Když se otevřou karty (výběr rasy po startu), okno se schová; pokud ho hráč nestihl
  dočíst, řekne mu to tatáž hláška v chatu.
- **„Příště už neukazovat“** drží CVar `hdTutorialOff` (`Config.wtf`, tedy pro tento počítač nebo
  prohlížeč). Řádek je nově v tabulce klienta (`benilla-app`, `cvars/table.rs`): klient
  v prohlížeči ukládá změněná nastavení sám asi 2 s po změně, kdežto `SavedVariables` addonu
  zapisuje až při odhlášení a zavření záložky by zaškrtnutí zahodilo. Pro klienta bez toho řádku
  se totéž píše i do `HeroDefenseDB.tutorialOff`.
- **Obrázky** jsou `addon/HeroDefense/Tutorial/Page01.tga` až `Page09.tga` (720 × 600, paleta
  256 barev, RLE; dohromady 2,4 MB). Vyrábí je `tools/tutorial/sestav_obrazky.ps1` ze screenshotů
  hry: vyřízne části, složí je na plátno stránky a nakreslí zvýraznění a čísla. Zdrojové
  screenshoty (33 MB) v gitu nejsou, má je Adam; souřadnice výřezů jsou ve skriptu.
- **Texty**: každý odstavec je v `Tutorial.lua` jeden řetězec a do angličtiny se překládá celý
  najednou (klíč v `tools/preklad/en.tsv` je přesně ten text). Čísla v textu („(1)“, „1 - …“)
  odkazují na čísla nakreslená v obrázku.
- Okno je široké 928 bodů; v užším okně hry se zmenší, aby se vešlo celé (kontroluje se dvakrát
  za sekundu). Nápis lobby nad ním se po dobu tutoriálu schová (`Lobby.lua`).
- Seznam zásoby klienta v prohlížeči (`web/zasoba.txt`) má nově `tutorial.lua` a devět obrázků,
  takže se stáhnou předem s ostatními soubory addonu.

**Co udělat po stažení**

- Server: jen `hd aktualizovat` (addon a `zasoba.txt`), herní server se nemění.
- Klient: nové sestavení pro prohlížeč i pro Windows kvůli řádku `hdTutorialOff`. Se starším
  klientem tutoriál funguje, jen se zaškrtnutí v prohlížeči uloží až při odhlášení do menu.
- Po změně textů: doplnit `en.tsv` a pustit `python tools/preklad/sestav.py`.

**Co zkoušet**

- Nový hráč (nebo prohlížeč bez uložených dat): tutoriál se v lobby otevře sám, jde listovat,
  texty odpovídají obrázkům. Po startu hry se schová pod kartami rasy.
- Zaškrtnout „Příště už neukazovat“, zavřít záložku a přihlásit se znovu: neotevře se.
- Angličtina, užší okno prohlížeče, `/tutorial`, tlačítko v Encyklopedii.
- Vyzkoušeno: zkouška addonu bez okna (262 kroků bez chyby; nové kroky pro listování, anglický
  překlad každého textu a zaškrtávátko) a vývojový klient pro Windows proti místnímu serveru se
  snímky všech devíti stránek česky i anglicky: tutoriál se v lobby otevřel sám, po zaškrtnutí se
  při dalším přihlášení neotevřel (i jen s CVarem, bez `SavedVariables`) a při měřítku UI 1,9 se
  zmenšil na 0,75 a vešel se. V prohlížeči a na hostingu vyzkoušeno není.

## 10. 12. 2026 (66) – Adam: text na kartách kouzel nepřetéká a nemá kódy barev

**Co se změnilo**

- V angličtině byly na kartě nového kouzla (výběr startovního kouzla, nabídka za level) vidět kódy
  barev (`|cffffffffEach 3 s: 12, total 96 (8x)|r`) a text přetékal pod spodní okraj karty až přes
  tlačítko „Choose later“.
- Karta má nově jen nejmenší výšku: když se text nevejde, vyroste, a ostatní karty v řadě vyrostou
  s ní. Platí pro oba jazyky a pro každou kartu (i pro vylepšení a rasy).
- Popis kouzla na kartě je v angličtině bez rozpisu poškození, stejně jako v češtině.

**Jak to funguje**

- Příčina: od changelogu 63 bere addon v jiném jazyce než češtině popis kouzla z tooltipu
  (`Spellbook.lua`, `SpellDescription`). Klient k popisu v tooltipu připojuje rozpis poškození
  (`spell_text.rs`, `damage_lines`: prázdný řádek a barevné řádky), takže se na kartu dostal i ten,
  včetně kódů barev, které karta nekreslí. Karta měla pevnou výšku 330 bodů.
- Addon (`Spellbook.lua`, `HeroDefense_CardDescription`): popis pro kartu se usekne před rozpisem
  (`\n\n|c`) a zbylé kódy barev se odstraní.
- Klient (`cards.rs`): `min_height` místo `height`; řada karty roztahuje na výšku nejvyšší z nich.
  Funkce `plain` odstraní kódy barev (`|cAARRGGBB`, `|r`; `||` je svislítko) z každého textu karty,
  ať přijde odkudkoli.
- Pozadí karty je jedna plocha přes celou kartu. Přechod a záře u ikony se počítají pro výšku
  základní karty (`FillMaterial::with_base_height`, v `hd_cards_fill.wgsl` hodnota `shape.w`);
  vyšší karta pod ní pokračuje spodní barvou přechodu. První verze opravy měla pod přechodem
  druhou plochu a na jejich styku byla vidět vodorovná linka.

**Co udělat po stažení**

- Server: jen `hd aktualizovat` (addon čte klient ze složky modulu), překládat se nemusí.
- Klient: úprava `cards.rs` a `hd_cards_fill.wgsl` se projeví až s novým sestavením klienta. Pro
  prohlížeč je na hostingu nahraný od 10. 12.; pro Windows je potřeba nové sestavení. Bez něj
  pomáhá jen část v addonu: karta je bez kódů barev a o rozpis poškození kratší, dlouhý popis ale
  přetéct pořád může.

**Co zkoušet**

- Anglicky i česky: výběr startovního kouzla a nabídka za level. Text má být celý uvnitř karty,
  karty v řadě stejně vysoké, tlačítka pod kartami nezakrytá.
- Vyzkoušeno: zkouška addonu bez okna (259 kroků bez chyby, nový krok pro popis s rozpisem)
  a jednotkové zkoušky klienta pro odstranění kódů barev. Vzhled ve vývojovém klientovi pro
  Windows se třemi kartami podstrčenými přes `HeroDefense_CardsAdd` (krátký text, dlouhý text
  s kódem barvy a vzácným řádkem, vylepšení): karty jsou stejně vysoké, text uvnitř, pozadí bez
  linky. Ve skutečné nabídce ze serveru a v prohlížeči zkouší Adam na hostingu.

## 10. 12. 2026 (65) – František: ukazatel průběhu na načítací obrazovce sedí do rámu

Výplň ukazatele byla obdélník položený přes malovaný rám: rohy trčely do zlatých špiček u lvů.
Vnitřek rámu má špičaté konce, proto mají žlab i výplň nově tvar protaženého šestiúhelníku
(klient `hero_defense/loading.rs`, `bar_texture`). Textura se špičkami se kreslí jako devítidílná:
střed se natahuje, špičky drží tvar, takže i čelo výplně je špička a při 100 % zapadne do pravého
konce rámu. Výplň má světlý pruh nad středem jako malovaná výplň v obrázku a u hran tmavne;
obdélníková záře kolem ní zmizela.

Ověřeno jen náhledem složeným mimo hru přes obrázek načítací obrazovky; v klientovi zatím ne.

## 10. 12. 2026 (64) – František: hlavní menu předělané kolem lobby

Menu po přihlášení má tři sloupce vedle sebe a nic se v něm neotvírá přes jiné: vlevo hrdina,
uprostřed lobby, vpravo hráči online. Okno Lobby se záložkami a přepínání Menu / Hrdinové zmizely.

**Rozložení**

- **Vlevo „1 - Hrdina“** (`HdSelect.lua`): nahoře okno s 3D modelem vybraného hrdiny, pod ním
  jméno, class, level a statistiky (dva řádky textu místo šesti políček), seznam hrdinů a tlačítka
  Nový hrdina a Smazat. Model se dřív kreslil přes celou obrazovku; klient ho kreslí do obdélníku
  rámce `CharacterSelect`, proto se ten rámec zmenšil na okno v panelu a `CharacterSelectUI`
  (rodič panelů) se ukotvil na celou obrazovku zvlášť. Klient se neměnil.
- **Uprostřed „2 - Lobby“** (`HdLobby.lua`):
  - bez lobby: velká tlačítka „Zalozit lobby“ a „Hrat sam“ a pod nimi seznam lobby na serveru
    (Pozadat o vstup; s pozvánkou Vstoupit),
  - v lobby: členové (účet, hrdina, stav, vedoucí může Vyradit), žádosti o vstup (Prijmout /
    Zamitnout) a dole „Opustit lobby“ a hlavní tlačítko.
- **Vpravo „Hraci online“** (`HdLobby.lua`): příchozí pozvánky jako políčka nahoře (dřív vyskakovací
  dotaz), hledání, hráči s tlačítkem Pozvat (přátelé první a zlatě); kliknutím se hráč vybere
  a tlačítko dole ho přidá do přátel nebo z nich odebere.
- **Nahoře vpravo** malá tlačítka Žebříček, Encyklopedie, Feedback, Nastavení, Odhlásit.

**Hlavní tlačítko**

- Vedoucí: „Spustit hru“ (s počtem hráčů). Člen: „Ceka se na vedouciho“ (šedé).
- Když menu člena uvidí, že vedoucí přešel z menu do hry, vstoupí člen do hry sám (hláška
  „… spustil hru, vstupujes za nim“). Je to jen v menu, server se neměnil: do instance lobby dál
  každého posadí při přihlášení postavy.
- Kdo přijde do lobby s rozehranou hrou nebo se ze hry vrátí do menu, má „Vstoupit do hry“
  a vstupuje sám; za vedoucím se podruhé samo nevstupuje.
- Bez hrdiny jsou tlačítka šedá a text říká, že je potřeba hrdinu založit.

**Co zůstalo**

- Do cizího lobby se dál vstupuje žádostí, kterou vedoucí přijme, nebo pozvánkou. Přepínač
  „kdokoli / jen pozvaní“ z návrhu není (chtěl by změnu serveru).
- Čekárna ve hře před startem (addon `Lobby.lua`) zůstala.
- Nová pozvánka nebo žádost se ohlásí zvukem.

**Ostatní**

- Okna přes menu (Žebříček, Encyklopedie, Feedback) mají pod sebou plnou černou, aby jimi
  neprosvítal text menu (`HdCommon.lua`, `HDG.Dim`).
- Slovník angličtiny doplněný o nové texty (`tools/preklad/en.tsv`, 38 řádků).
- Zkouška klienta v prohlížeči `web/zkousky/hra.mjs --novy-hrdina` má nové souřadnice kliknutí.

## 10. 12. 2026 (63) – František: jazyk hry – čeština a angličtina

Hráč si přepne jazyk hry a všechny nápisy se hned přepíšou. Výchozí je čeština.

**Přepínač**

- V menu: Nastavení (na přihlašovací obrazovce i v hlavním menu) má pod rozcestníkem tlačítko
  „Jazyk: Cestina“ / „Language: English“ (`HdOptions.lua`).
- Ve hře: stejné tlačítko na lístku pod nabídkou Esc (`Blizzard.lua`).
- Volba je v CVaru `hdLanguage` (`cs` / `en`), klient si ji pamatuje (klient `cvars/table.rs`).

**Jak překlad funguje**

- Zdrojové texty zůstávají česky všude (addon, menu, server, data). Překládá je klient při
  kreslení: `addon/HeroDefense/Lang.lua` obalí `SetText` nápisů a tlačítek, řádky tooltipů a
  zprávy hry v chatu (zprávy hráčů ne). Server se neměnil a o jazyku hráče neví.
- Slovník je „český kousek → anglicky“. Kousek je text mezi čísly, barvami a konci řádků
  („Vlna 5 z 20“ = „Vlna“ a „z“), takže věty s dosazenými čísly nepotřebují vlastní řádek.
  Kde jsou v textu dosazená jména, nahrazují se nejdelší známé fráze.
- Kód addonu dál pracuje s českými texty: `GetText` vrací původní text.
- Okno karet kreslí klient mimo Lua: nadpisy, nápovědu, tlačítka a vzácnost bere podle CVaru
  (`cards.rs`), texty karet přeloží addon předem (`Spellbook.lua`); popis nového kouzla v jiném
  jazyce než češtině pošle addon z tooltipu kouzla.
- Encyklopedie: server posílá text detailu už zalomený, věty jsou tedy rozdělené mezi řádky.
  V jiném jazyce se řádky odstavce spojí, přeloží a zalomí znovu (`Lang.lua` `Paragraphs`,
  `Wiki.lua`, `HdWiki.lua`).

**Slovník a nástroje** (`tools/preklad/`)

- `en.tsv`: 2 867 řádků „česky TAB anglicky“ (2 293 přeložených, zbytek jsou názvy a texty,
  které se nepřekládají: stejný text v obou sloupcích). Pokrývá addon, menu, texty serveru
  (hlášky, encyklopedie, popisy kouzel a talentů), SQL data (jednotky, předměty, nepřátelé)
  a popisy kouzel hrdinů z `tools/data/spells.csv`.
- `python tools/preklad/sestav.py` z něj vyrobí `addon/HeroDefense/LangEN.lua` a kopie pro menu
  (`glue/HeroDefenseGlue/HdLangEN.lua`, `HdLang.lua`). **`Lang.lua` se upravuje jen v addonu**,
  kopii v menu přepisuje `sestav.py`.
- `python tools/preklad/vytah.py` vypíše české texty, které ve slovníku chybí; s `--pridat` je
  připíše na konec `en.tsv` k přeložení. Pouštět po každé změně textů.
- Ladění ve hře: `HeroDefense_Lang.track = true` sbírá do `HeroDefense_Lang.missing` kousky,
  které se nepodařilo přeložit.

**Menu (opravy po zkoušce)**

- **Panel přihlášení za hrdinou.** V hlavním menu občas zůstal za hrdinou vidět panel přihlášení
  (od changelogu 62 v našem vzhledu). Stalo se při spuštění, které začalo úvodní obrazovkou
  `movie` a přihlásilo se samo; zkouškou se to vyvolat nepodařilo (ta začíná rovnou na `login`).
  Pojistka `HdLoginGuard` v `HdLogin.lua`: dokud je vidět výběr nebo tvorba hrdiny, přihlašovací
  obrazovka i `AccountLoginUI` se schovají, po návratu na přihlášení se panel zase ukáže
  (ověřeno: menu, zavření Nastavení, návrat ze hry, návrat na přihlášení).
- **Talenty v menu nejsou vidět.** Šedé tlačítko „Talenty (pripravujeme)“ z changelogu 62 je
  schované, tlačítka pod ním jsou o řádek výš (`HdSelect.lua`); z panelu „Pred hrou“ ve hře
  zmizel řádek o permanentních talentech (`Lobby.lua`).

**Ověřeno**: zkouška addonu bez okna česky 258 kroků bez chyby (anglicky spadne jen krok, který
porovnává český text encyklopedie); snímky v angličtině: přihlášení, Nastavení s tlačítkem,
hlavní menu, výběr rasy a karta nového levelu, HUD, chat, statistiky, nabídka Esc, Postava,
encyklopedie, tooltip kouzla; přepnutí zpět do češtiny naživo.

**Neověřeno a zbývá**

- Klient v prohlížeči (potřebuje nové sestavení: `cards.rs`, CVar; nové soubory jsou
  v `web/zasoba.txt`), klient na Windows z balíčku.
- Jména nad hlavami jednotek a nepřátel kreslí klient mimo Lua a zůstávají česky.
- Stránky webu (přihlášení, žádost o účet) jsou jen česky.
- Překlad je strojový a neprošel korekturou rodilým mluvčím; jména jednotek bez předlohy ve
  WoW jsou volně přeložená.

## 10. 12. 2026 (62) – František: úpravy rozhraní po revizi (karty, menu, okna ve hře, web)

Revize rozhraní celé hry (backlog 45 až 71). Hotové body z backlogu zmizely, zbytek je v něm
pod čísly 54, 57, 65, 72 a 73.

**Karty (výběr rasy, nový level)**

- Dokud jsou karty vidět, okna pod nimi se schovají (Postava, Talenty, Encyklopedie, Hráči,
  banka, Feedback, kniha kouzel, batoh) a mlčí banner hlášek i nápis Lobby: dřív ležely pod
  kartami a pod jejich nadpisem (`Spellbook.lua` `HeroDefense_CardsOpen`, `HeroDefense.lua`,
  `Lobby.lua`).
- Nápověda je jen nad kartami („Klikni na kartu, kterou chceš“); řádek pod kartami zakrývala
  lišta jednotek. Karty stojí o kus výš, tlačítko „Vybrat později“ už neleží přes lištu
  jednotek. Vzácnost karty je česky (klient `cards.rs`).

**Menu**

- **Přihlašovací obrazovka klienta na Windows** má pozadí hlavního menu, nadpis Argent Stand
  a panel Přihlášení s poli a tlačítkem ve stylu menu. Pryč je obrázek s cizím logem, červeným
  tlačítkem a namalovanými poli (`HdLogin.lua`; dlaždice `Login/Bg` v addonu zůstaly nepoužité).
- **Tvorba hrdiny** má stejné pozadí jako menu místo ulice z WoW (klient `glue_booth.rs`:
  scéna se schová i při tvorbě; `HdSelect.lua`) a pole jména v našem stylu.
- **Talenty** v menu jsou šedé s nápisem „připravujeme“; dřív otevřely okno, které jen řeklo,
  že nic není.
- **Smazat hrdinu** je malé tlačítko v seznamu hrdinů vedle Zpět, ne pod velkým Hrát.
- Panel Vybraný hrdina: místo dlaždice „Volné talenty –“ je Level; text o tom, co udělá Hrát
  (lobby), je bílý a hned nad tlačítkem.
- Okna menu mají pod sebou jedno silnější ztmavení (hrdina a panely pod oknem ustoupí),
  encyklopedie nezakrývá nadpis hry.
- **Encyklopedie** (v menu i ve hře) má posuvníky: jezdec ukazuje polohu, klik nebo tažení
  seznam posune (`HDG.ScrollBar`, `HeroDefense_ScrollBar`).
- Žebříček zvýrazní hrdiny přihlášeného účtu; sloupec „Class“ je „Třída“ (i ve hře
  a v tvorbě hrdiny).
- Šipky otáčení hrdiny (menu, tvorba hrdiny, okno Postava) jsou v našem stylu.

**Ve hře**

- Chat: pryč jsou uvítací hlášky jádra serveru, šipky vlevo od chatu a ikona přátel WoW
  (na 3.3.5a se jmenují jinak než na 1.12, proto zůstávaly); tlačítko Feedback je u okraje
  zrcadlově k Hráči. Písmo chatu zůstalo: jako jediné umí diakritiku, kterou hráči píší.
- „Připraven“ (dřív READY) a „Investovat“ visí přímo z lišty hradu a panelu Goldy.
- Tlačítko Statistiky je v lobby šedé (tam nic nepřepíná, backlog 39).
- Okno Postava ukazuje jen bonusy z vybavy, které hrdina má (dřív samé nuly).
- Kniha kouzel: pryč je ouško „Spellbook“ pod oknem (backlog 38) a hnědé prázdné políčko;
  nadpis a stránkování česky.
- Banka: popisek ve třech krátkých řádcích (dřív končil třemi tečkami), okno se staví vedle
  batohu (batoh se otevře dřív než banka).
- Česky: kamera (Shora / Zblízka), sloupce statistik, nabídka Esc, batoh, popisky tlačítek
  spodní lišty.

**Web**

- Přihlašovací stránka nemá pod tlačítkem prázdný pruh (řádek hlášky je jen s hláškou).
- Správa na úzké obrazovce: hlavička se zalomí, filtr se zúží, tmavé posuvníky.

**Diakritika:** písma hry (`FRIZQT__`, `MORPHEUS`, `SKURRI`) nemají ř, č, ě, ů, ť, ň a ď
(ověřeno snímkem). Hra je proto celá bez diakritiky, i dříve smíšená přihlašovací obrazovka;
web s diakritikou zůstává (backlog 72).

### Zkoušeno a nezkoušeno

Zkouška addonu bez okna (258 kroků bez chyby). Snímky místního klienta na Windows se zkušebním
serverem: přihlášení, menu, seznam hrdinů, tvorba hrdiny, encyklopedie a žebříček v menu; ve hře
karty rasy a nového levelu, okno Postava, kniha kouzel, banka s batohem, nabídka Esc. Správa
na šířce 390 px v prohlížeči (zkušební data). **Nezkoušeno:** klient v prohlížeči (potřebuje
nové sestavení kvůli kartám a pozadí tvorby hrdiny), tažení posuvníku myší, smazání hrdiny
novým tlačítkem, přihlašovací stránka na hostingu, hra více hráčů.

## 10. 12. 2026 (61) – František: `hd aktualizovat` přežije aktualizaci systému

- Hosting si sám instaluje bezpečnostní opravy Ubuntu (`unattended-upgrades`). Po opravě
  systémových hlaviček (10. 12. `libc6-dev`) překladač odmítl předkompilované hlavičky herního
  serveru a `hd aktualizovat` skončil chybou; běžela dál stará verze a hlavičky se musely smazat
  ručně.
- `hd aktualizovat` teď před překladem zastaralé předkompilované hlavičky smaže sám
  (`tools/prostredi/linux/hd`). Poznají se podle toho, že systém od jejich vzniku změnil některý
  soubor v `/usr/include` nebo ve složkách překladače. Překlad pak proběhne napoprvé, jen trvá
  déle (celý server, na hostingu desítky minut) a skript to předem napíše.

### Zkoušeno a nezkoušeno

Na hostingu po nasazení: hlavičky vyrobené po dnešní opravě systému skript nemaže (běžná
aktualizace zůstává rychlá). **Nezkoušeno:** samotné smazání při další opravě systému.

## 10. 12. 2026 (60) – František: Správa ve třech záložkách, stav serveru

- **Stránka správy (`/sprava.html`) má tři záložky** místo jedné dlouhé stránky:
  - **Obecné:** stav serveru a limity žádostí o účet.
  - **Hráči:** žádosti, účty se statistikami, odmítané adresy a e-maily.
  - **Feedback:** feedback hráčů.
  Záložky Hráči a Feedback ukazují počet čekajících žádostí a nových feedbacků. Vybraná záložka
  se drží v adrese (`#hraci`), filtr nahoře hledá v hráčích i ve feedbacku.
- **Stav serveru** (záložka Obecné): herní server běží / neběží a jak dlouho, hráči ve hře
  a připojené účty (i v menu), počet lobby a rozehraných her, zátěž procesoru a paměť stroje,
  počet účtů a čekajících žádostí. Na záložce Obecné se obnovuje sám po 20 s.
- Herní server svůj stav každých 10 s zapisuje do jediného řádku tabulky `hd_server_status`
  v databázi postav (`src/hd_status.cpp`, `data/sql/db-characters/hd_06_stav_serveru.sql`);
  řádek starší než 40 s znamená, že server neběží. Rozehrané hry počítá z evidence her
  (`HdStatus::Register` v konstruktoru `HdGame`), lobby z `HdLobby::Count`.
- Server stránky přidal do `/api/sprava/prehled` pole `server` (z tabulky; `null`, dokud ji herní
  server nemá) a `stroj` (zátěž a paměť z `/proc`; `null` na Windows) (`ucty.rs` v repozitáři
  klienta).

### Zkoušeno a nezkoušeno

Zkoušky serveru stránky procházejí (nová `the_machine_load_reads_the_minute_average_and_used_memory`).
Místní herní server řádek stavu zapisuje a obnovuje. Stránka vykreslená v prohlížeči
s ukázkovými daty: všechny tři záložky. **Nezkoušeno:** stránka proti skutečnému serveru stránky
(místně není správa účtů zapnutá), počty lobby a her při rozehrané hře.

### Co udělat po stažení

Přeložit herní server (SQL se použije samo při startu) a server stránky; klient se nemění.

## 10. 12. 2026 (59) – František: Odhlásit v menu, okna a ovládací prvky WoW v našem vzhledu

- **Tlačítko „Konec“ v hlavním menu je „Odhlasit“.** V prohlížeči dřív nedělalo nic (klient tam
  nemá co ukončit). Teď odhlásí stránku a vrátí hráče na její přihlášení; totéž udělá „Exit Game“
  v nabídce Esc ve hře. Klient na Windows se odpojí od serveru a vrátí se na přihlašovací
  obrazovku (tam je dál „Konec“).
  - Klient v prohlížeči při každém ukončení zavolá `window.__benilla_quit` stránky
    (`hero_defense.rs`, `web/index.html`): `POST /api/logout` a nové načtení stránky.
- **Okna WoW ve hře, která ještě neměla náš vzhled:** nastavení grafiky, zvuku a rozhraní
  (ve 3.3.5a se jmenují jinak než v 1.12, proto zůstala původní), nastavení chatu, výběr barvy,
  rozbalovací nabídky (pravé tlačítko, pole v nastavení), nabídky chatu, další tooltipy, hod
  o kořist, dělení hromádky, obchod mezi hráči, náhled vybavení (`Blizzard.lua`).
- **Ovládací prvky** v oknech už nejsou obrázky z WoW: zaškrtávátka, posuvníky, rolovací lišty,
  rozbalovací pole, textová pole a malé šipky mají plochý tmavý podklad s matně zlatým rámem
  (`SkinControls.lua`). Kreslí se jen plnými plochami, žádný obrázek nepotřebují: zaškrtnutí je
  zlatý čtvereček, šipka trojúhelník z proužků. Okna se, dokud jsou vidět, jednou za vteřinu
  projdou znovu, aby se převlékly i prvky vzniklé až po otevření.
- Červená tlačítka potvrzovacích oken (Yes / No) mají náš vzhled a modré zvýraznění vybrané
  kategorie v nastavení je zlaté.
- **Menu před hrou:** nastavení grafiky a zvuku, jeho rozcestník, hlášky a potvrzení (okno
  „Connecting“) a rozbalovací nabídky mají naše panely, tlačítka a ovládací prvky
  (`glue/HeroDefenseGlue/HdOptions.lua`, `HdControls.lua` je kopie `SkinControls.lua`).
- Nové soubory menu a addonu jsou v zásobě klienta v prohlížeči (`web/zasoba.txt`).
- **Zůstává z WoW:** mapa světa (M), sloty předmětů, záložky a pole chatu, ikony v liště.

### Zkoušeno a nezkoušeno

Zkouška addonu bez okna prochází (235 kroků, 0 chyb). Na snímcích z klienta na Windows
(místní server) zkontrolováno: v menu tlačítko Odhlasit, rozcestník nastavení, okna Video
a Sound, potvrzovací okno; ve hře nabídka Esc, okna Video, Sound, Interface a nastavení chatu,
potvrzovací okno, dělení hromádky, rozbalovací nabídka, výběr barvy a tooltip.
**Nezkoušeno:** klient v prohlížeči (odhlášení stránky tlačítkem Odhlasit a „Exit Game“), kliknutí
na Odhlasit v klientovi na Windows, hod o kořist, obchod mezi hráči a náhled vybavení.

### Co udělat po stažení

Klient v prohlížeči je potřeba znovu sestavit (`web/build.sh play`); klientovi na Windows stačí
nový addon a menu, odhlášení stránky se ho netýká.

## 10. 12. 2026 (58) – Adam: Tlačítko Feedback a feedback ve správě

Příprava na beta testování: hráč pošle vývojářům zprávu přímo ze hry a správci ji čtou a
vyřizují na stránce správy.

### Co se změnilo

- **Tlačítko Feedback ve hře** je v levém horním rohu okna chatu (Hráči jsou vpravo); okno
  otevře i příkaz `/feedback`. **V hlavním menu** je tlačítko Feedback pod Encyklopedií.
- **Okno Feedback:** druh zprávy (Chyba, Nápad, Balanc, Jiné), pole na text o více řádcích
  (nejvýš 1500 znaků, posouvá se kolečkem a s kurzorem), počet znaků a tlačítka Odeslat a Zavřít.
  Odeslat jde od 10 znaků. Po uložení okno poděkuje a pole vyprázdní; když server feedback
  nepřijme, napíše proč a text v poli nechá.
- **Server k textu přidá, kdo a odkud ho poslal:** účet, hrdinu s class a úrovní, jestli hráč
  právě hrál (a ve které vlně), byl ve světě mimo hru, nebo v menu, a verzi klienta, kterou
  klient hlásí po vstupu do hry.
- **Omezení:** jeden feedback za 30 sekund a deset za hodinu na účet, text nejvýš 4000 bajtů
  a 60 řádků. Hláška o odmítnutí je v okně, ne v chatu.
- **Správa** (`/sprava.html`) má novou část Feedback: seznam (nové první) se stavem, časem,
  účtem a hrdinou, druhem, místem a textem. Správce nastaví stav (nový, přečtený, v backlogu,
  vyřízený, zamítnutý) a poznámku, třeba číslo bodu v backlogu, a uloží. Výběr podle stavu
  (výchozí jsou nové a rozpracované), společný filtr stránky hledá i v textu a poznámce.
  **Kopírovat** dá do schránky text i s údaji pro vložení do backlogu, **Smazat** feedback smaže.
  V nadpisu je počet nových.

### Jak to funguje

- Příkaz addonu i řádek `CMSG_DBLOOKUP` unesou jen krátký text, proto jde feedback po kusech:
  `FB;B;druh`, `FB;T;text` (nejvýš 180 bajtů, znak UTF-8 se nepůlí), `FB;N` za koncem řádku
  a `FB;E`. Okno posílá jeden kus za 0,05 s; text o 30 řádcích tak odchází asi 3 sekundy a okno
  po tu dobu píše „Odesilam...“. Na `FB;E` server odpoví `FB;OK`, nebo
  `FB;X;důvod`. Ze hry jde všechno příkazem addonu, z menu stejnou cestou jako lobby
  (`HeroDefense_LobbySend`); tam server za každým příkazem pošle i řádek `LE`, na který klient
  čeká. Protokol popisuje `src/hd_feedback.h`.
- `hd_feedback.cpp` drží rozepsané feedbacky v paměti (nedokončený po dvou minutách propadne),
  z textu odstraní řídicí znaky a neplatné UTF-8 a hotový feedback zapíše do tabulky
  `hd_feedback` databáze postav (`hd_05_feedback.sql`). Do `HeroDefense.log` přidá řádek
  `Feedback (druh, místo) od …`.
- Verzi klienta si `hd_log.cpp` pamatuje z řádku `LOG;I;…`, který klient posílá po vstupu do
  hry. Feedback z menu ji má, jen když účet od startu serveru aspoň jednou vstoupil do hry.
- Správa čte tabulku přímo (`ucty.rs` serveru stránky, `GET /api/sprava/prehled`, nejvýš 500
  řádků) a stav, poznámku a smazání zapisuje `POST /api/sprava/feedback`. Sloupce `state`,
  `note`, `decided` a `decided_by` mění jen správa. Dokud tabulka v databázi není (herní server
  není aktualizovaný), správa to napíše místo seznamu.

### Co udělat po stažení

1. Přeložit herní server; přibyl zdrojový soubor, takže nejdřív `cmake` (na hostingu to udělá
   `hd aktualizovat`). SQL `db-characters/hd_05_feedback.sql` se použije samo při startu.
2. Server stránky přeložit z větve `web_client` (na hostingu `hd aktualizovat`): bez toho správa
   feedback neukáže. `sprava.html` a `web/zasoba.txt` bere `hd aktualizovat` z gitu.
3. Program klienta se nemění, nové sestavení není potřeba.

### Co zkoušet

- Ve hře: tlačítko Feedback u chatu a `/feedback`, všechny čtyři druhy, text o více řádcích
  s diakritikou, dlouhý text (posun kolečkem, kurzor zůstává vidět), odeslání za hry i mimo ni.
- V menu: tlačítko Feedback pod Encyklopedií, odeslání, zavření klikem mimo okno.
- Limity: druhý feedback do 30 sekund server odmítne a text v okně zůstane.
- Správa: feedback se objeví mezi novými se správným účtem, hrdinou, místem a vlnou.
- Sonda bez grafiky (klient, větev `web_client`): `HD_PROBE_A=ucet:heslo cargo run -p
  benilla-protocol --example hd_lobby_probe -- feedback` pošle feedback z menu i ze hry a ověří
  odpovědi serveru včetně odmítnutí. Uloží dva feedbacky, jde tedy nejvýš pětkrát za hodinu.

### Zkoušeno a nezkoušeno

Zkoušeno 9. a 10. 12. 2026 na Adamově počítači proti místnímu serveru přeloženému z changelogu
57 a těchto změn (překlad bez varování, SQL se při startu použilo samo):

- **Sonda `hd_lobby_probe -- feedback`** (9 kontrol): z menu konec bez začátku, krátký text,
  moc dlouhý text (25 řádků po 180 bajtech), uložení dvou řádků s diakritikou, středníkem,
  apostrofem, zpětným lomítkem a řídicím znakem, druhý feedback do půl minuty; ze hry společný
  limit s menu a uložení po 31 sekundách. V databázi byl text přesně, řídicí znak pryč, místo
  `menu` a `lobby` a v `HeroDefense.log` řádek ke každému.
- **Klient pro Windows** (vývojové sestavení z `web_client`, skryté okno, snímky): okno ve hře
  otevřené tlačítkem u chatu, text o 31 řádcích (pole se posune, rozsah posunu 261), odeslání
  a poděkování; feedback za rozehrané hry se uložil jako `hra`, vlna 1; okno v menu otevřené
  tlačítkem pod Encyklopedií, text, odeslání a poděkování. Uložené feedbacky měly verzi klienta.
- **Správa** v prohlížeči proti místní databázi: těchto pět feedbacků ze hry se správným účtem,
  hrdinou, místem, vlnou a verzí klienta, uložení stavu a poznámky. Dřív s ručně vloženými
  řádky: výběry podle stavu, filtr v textu a poznámce, text pro schránku, smazání, odmítnutí
  neznámého stavu, neexistujícího čísla a příliš velkého dotazu; značky HTML v textu hráče se
  ukážou jako text.
- **Addon bez okna** (`tools/vyvoj/addon_bez_okna.js`, 258 kroků bez chyby; nové kroky na konci
  scénáře) a `cargo test -p benilla-web-host` (60 zkoušek, jedna nová).

**Nezkoušeno:** klient v prohlížeči a hosting (jen Windows a místní server), psaní do pole
z klávesnice a posun kolečkem rukou (text vkládal skript), limit deseti feedbacků za hodinu,
dva hráči najednou a neplatné UTF-8 od klienta.

### Soubory

- Server: nové `src/hd_feedback.h`, `src/hd_feedback.cpp`,
  `data/sql/db-characters/hd_05_feedback.sql`; upravené `hd_hooks.cpp`, `hd_core_bridge.cpp`,
  `hd_log.h/.cpp`, `tools/vyvoj/addon_scenar.txt`, `tools/prostredi/linux/CTI_ME.md`.
- Addon: nový `Feedback.lua`; upravený `HeroDefense.toc`.
- Menu: nový `HdFeedback.lua`; upravené `HeroDefenseGlue.toc`, `HdSelect.lua`.
- Klient (větev `web_client`): `crates/benilla-web-host/src/ucty.rs`, `web/sprava.html`,
  `web/zasoba.txt` (dva nové soubory) a nový režim `feedback` sondy
  `crates/benilla-protocol/examples/hd_lobby_probe.rs`.

## 9. 12. 2026 (57) – František: Bez přihlašovací obrazovky WoW v prohlížeči, stránka jen pod svým jménem

- **Hráč v prohlížeči už nevidí přihlašovací obrazovku WoW.** Přihlásí se na stránce, klient se
  jménem a heslem z formuláře přihlásí k hernímu serveru sám (to dělal už dřív), ale přihlašovací
  obrazovku a okna „Connecting“ teď zakrývá opona s obrázkem menu a nápisem „Nacitam...“, dokud
  se neukáže menu s hrdinou. Samotné přihlášení k hernímu serveru vynechat nejde: hra bez něj
  nenaváže šifrované spojení.
- Opona spadne i při chybě (okno s tlačítkem OK: herní server neběží, účet je zamčený), aby hráč
  viděl hlášku a mohl se přihlásit ručně, a pro jistotu po 45 s bez výsledku. Po odhlášení ze hry
  je přihlašovací obrazovka vidět jako dřív.
- Klient to menu říká CVarem `hdAutoLogin` (1 po dobu běhu, když jméno a heslo dostal od stránky
  nebo z prostředí; neukládá se; `hero_defense.rs`). Opona je v `glue/HeroDefenseGlue/HdLogin.lua`.
  Klient pro Windows spuštěný bez jména a hesla se nemění.
- **Server stránky odpovídá jen pod svým jménem:** nový přepínač `--host <jméno>` (lze opakovat).
  Dotaz na jiné jméno (stará doména, holá adresa serveru) skončí chybou 421 ještě před stránkou
  a přihlášením; tento počítač (`127.0.0.1`, `localhost`) projde vždy. Na hostingu se jména
  zadávají v `/srv/hd/nastaveni` jako `HDW_WEB_HOST` (`web_start.sh`, `nastaveni.vzor`); bez
  nastavení odpovídá stránka na každé jméno jako dosud.

### Zkoušeno a nezkoušeno

Zkoušky serveru stránky procházejí (nová `the_host_list_lets_only_its_names_and_this_computer_through`).
Opona zkoušená v okně klienta na Windows se jménem a heslem z prostředí: při čekání na spojení
je vidět, po chybě spojení spadne, po přihlášení k místnímu serveru je vidět rovnou menu
s hrdinou. Klient v prohlížeči nezkoušen.

## 9. 12. 2026 (56) – František: Pozadí menu u účtu bez hrdiny

- **Oprava:** účet, který ještě nemá žádného hrdinu, viděl v hlavním menu přes obrázek pozadí
  původní scénu výběru postavy z WoW; obrázek menu vykukoval jen po stranách širokého okna.
  Klient scénu schovával, jen když na ní stál vybraný hrdina. Teď rozhoduje, že je vidět panel
  výběru postavy, ať na něm někdo stojí, nebo ne (`GluePreview::select`,
  `hd_bare_select_scene` v `portrait/glue_booth.rs` klienta).
- Přihlašovací obrazovka a tvorba hrdiny se nemění.

### Zkoušeno a nezkoušeno

Klient přeložený, nová zkouška `the_select_scene_is_bare_under_the_menu_backdrop_with_nobody_standing`
prochází. V okně hry s účtem bez hrdiny nezkoušeno.

## 9. 12. 2026 (55) – František: Logo na přihlašovací stránce

- Nad přihlašovacím formulářem stránky je **logo Argent Stand** místo textového nadpisu. V nízkém
  okně se zmenší, aby se formulář vešel.
- Logo je `web/logo.webp` v repozitáři klienta (960 × 480, 230 kB, zmenšené z předlohy od
  Františka). Server stránky ho vydává i bez přihlášení (`OPEN_PATHS` v `auth.rs`), `web/build.sh`
  ho kopíruje ke stránce a `hd aktualizovat` ho bere z gitu spolu se stránkami.

## 9. 12. 2026 (54) – František: Hra se jmenuje Argent Stand

- **Nový název hry je Argent Stand**; Hero Defense byl pracovní. Mění se to, co vidí hráč:
  titulek a nadpis přihlašovací stránky, stránky žádosti a správy účtů, e-maily o žádostech,
  nadpis výběru hrdiny v menu, text u adresy serveru na přihlašovací obrazovce, hlášky addonu
  v chatu (`Argent Stand: …`), záhlaví kláves v nastavení a nadpis žebříčku.
- **Nemění se** názvy uvnitř: modul `mod-hero-defense`, addon `HeroDefense`, příkazy `/hd…`,
  tabulky `hd_*`, příkaz `hd` na hostingu ani názvy v dokumentaci a komentářích.
- Hosting přechází na novou doménu a schránku (adresy jsou jen v souborech na serveru, ne
  v gitu): záznam A domény, certifikát rozšířený o nové jméno, `adresa_stranky`, `smtp_uzivatel`
  a `posta_od` v `/srv/hd/ucty` a heslo nové schránky v `/srv/hd/.smtp_heslo`.

### Zkoušeno a nezkoušeno

Server stránky i herní server přeloženy, zkoušky serveru stránky procházejí. Obrázky s nápisem
(načítací obrazovka, pozadí menu) se neměnily a nekontrolovaly.

## 9. 12. 2026 (53) – František: Žádosti o účet a správa účtů na stránce hry

- **Registrace na přihlašovací stránce.** Odkaz *Požádej o něj* vede na formulář (jméno účtu,
  heslo, e-mail). Žádost se uloží a správcům přijde e-mail s odkazem; na stránce z odkazu ji
  správce tlačítkem schválí nebo zamítne. Schválením vznikne herní účet a žadateli přijde e-mail.
- **Omezení.** Jeden e-mail smí mít jednu žádost a jeden účet. Počet žádostí za čas je omezený
  celkově (výchozí 10 za hodinu) i z jedné adresy (2 za den). Adresy (IP, síť) a e-maily (adresa,
  doména) jde odmítat a registraci jde zavřít. Všechno se mění na stránce správy a platí hned.
- **Správa účtů** na `/sprava.html`, jen pro účet s právy správce hry (úroveň 3): žádosti, účty
  se statistikami (počet her a výher, průměrná úroveň hrdiny, průměrná a nejvyšší vlna, čas na
  serveru a čas ve hře), zablokování účtu, filtr podle jména, e-mailu a adresy, odmítané adresy
  a limity.
- **Účet správce musí mít e-mail.** Správce, který ho nemá, ho po nejbližším přihlášení na
  stránce hry nebo ve správě musí zadat; dřív hra nezačne a správa se neukáže. Zprávy o žádostech
  chodí na e-maily všech účtů správců a navíc na adresy `spravci` z nastavení (ty jsou nepovinné).
- **Hra k výsledku zapisuje účet a úroveň hrdiny** (`hd_04_ucet_a_uroven.sql`, `SaveResult`),
  aby statistiky šly počítat podle účtu. U starších her se účet dohledá přes hrdinu a úroveň chybí.
- Na hostingu to zapíná soubor `/srv/hd/ucty` (vzor `tools/prostredi/linux/ucty.vzor`); bez něj
  se nic nemění. Postup, pošta a popis správy: `tools/prostredi/linux/CTI_ME.md`, oddíl Žádosti
  o účet a správa účtů. `hd aktualizovat` nově kopíruje i stránky `index.html`, `zadost.html`
  a `sprava.html` z gitu, takže se kvůli nim nemusí nahrávat klient.

### Jak to funguje

- Všechno dělá server stránky (`benilla-web-host`, přepínač `--ucty <soubor>`; moduly `ucty.rs`
  a `posta.rs`). Je to jediné místo, kde sahá do databáze hry (`mysql_async`); tabulky
  `hd_web_zadost`, `hd_web_filtr` a `hd_web_nastaveni` si zakládá sám v databázi účtů.
- **Heslo se neukládá.** Z hesla ve formuláři se hned spočítá sůl a ověřovač SRP6
  (`benilla_srp::generate_account`) a u žádosti leží jen ty. Schválení je vloží do tabulky
  `account` (a řádek do `realmcharacters`), stejně jako to dělá `account create`; u rozhodnuté
  žádosti se přepíšou nulami.
- **Odkaz z e-mailu** nese náhodný klíč (256 bitů), v databázi je jen jeho otisk SHA-256.
  Otevření odkazu jen žádost ukáže; rozhoduje až tlačítko (`POST /api/zadost`), protože poštovní
  servery odkazy samy otvírají. Kdo má odkaz, může žádost schválit bez přihlášení.
- **Pošta** jde přes SMTP s TLS (`lettre`, port 465 nebo STARTTLS). Bez `smtp_server` se zprávy
  ukládají do složky `posta` ve stavu serveru: tak se to zkouší a tak se o žádost nepřijde.
- Správa ověřuje sezení stránky a úroveň účtu v `account_access` při každém dotazu. Zablokování
  je řádek v `account_banned` (trvalý ban, jako `ban account`); účet správce odsud zablokovat nejde.
- Brzda formuláře mimo nastavení: 8 odeslání z jedné adresy za 10 minut, i odmítnutých.

### Zkoušeno a nezkoušeno

Místně (server stránky proti místní databázi a přihlašovacímu serveru, pošta do složky): žádost,
odmítnutí špatných vstupů, stejného e-mailu a jména, limit z adresy, brzda formuláře, odmítaná
adresa a doména, zavřená registrace, schválení odkazem, přihlášení novým účtem (skutečné SRP6),
zamítnutí, výzva správci k zadání e-mailu (na stránce hry i ve správě, obsazený e-mail odmítne)
a zpráva o žádosti na e-mail účtu správce, správa (práva, přehled se statistikami, zablokování a odblokování, pravidla, limity)
a všechny tři stránky v prohlížeči bez chyb skriptu. **Nezkoušeno:** odeslání skutečného e-mailu
přes SMTP (není schránka) a zápis účtu a úrovně na konci skutečné hry (přeloženo, sloupce v
databázi jsou, hra se kvůli tomu nehrála).

## 9. 12. 2026 (52) – František: Tanky – kouzla v běžné liště, střelba a zničení

- **Kouzla tanku jsou v běžné spodní liště** na místech 1 až 3 (jako postoje válečníka), fungují
  i klávesami lišty. Panel „Tank“ s tlačítky Vpřed a Vystoupit z changelogu 51 je pryč.
  1. **Speed Boost** – zrychlení na dvojnásobek na 5 s.
  2. **Cannon** – střela, 4 s cooldown.
  3. **Eject All Passengers** – vystoupit.
- **Střelba** zasahuje jen druhý tank: nejbližší tank v kuželu 90° před střelcem do 60 yd.
  Na nic jiného (hráče, závodníky, vlastní tank) nepůsobí. Zásah ubere **25 % plných životů**
  (`HD_TANK_SHOT_PCT` v `hd_raceway.cpp`), čtvrtý zásah tank zničí.
- **Zničený tank** vysadí řidiče, po 2 s zmizí a **15 s po zničení** se na svém místě objeví nový.
- Životy tanku se samy nedoplňují. Opuštěný poškozený tank, který stojí na svém místě, se opraví
  20 s po posledním zásahu; tank opuštěný jinde se jako dřív po 20 s vrátí na místo (celý).

### Jak to funguje

- Střela je kouzlo 34154 Cannon (tonky z Darkmoon Faire; ve světě ho žádný tvor nepoužívá): míří
  kuželem před sebe a cíle bere podle podmínek, tedy bez označování cíle. `hd_31_tank_strelba.sql`
  mu nastavuje podmínky (jen šablony 91000 a 91001), kužel 90° (`spell_cone`) a skript
  `spell_hd_tank_cannon`; ten vybere nejbližší cizí tank, zruší poškození kouzla a ubere pevný díl
  životů bez boje a bez odměny za zabití. Dostřel 60 yd místo 20 yd nastavuje `HdTankSpells`
  v paměti serveru při načtení kouzel.
- Vystoupení je kouzlo 50630, které jádro už umí (`spell_gen_eject_all_passengers`).
- Šablony tanků mají `RegenHealth = 0` a spawny `curhealth` nad maximem (tvor bez doplňování
  životů se jinak načte s 1 životem).
- Addon `Tank.lua` už jen vypíná výměnu spodní lišty za lištu vozidel WoW
  (`MainMenuBar_ToVehicleArt`): kouzla vozidla pak WoW sám ukáže v druhé sadě tlačítek
  (`BonusActionButton`), kterou `Layout.lua` drží na místě kouzel hrdiny.

### Zkoušeno

Místně na snímcích jednoho klienta: kouzla v liště po nástupu a původní lišta po výstupu, Speed
Boost, čtyři zásahy (80 130 → 60 097 → 40 064 → 20 031 → zničen), zmizení a nový tank na místě
16 až 17 s po zničení, oprava opuštěného tanku, střela nezasahuje vlastní tank. Zkouška addonu
bez okna: 235 kroků bez chyby. Data klienta se nezměnila (zmenšený klient vyšel stejně jako
u changelogu 51). Nezkoušeno: dva hráči proti sobě (zničení tanku s řidičem), klávesy 1 až 3,
klient v prohlížeči.

### Soubory

- Server: nové `data/sql/db-world/hd_31_tank_strelba.sql`; upravené `src/hd_raceway.cpp`,
  `tools/klient/pouziva_hra.json` (dvě kouzla navíc).
- Addon: přepsaný `Tank.lua`.

## 9. 12. 2026 (51) – František: Závodiště v lobby – závod a dva tanky k řízení

Na závodní dráze jižně od hradu (u šachovnicového transparentu s tribunami) je před hrou živo.

- **Závod** běží pořád dokola: goblinské a gnómské auto vyjedou z depa na start pod
  transparentem, objedou okruh a dojedou zpět do cíle pod transparentem. Je to původní událost
  ze Shimmering Flats (Daisy, Kronkrider, Fobeed, posádky, hlášky), jen s kratšími přestávkami:
  další závod začíná asi půl minuty po dojezdu.
- **Dva tanky** stojí zaparkované na rovince asi 85 yd východně od transparentu (gnómský
  a goblinský). Nastupuje se pravým kliknutím, řídí se klávesami pohybu. Dokud hráč v tanku sedí,
  je místo spodní lišty panel **Tank** se dvěma tlačítky: **Vpřed** na 5 sekund zdvojnásobí
  rychlost, **Vystoupit** z tanku vystoupí. Opuštěný tank se do půl minuty vrátí na své místo.
- Jakmile se v instanci **spustí hra**, závod i tanky zmizí (kdo v tanku sedí, vystoupí
  a přenese se do své arény jako ostatní). Po konci hry se všechno vrátí.

### Co je jinak než v původním světě

Původní start závodu leží v místě, kde hra má skály kolem arén, a původní okruh jimi prochází.
Start i cíl jsou proto pod transparentem na rovince a auta jedou z rovinky na okruh, objedou ho
a vrátí se po rovince. Vzdálenější část okruhu je dál, než kam hráče pustí hranice hry (380 yd
od hradu); auta jsou vidět přes celý okruh. Hranice hry se nezměnila: tankem se dá jezdit
po rovince a v okolí, za hranicí hra hráče vrátí k hradu a tank se vrátí na místo.

### Jak to funguje

- `hd_30_zavodiste.sql` přesouvá spawny závodu do mapy hry (900) a zapíná je (od changelogu
  s hranicí hry byly vypnuté), přepisuje trasy (`waypoint_data` 425100–425202, 450700), zkracuje
  čekání ve skriptech a zakládá tanky: šablony 91000 a 91001 (vozidla 117 a 324, kouzlo 62299
  Speed Boost, nástup přes `npc_spellclick_spells`) a jejich spawny 9000010 a 9000011.
- `hd_raceway.cpp`: `HdRaceway::Hide` při startu hry spawny závodiště schová (dlouhý čas
  do obnovení), `HdRaceway::Show` po konci hry je obnoví. Hrad tyto tvory nemaže jako cizí
  (`HdForeignCreatureCheck`). Skript `hd_tank` vrací opuštěný tank domů.
- Addon `Tank.lua`: panel s tlačítky; „Vpřed“ pouští první kouzlo vozidla (slot akce 121).
  Lištu vozidel WoW schovává, překrývala by okno lobby.

### Data klienta

Goblinský tank používá model, který starší zmenšený klient nemá (vzhled 26403). Změnil se jediný
archiv, `Data\lichking.MPQ`. Na hostingu je vyměněný (klient v prohlížeči je aktuální) a seznam
stránky `web/zasoba.txt` je doplněný. **Balíček pro Windows a `klient\WoW` zůstávají staré**:
hráč s nimi neuvidí správně goblinský tank. Stav a nápravu popisuje `tools/klient/CTI_ME.md`.

### Zkoušeno

Místně na snímcích jednoho klienta: závod (depo, start, okruh, cíl, hlášky), nástup do tanku,
jízda, Vpřed (aura Speed Boost), Vystoupit, návrat opuštěného tanku, zmizení při startu hry
a návrat po konci. Zkouška addonu bez okna: 235 kroků bez chyby. Nezkoušeno: dva hráči
najednou, hráč sedící v tanku ve chvíli startu hry, klient v prohlížeči.

### Soubory

- Server: nové `src/hd_raceway.h`, `src/hd_raceway.cpp`, `data/sql/db-world/hd_30_zavodiste.sql`;
  upravené `hd_game.cpp`, `hd_loader.cpp`, `hero_defense_internal.h`,
  `tools/klient/pouziva_hra.js` (spawny i z mapy 900), `tools/klient/pouziva_hra.json`.
- Addon: nový `Tank.lua`; upravený `HeroDefense.toc`.
- Klient (`web_client`): `web/zasoba.txt` (řádek pro `Tank.lua`).

## 9. 12. 2026 (50) – František: Encyklopedie ve hře i v hlavním menu

Nové okno Encyklopedie se čtyřmi záložkami: vlevo seznam s filtry, vpravo detail vybrané položky.

- **Jednotky** (145 položek, filtr podle rasy): cena, staty po přepočtu nastavením hry, schopnosti
  a strom vylepšení s odkazy, kterými se dá stromem proklikat.
- **Předměty** (63 položek, filtr podle druhu): základní staty, kolik a jakých vlastností může
  předmět dostat a v jakém rozsahu, trinkety podle mechaniky, legendární předměty s efektem
  po stupních.
- **Hrdinové** (149 položek, filtr podle třídy): talenty a kouzla, která může třída dostat.
  U kouzla je popis, typ poškození a vylepšení z karet: hodnota vylepšení je pro každou
  vzácnost karty pevná, náhodné je jen to, které vylepšení karta nabídne.
- **Vlny** (31 položek): všechny vlny včetně bossů, počty, staty, vlastnosti nepřátel
  a schopnosti bossů.

Ve hře se okno otevírá novým tlačítkem v liště vedle talentů, příkazem `/wiki` nebo
`/encyklopedie`, nebo klávesou (Nastavení kláves, Hero Defense). V hlavním menu je tlačítko
Encyklopedie pod Nastavením.

### Jak to funguje

Všechen text skládá server ze stejných tabulek a stejným přepočtem, s jakými hraje hra
(`hd_wiki.cpp`), obě okna ho jen vykreslí. Po změně čísel v databázi se tedy encyklopedie
opraví sama (server si obsah drží 5 minut). Popisy kouzel se berou z `tools/data/spells.csv`:
po její změně pustit `node tools/data/gen_wiki_spells.js`, který přepíše `src/hd_wiki_spells.h`.

Dotaz `W;L;<záložka>` vrací seznam, `W;D;<záložka>;<id>` detail. Z menu jde stejnou cestou
jako lobby (`CMSG_DBLOOKUP`), ze hry zprávou addonu. Tvar odpovědí popisuje `src/hd_wiki.h`.

### Soubory

- Server: nové `src/hd_wiki.h`, `src/hd_wiki.cpp`, `src/hd_wiki_spells.h`,
  `tools/data/gen_wiki_spells.js`; upravené `hd_core_bridge.cpp`, `hd_hooks.cpp`, `hd_game.h`,
  `hd_spellbook.h/.cpp`.
- Addon: nový `Wiki.lua`; upravené `HeroDefense.toc`, `Bindings.xml`, `Layout.lua`.
- Menu: nový `HdWiki.lua`; upravené `HeroDefenseGlue.toc`, `HdSelect.lua`.
- Klient (větev `web_client`): `web/zasoba.txt` (dva nové soubory) a nový režim `wiki` sondy
  `hd_lobby_probe`. Kód klienta se neměnil.

### Co udělat po stažení

Přeložit server; přibyl zdrojový soubor, takže nejdřív `cmake build` (na hostingu to udělá
`hd aktualizovat`). Klienta překládat není třeba, stačí nový `web/zasoba.txt`.

### Co zkoušet

- Všechny čtyři záložky ve hře i v menu, filtry, kolečko myši, odkazy ve stromu vylepšení.
- Zkoušeno 9. 12. 2026 na místním serveru: sonda `hd_lobby_probe wiki` (388 položek, 854 odkazů,
  nejdelší řádek 83 znaků, vše v pořádku), zkouška addonu bez okna (235 kroků bez chyby),
  snímky obou oken v klientovi pro Windows a regresní zkouška v prohlížeči (prošla, 16 bodů).
- Nezkoušeno: okno encyklopedie přímo v prohlížeči (regresní zkouška ho neotevírá) a na hostingu.

## 9. 12. 2026 (49) – František: Oprava – šepot dojde i hráči s právy správce hry

Šepot (tlačítko Chat v okně Hráči nebo `/w`) hráči v jiném lobby končil hláškou, že takový
hráč nehraje. Nebylo to jiným lobby: jádro ve výchozím nastavení (`GM.WhisperingTo = 2`)
nedoručuje šepot účtům s právy správce hry a odesílateli napíše, že hráč není online. Modul
teď při startu nastaví, že tyto účty šepot při každém přihlášení přijímají
(`hd_core_bridge.cpp`). Hráč, který je přihlášený už při nasazení, se musí přihlásit znovu
(nasazení server stejně pouští znovu).

### Co udělat po stažení

Přeložit server.

### Co zkoušet

- Šepot hráči s právy správce hry, i z jiného lobby.
- Sonda `hd_lobby_probe` má na to kontrolu (38 kontrol): na serveru před opravou neprošla,
  po opravě ano (9. 12. 2026, místní server).

## 9. 12. 2026 (48) – František: Spustit klienta.bat pouští klienta, který umí instance

Klient pro Windows ze složky `benilla-wotlk` (větev `hero-defense` klienta) neumí instance her
ani lobby v menu (changelog 45) a na současný server se s ním hrát nedá. `Spustit klienta.bat`
proto pustí sestavení ze složky `benilla-wotlk-web` (větev `web_client`), když tam je; jinak
jako dosud to z `benilla-wotlk`. Nastavení, cache a addony klienta zůstávají ve složce
`benilla-wotlk\target\play\benilla-config`, pokud už existuje. Okno navíc vypíše, který klient
se pouští.

### Co udělat po stažení

Zkopírovat `tools\prostredi\Spustit klienta.bat` do pracovní složky. Kdo chce klienta pro
Windows, přeloží ho ve složce `benilla-wotlk-web`:
`cargo build --profile play -p benilla --no-default-features --target x86_64-pc-windows-msvc`.

## 9. 12. 2026 (47) – František: Přátelé, okno Hráči ve hře a ztmavení pod okny menu

### Co se změnilo

- **Ztmavení pod aktivním oknem v menu.** Okna menu (Lobby a jeho dotaz, Žebříček, okno
  „připravujeme“, LAN hra) mají pod sebou přes celou obrazovku lehce ztmavenou plochu
  (`HDG.Dim` v `HdCommon.lua`). Plocha nepouští kliknutí na menu pod sebou; u Lobby, Žebříčku
  a okna „připravujeme“ kliknutí mimo okno okno zavře.
- **Přátelé.** Přátelství je mezi účty, jednostranné a ukládá se na serveru (tabulka
  `hd_friends` databáze postav), nejvýš 100 přátel na účet.
- **Menu, záložka Hráči online:** hráč se vybere kliknutím na řádek a tlačítko vlevo dole
  (jinde Založit lobby / Odejít z lobby) se změní na Přidat do přátel nebo Odebrat z přátel.
  Přátelé jsou v seznamu vždy první, podle abecedy, zlatě a s poznámkou „(pritel)“.
- **Ve hře okno Hráči** (`addon/HeroDefense/Social.lua`): tlačítko Hráči v okně chatu,
  klávesa společenského okna (O) nebo `/hraci`. Záložka Online (všichni přihlášení, i ti
  v menu a v jiných hrách, přátelé první) a záložka Přátelé (i odpojení, šedě). U hráče jde
  začít chat (šepot hrdinovi; jen když je ve hře), poslat pozvánku do lobby a přidat ho do
  přátel nebo odebrat; přítele jde přidat i jménem účtu. Delší seznam se posouvá kolečkem.
- Protokol (`src/hd_lobby.h`): příkazy `F;ucet` a `U;ucet`, řádek `LO` má na konci pole přítel,
  do hry chodí na příkaz `S` seznamy `LBB` / `LBO` / `LBF` / `LBE`.

### Co udělat po stažení

1. Přeložit server; SQL `db-characters/hd_03_pratele.sql` se použije samo při startu.
2. Klient v prohlížeči: nový soubor addonu je v `web/zasoba.txt` (repozitář klienta); program
   klienta se nemění, nové sestavení není potřeba.

### Co zkoušet

- Menu: otevřít Lobby (pozadí ztmavne), na záložce Hráči online vybrat hráče, Přidat do přátel,
  přítel se zařadí nahoru; Odebrat z přátel.
- Ve hře: tlačítko Hráči u chatu, obě záložky, Chat, Pozvat, Přítel +, Odebrat, přidání jménem.
- Vyzkoušeno 9. 12. 2026 na místním serveru: sonda `hd_lobby_probe` (37 kontrol, nově přátelé
  v menu i ve hře), `node tools/vyvoj/addon_bez_okna.js` (206 kroků, nově okno Hráči), snímky
  klientem pro Windows (menu se ztmavením a přítelem, okno Hráči ve hře) a regresní hra
  v prohlížeči (16 bodů z 16). Chat (šepot) jsem nezkoušel: boti sondy byli jen v menu.

## 9. 12. 2026 (46) – František: Okno Lobby v menu má záložky

Okno Lobby v hlavním menu bylo se třemi sloupci vedle sebe nepřehledné. Teď má tři záložky
a vidět je vždy jedna přes celé okno.

### Co se změnilo

- Záložky **Moje lobby**, **Hráči online** a **Lobby na serveru**, každá s počtem v názvu;
  Moje lobby ukazuje vedoucímu i počet čekajících žádostí o vstup.
- Řádek seznamu je přes celou šířku okna: účet, hrdina a class, stav, tlačítko vpravo.
- Hledání je i na záložce Lobby na serveru (podle jména vedoucího).
- Hráč, který už je v mém lobby, má v seznamu online stav „v mem lobby“ místo tlačítka Pozvat;
  lobby, do kterého mám pozvánku, má poznámku „pozvanka“ a tlačítko Vstoupit.
- Protokol ani server se nemění, jen `glue/HeroDefenseGlue/HdLobby.lua`.

### Co udělat po stažení

Nic: menu čte klient ze složky modulu (na hostingu po `hd aktualizovat`).

### Co zkoušet

- Tlačítko Lobby v menu, přepnutí všech tří záložek, hledání na druhé a třetí.
- Vyzkoušeno 9. 12. 2026 klientem pro Windows na místním serveru se dvěma účty sondy
  (`hd_lobby_probe -- drz`): všechny tři záložky, bez chyb Lua. Žádosti o vstup na záložce
  Moje lobby (mezititulek a tlačítka Přijmout a Zamítnout) vidět nebyly, zkouška je nevyvolala.

## 8. 12. 2026 (45) – František: Instance her a lobby v menu

Na větvi `instance_lobby` (server i klient). Ověřeno síťovou sondou bez grafiky, zkouškou addonu
bez okna a 9. 12. 2026 klientem pro Windows i v prohlížeči na místním serveru (část Co zkoušet).

### Co se změnilo

- **Každá hra běží ve vlastní instanci.** Okolí hradu už není společný svět: je to mapa 900,
  kopie výřezu Kalimdoru typu dungeon, a každé lobby má vlastní kopii s vlastním hradem a hrou.
  Žádné místo na mapě není sdílené mezi instancemi.
- **Lobby se skládá v hlavním menu** (tlačítko Lobby). Lobby založí kdokoli, není kapacitně
  omezené; ukazuje jméno účtu a vybraného hrdinu každého člena. V okně je seznam hráčů online
  s hledáním a tlačítkem Pozvat a seznam lobby na serveru s tlačítkem Požádat o vstup.
- **Pozvánka a žádost o vstup** vyskočí jako dotaz v menu i ve hře. Žádost potvrzuje nebo
  zamítá vlastník lobby. Kdo pozvánku přijme ve hře, odejde ze své instance do menu.
- **Hrát** vstoupí do instance lobby, i když ostatní už hrají. Kdo lobby nemá, dostane vlastní
  o jednom hráči. U hradu zůstává Připojit se / Start hry / Odejít.
- Lobby žije, dokud je aspoň jeden člen online (odpojený člen má 60 s na návrat); vedení přejde
  na dalšího, s posledním odchodem zaniká lobby i instance.
- Pauza je po hrách (dřív jedna pro celý server). Seznam „online“ u hradu ukazuje hráče
  v instanci, kteří nejsou připojeni do hry.
- **Klient pro Windows s touto verzí serveru nefunguje** (nezná mapu 900); jen klient
  v prohlížeči.

### Jak to funguje

- Mapa: `data/sql/db-world/hd_29_mapa_instance.sql` (`map_dbc`, `mapdifficulty_dbc`,
  `instance_template`, hrad na mapě 900, vchod mapy `areatrigger_teleport` 90000),
  `tools/data/mapa_instance.sh` (kopie souborů terénu mapy 1 pod číslem 900). Klient mapu 900
  kreslí z dat Kalimdoru (`hero_defense.rs` `data_map`).
- Lobby: `src/hd_lobby.cpp`, protokol v `src/hd_lobby.h`. Stav je jen v paměti serveru. Před
  `CMSG_PLAYER_LOGIN` modul postavu sváže s instancí lobby (`InstanceSaveMgr`), přepíše ji na
  mapu 900 a jádro ji do instance posadí samo.
- Menu → server: `CMSG_DBLOOKUP` s textem `LB;…` (klient `HeroDefense_LobbySend`), odpověď je
  celý stav v řádcích `SMSG_DBLOOKUP`. Klient v menu sám ze sítě nečte, proto se menu ptá každé
  2 s (`glue/HeroDefenseGlue/HdLobby.lua`). Ve hře jdou příkazy přes addon (`LobbyAsk.lua`).
- Úpravy jádra: `Opcodes.cpp` (`CMSG_DBLOOKUP` přijímaný po přihlášení), `Map.cpp` a
  `PlayerStorage.cpp` (do instance mapy 900 smí víc hráčů bez skupiny), konstanta
  v `HeroDefenseHooks.h`.
- `MapUpdate.Threads` musí zůstat 1: modul má stavy společné pro všechny instance.

### Co udělat po stažení

1. Přeložit server (nový soubor: nejdřív `cmake -S azerothcore -B build`).
2. Vyrobit terén mapy 900: `tools/data/mapa_instance.sh <složka data serveru>`.
3. SQL se použije samo při startu (svět i postavy; postavy z mapy 1 se přepíší na mapu 900).
4. Sestavit a nahrát klienta v prohlížeči z větve `instance_lobby`.

### Co zkoušet

- Sonda bez grafiky (tři účty proti místnímu serveru), 32 kontrol:
  `HD_PROBE_A=ucet:heslo HD_PROBE_B=… HD_PROBE_C=… cargo run -p benilla-protocol --example hd_lobby_probe`
  (v klientovi; zkušební účet založí `… -- sql <ucet> <heslo>`).
- `node tools/vyvoj/addon_bez_okna.js`: dotazy lobby ve hře.
- `node web/zkousky/hra.mjs` a totéž s `--hrdina Zkousec --novy-hrdina` (klient v prohlížeči):
  hra v instanci od přihlášení po devátou vlnu, založení hrdiny a vstup tlačítkem Hrát.
- Sonda umí i `… -- drz <vteřin> <ucet>`: dva účty zůstanou v menu, jeden pozve zadaný účet
  a přijme jeho žádost, druhý si založí vlastní lobby (protistrana pro zkoušku klientem).

Vyzkoušeno 9. 12. 2026 na místním serveru: sonda 32/32, addon 189 kroků bez chyby, klient pro
Windows (okno Lobby, dotaz na pozvánku a její přijetí, hledání, vstup do instance a start hry,
odchod z lobby ze hry zpět do menu), klient v prohlížeči (obě zkoušky výše, 16 bodů z 16).
Zbývá vyzkoušet: dva skuteční klienti v jedné instanci, pozvánka přijatá ve hře klientem,
zátěž serveru při více běžících hrách.

### Opravy ze zkoušky klientem

- Po návratu ze hry do menu (odchod z lobby, vyhození serverem) zůstávala přes menu nabídka
  karet „Vyber rasu“: klient ji při opuštění světa zavře (`hero_defense/cards.rs`).
- Okno Lobby a jeho dotaz mají neprůhledné pozadí (prosvítalo menu pod nimi).
- `HdLobby.lua` a `LobbyAsk.lua` jsou v seznamu zásoby stránky (`web/zasoba.txt`).
- Regresní zkouška: tlačítko Hrdinové je v menu o řádek níž (`web/zkousky/hra.mjs`).

## 8. 12. 2026 (44) – František: Oprava – jednotky zase jdou vylepšovat

### Co se změnilo

- **Panel jednotky zase nabízí vylepšení** (a hodnosti). Od changelogu 41 ukazoval jen
  „Prodat“: jednotky nešly vylepšit vůbec.

### Jak to funguje

Chyba z changelogu 41: seznam online hráčů u hradu dostal značku řádku `O`, kterou už používala
možnost vylepšení jednotky (`O;pořadí;entry;jméno;cena;popis`, `HdGame::SendTowerInfo`). Addon
(`HeroDefense.lua`) má větve za sebou a řádky vylepšení bral jako seznam hráčů. Seznam online se
teď jmenuje `OL` (`HdGame::HudOnlineLines`, `src/hd_game_client.cpp`), `O` zůstává vylepšením.
Zkouška addonu bez okna (`tools/vyvoj/addon_scenar.txt`) nově kontroluje, že se tlačítka
vylepšení po řádcích `O` ukážou; na chybě z changelogu 41 padá.

### Co udělat po stažení

Přeložit server (mění se text řádku, který posílá) a vzít nový addon; na hostingu
`hd aktualizovat`. Starý server s novým addonem (nebo naopak) jen neukáže seznam online u hradu.

### Co zkoušet

- Ve hře postavit jednotku, vybrat ji: panel nabízí vylepšení, kliknutí ji vylepší; na poslední
  úrovni nabízí hodnost.
- V lobby u hradu karta Hráči dál ukazuje online hráče pod připojenými.

## 8. 12. 2026 (43) – František: Nastavení v hlavním menu otevírá standardní nastavení hry

### Co se změnilo

- **Tlačítko „Nastavení“ v hlavním menu** (výběr hrdiny) otevře standardní okno nastavení hry:
  Video, Sound, Reset User Options. Je to stejné okno, které otevírá Nastavení na přihlašovací
  obrazovce, a stejná nastavení obrazu a zvuku jako ve hře pod Esc. Dřív tlačítko jen ukázalo
  hlášku „připravujeme“.
- Nastavení rozhraní a kláves hra v menu nemá (původní klient je nabízí až ve světě), ta
  zůstávají ve hře pod Esc.

### Jak to funguje

`glue/HeroDefenseGlue/HdSelect.lua`: `optionsButton` zavře případnou hlášku a zavolá
`OptionsSelectFrame:Show()` (okno z původního GlueXML). Kdyby okno v klientovi chybělo, ukáže
hlášku s odkazem na nastavení ve hře.

### Co udělat po stažení

Nic se nepřekládá, SQL se nemění; menu je v modulu (na hostingu po `hd aktualizovat`).

### Co zkoušet

- Hlavní menu, Nastavení: otevře se okno Options, z něj Video a Sound; změna se uloží a platí
  i ve hře.

## 8. 12. 2026 (42) – František: LAN hra není v hlavním menu po přihlášení

### Co se změnilo

- **Tlačítko „LAN hra“ zmizelo z hlavního menu** (výběr hrdiny, po přihlášení). Přihlášený hráč
  už na serveru je; tlačítko ho jen odhlásilo a otevřelo zadání adresy. Tlačítka pod ním
  (Permanentní talenty, Žebříček, Nastavení) se posunula nahoru.
- **Na přihlašovací obrazovce „LAN hra“ zůstává** beze změny (adresa serveru pro klienta pro
  Windows).
- Kód tlačítka je v `glue/HeroDefenseGlue/HdSelect.lua` zakomentovaný („LAN hra (zakomentovano,
  changelog 42)“), aby šel vrátit.

### Co udělat po stažení

Nic se nepřekládá, SQL se nemění. Menu je v modulu: klient v prohlížeči ho dostane ze serveru
stránky po `hd aktualizovat`, klient pro Windows z pracovní složky nebo z nového balíčku.

### Co zkoušet

- Hlavní menu: Hrdinové, Permanentní talenty, Žebříček, Nastavení, Konec, bez mezery po LAN hře.
- Přihlašovací obrazovka: LAN hra dál otevře panel s adresou.

## 8. 12. 2026 (41) – František: karta lobby ukazuje i hráče, kteří jsou online mimo lobby

### Co se změnilo

- **Karta Hráči v lobby má dva oddíly.** Nahoře jako dřív hráči připojení do lobby, tedy ti,
  kteří budou hrát (záhlaví sloupce „V lobby, budou hrat“). Pod nimi nový oddíl „Online mimo
  lobby: N“ se jmény všech ostatních hráčů, kteří jsou právě na serveru, ale do lobby se
  nepřipojili. Jména jsou v barvě class, ve čtyřech sloupcích; vejde se jich 16, při větším počtu
  je na posledním místě „a dalsich N“. Když nikdo další online není, oddíl to řekne.
- Ve hře a u výsledků poslední hry se karta nemění (statistiky).

### Jak to funguje

- **Server** (`src/hd_game_client.cpp`, `HdGame::HudOnlineLines`): ve fázi lobby přidá ke
  zprávám HUD řádky `O;celkem;od;jméno:class;…`. Bere všechny hráče ve světě (ne jen u hradu),
  kteří nejsou připojení do lobby, seřazené podle jména. Na jednu zprávu jde nejvýš 12 jmen
  (zpráva addonu má 255 znaků), celkem nejvýš 60; `celkem` je skutečný počet. Zpráva s `od` = 1
  začíná nový seznam, bez nikoho přijde `O;0;1`. Chodí se stavem lobby jednou za sekundu a hned
  po připojení nebo odchodu z lobby.
- **Addon** (`addon/HeroDefense/HeroDefense.lua`): zpráva `O` plní `HD.online`, `LayoutOnline`
  rozloží oddíl pod řádky připojených a karta podle něj roste. Jména jsou jen text, na kliknutí
  nereagují.
- Kartu lobby (a tím i nový oddíl) vidí jako dřív jen hráč u hradu nebo připojený do lobby.

### Co udělat po stažení

Přeložit herní server (SQL se nemění). Addon je v modulu: klient v prohlížeči ho dostane ze
serveru stránky po `hd aktualizovat`, klient pro Windows s novým addonem z pracovní složky nebo
z nového balíčku. Starý addon zprávu `O` nezná a přeskočí ji, nový addon se starým serverem
ukáže „Online mimo lobby: nikdo dalsi“.

### Co zkoušet

- Dva hráči u hradu, nikdo připojený: oba se navzájem vidí v oddílu „Online mimo lobby“ (sám
  sebe tam nepřipojený hráč vidí taky).
- Jeden se připojí: přesune se nahoru mezi připojené a z dolního oddílu zmizí; po „Odejít
  z lobby“ se vrátí dolů.
- Tlačítka lobby pod kartou musí zůstat celá a klikatelná i s plným dolním oddílem.
- `node tools/vyvoj/addon_bez_okna.js` (scénář má nové kroky se zprávou `O`).

## 8. 12. 2026 (40) – František: stránka s hrou otevřená všem adresám a zámek po třech špatných heslech

Stránka s klientem v prohlížeči už nemusí být jen pro vyjmenované adresy: jde otevřít všem a data
hry pak chrání přihlášení herním účtem. K tomu přísnější pravidlo pro špatná hesla, na stránce
i u přihlašovacího serveru, a pohodlnější zakládání účtů.

### Co se změnilo

- **Nové pravidlo pro špatná hesla:** každý třetí špatný pokus z jedné adresy ji zamkne, poprvé
  na 2 minuty, pak pokaždé na 15 minut. Během zámku neprojde ani správné heslo. Počítadlo smaže
  správné přihlášení nebo půl hodiny bez špatného pokusu. Dřív stránka zamykala po pátém pokusu
  na 30 s se zdvojováním a přihlašovací server nezamykal vůbec.
- **Pravidlo platí na obou vstupech:** na stránce (hráči v prohlížeči) i u přihlašovacího serveru
  (hráči s klientem pro Windows, port 3724). Každý vstup počítá zvlášť.
- **`hd verejna zapnout | vypnout`** na hostingu: stránka pro všechny adresy, nebo zpět jen pro
  adresy z `hd povolit`. Seznam povolených adres při tom zůstává uložený.
- **`hd ucet <jméno>`** vypíše jméno a heslo, jen když účet opravdu vznikl. Dřív je vypsal vždy
  a výsledek se musel hledat v konzoli. Kontroluje jméno (písmena a číslice, nejvýš 16 znaků),
  odmítne účet, který už existuje, a zadané heslo jiné délky než 8 až 16 znaků.
- **`hd stav`** píše, jestli je stránka otevřená všem, nebo jen povoleným adresám.

### Jak to funguje

**Server stránky** (repozitář klienta, `crates/benilla-web-host`):

- `auth.rs`: `LOCK_EVERY = 3`, `LOCK_FIRST` 2 minuty, `LOCK_NEXT` 15 minut. Zámek se nastaví při
  každém špatném pokusu, jehož pořadí je násobek tří; při třetím `LOCK_FIRST`, jinak `LOCK_NEXT`.
  Počítadlo adresy maže správné přihlášení a `FORGET_AFTER` (30 minut). Strop pro všechny adresy
  dohromady (40 špatných pokusů za 5 minut) zůstal.
- `allow.rs`: `Allow::everyone()` (`0.0.0.0/0` a `::/0`). Přepínač `--allow` dál širší veřejný
  rozsah odmítá; všechny adresy jdou jen přepínačem `--public`.
- `main.rs`: `--public` jde jen s `--auth --tls` a nejde s `--allow`. Server při startu vypíše
  `povolene site: VSECHNY (--public), data chrani jen prihlaseni hernim uctem`.
- Brána (`auth::gate`) je beze změny: bez platného sezení server nevydá nic než přihlašovací
  stránku a `/api/session`; klient, data hry, soubory Hero Defense i `/ws` odpoví 401.

**Přihlašovací server** (`src/server/apps/authserver/Server/AuthSession.cpp`, zásah do jádra):

- `HdWrongPassFailed(adresa)` počítá špatná hesla podle adresy v paměti procesu (pod zámkem,
  nejvýš 4096 adres, záznam se po 30 minutách bez pokusu zahodí) a při každém třetím vrátí délku
  zámku: 120 s, pak 900 s. `HandleLogonProof` s ní zapíše řádek do `acore_auth.ip_banned`
  připraveným dotazem `LOGIN_INS_IP_AUTO_BANNED`; prošlé řádky jádro maže samo při dalším
  přihlášení. Do `Auth.log` jde řádek `address blocked for <s> seconds after repeated wrong
  passwords`.
- Správné přihlášení počítadlo adresy smaže (`HdWrongPassForget`).
- **Adresy tohoto počítače (`127.0.0.1`, `::1`) se nepočítají a nezamykají.** Server stránky
  ověřuje hesla hráčů z prohlížeče u přihlašovacího serveru právě z `127.0.0.1`; zámek této adresy
  by odřízl všechny hráče v prohlížeči. Jejich pokusy hlídá server stránky podle skutečné adresy.
- Vestavěné `WrongPass.MaxCount` zůstává vypnuté (0): počítá podle účtu, ne podle adresy, a nezná
  dvě délky zámku.

**Hosting** (`tools/prostredi/linux`):

- `hd verejna zapnout` zapíše `HDW_WEB_VEREJNA="1"` do `/srv/hd/nastaveni`, přidá do `ufw`
  pravidlo pro port stránky bez omezení adres a pustí znovu server stránky; `web_start.sh` mu
  pak dá `--public` místo `--allow`. `hd verejna vypnout` pravidlo odebere a hodnotu vyprázdní.
  Pravidla jednotlivých adres z `hd povolit` zůstávají.
- `hd ucet` po příkazu na konzoli čeká až 10 s, než se účet objeví v databázi. Chyby píše na
  chybový výstup a končí kódem 1 (špatné jméno nebo heslo, server neběží), 4 (účet existuje)
  nebo 5 (účet nevznikl).

### Známá omezení

- Zamyká se adresa, ne účet: útočník s mnoha adresami zkouší dál, jen pomalu (z každé adresy tři
  pokusy, po dvou minutách další tři a pak tři za čtvrt hodiny). Proto účty jen s náhodným heslem (`hd ucet <jméno>` bez
  hesla); účty správců hry zvlášť.
- Hráči za jednou veřejnou adresou (jedna domácnost) sdílejí počítadlo i zámek.
- Strop 40 špatných pokusů za 5 minut ze všech adres chrání před hádáním z mnoha adres, ale kdo
  jich má aspoň sedm, umí jím přihlašování na stránce na chvíli zavřít všem. Kdo už hraje,
  toho se to netýká.
- Klient pro Windows dostane při zámku odpověď jako pro zablokovanou adresu (hlášení o uzavřeném
  účtu), ne „špatné heslo“. S klientem pro Windows zkoušené není, jen voláním přihlášení.
- Počítadla jsou v paměti: restart serveru stránky nebo přihlašovacího serveru je vynuluje. Už
  zapsaný zámek přihlašovacího serveru restart přežije (je v databázi).

### Co udělat po stažení

SQL se nemění. Přeložit je potřeba **přihlašovací server** (herní server se nemění, ale překlad
ho projde) a **server stránky** (`cargo build --release -p benilla-web-host` ve větvi
`web_client`). Klient v prohlížeči ani klient pro Windows se nemění.

Na hostingu: `hd aktualizovat` (když nikdo nehraje) a potom podle potřeby `hd verejna zapnout`.

Místně (Windows) zůstává všechno jako dřív: `Spustit web pro kamarady.bat` bere povolené adresy
z `nastaveni.bat` a `--public` nepoužívá.

### Co zkoušet

- Na stránce třikrát špatné heslo: formulář má hlásit čekání kolem dvou minut a správné heslo
  během něj nesmí projít. Po vypršení se správným heslem přihlásit; další tři špatná mají dát
  čtvrt hodiny.
- `hd stav` po `hd verejna zapnout`: řádek `stranka` má říkat „otevrena vsem adresam“, `ufw
  status` má mít port stránky povolený odkudkoli a `hd log web` řádek `povolene site: VSECHNY`.
- Bez přihlášení z cizí adresy: stránka se načte, `/data/...` odpoví 401.
- `hd ucet <jméno>` dvakrát po sobě: podruhé „Ucet <jméno> uz existuje.“ a žádné heslo.

## 8. 12. 2026 (39) – František: klient v prohlížeči, zvuk při načítací obrazovce a propady snímků za boje

Backlog 32 a 33. Změny jsou v repozitáři klienta (větev `web_client`) a v dokumentaci; herní
server, SQL ani addon se nemění.

### Co se změnilo

- **Hudba při načítací obrazovce vstupu do světa se netrhá.** Dřív při ní za 13 s zaznělo 2,6
  až 3,0 s ticha; teď žádné (měřeno v devíti bězích, místně i proti hostingu).
- **Propady snímků při běhání a rozhlížení za boje jsou menší.** Zkouška s pohybem v boji našla
  dvě příčiny a obě jsou opravené: ukazatele života jednotek přepisovaly při každé změně pohledu
  všechny sítě rozhraní a klient při běhání kolem hradu uvolňoval a znovu načítal řadu dlaždic
  terénu. Ve zkoušce vzrostl medián ze 121 na 142 snímků za sekundu, nejnižší půlsekunda ze 63
  na 83 a propadů ubylo z 10 na 2; při boji dál od hradu z 13 na 0 (nejnižší půlsekunda ze 48
  na 66).
- **Regresní zkouška má 16 bodů** (`web/zkousky/hra.mjs` v repozitáři klienta). Nové body:
  `propady snimku` (půlsekundy pod 60 % mediánu snímků za sekundu, tedy to, co ukazuje ukazatel
  v rohu), `teren za hry` (klient nesmí znovu načíst dlaždici, kterou uvolnil) a `zvuk pri
  nacitani` (ticho při načítací obrazovce). Nový scénář `--boj`: hrdina za vln běhá kolem své
  jednotky, otáčí se a rozhlíží myší; `--boj --daleko` staví šest jednotek a vede boj 90 yd od
  hradu.
- **`web/zkouska.mjs`:** přepínač `--pohyb` (běhání a rozhlížení jako hráč), `--zaseky` počítá
  i propady po půlsekundách a u propadů vypíše, kolik milisekund na snímek stály funkce klienta
  v propadech proti celému měření.
- **Klient píše do logu**, když znovu načte uvolněnou dlaždici terénu (`terrain: tile (x, y)
  reloads after its release`), kolik ticha zaznělo při načítací obrazovce (`audio: held mix
  released: …`) a s `?ui_mesh_stat=1` v adrese každých 5 s, kolik sítí rozhraní přepsal.
- **Na hostingu běží nový klient od 8. 12. 2026 18:51** (oprava zvuku samotná od 17:17).
  Restart nebyl potřeba, nikdo nehrál.
- **Backlog:** bod 32 je uzavřený, bod 33 zůstává otevřený jen pro ověření ve skutečné hře,
  nové body 35 (zásoba souborů zmizela ze zkušebního profilu prohlížeče) a 36 (hudba menu se
  zadrhne těsně před načítací obrazovkou).

### Jak to funguje

- **Zvuk.** V prohlížeči se zvuk míchá na hlavním vlákně a do Web Audio se řadí jen 80 až 350 ms
  dopředu. Načítání světa drží hlavní vlákno i stovky milisekund, a tak nebylo co hrát. Po dobu
  načítací obrazovky, když hraje hudba menu, si teď výstup namíchá 6 s dopředu
  (`sound/output/web.rs`, `hold_ahead`). Když načítání skončí, namíchaná zásoba se 3 s ztlumí na
  vlastní sběrnici (`GainNode`) a téma v mixéru se utne, aby nehrálo dvakrát (`release_ahead`,
  `sound/glue.rs`, `sound/mixer.rs`).
- **Ukazatele života.** Rozhraní se kreslí po dávkách: po sobě jdoucí obdélníky se stejnou
  texturou jsou jedna síť a jedno kreslení; rozhraní hry jich má kolem 1 650.
  `hero_defense/bars.rs` kreslil každý ukazatel zvlášť (plocha, ikona, hodiny, písmo), takže
  každá jednotka přidala 5 až 10 dávek. Hloubka dávky se počítala z pořadí a z počtu všech
  dávek: kdykoli ukazatel přibyl nebo zmizel z pohledu, změnila se hloubka všem a přepsaly se
  všechny sítě. Nově se ukazatele skládají ve čtyřech vrstvách přes všechny jednotky najednou
  (plochy, ikony seřazené podle textury, hodiny, písmo), změna hloubky je jen zápis polohy dávky
  a dávky se stálým obsahem mají místa v zásobě sítí první, takže je ukazatele neposouvají
  (`ui_pass.rs`). Za boje se přepíše v průměru 4 až 7 sítí na snímek.
- **Terén.** Klient drží terén v okně ±26 chunků kolem hrdiny a dlaždici uvolňoval, když z okna
  vyjela o jeden chunk (33 yd). Hrad stojí 20 yd od místa, kde se okno posouvá o řadu dlaždic;
  hrdina, který přeběhl 50 yd tam a zpět, pokaždé řadu pěti dlaždic uvolnil a načetl.
  V prohlížeči se při načtení staví kolize dlaždice na hlavním vlákně, 26 až 37 ms za každou.
  V prohlížeči se teď dlaždice uvolní až osm chunků za oknem (`KEEP_BAND_CHUNKS`
  v `terrain_stream/window.rs`); klient pro Windows zůstává na jednom.
- Podrobně v repozitáři klienta: `docs/WEB_KLIENT.md` (Propady snímků za boje)
  a `docs/WEB_ZKOUSKA.md` (Boj s pohybem, Vyhodnocení).

**Vyzkoušeno** (8. 12. 2026, skrytý Chrome, okno 1917×915, hráčské sestavení, karta NVIDIA
nevytížená ničím jiným; „staré“ je sestavení z changelogu 36 s opravou zvuku):

- `cargo test -p benilla-app --lib ui_pass`: 13 testů, mezi nimi nový
  `a_new_overlay_run_rewrites_no_base_mesh`;
- **zvuk:** 0 ms ticha při načítací obrazovce ve všech devíti bězích (sedm místních, dva proti
  hostingu); dřív 2,6 až 3,0 s;
- **`--boj`:** staré sestavení medián 121, nejnižší půlsekunda 63, 10 z 309 půlsekund pod 60 %
  mediánu (bod neprošel), práce na snímek 8,1 ms a v propadech 14,6 ms; sestavení s úpravou
  rozhraní 142, 83, 2 z 310, práce 6,9 a 11,9 ms;
- **`--boj --daleko`:** staré 109, 48, 13 z 309 a sedm staveb kolize terénu v nejhlubším
  propadu; nové 106, 66, 0 z 310, žádná stavba kolize a žádná znovu načtená dlaždice;
- **základní zkouška na novém sestavení:** místně 16 bodů z 16 (0 snímků nad 50 ms, medián 131,
  jedna půlsekunda pod 78); **proti hostingu po nahrání** 16 z 16 (odezva 42 ms, 0 snímků nad
  50 ms, medián 127, jedna půlsekunda pod 76, zásoba se nestahovala znovu, na serveru `tick mapy
  prumer 10 ms, max 12 ms` a `Konec hry: ukonceno vyvojarem, vln 9`); zkušební účet je uklizený;
- **těžká scéna** (`DEV;stress`, 896 věží a 280 nepřátel): staré 17,5 snímku za sekundu (medián
  55,6 ms), nové 19,7 (50,0 ms);
- na snímcích z boje (24 nepřátel v aréně) mají ukazatele života ikony, pruhy i čísla na místě.

**Nevyzkoušeno:**

- **skutečná hra v okně na monitoru.** Hlášených 34 snímků za sekundu (vlna 5, 18 nepřátel,
  otevřená okna Poškození a Statistiky) se ve zkoušce napodobit nepovedlo: skrytý Chrome kreslí
  bez omezení obnovovací frekvencí a zkouška má lehčí scénu. Jestli propady zmizely i tam, ukáže
  až hra (backlog 33);
- `--boj` na úplně posledním sestavení (měřeno na sestavení jen s úpravou rozhraní; úprava
  terénu se v tom scénáři neprojeví) a klient pro Windows sestavený z větve `web_client`;
- kolik paměti stojí širší pás terénu (až o řadu dlaždic víc na každé straně);
- víc hráčů, Edge a jiné grafické karty.

**Známé vlastnosti:**

- Scénář `--boj` postaví jen jednu jednotku: server staví na pole, kde hrdina stojí, a dalších
  pět pokusů skončí hláškou „pole už je obsazené“. Nesmrtelnost správce hry hrdinu před hrou
  neochrání úplně, kolem 8. vlny obvykle padne.
- Změna stálé části rozhraní pořád přepíše 850 až 1 550 sítí najednou, při boji zhruba jednou
  za sekundu.
- Hudba menu se ve zkoušce zadrhne na 290 až 510 ms těsně před načítací obrazovkou, kdy stránka
  ještě startuje (backlog 36).
- Zkušební profil prohlížeče přišel během dne o zásobu souborů a stáhl ji celou znovu (810 až
  840 MB); výměna klienta to nezpůsobila, příčina se nenašla (backlog 35).
- V nasazeném sestavení má řádek `glue music: the world's load drained …` uprostřed mezery
  navíc; ve zdrojovém kódu je to opravené a projeví se s dalším sestavením.

### Co udělat po stažení

Herní server se nepřekládá a SQL se nemění. Klient pro Windows (větev `hero-defense`) je beze
změny.

Klient v prohlížeči (větev `web_client`): `web/build.sh play web/dist-hraci` a pustit server
stránky znovu.

Na hostingu je nový klient nahraný a nic dalšího se tam pouštět nemusí. Obě starší kopie
klienta (changelog 36 a changelog 36 s opravou zvuku, každá 278 MB) jsou od 8. 12. 2026 19:13
smazané; návrat ke staršímu klientovi by znamenal sestavit ho znovu ze staršího commitu
a nahrát podle `tools/prostredi/linux/CTI_ME.md` (Nahrání nového klienta pro prohlížeč).

### Co ve hře zkoušet

- Načítací obrazovka po kliknutí na Hrát: hudba menu má hrát bez zadrhnutí a na konci se ztišit.
- Boj s vlnou, běhání kolem a rozhlížení: ukazatel v rohu nemá padat tak hluboko jako dřív.
  Kdyby padal, poznamenat si vlnu, počet postavených jednotek, velikost okna a jestli na
  počítači běží něco dalšího náročného na grafickou kartu.
- Ukazatele života nad jednotkami a nepřáteli: ikony, pruhy a čísla mají vypadat jako dřív.
- `node web/zkousky/hra.mjs` proti vlastnímu serveru má skončit `VYSLEDEK: PROSLA (16 bodu)`.

## 8. 12. 2026 (38) – František: výpadek hry na hostingu po automatické aktualizaci databáze, oprava služeb

### Co se změnilo

- **Hra na hostingu 8. 12. 2026 od 6:53 do 16:10 neběžela.** Stránka se otevřela, přihlášení ale
  skončilo hláškou „Herní server neodpovídá. Zkus to za chvíli.“ Automatická aktualizace systému
  (`unattended-upgrades`) v 6:53 aktualizovala MySQL a na 9 s ji zastavila. Služby `hd-auth`
  a `hd-world` měly databázi jako `Requires`, takže je systemd zastavil s ní a po jejím startu už
  nepustil. Počítač, databáze i stránka běžely dál, proto dohled poskytovatele nic nehlásil.
  V 16:10 je pustil ruční start.
- **Služby `hd-auth` a `hd-world` mají databázi jen jako `Wants`**
  (`tools/prostredi/linux/hd-auth.service`, `hd-world.service`). Zastavení databáze je už
  nezastaví: krátký výpadek servery přečkají a připojí se znovu, při delším se ukončí samy
  a služba je pustí znovu.
- **Návod pro hosting** (`tools/prostredi/linux/CTI_ME.md`): nová část Když se nejde přihlásit.
- **Backlog:** body 32 a 33 (zvuk při načítací obrazovce a propady snímků v prohlížeči, František
  8. 12.) a bod 34 (výpadek herních služeb nikdo nehlásí).

### Jak to funguje

- `Requires=mysql.service` říká systemd, že služba bez databáze běžet nemá: než databázi zastaví,
  zastaví služby, které ji vyžadují. Aktualizace balíčku pak pustila jen `mysql`. `Restart=`
  u služeb nepomohl, platí pro proces, který skončí sám, ne pro zastavení systémem. `Wants=`
  spolu s `After=` nechává pořadí při startu počítače (databáze první) a zastavení databáze se na
  služby nepřenáší.
- Herní i přihlašovací server ztracené spojení s databází obnovují samy při dalším dotazu. Když
  se to do půl minuty nepovede, ukončí se (`Failed to reconnect to the MySQL server, terminating
  the server to prevent data corruption!`) a služba je po 5 s pustí znovu (`Restart=always`
  u herního, `Restart=on-failure` u přihlašovacího serveru).

**Vyzkoušeno** (hosting 8. 12. 2026 odpoledne, nikdo nehrál; databáze zastavená a puštěná příkazy
`systemctl stop mysql` a `start`):

- jednotky nainstalované ručně a načtené (`systemctl daemon-reload`) bez restartu služeb;
  `systemctl show` u obou dává `Wants=mysql.service` a v `Requires` databáze není;
- **databáze 9 s zastavená** (jako ráno): obě služby zůstaly `active`, stejné procesy,
  0 restartů. Oba servery zapsaly `Lost the connection to the MySQL server!`, při dalším dotazu
  se připojily (příkazy na konzoli herního serveru odpověděly) a přihlášení přes stránku zkušebním
  účtem prošlo (`200 {"ok":true,…}`);
- **databáze 40 s zastavená:** herní server po 32 s skončil a služba ho za 6 s pustila znovu,
  2 s před startem databáze; svět naběhl. Přihlašovací server se ukončil hláškou výše a služba ho
  pustila 7 s po startu databáze. Porty 3724 a 8085 poslouchaly, přihlášení přes stránku prošlo,
  zkušební účet je uklizený (0 účtů, 0 hrdinů).

**Nevyzkoušeno:** výpadek databáze za rozehrané hry (při delším hru ukončení herního serveru
zruší), výpadek delší než minutu a skutečná aktualizace balíčku MySQL s novými jednotkami.

**Známá vlastnost:** automatické aktualizace systému běží dál, každý den mezi 6. a 7. hodinou
ráno, a databázi při její aktualizaci na pár sekund zastaví.

### Co udělat po stažení

Nic. Herní server se nepřekládá, SQL se nemění, klient je beze změny. Na hostingu jsou opravené
jednotky od 8. 12. 2026 nainstalované ručně; `hd aktualizovat` je instaluje z gitu
(`instalace.sh`), takže po něm zůstanou.

### Co ve hře zkoušet

Ve hře nic. Když se nejde přihlásit, postup je v `tools/prostredi/linux/CTI_ME.md`.

## 8. 12. 2026 (37) – František: changelog 36 nasazený na hosting, zkouška po nasazení, poznámka pro Adama

### Co se změnilo

- **Na hostingu běží changelog 36 celý.** `hd aktualizovat` proběhl 7. 12. 2026 ve 23:46, když
  nikdo nehrál: herní server `138fcbae0`, menu ze záznamu 35, nový seznam zásoby a příkaz
  `hd zkouska`. Dvě starší kopie klienta (`/srv/hd/web/dist-hraci.stare` a `.stare2`, každá
  278 MB) jsou smazané.
- **`web/zkouska.mjs` zapisuje, jak skončilo každé spojení klienta se serverem**, například
  `zkouska: websocket /ws/8085 zavren: kod 1006, neciste, spojeni spadlo`. Klient sám napíše jen
  `websocket closed`; z kódu je vidět, jestli spojení ukončil server, nebo spadlo po cestě.
- **Poznámka pro Adama** v `docs/NAVOD_PRO_ADAMA.md` (Hosting): co má v gitu k regresní zkoušce,
  proč se jeho agent nepřipojil na hosting a co k tomu na svém počítači potřebuje, stav hostingu.
- **Backlog:** nový bod 31 (odpojení za hry, u kterého není znát příčina).

### Jak to funguje

- Stránka pod zkouškou dostane ještě před načtením obal kolem `WebSocket`
  (`Page.addScriptToEvaluateOnNewDocument`), který při události `close` vypíše kód a to, jestli
  zavření volala stránka. Když spojení ukončí herní server, server stránky pošle zavírací rámec
  bez kódu a prohlížeč hlásí 1005, čistě; spojení, které spadne po cestě, hlásí 1006, nečistě.
  Protokol DevTools zavírací rámce nehlásí (vyzkoušeno), proto to měří stránka sama.
- Proč herní server hráče odpojil, se při běžné úrovni výpisu nezapisuje (zprávy `network.kick`
  jsou úrovně info, výpis bere jen chyby). Do restartu to zapne
  `hd prikaz server set loglevel 1 root 4`, zpět `hd prikaz server set loglevel 1 root 2`. První
  číslo je `1` pro logger; písmeno `l` z nápovědy příkazu server nevezme.

**Vyzkoušeno** (hosting z domácího připojení, skrytý Chrome, okno 1917×915):

- `hd aktualizovat`: verze `138fcbae0`, všechny čtyři služby `active`. Soubory klienta na
  hostingu mají stejné součty jako místní sestavení, `zasoba.txt` u stránky má 45 849 řádků.
  Profil prohlížeče, který zásobu už měl, si po přihlášení na pozadí dotáhl nové soubory (server
  stránky: `zasoba: 10331 z 10331 souboru, 290 MB za 29.3 s`).
- `hd zkouska stav | zaloz | uklid` nainstalovaný přes `hd aktualizovat`: třikrát celý cyklus,
  po každém `zkusebni ucet zkouska: 0, jeho hrdinu: 0`.
- Menu ze záznamu 35 na hostingu: zkouška v něm třikrát založila hrdinu; na snímku má pozadí přes
  celé okno 1917×915.
- Regresní zkouška po nasazení, tři běhy:
  - **první neprošel** (9 z 13 bodů). Ve 119. sekundě, 22 s po startu hry a 3 s po příkazu
    `DEV;build`, se klientovi zavřelo spojení s herním serverem (`net: world stream closed:
    websocket closed`) a vrátil se na přihlašovací obrazovku. Jednotka se předtím postavila. Hra
    na serveru zůstala rozehraná bez hráče; uklidil ji restart herního serveru (nikdo nebyl
    připojený). Příčina se nenašla: ve výpisu herního serveru, serveru stránky ani systému v tu
    chvíli nic není, žádná služba se nepouštěla znovu a nespadla;
  - **druhý** (po restartu herního serveru) **a třetí prošly** všemi 13 body: odezva 42 a 49 ms,
    1 a 0 snímků nad 50 ms, na serveru `tick mapy prumer 10 ms` a `Konec hry: ukonceno
    vyvojarem, vln 9`.
- Záznam o zavření spojení: malý místní server se třemi způsoby konce dal `kod 1000, ciste,
  zavrel ho server`, `kod 1006, neciste, spojeni spadlo` a `kod 1005, ciste, zavrela ho stranka`.
  Ve třetím běhu proti hostingu jsou v logu řádky pro `/ws/8085` a `/ws/3724` (obě spojení
  zavřela stránka při přechodu z přihlášení do světa) a zkouška s ním prošla.
- Podrobnější výpis herního serveru byl zapnutý ve třetím běhu (zapsal založení a přihlášení
  hrdiny) a po něm vrácený. V druhém běhu zapnutý nebyl, příkaz měl chybný zápis.

**Nevyzkoušeno:** jestli podrobnější výpis zapíše i důvod odpojení, a jak vypadá v logu zkoušky
odpojení herním serverem přes server stránky (kód 1005 plyne z kódu `ws.rs`, naostro ho zkouška
neviděla); od zapnutí obojího k žádnému odpojení nedošlo. Proč se první běh odpojil, se neví
(backlog 31).

**Známá vlastnost:** `hd zkouska zaloz` posílá heslo zkušebního účtu na konzoli herního serveru
a v historii jejího okna (`hd konzole`) zůstane, dokud ji nepřepíšou další řádky nebo restart.
Konzoli vidí jen `root` a účet se po zkoušce maže, heslo pak k ničemu není.

### Co udělat po stažení

Nic. Herní server se nepřekládá, SQL se nemění a klient je beze změny (mění se jen zkušební
nástroj `web/zkouska.mjs`). Na hostingu není potřeba nic pouštět.

### Co ve hře zkoušet

- Na hostingu menu ze záznamu 35 (přepočítá se při změně velikosti okna) a ukazatel vpravo dole.
- Kdyby hráče za hry vyhodilo na přihlašovací obrazovku, poznamenat si čas a co zrovna dělal:
  je to bod 31 v backlogu.

## 7. 12. 2026 (36) – František: záseky v prohlížeči, ukazatel snímků a odezvy, regresní zkouška

### Co se změnilo

- **Hra v prohlížeči se přestala zasekávat** na začátku vlny, při přesunu mezi hradem a arénou
  a při rychlém otočení. Herní server za to nemohl (vytížený nebyl); klient dělal uvnitř snímku
  věci, které trvají desítky až stovky milisekund. V měřené hře (devět vln, otáčení, dva přesuny,
  160 s) bylo dřív 8 snímků delších než 50 ms, nejdelší 167 ms; teď žádný.
- **Ukazatel snímků a odezvy** v pravém dolním rohu stránky, například `168 fps · 42 ms`: snímky
  za sekundu a odezva herního serveru. Po snímku delším než 100 ms k tomu na 6 s přibude
  `zásek 167 ms`. Je malý, poloprůhledný a kliknutí jím prochází; `?mereni=0` v adrese ho schová.
- **Seznam zásoby má celou složku `Character`.** Chyběly v něm modely šesti ras, které hra
  používá pro nepřátele, celý draenei a textury vzhledu hrdinů; klient je četl ze serveru po
  jednom, když se takový nepřítel nebo hrdina poprvé ukázal. Nový hráč tím stáhne 830 MB místo
  675 (před startem pořád 115 MB a 19 MB klient, na pozadí 695 MB místo 540) a zásoba mu
  v prohlížeči zabere 1,7 GB místo 1,4. Kdo už hrál, dotáhne na pozadí 154 MB.
- **Regresní zkouška klienta v prohlížeči.** `node web/zkousky/hra.mjs` (repozitář klienta, větev
  `web_client`) odehraje ve skrytém Chrome celou hru: přihlášení, lobby, rasa, karta kouzla,
  jednotka, devět vln, pohyb, přesun do arény a zpět, konec. Z logu vyhodnotí 13 bodů a řekne
  PROŠLA, nebo NEPROŠLA. Jde pustit proti vlastnímu serveru i proti hostingu, potřebuje jen
  Node.js a Chrome. Kroky, vyhodnocení a co je k ní potřeba popisuje `docs/WEB_ZKOUSKA.md`
  v repozitáři klienta; je psaný tak, aby podle něj zkoušku pustil i agent.
- **`hd zkouska stav | zaloz | uklid`** na hostingu: zkušební účet správce hry jen po dobu
  zkoušky. `zaloz` vypíše jen heslo (dá se rovnou přesměrovat do souboru) a odmítne, když někdo
  hraje; `uklid` smaže hrdiny účtu i účet.
- **Návod, jak na hosting pustit dalšího člověka a jeho agenta**
  (`tools/prostredi/linux/CTI_ME.md`, Přístup dalšího člověka): klíč SSH, tři věci, které musí
  platit, aby se uměl připojit i agent (cesta po síti, klíč použitelný bez psaní hesla, svolení
  ho použít), a pravidla, co se na serveru smí. `docs/NAVOD_PRO_ADAMA.md` na to odkazuje.
- **`web/zkouska.mjs`** umí nově `--zaseky` (najde snímky delší než 50 ms a řekne, ve kterých
  funkcích klienta byly), `--cekej` (počká na řádek v konzoli stránky a posune další kroky, takže
  scénář nezávisí na rychlosti stahování) a `--text-soubor` (napíše heslo ze souboru).
- **Backlog:** nové body 28 (zbylá synchronní čtení uvnitř snímku), 29 (varianty shaderů, které
  předehřátí nezná) a 30 (tlačítko Konec v menu nechá stránku v prohlížeči stát).

### Jak to funguje

Podrobně v `docs/WEB_KLIENT.md` klienta (Jak to funguje a Záseky ve hře). Ve zkratce:

- **Překlad shaderů mimo snímek.** Každá kombinace shaderu a nastavení kreslení se před prvním
  použitím překládá a Chrome ji překládal v pořadí ostatních příkazů grafiky: snímek, který ji
  poprvé použil, čekal 55 až 178 ms. Stránka teď volání `createRenderPipeline` obalí
  (`window.__benilla_pipeline` ve `web/index.html`): překlad pustí vedle přes
  `createRenderPipelineAsync` a klient si hotový výsledek vyzvedne později; do té doby věc
  nekreslí. Klientova půlka je záplata v `third_party/bevy_render` (`pipeline_cache.rs`, popis
  v `BENILLA.md` vedle). `?shadery=0` v adrese vrátí staré chování.
- **Čtení modelů a textur mimo snímek.** `MpqAssetReader` (`benilla-assets`) četl soubory ze
  zásoby synchronně, desítky milisekund na nový model. Teď si o soubor řekne stránce
  (`window.__benilla_zasoba_cti` ve `web/zasoba.js`) a čeká na něj, zatímco snímky běží dál.
  `?cteni=0` vrátí staré chování.
- **Seznam zásoby** skládá `tools/klient/zasoba_webu.js`. Vynechával textury postav a složky ras,
  ze kterých v seznamu nic nebylo, což bylo kruhové: rasa nepřítele, kterou zkušební hry
  nepotkaly, se do seznamu nedostala nikdy. Hrdina má navíc náhodnou rasu, pohlaví i vzhled.
- **Ukazatel** počítá snímky na stránce (`requestAnimationFrame`), takže ukazuje, co hráč vidí,
  i když klient stojí. Odezva je čas posledního pingu na herní server a zpět, který klient
  posílá jednou za 30 s (`ui_net.rs`, `window.__benilla_ping_ms`).
- **Regresní zkouška** ovládá hru stejnou cestou jako hráč s addonem: píše do chatu `/run …`,
  vývojářské příkazy `DEV;…` hru zrychlují (proto účet s právy správce hry). Výsledek čte z logu
  klienta: zprávy serveru (`Hra zacina!`, `Stavis za rasu`, souhrn vlny 9), stav zásoby, počty
  přeložených shaderů, ukazatel v rohu a měření záseků. Na menu a na vstup do světa čeká podle
  řádků klienta, ne podle hodin.
- **`hd zkouska`** je nová část příkazu `hd` (`tools/prostredi/linux/hd`); na hosting se dostane
  s `hd aktualizovat`. Do té doby jde pustit z gitu:
  `ssh root@<server> "bash -s -- zkouska stav" < tools/prostredi/linux/hd`.

**Vyzkoušeno** (7. 12. 2026, skrytý Chrome, okno 1917×915, hráčské sestavení, karta NVIDIA):

| Běh | Snímků nad 50 ms | Nejdelší |
|---|---|---|
| sestavení z changelogu 35 | 8 | 167 ms |
| nové sestavení, opravy vypnuté (`?shadery=0&cteni=0`), bez uložených shaderů | 7 | 178 ms |
| nové sestavení | 0 | – |
| nové sestavení, bez uložených shaderů (hráč hraje poprvé), dva běhy | 0 a 0 | – |
| nové sestavení na hostingu přes internet (odezva 44 až 75 ms), dva běhy | 0 a 0 | – |

- Svět je vidět v 17. sekundě od otevření stránky (staré sestavení 19).
- Ukazatel je vidět v menu i ve hře, místně i na hostingu (`121 fps · 75 ms`).
- Nový seznam zásoby místně: 10 409 souborů navíc staženo na pozadí (154 MB), ve hře žádné čtení
  mimo zásobu.
- Regresní zkouška místně s hotovým hrdinou (tři běhy) a proti hostingu se zkušebním účtem
  (`hd zkouska zaloz`, formulář, hrdina založený v menu, `hd zkouska uklid`): prošla všemi 13
  body. Místní běh se založením hrdiny v menu prošel 12 body; třináctý (záseky) ne, příčina je
  o tři odrážky níž. Heslo zkušebního účtu v logu není. Na serveru po zkoušce zůstalo
  `Konec hry: ukonceno vyvojarem, vln 9` a žádný zkušební účet ani hrdina.
- První pokus proti hostingu neprošel a zkoušku opravil: stránka se načítala o 10 s déle,
  kliknutí přišlo do nehotového menu a trefilo tlačítko Konec (z toho bod 30 v backlogu). Proto
  zkouška čeká na řádky klienta.
- Tři dlouhé snímky (89, 200 a 317 ms) při čtení zvuku ze zásoby nastaly přesně ve chvíli, kdy
  zkouška pořizovala snímek obrazovky: zdrželo je focení, ne hra. `--zaseky` takové snímky od té
  doby nepočítá. Ve hře se pak už žádný takový neobjevil, vyřazení je proto ověřené na umělé
  stránce, která se každých 400 ms na 90 ms zastaví: z 18 dlouhých snímků vyřadilo dva, které se
  potkaly s focením, a 16 započítalo.
- Když na počítači současně běžela hra, klesl průměr ze 119 na 74 až 89 snímků za sekundu a ve
  třech bězích přibylo dva až šest snímků dlouhých 50 až 61 ms (jeden běh tím neprošel limitem
  tří záseků). Čísla v tabulce jsou z běhů bez téhle zátěže.
- `cargo test -p benilla-web-host` (53 zkoušek), `cargo test -p benilla-formats --test web_names`
  (4), `cargo check -p benilla-app` pro Windows i pro prohlížeč.

**Nevyzkoušeno:** Edge, jiné grafické karty a hra více hráčů najednou. Příkaz `hd zkouska`
nainstalovaný přes `hd aktualizovat` (zkoušel se spuštěný z gitu přes SSH). Postup pro přístup
dalšího člověka na hosting je popsaný podle toho, jak funguje přístup stávající; přidání cizího
klíče se nezkoušelo. Jestli zvuk hraje, zkouška nepozná.

### Co udělat po stažení

Herní server se kvůli tomuhle záznamu nepřekládá a SQL se nemění. Klient pro Windows (větev
`hero-defense`) je beze změny.

Klient v prohlížeči (větev `web_client`): `web/build.sh play web/dist-hraci` a pustit server
stránky znovu (seznam zásoby čte při startu).

Na hostingu je nový klient nahraný od 7. 12. 2026 22:32, ukazatel a opravy záseků tam tedy už
jsou. `hd aktualizovat` (až nikdo nehraje) k tomu přidá nový seznam zásoby, menu ze záznamu 35
a příkaz `hd zkouska`; hráčům se pak na pozadí dotáhne 154 MB. Po něm pustit regresní zkoušku
proti hostingu (`docs/WEB_ZKOUSKA.md`). Na serveru zůstávají dvě starší kopie klienta
(`/srv/hd/web/dist-hraci.stare` a `.stare2`, každá 278 MB), dokud je někdo nesmaže.

### Co ve hře zkoušet

- V prohlížeči má být vpravo dole ukazatel `… fps · … ms` (odezva se objeví do půl minuty po
  vstupu do světa).
- Začátek vlny s novým druhem nepřátel, přesun do arény a zpět, rychlé otočení: hra se nemá
  zaseknout. Kdyby ano, ukazatel na 6 s napíše `zásek N ms`; stojí za to si poznamenat, při čem.
- `node web/zkousky/hra.mjs` proti vlastnímu serveru má skončit `VYSLEDEK: PROSLA (13 bodu)`.

## 7. 12. 2026 (35) – František: načítací obrazovka a menu se přizpůsobí velikosti okna

### Co se změnilo

- **Načítací obrazovka se už neořezává** (klient v prohlížeči). Obrázek dosud vyplnil okno na
  šířku a co přesáhlo, zmizelo: v okně prohlížeče, které je širší než 16:9, byla useknutá hlava
  rytíře a ukazatel průběhu vyjížděl dolů z okna (na ultraširokém monitoru nebyl vidět vůbec).
  Teď jsou postavy, jmenovky a ukazatel vidět v každém okně; místo, které kolem obrázku zbude,
  vyplní jeho rozmazaná ztmavená kopie.
- **Menu se přepočítá, když se změní velikost okna** (oba klienti). Dosud si šířku spočítalo
  jednou při spuštění: po roztažení okna, přepnutí na celou obrazovku nebo zúžení zůstalo
  roztažené nebo zúžené a panely se mohly překrýt.
- **Pozadí menu je přes celé okno.** V okně širším než 16:9 byly vedle menu černé pruhy; teď je
  přes ně obrázek menu. Panely zůstávají ve střední části jako dřív.

### Jak to funguje

- **Načítací obrazovka** (`crates/benilla-app/src/hero_defense/loading.rs`, repozitář klienta,
  větev `web_client`): funkce `place` zvolí měřítko tak, aby se do okna vešla celá výška obrázku
  a na šířku část od cípu pláště rytíře po pravého lva ukazatele (`SAFE_X`). Okno v poměru 4:3 až
  16:9 tedy obrázek vyplní celé a oříznou se jen kraje krajiny, v širším nebo vyšším okně se
  obrázek zmenší. Pozadí je zmenšenina obrázku (192 px na šířku) rozmazaná při startu klienta
  a roztažená přes okno. Ukazatel průběhu se počítá ze stejného měřítka, takže sedí na
  namalovaném místě.
- **Menu** (`glue/HeroDefenseGlue/HdCommon.lua`): původní menu WoW nastavuje pruhy po stranách jen
  jednou (`GlueParent_OnLoad`). Nový hlídač porovnává velikost obrazovky každý snímek a při změně
  pruhy nastaví znovu. `HDG.SideBar()` vrací šířku jednoho pruhu; pozadí výběru hrdiny
  (`HdSelect.lua`) se o ni na obě strany roztáhne.
- Přihlašovací obrazovka a tvorba hrdiny zůstávají v poměru nejvýš 16:9 s černými pruhy
  (přihlašovací obrázek má namalované logo a pole, která by se v širokém okně ořízla).
- Zkouška `web/zkouska.mjs` umí nově `--velikost 2560x1080@20`: změní velikost okna za běhu.

### Co přibylo v dokumentaci

Záznam uzavírá první den provozu na hostingu, proto je v něm i to, co se ten den zjistilo
a v návodech chybělo:

- **`tools/prostredi/linux/CTI_ME.md`**: jak nahrát nového klienta pro prohlížeč na hosting bez
  restartu a jak se vrátit ke starému; co si hráč v prohlížeči stahuje znovu a kdy; postup „Když
  se hra zadrhává“ (co změřit na serveru, na síti a v prohlížeči a jaké hodnoty jsou v pořádku).
- **`tools/klient/CTI_ME.md`**: co hráči stahují znovu po novém zmenšení klienta, s rozpisem
  zásoby po archivech.
- **`docs/WEB_KLIENT.md`** (repozitář klienta): volba `--velikost`, nahrání klienta na hosting,
  zásoba patří k prohlížeči a ne k účtu, chování při změně velikosti okna.
- **`docs/BACKLOG.md`**: nové body 23 až 27 (účet bez hrdiny vidí v menu původní scénu, načítací
  obrazovka v klientovi pro Windows, návrat ke staršímu klientovi v prohlížeči, značka zásoby po
  souborech, zátěž serveru v klidu).
- Záznamy 33 a 34: doplněno, co se ověřilo až po jejich odeslání (`hd aktualizovat` na hostingu,
  první skutečná hra bez zadrhávání).

**Vyzkoušeno** (7. 12. 2026, skrytý Chrome proti místnímu serveru):

- Načítací obrazovka v oknech 1917×915 (okno prohlížeče na monitoru 1920×1080), 2560×1080,
  1024×768 a 900×1000: hlava rytíře, jmenovky i celý ukazatel jsou vidět, výplň ukazatele sedí.
  Před úpravou byla ve dvou širokých oknech hlava useknutá a ukazatel mimo okno.
- Změna velikosti okna během načítání (1280×720, 2200×900, 800×900): obrázek se přizpůsobí hned.
- Menu po změnách velikosti 1917×915 → 1024×768 → 2560×1080 → 900×1000: panely vedle sebe bez
  překrytí, pozadí přes celé okno. Před úpravou se v posledním okně panely překryly.
- `cargo test -p benilla-app --lib hero_defense::loading`: 4 zkoušky rozložení.
- Klient pro Windows (skryté vývojové sestavení): menu se načte bez chyb Lua, přihlašovací
  obrazovka vypadá jako dřív.
- Na hostingu (dočasný účet, okno 1917×915): nový klient nahraný vedle běžící stránky bez
  restartu serveru stránky, prohlížeč si ho stáhl sám, načítací obrazovka je celá a hrdina vstoupil
  do lobby. Menu se na hosting dostane až s tímto záznamem (`hd aktualizovat`).
- Zmenšení klienta dvakrát po sobě se stejným `pouziva_hra.json`: všech 15 archivů vyšlo bajt po
  bajtu stejných, takže hráči po novém zmenšení stahují jen archivy, kde se výběr změnil.

**Nevyzkoušeno:** výběr hrdiny v klientovi pro Windows v okně širším než 16:9, obrazovka s jiným
měřítkem než 100 % (zvětšení ve Windows nebo v prohlížeči) a návrat ke staršímu klientovi na
hostingu.

### Co udělat po stažení

Server se nepřekládá, SQL se nemění. Menu je ve složce `glue` modulu a klient pro Windows si ho
čte při každém spuštění, takže stačí stáhnout. Načítací obrazovka je v programu klienta
v prohlížeči: `web/build.sh play web/dist-hraci` a pustit server stránky znovu. Klient pro Windows
(větev `hero-defense`) má načítací obrazovku beze změny.

Na hostingu `hd aktualizovat` (menu). Nový klient s načítací obrazovkou je tam nahraný od
7. 12. 2026; postup je v `tools/prostredi/linux/CTI_ME.md` (Nahrání nového klienta pro prohlížeč).

### Co ve hře zkoušet

- V prohlížeči vstoupit do hry: na načítací obrazovce má být vidět celý rytíř i ukazatel průběhu.
- V menu roztáhnout nebo zúžit okno, případně F11: panely se mají srovnat a pozadí má být přes
  celé okno.

## 7. 12. 2026 (34) – František: klient v prohlížeči se za hry nezadrhává

### Co se změnilo

- **První hra v prohlížeči se zadrhávala.** Klient si soubory hry stahuje předem podle seznamu
  (zásoba). Co v seznamu nebylo, četl za hry po jednom, a než soubor přišel, hra stála. Seznam
  vznikl z několika zkušebních her, takže při první skutečné hře na hostingu chybělo skoro
  všechno nové: 464 souborů za sedm minut (zvuky a modely nepřátel každé další vlny, okolí arény,
  efekty). Server ani síť za to nemohly (krok světa průměrně 1 ms, odezva sítě 40 ms beze ztrát).
- **Seznam zásoby teď obsahuje skoro celý zmenšený klient.** Na pozadí se místo 1 571 souborů
  stahuje 31 535. Hra začne stejně rychle jako dřív, zbytek dojde za hry.
- **Nový nástroj `tools/klient/zasoba_webu.js`**: seznam (`web/zasoba.txt` v repozitáři klienta)
  doplní ze zmenšeného klienta, takže už nezávisí na tom, co kdo odehrál.
- **`hd aktualizovat` kopíruje seznam zásoby ke stránce.** Změna seznamu se tak na hosting dostane
  gitem, bez nahrávání z Windows.
- **Větší stahování.** Nový hráč stáhne 675 MB místo 190 (115 MB před startem jako dřív, 19 MB
  klient, 540 MB na pozadí) a zásoba mu v prohlížeči zabere 1,4 GB místo 0,6.

### Jak to funguje

- **Co do seznamu jde.** Zmenšený klient obsahuje jen to, co hra používá, proto jde do zásoby
  celý kromě toho, co hra skoro jistě nečte: textury postav a rasy, které hra nepoužívá, hlasy
  ras hráčů, menu, mapy světa, shadery, tabulky DBC a `.wdt` a `.wdl` jiných map. Ze zvuků kouzel
  jen ty, které patří kouzlům hry (`pouziva_hra.json`; cesta Spell, SpellVisual, SpellVisualKit,
  SoundEntries). Dosavadní položky zůstávají, kde byly; nové jdou na pozadí.
- **Co chybí, doplní se samo.** Soubor, o který si klient přece řekne jednotlivě, si server
  stránky zapíše (`hd-web-nauceno.txt` ve složce stavu) a dalším hráčům ho pošle předem. Do
  seznamu ho přenese `zasoba_webu.js --nauceno <soubor>`.
- **Jak poznat, že se hra zadrhává kvůli tomuhle:** `hd-web-nauceno.txt` za hry roste (na hostingu
  `/srv/hd/web_stav`). Stav zásoby ve stránce: `window.__benilla_zasoba_stav` (`mimo` = kolikrát
  klient četl soubor mimo zásobu).
- Podrobnosti: `tools/klient/CTI_ME.md` (část Seznam zásoby pro klienta v prohlížeči)
  a `docs/WEB_KLIENT.md` v repozitáři klienta.

**Vyzkoušeno** (7. 12. 2026):

- Místní server stránky se seznamem: 35 331 položek, odpověď se seznamem za 0,15 s. Prohlížeč
  s čistým profilem uložil všech 35 331 souborů (1 177 MB) bez chyby.
- Hosting, skrytý Chrome z domácího počítače přes internet, čistý profil jako nový hráč: menu za
  23 s od otevření stránky, 262 MB před startem za 8 s, na pozadí 915 MB (po síti 539 MB) za
  117 s; mezitím nový hrdina a vstup do světa.
- Hosting, hra se všemi 30 vlnami po 7 s včetně bossů: klient četl mimo zásobu jediný soubor
  (textura vlasů hrdiny). Při první hře před úpravou jich bylo za deset vln přes 500. 117 až 159 snímků
  za sekundu, nejdelší snímek 222 ms.
- Hosting, `DEV;stress` v lobby (8 arén, jednotky všech 36 linií): mimo zásobu žádný soubor,
  32 snímků za sekundu, nejdelší snímek 117 ms.
- Rozbor zvuků kouzel našel 33 z 37 zvuků, které hra do té doby prokazatelně četla; zbylé čtyři
  jsou v seznamu z učení serveru.

**Nevyzkoušeno:** nový hráč na pomalé lince (stahování na pozadí je pětkrát větší než dřív), dlouhá
hra s vylepšenými jednotkami, předměty a kouzly všech class (jejich soubory v seznamu jsou podle
rozboru dat, ne z odehrané hry).

Doplněno po pushi: `hd aktualizovat` seznam ke stránce zkopíroval (zkoušeno s úmyslně podvrženým
starým seznamem). První skutečná hra po nasazení, jeden hráč v prohlížeči, 15 vln za 16 minut,
se podle hráče nezadrhávala. Prohlížeč, který už měl starou zásobu, si stáhl jen nové soubory na
pozadí (29 414 souborů, 794 MB před zabalením, za minutu).

### Co udělat po stažení

Server ani klient se nepřekládá, SQL se nemění. Kdo pouští server stránky doma: seznam ke stránce
dostane `web/build.sh`, nebo stačí zkopírovat `web/zasoba.txt` do `web/dist-hraci` (a `web/dist`)
a pustit server stránky znovu. Prohlížeč pak při prvním spuštění stáhne na pozadí 540 MB.

Na hostingu `hd aktualizovat`.

Po příští změně hry s novým vzhledem: `Zmensit klienta.bat` a potom ve složce modulu
`node tools/klient/zasoba_webu.js`; změněný `web/zasoba.txt` commitnout do repozitáře klienta.

### Co ve hře zkoušet

- První hra v prohlížeči (nebo po `?zasoba=smaz` v adrese): hra se nemá zadrhávat, když přijde
  nová vlna nebo se postaví nová jednotka. První dvě minuty se ještě stahuje na pozadí.

## 7. 12. 2026 (33) – František: server na Linuxu (hosting) a první přihlášení nového účtu

### Co se změnilo

- **Hero Defense běží na pronajatém počítači s Linuxem.** Herní server, přihlašovací server
  a stránka s klientem v prohlížeči jedou na VPS s Ubuntu 24.04 LTS (2 jádra, 8 GB paměti).
  Zdrojáky serveru, modulu ani serveru stránky se kvůli Linuxu měnit nemusely.
- **Nová složka `tools/prostredi/linux`** s tím, co na Linuxu nahrazuje spouštěče `.bat`:
  - `hd`: příkaz, kterým se server ovládá (`hd stav`, `spustit`, `zastavit`, `restart`,
    `aktualizovat`, `konzole`, `prikaz`, `ucet`, `povolit`, `zakazat`, `zaloha`, `log`).
  - Služby `hd-auth`, `hd-world` a `hd-web`: po startu počítače se pustí samy a herní server
    se po pádu pustí znovu.
  - `instalace.sh` (příkaz, služby, výchozí nastavení, konfigurace serveru, denní záloha účtů
    a postav), `certifikat.sh <doména>` (certifikát Let's Encrypt a stránka na portu 443),
    `web_start.sh`, `nastaveni.vzor` a návod `CTI_ME.md`.
- **Nový účet se dostane rovnou do menu.** Účet bez hrdiny dřív po přihlášení skončil na
  původní anglické obrazovce „Choosing a Realm“ a musel se jí proklikat. Teď se realm vybere sám.
- Kapitola „Na hostingu“ v `docs/WEB_KLIENT.md` (repozitář klienta, větev `web_client`) popisuje
  Linux a změřenou zátěž.

### Jak to funguje

- **Rozložení.** Všechno je v `/srv/hd` a běží pod uživatelem `hd`: zdrojáky obou repozitářů,
  přeložený server, mapy, data hry pro prohlížeč (zmenšený klient) a sestavená stránka. Herní
  server běží v `tmux`, aby měl konzoli (`hd konzole`, `hd prikaz <řádek>`).
- **Síť.** Z internetu je otevřené jen SSH (jen klíčem) a port stránky, a ten jen adresám
  přidaným přes `hd povolit` (zapíše je serveru stránky i do firewallu). Herní a přihlašovací
  server po instalaci poslouchají jen uvnitř počítače; hráči v prohlížeči k nim jdou přes
  server stránky. Pro hráče s klientem pro Windows se porty 3724 a 8085 otevírají zvlášť (pět
  příkazů v `CTI_ME.md`, část Hráči s klientem pro Windows); na našem hostingu otevřené jsou.
  Databáze je systémová MySQL 8.0 a ven se neotvírá.
- **Aktualizace.** `hd aktualizovat` stáhne oba repozitáře, přeloží herní server a server
  stránky a teprve pak servery na chvíli zastaví. Stránka (`web/dist-hraci`) a data hry se
  sestavují na Windows a na server se nahrávají hotové.
- **Výběr realmu.** Původní klient pošle účet bez hrdiny, který v dané relaci realm nevybral,
  na průvodce (`SetGlueScreen("realmwizard")`). `HdSelect.lua` to volání zachytí a zavolá
  `SetPreferredInfo(1)`, tedy totéž, co v průvodci dělá tlačítko Suggest Realm; obrazovka výběru
  postavy se pak připojí sama. Účtů s hrdinou se to netýká.
- **Adresa serveru, doména, hesla ani klíče v gitu nejsou** a nepatří tam.

**Vyzkoušeno** (7. 12. 2026, VPS se 2 jádry AMD EPYC a 8 GB paměti, skrytý Chrome z domácího
počítače přes internet, hráčské sestavení klienta, zmenšená data hry):

- Překlad: herní server s modulem 14,5 minuty (clang 18, bez chyb), server stránky 2 minuty.
  První start si naplnil prázdné databáze sám (95 s).
- Stránka z internetu odpovídá s platným certifikátem; bez přihlášení server nevydá klienta ani
  data hry (401). Port databáze je zvenku zavřený; porty herního serveru taky, dokud se
  neotevřou pro klienta na Windows.
- Celá cesta nového hráče: přihlášení novým účtem, menu bez průvodce realmem, nový hrdina, vstup
  do světa (načtení 14 s), lobby, start, stavba jednotek, vlny 15 a 25, konec hry s tabulkou.
  Bez výjimek v klientovi, bez chyb ve výpisu serveru. První návštěva stáhla 188 MB.
- Zátěž herního serveru z jednoho jádra: nikdo nehraje 50–60 %, hra jednoho hráče 50–65 %,
  `DEV;stress` (8 arén, 896 věží, 280 nepřátel) 70–78 %; tick mapy průměr 10 ms, nejvíc 23 ms
  (jednou 47 ms při rozjezdu). Ostatní procesy do 3 %. Paměť 3,2 GB z 8.
- Opakované spuštění `instalace.sh` a `certifikat.sh` nic nerozbije; zkouška obnovy certifikátu
  nanečisto prošla.

- Klient pro Windows přes internet (po otevření portů 3724 a 8085; skryté vývojové sestavení
  klienta z changelogu 25): přihlášení, realm na veřejné adrese serveru, vstup do světa
  a rozhraní hry v lobby. Nový účet bez hrdiny skončil rovnou v menu Hero Defense, bez
  průvodce realmem. Klient v prohlížeči se po otevření portů připojil stejně jako předtím.

**Nevyzkoušeno:** osm skutečně připojených hráčů a celá hra klientem pro Windows proti hostingu
(jen připojení, menu a lobby).

Doplněno po pushi: `hd aktualizovat` na hostingu stáhl oba repozitáře, přeložil a pustil servery
znovu (beze změny C++ 18 s); nastavení v `server/etc` a `/srv/hd/nastaveni` nechal být.

### Co udělat po stažení

Na Windows nic: server ani klient se nepřekládá a SQL se nemění. Menu (`glue`) si klient čte ze
složky modulu; hráči s balíčkem dostanou opravu výběru realmu až s novým balíčkem.

Na Linuxu podle `tools/prostredi/linux/CTI_ME.md`; po změnách hry stačí `hd aktualizovat`.

Kdo chce hrát klientem pro Windows na hostingu, nastaví si jeho adresu: `WOW_HOST` v
`nastaveni.bat`, v balíčku `adresa_serveru.txt`. Adresu řekne František, do gitu nepatří.

### Co ve hře zkoušet

- Nový účet bez hrdiny se po přihlášení dostane rovnou do menu Hero Defense (i v klientovi pro
  Windows).

## 7. 12. 2026 (32) – Adam: Fel Reaver už nebije hrdinu z dálky

### Co se změnilo

- **Dosah rány Fel Reavera** (boss vlny 20) je 9 yd od jeho středu. Dřív zasáhl hrdinu až 14,6 yd od
  středu, tedy asi 10 yd od rukou modelu (Adam, 3. a 6. 12., backlog 78).

### Jak to funguje

- **Příčina.** Boss bije cíl do 7 yd (`HD_BOSS_REACH`), jenže vzdálenost se měřila mezi okraji: jádro
  od ní odečítá combat reach obou. Ten je u Fel Reavera 6,1 yd (vzhled 18671: 20 yd × měřítko 0,303)
  a u hrdiny 1,5 yd, dohromady 7 + 6,1 + 1,5 = 14,6 yd od středu. Ruce modelu přitom sahají asi
  4,7 yd od středu.
- **Oprava.** Boss s řádkem v nové tabulce `hd_boss` má dosah měřený od svého středu ke středu cíle
  (`hd_enemyAI::m_centerReach`, `FightDist`). Fel Reaver tam má 9 yd: stejně daleko, odkud na něj
  dosáhne hrdina zblízka (6,1 + 1,5 + 1,3 yd).
- **Ladění.** Tabulka se čte při každém bossovi (`HdLoadBossReach`), změna čísla platí od příštího
  bosse bez restartu serveru.
- **Ostatní bossové** řádek nemají a bijí po staru: Sindragosa do 13,9 yd od středu. Velký kodo má tři
  náhodné vzhledy a jen jeden z nich má v `creature_model_info` combat reach, takže bije do 19,4 yd,
  nebo do 12,3 yd. Zůstává to v backlogu jako bod 78; stačí jim doplnit řádek do `hd_boss`.
- Dosahy schopností bosse (salva, plamen, miny) se měří v jejich obrazcích od středu a oprava se
  jich netýká.
- **Data:** `data/sql/db-world/hd_28_boss_wotlk_32.sql` (jde spustit opakovaně).

### Co udělat po stažení

Přeložit a nainstalovat server; databázi si upraví při startu sám. Klient ani addon se nemění.

Změněné zdrojáky prošly kontrolou překladačem (clang, jen syntaxe) a SQL prošlo dvakrát po sobě na
zkušební databázi. **Ve hře neověřeno.**

### Co ve hře zkoušet

- Fel Reaver zasáhne hrdinu jen zblízka (do 9 yd od středu, asi 4 yd od rukou) a dál už ne.
- Jestli 9 yd sedí; jinak změnit `reach` v tabulce `hd_boss`.
- Boss za hrdinou dál chodí a bije ho, když ho dojde.

## 6. 12. 2026 (31) – Adam: Černý trh se sloty nabídky

### Co se změnilo

- **Jeden kus na začátku.** Obchodník nabízí každou vlnu tolik náhodných kusů, kolik má hráč slotů
  nabídky. Na začátku hry je to jeden (dřív vždy tři).
- **Zakoupit další slot.** Poslední položka v okně obchodu se jmenuje „Zakoupit dalsi slot“ a má ikonu
  plus. Koupě přidá slot do konce hry: kus navíc přibude hned do aktuální nabídky a každou další vlnu
  je kusů o jeden víc.
- **Cena.** První slot stojí 30g a každý další o 30g víc (30, 60, 90 …).
- Žeton přehození karet se dál nabízí navíc ke slotům (šance 25 %). Tlačítko Nová nabídka (30g) losuje
  tolik kusů, kolik má hráč slotů.

Co jsem zvolil sám, protože to zadání neříkalo:

- Strop je 8 slotů (7 koupí, dohromady 840g), aby se nabídka i s žetonem a s položkou slotu vešla na
  jednu stránku okna obchodu. Na stropu položka ze seznamu zmizí.
- Štěstí cenu slotu nesnižuje a cena neroste s vlnou.
- Sloty jsou na hráče a na hru; nová hra začíná zase od jednoho.

### Jak to funguje

- **Čísla** jsou v `src/hd_items.h`: `HD_MARKET_SLOTS_START` 1, `HD_MARKET_SLOTS_MAX` 8,
  `HD_MARKET_SLOT_GOLD` 30 (první cena i krok). `HD_MARKET_OFFERS` zaniklo.
- **Počet slotů** je u hráče (`HdPlayerSlot::marketSlots`, nuluje se při startu hry), `HdGame::MarketSlots`
  a `MarketSlotPrice` z něj počítají kusy a cenu dalšího slotu.
- **Losování:** `HdItems::RollMarket` dostává počet kusů. Jeden kus do hotové nabídky přidá
  `HdItems::AddMarketOffer` (jiná šablona než všechny v ní, vkládá se před žeton).
- **Položka slotu** je předmět 90203 (`ITEM_HD_MARKET_SLOT`). `HdGame::MarketList` ji posílá jako poslední
  řádek s cenou podle počtu koupených slotů a bez omezení počtu. `HdGame::MarketBuy` ji pozná podle
  čísla a zavolá `BuyMarketSlot`: strhne goldy, přidá slot a kus a pošle seznam znovu. Do batohu nejde.
- **Ikona:** vzhled předmětu 35272 má jen ikonu `Spell_ChargePositive` (symbol plus) a žádný model.
  Ikony rozhraní má zmenšený klient všechny, takže se nemění (`pouziva_hra.json` má jen nový předmět
  a vzhled).
- **Log:** `HeroDefense.log` má řádek „Cerny trh: Adam koupil slot nabidky za 30g, ma 2“.
- **Data:** `data/sql/db-world/hd_27_trh_wotlk_31.sql` (jde spustit opakovaně).

### Co udělat po stažení

Přeložit a nainstalovat server; databázi si upraví při startu sám. Klient ani addon se nemění.

Změněné zdrojáky prošly kontrolou překladačem (clang, jen syntaxe), SQL prošlo dvakrát po sobě na
zkušební databázi a ikona je i ve zmenšeném klientu. **Ve hře neověřeno.**

### Co ve hře zkoušet

- Na začátku hry má obchodník jeden kus a pod ním „Zakoupit dalsi slot“ za 30g s ikonou plus a popiskem.
- Koupě slotu: goldy se strhnou, v okně hned přibude druhý kus a cena dalšího slotu je 60g.
  Bez goldů koupě neprojde.
- Další vlnu má nabídka tolik kusů, kolik je slotů; totéž po tlačítku Nová nabídka.
- Koupený kus z nabídky zmizí a položka slotu zůstává poslední.
- Jestli sedí cena a strop 8 slotů.

## 6. 12. 2026 (30) – Adam: méně dropu z běžných nepřátel, elita na zavolání

### Co se změnilo

- **Drop z běžných nepřátel je poloviční.** Šance na kus výbavy (nebo žeton přehození karet) z běžného
  nepřítele je 50 % dosavadní. Minibossové ve vlnách (vlny 14, 18, 24, 28 a kolos vlny 29, i jejich
  menší kusy po rozpadu) mají šanci jako dřív. Bez štěstí to dřív vycházelo asi na 2 kusy do vlny 10,
  7,5 do vlny 20 a 17 za celou hru na hráče, teď asi na 1, 4,5 a 10,5.
- **Elita na zavolání.** V aréně každého hráče stojí vedle Černého trhu nové NPC **Vyvolavac elit**.
  Od vlny 11, tedy po prvním bossovi, si u něj hráč ve stavební fázi zavolá do příští vlny elitu:
  jeden náhodný nepřítel jeho arény (hlavní i ze skupiny, tedy i miniboss vlny) pak má 2x životy
  a 2x poškození, včetně výbuchu minibosse a střely střelce. Za zabití dá 2x goldy a 2x XP a v aréně
  z něj vždy padne kus výbavy s o něco lepší raritou (65 / 28 / 6 / 1 % místo 80 / 17 / 2,5 / 0,5 %).
- **Oznámení a zvuk.** Všichni hráči dostanou oranžovou hlášku „Adam si do pristi vlny zavolal
  elitniho nepritele!“ (i do chatu) a zazní roh Pohromy. Na začátku vlny se hráč v chatu dozví, který
  nepřítel je elitní.
- **Označení.** Elita je o 30 % větší než ostatní a její ukazatel života je větší, ve zlatém rámečku
  a vždy s čísly životů.

Co jsem zvolil sám, protože to zadání neříkalo:

- Zavolání nic nestojí, jde jednou na vlnu a nejde vzít zpět (ostatní už dostali oznámení).
- K bossovi elitu zavolat nejde; rozhovor to řekne předem.
- Elita, která z arény uteče k hradu, kus výbavy nedá, stejně jako z žádného uprchlíka nic nepadá.
  Goldy za ni dostane hráč arény podle dosavadních pravidel.
- Z elity padá vždy kus výbavy, nikdy žeton přehození karet.
- Když se elita po smrti rozpadá (vlny 18, 23, 24, 29), menší kusy jsou také silnější, dávají
  dvojnásobek a mají zlatý rámeček; jistý kus výbavy ale dá jen původní elita.
- Poškození hradu při průniku elita nemá větší.
- NPC vypadá jako eredar (vzhled štítonoše vlny 15), jméno „Vyvolavac elit“.

**K balanci:** v prvních vlnách by 2x silnější zajíc nebo kobold byl skoro bez rizika a jistý kus
výbavy zadarmo, proto jde elita zavolat až od vlny 11 (Adam, 6. 12.). Kdo ji pak volá každou vlnu,
má až 18 jistých kusů za hru (vlny 11 až 19 a 21 až 29) proti asi 10 z běžného dropu. Kdyby to bylo
moc, jde zvednout násobky nebo posunout první vlnu (nastavení níže), případně přidat cenu.

### Jak to funguje

- **Názvy v kódu.** Elita na zavolání je v kódu a v nastavení „champion“ (`HD_TRAIT_CHAMPION`,
  `hd_game_champion.cpp`), protože „elite“ (`HD_TRAIT_ELITE`, `HD_ELITE_*`) už znamená minibosse vlny.
  Ve hře se jí říká elita.
- **Nastavení** v `hd_config` (načítá se při startu hry, mění se bez překladu): `loot_normal_pct` 50,
  `champion_health_pct` 200, `champion_damage_pct` 200, `champion_reward_pct` 200 a
  `champion_from_wave` 11 (první vlna, do které jde elitu zavolat).
- **Drop** (`HdGame::RollLoot`): šance je dál XP za zabití / `loot_xp` x štěstí; nepřítel bez
  vlastnosti `elite` ji má násobenou `loot_normal_pct`. Elita na zavolání hod přeskočí. Raritu jejího
  kusu určují váhy `HD_CHAMPION_RARITY_WEIGHTS` (`HdItems::Pick` bere místo `bool boss` zdroj
  `HdDropSource`).
- **Zavolání** (`HdGame::CanCallChampion`, `CallChampion`): jen hráč arény, jen ve stavební fázi mimo
  pauzu, jen do běžné vlny a nejdřív do vlny `champion_from_wave`. Hráči se zavolanou elitou jsou
  v `m_championCalls` do začátku vlny.
- **Výběr** (`PickChampions` ve `StartWaveAt`): pro každého takového hráče náhodné pořadí v seznamu
  nepřátel vlny. `SpawnSpecFor` pak tomu jednomu nepříteli v jeho aréně upraví životy, ránu, odměnu
  a velikost; ostatní arény dostanou vlnu beze změny.
- **Rozhovor** (`hd_gossip.cpp`, skript `hd_champion_caller`): řádek s pravidly a čísly z nastavení
  a volba „Zavolat elitu do vlny N (jméno vlny)“, nebo důvod, proč to teď nejde.
- **NPC** 90010 vzniká a mizí s Černým trhem (`HdGame::SpawnMerchants`). Stojí 99 yd od hradu a 25 yd
  od osy (`HD_CHAMPION_CALLER_*`), 5 yd od obchodníka. Místo je schválně ještě v dosahu výklenku trhu:
  síť terénu klienta je tam rovná do 2 yd ve všech arénách, o yard dál už by NPC stálo ve svahu skály.
  Hlídá to nový test klienta `champion_caller_spot_is_flat_on_the_terrain_mesh`
  (`benilla-assets`, `hd_mesh_check.rs`).
- **Klient** (`hero_defense/bars.rs`): řádek `ER` má za znakem role volitelné `E` (`ER;guid,SE`),
  klient takové jednotce kreslí zlatý rámeček. Starší klient druhý znak ignoruje.
- **Addon:** druh hlášky `L` (oranžová, 7 s) a zvuk `Elite` (`Sound\Events\scourge_horn.wav`, cesta
  už v addonu byla).
- **Log:** `HeroDefense.log` má řádky „Elita: Adam si zavolal elitu do vlny 5“ a „Elita: Adam ma ve
  vlne 5 elitniho nepritele Quilboar“.
- **Data:** `data/sql/db-world/hd_26_elita_wotlk_30.sql` (jde spustit opakovaně). Vzhled NPC hra už
  používá, zmenšený klient se nemění (`pouziva_hra.json` má jen novou šablonu 90010).

### Co udělat po stažení

1. Přeložit a nainstalovat server. Databázi si server upraví při startu sám
   (`hd_26_elita_wotlk_30.sql`).
2. Přeložit klienta (`benilla-wotlk`, zlatý rámeček) a zkopírovat addon; obojí dělá
   `Aktualizovat WotLK.bat`.

Změněné zdrojáky prošly kontrolou překladačem (clang, jen syntaxe; klient `cargo check`), SQL prošlo
dvakrát po sobě na zkušební databázi a nový test místa NPC na síti terénu klienta prošel. Zvuk rohu
je i ve zmenšeném klientu. **Ve hře neověřeno.**

### Co ve hře zkoušet

- Vyvolavac elit stojí vedle Černého trhu na rovné zemi ve všech arénách, jde na něj kliknout a nestojí
  ve zboží obchodníka ani ve skále.
- Před vlnou 11 rozhovor řekne, že elitu jde zavolat až do vlny 11 a pozdějších; první zavolání jde
  ve stavební fázi po bossovi z vlny 10.
- Zavolání ve stavební fázi: hláška a zvuk u všech hráčů; druhé zavolání na stejnou vlnu nejde;
  během vlny, v pauze, před bossem a u cizího NPC rozhovor řekne proč.
- Ve vlně je právě jeden nepřítel větší a se zlatým rámečkem, jen v aréně toho, kdo volal. Má
  dvojnásobné životy (čísla na ukazateli) a po zabití dá kus výbavy do mrtvoly.
- Elita miniboss (vlna 14 nebo 18): jestli se dá ubránit a jestli výbuch dává dvojnásobek.
- Jestli je zlatý rámeček dost vidět v houfu a když je elita v cíli (bílá linka uvnitř rámečku).
- Jestli poloviční drop z běžných nepřátel sedí, když se k němu přidá jistý kus z elity.

## 4. 12. 2026 (29) – František: klient v prohlížeči, rychlé načítání, výkon a příprava na hosting (větev `web_client`)

### Co se změnilo

Čtvrtá, poslední fáze klienta v prohlížeči. Kamarádovi se hra přes internet načte za minutu a půl
místo šesti minut, při dalším spuštění už skoro nic nestahuje a server stránky je připravený na
hosting. Vyzkoušené je to pořád jen na počítači, kde server běží.

- **Zásoba souborů.** Klient dřív četl každý soubor hry zvlášť, asi 4 600 dotazů do vstupu do
  světa. Teď si stránka před startem stáhne všechny potřebné soubory jedním zabaleným proudem
  (120 MB) a uloží je v prohlížeči; dalších asi 50 MB (modely a zvuky jednotek a vln) stahuje na
  pozadí za hry. Příště stahuje jen to, co se na serveru změnilo. Platí to i pro kamaráda, který
  jen potvrdil varování prohlížeče a dřív stahoval při každém spuštění všechno.
- **Uložený klient.** Stejně se v prohlížeči ukládá i klient sám.
- **Seznam souborů se doplňuje sám.** Na co se klient zeptá jednotlivě, to si server stránky
  zapíše (`web_kamaradi\hd-web-nauceno.txt`) a dalším hráčům to pošle předem. Do seznamu stránky
  (`web/zasoba.txt`) to přenese `web/zasoba_pridej.sh`.
- **Výkon při velkých bitvách.** Při zátěžové zkoušce (8 arén, 896 věží, 280 nepřátel) brala
  čtvrtinu času klienta příprava materiálů: efekty kouzel s animovaným odstínem přepisovaly svůj
  materiál každý snímek. Odstín teď jde přes sdílenou tabulku animací a materiál se nepřepisuje,
  odstín modelů s částicemi se zapisuje jen při změně a `RenderDevice` si pamatuje funkce
  grafické karty (čtvrtá úprava ve `third_party/bevy_render`). Snímek je při zátěži o čtvrtinu
  kratší.
- **Hosting.** Server stránky umí certifikát, kterému prohlížeče věří (`--tls-cert`,
  `--tls-key`); kamarádi pak nevidí varování. `Spustit web pro kamarady.bat` bere z `nastaveni.bat`
  volitelně port (`HDW_WEB_PORT`), certifikát (`HDW_WEB_CERT`, `HDW_WEB_KEY`) a seznam adres, odkud
  smí přijít klient (`HDW_WEB_ALLOW`). `Spustit web.bat` dává serveru složku stavu, aby se seznam
  souborů doplňoval i při zkouškách. Návod je ve `WEB_KLIENT.md`, část Na hostingu.
- **Zkoušky.** `web/zkouska.mjs` umí zaznamenat profil procesoru stránky (`--cpu od,do`) a měřit
  snímky (`--fps od,do`).

**Vyzkoušeno** (skrytý Chrome proti serveru pro kamarády na tomto počítači, hráčské sestavení,
stahování omezené na 20 Mbit/s a 30 ms na dotaz):

| | Dřív | Teď |
|---|---|---|
| nový hráč: od otevření stránky do hry | 5 min 45 s | 1 min 29 s |
| další spuštění: do hry | jako poprvé | 28 s |
| další spuštění: staženo | 229 MB | 0,1 MB |

Zátěžová zkouška, staré a nové sestavení hned po sobě: příprava materiálů klesla z 25 % času
hlavního vlákna na 2,6 % a jeden snímek ze 111 ms na 83 ms (z 8,7 na 12,1 snímku za sekundu).
Na počítači při tom běžela jiná hra, na volném budou obě čísla lepší; podíly z profilu platí.
Běžná hra jednoho hráče (vlny 15 a 25) vytíží hlavní vlákno z poloviny, stejně jako dřív. Barvy
efektů jsou na srovnávacích snímcích starého a nového sestavení stejné.

53 zkoušek serveru stránky a 3 nové zkoušky klienta prochází. Spouštěče jsou vyzkoušené naprázdno
(s certifikátem i bez, se seznamem adres, s chybějícím klíčem). Server stránky s certifikátem
dodaným zvenku nastartoval a bez přihlášení vydal jen přihlašovací stránku.

**Nevyzkoušeno:** připojení z jiného počítače a provoz na hostingu, certifikát od skutečné
autority, Edge a jiné grafické karty než NVIDIA, výkon nového sestavení na volném počítači
a hra osmi hráčů s plnými arénami.

**Co zůstává:** zásoba zabere v prohlížeči asi 600 MB. Zmenšený klient z balíčku (`klient\WoW`)
jako zdroj dat pro server stránky nestačí, dokud se nezmenší znovu: chybí mu 321 souborů jednotek
přidaných od změny 12. Velká bitva zůstává těžká: zátěžová zkouška, čtyřnásobek nejtěžší skutečné
hry, běží i na rychlém procesoru na 12 snímků za sekundu, protože klient v prohlížeči má jedno
vlákno. Zbylý čas je rozložený rovnoměrně, další zrychlení už není jedna oprava.

### Co udělat po stažení

1. Nic povinného, herní server, databáze ani hratelný klient se nemění.
2. Kdo pouští klienta v prohlížeči: ve `<kořen>\benilla-wotlk-web` stáhnout větev `web_client`,
   přeložit server stránky (`cargo build -p benilla-web-host`), v Git Bash sestavit stránku
   (`web/build.sh` a `web/build.sh play web/dist-hraci`) a zkopírovat `Spustit web.bat`
   a `Spustit web pro kamarady.bat` z `tools\prostredi` do kořene pracovní složky.
3. Hráči nedělají nic: stránka si při prvním otevření stáhne asi 190 MB a příště už jen změny.

## 4. 12. 2026 (28) – František: klient v prohlížeči, server pro kamarády s přihlášením (větev `web_client`)

### Co se změnilo

Server stránky, který klientovi v prohlížeči vydává hru, umí běžet i pro kamarády v domácí síti
a v Radmin VPN. Je to třetí ze čtyř fází. Kamarád nic neinstaluje: otevře adresu v Chromu nebo
Edge, přihlásí se herním účtem a hraje. Zatím je to vyzkoušené jen na počítači, kde server běží;
z jiného počítače ne.

- **Spouštěč `Spustit web pro kamarady.bat`** (v `tools\prostredi`, kopie v pracovní složce).
  Pustí server stránky na portu 8443 a vypíše adresy, které poslat kamarádům. Herní server bere
  z `WOW_HOST` v `nastaveni.bat` jako klient pro Windows. `Spustit web.bat` zůstává pro zkoušky
  na vlastním počítači.
- **Přihlášení herním účtem.** Bez přihlášení server nevydá nic než přihlašovací stránku: žádná
  data hry, žádné soubory Hero Defense, žádné spojení na herní server. Jméno a heslo ověří
  u přihlašovacího serveru hry a hráč je pak do hry nepíše podruhé.
- **Zamykání.** Po pátém špatném hesle z jedné adresy server adresu na 30 s zamkne a každý další
  špatný pokus dobu zdvojnásobí, nejvýš na 15 minut.
- **HTTPS.** Bez něj v prohlížeči mimo vlastní počítač neběží WebGPU. Server si certifikát
  vystaví sám a uloží do složky `web_kamaradi`; prohlížeč se proto kamaráda poprvé zeptá, jestli
  stránce věří. Soubor `hd-web.key` v té složce je soukromý klíč a nesmí k nikomu ani do gitu.
- **Jen domácí sítě a Radmin VPN.** Spojení odjinud server zavře hned. Veřejně na internet
  nepatří, protože vydává data hry.
- **Menší stahování.** Klient jde po síti zabalený: kolem 20 MB místo 190 MB. `web/build.sh`
  zabalené kopie dělá sám a umí sestavit hráčskou verzi do vlastní složky
  (`web/build.sh play web/dist-hraci`), kterou server pro kamarády použije, když existuje.
  Pomáhá to i při zkouškách na vlastním počítači: opakované spuštění stáhne 23 MB místo 206 MB.
- **Stránka.** Ukazuje přihlašovací formulář a průběh stahování klienta v procentech. Přihlášení
  jménem a heslem v adrese (`?user=…&pass=…`) funguje už jen při zkouškách na vlastním počítači.
- **Zkoušky.** `web/zkouska.mjs` umí předat přepínač Chromu (`--prepinac`), zpomalit síť
  (`--rychlost`, `--odezva`) a na konci vypíše největší stažené soubory. Server stránky má
  vlastní zkoušky (`cargo test -p benilla-web-host`).

Návod pro toho, kdo server pouští, i pro kamaráda je v `benilla-wotlk-web\docs\WEB_KLIENT.md`,
část Server pro kamarády.

**Vyzkoušeno:** všechno na počítači, kde server běží, proti skutečnému přihlašovacímu a hernímu
serveru. Bez přihlášení server vydá jen přihlašovací stránku, po přihlášení vše, po odhlášení
zase nic. Skrytý Chrome jako nový kamarád: varování o certifikátu, přihlášení formulářem, výběr
hrdiny, vstup do světa a hra od lobby po první vlnu. Zamykání po špatných heslech. 44 zkoušek
serveru stránky prochází.

**Nevyzkoušeno:** připojení z jiného počítače (domácí síť, Radmin VPN), pravidlo brány firewall,
Edge a instalace certifikátu do Windows.

**Co zůstává:** kamarád, který jen potvrdil varování prohlížeče, stahuje při každém spuštění
všechno znovu (200 až 230 MB do vstupu do světa), protože takové stránce Chrome nic neukládá.
Při zkoušce se stahováním omezeným na 20 Mbit/s trvala cesta od otevření stránky do hry necelých
šest minut. Rychlejší načítání je fáze 4.

### Co udělat po stažení

1. Nic povinného, herní server, databáze ani hratelný klient se nemění.
2. Kdo chce pustit server pro kamarády: ve `<kořen>\benilla-wotlk-web` stáhnout větev `web_client`,
   přeložit server stránky (`cargo build -p benilla-web-host`) a v Git Bash sestavit stránku
   (`web/build.sh play web/dist-hraci`), zkopírovat `tools\prostredi\Spustit web pro kamarady.bat`
   do kořene pracovní složky, povolit port 8443 v bráně firewall (příkaz je ve `WEB_KLIENT.md`),
   pustit herní server a potom spouštěč.
3. Složka `<kořen>\web_kamaradi`, kterou si server vytvoří, obsahuje soukromý klíč: nikomu ji
   nedávat a nedávat ji do gitu.

## 4. 12. 2026 (27) – František: klient v prohlížeči, hra ve světě (větev `web_client`)

### Co se změnilo

V prohlížeči se dá přihlásit, vybrat hrdinu, vejít do světa a odehrát hru Hero Defense i se
zvukem. Je to druhá ze čtyř fází. Funguje to zatím jen na počítači, kde běží server stránky:
pro kamarády přes internet chybí přihlášení k serveru stránky (fáze 3) a rychlejší načítání
(fáze 4).

- **Síť.** Prohlížeč neumí TCP, proto se stránka k přihlašovacímu a hernímu serveru připojuje
  přes server stránky, který spojení přeposílá. Herní server se nemění a o prohlížeči neví.
  `Spustit web.bat` nově předá serveru stránky adresu herního serveru z `WOW_HOST`
  v `nastaveni.bat`, takže stránka míří na stejný server jako klient pro Windows.
- **Addon a hra.** Addon Hero Defense se na stránce načte ze serveru stránky stejně jako menu
  a modely. Lobby, karty, stavba jednotek kliknutím do arény i vlny fungují jako v `benilla.exe`.
- **Zvuk.** Hudba, zvuky světa i zvuky addonu hrají přes Web Audio. Prohlížeč zvuk pustí až po
  prvním kliknutí nebo stisku klávesy na stránce.
- **Nastavení.** Nastavení hry a uložené proměnné addonů se ukládají do úložiště prohlížeče
  (nastavení 2 s po změně, proměnné addonů ve světě každých 30 s). Nový hráč dostane stejné
  výchozí nastavení jako v balíčku pro Windows, jinak by po prvním přihlášení viděl výběr realmu
  WoW.
- **Skrytá záložka.** Záložce, která není vidět, prohlížeč zastaví vykreslování a herní server
  by hráče po minutě odpojil. Klient proto na pozadí posílá serveru každých 20 s zprávu, že žije.
- **Změny společné s klientem pro Windows** (jen ve větvi `web_client`): shader `static_gx.wgsl`
  vzorkuje textury mimo podmínku (Chrome to vyžaduje, jinak zůstane obrazovka černá) a čekání na
  data účtu po vstupu do světa se počítá po snímcích, ne podle hodin.
- **Zkoušky.** `web/zkouska.mjs` umí podržet klávesu (`--drz`), vyhodnotit výraz na stránce
  (`--js`) a skrýt záložku (`--skryj`); zkušební účet jde přihlásit adresou
  `?user=…&pass=…&char=…`. Popis je v `benilla-wotlk-web\docs\WEB_KLIENT.md`.

**Vyzkoušeno:** skrytý Chrome s WebGPU proti serveru stránky a hernímu serveru na tomtéž
počítači, účet `hdtest`: přihlášení, výběr hrdiny, vstup do světa (načítací obrazovka 15 až
22 s), chůze, chat a klikání; hra od lobby přes Připojit se, Start hry, karty rasy a stavbu dvou
jednotek kliknutím do arény po první vlnu a konec hry; zvuk podle měření výstupu (bez poslechu);
nastavení a `HeroDefense.lua` v úložišti prohlížeče.
Skrytá záložka s účtem bez práv GM: bez udržování spojení server hráče po 52 s odpojil, s ním
spojení vydrželo 75 s skryté záložky a hra pokračovala. Nový hráč (prázdný profil prohlížeče):
po přihlášení se neukáže výběr realmu WoW, do vstupu do světa se stáhne celkem 333 MB, z toho
190 MB je klient ve vývojovém sestavení.
Klient pro Windows sestavený z větve `web_client` (skryté okno): přihlášení, vstup do světa,
start hry a první vlna bez chyb v logu; kontrola překladu celého projektu a testy protokolu
a sítě prošly. Čtyři testy nastavení selhávají kvůli dřívějším úpravám Hero Defense (uložené
heslo, dosah kamery), ne kvůli této změně.
Nevyzkoušené: víc hráčů, delší hra než první vlna, obchod, kořist a talenty v prohlížeči, běžné
viditelné okno, jiný prohlížeč než Chrome, jiný počítač, hra přes internet.

### Co udělat po stažení

1. Nic povinného, server ani hratelný klient se nemění.
2. Kdo chce klienta v prohlížeči zkusit: ve `<kořen>\benilla-wotlk-web` stáhnout větev
   `web_client`, znovu sestavit stránku i server stránky (`web/build.sh` a
   `cargo build -p benilla-web-host`), zkopírovat `tools\prostredi\Spustit web.bat` do kořene
   pracovní složky, pustit herní server a potom `Spustit web.bat`.

## 4. 12. 2026 (26) – František: klient v prohlížeči, přihlašovací obrazovka (větev `web_client`)

### Co se změnilo

Klient jde přeložit do WebAssembly a pustit v záložce Chromu nebo Edge, grafika jde přes WebGPU.
Hotová je první ze čtyř fází: ukáže se přihlašovací obrazovka Hero Defense a jde do ní psát
a klikat. Přihlásit se a hrát zatím nejde: síť, zvuk a addon ve hře jsou další fáze.

- Práce je ve forku klienta na větvi `web_client` (pracovní kopie `<kořen>\benilla-wotlk-web`).
  Větev `hero-defense` a hratelný klient se nemění. Jak se stránka sestaví, jak funguje a co
  zbývá, je v `benilla-wotlk-web\docs\WEB_KLIENT.md`. Vzor je wenilla, Benilla pro 1.12 převedená
  do prohlížeče.
- **`Spustit web.bat`** (`tools/prostredi`, kopíruje se do kořene pracovní složky jako ostatní)
  pustí místní server stránky a otevře `http://127.0.0.1:8090/` v Chromu. Server stránky běží
  ve vlastním okně „HD WotLK - web“, zavřením okna se vypne. Stránku a server je potřeba předem
  sestavit, soubor řekne čím.
- Server stránky (`benilla-web-host`) vydává klienta, soubory hry z archivů instalace a modely,
  menu a addon Hero Defense z modulu. Jsou v tom data Blizzardu: poslouchá jen na tomto počítači
  a jinou adresu odmítne. Hraní pro kamarády přes internet bude chtít přihlášení (fáze 3).

**Vyzkoušeno:** skrytý Chrome s WebGPU proti serveru stránky na tomtéž počítači: přihlašovací
obrazovka Hero Defense vypadá stejně jako v `benilla.exe`, jméno jde napsat a tlačítko Nastavení
otevře okno voleb; od otevření stránky asi 6 s, při první návštěvě se stáhne 190 MB klienta
(vývojové sestavení) a 38 MB dat. `Spustit web.bat` bez otevření prohlížeče: server naběhl
a stránka se načetla. Klient pro Windows sestavený z větve `web_client` (skryté okno, čisté
nastavení): přihlašovací obrazovka stejná jako z větve `hero-defense`, bez chyb v logu.
Nevyzkoušené: stránka v běžném okně prohlížeče, jiný prohlížeč než Chrome, jiný počítač.

### Co udělat po stažení

1. Nic povinného, server ani hratelný klient se nemění.
2. Kdo chce klienta v prohlížeči zkusit: větev `web_client` klienta jako další pracovní kopii
   `<kořen>\benilla-wotlk-web`, podle `docs\WEB_KLIENT.md` nástroje a sestavení (`web/build.sh`
   a `cargo build -p benilla-web-host`), zkopírovat `tools\prostredi\Spustit web.bat` do kořene
   pracovní složky a spustit ho.

## 3. 12. 2026 (25) – Adam: nepřátelé střelci a oslabovači, schopnosti minibossů

### Co se změnilo

Bod 75 společného backlogu: vlny měly jen útok zblízka do jednoho cíle. Přibyly čtyři vlastnosti
nepřátel a vlny, které je používají. Které vlny a jaká čísla, jsem zvolil sám; všechno je v jednom
souboru SQL a jde přepsat bez překladu.

- **Střelci (ikona luku).** Střílí na 18 yd a blíž k cíli nejdou. Lovci u gnollů ve vlně 6 (4 kusy,
  luk a šípy), celá vlna impů (16, Firebolt) a gargoyl (27, Gargoyle Strike). Střelci bijí všichni
  naráz, ne jen ti, kteří se k jednotce vejdou, proto obě hejna dávají ranou o čtvrtinu méně (impové
  15 → 11, gargoyly 33 → 25; assassini u gargoyl mají ránu jako dřív).
- **Oslabovači (ikona Cripple).** Každých 6 s sešlou na jednotky hráčů do 30 yd Cripple: 5 s dávají
  o 30 % menší poškození. Oslabená jednotka má na sobě po tu dobu fialový efekt Cripple a nad
  ukazatelem života jeho ikonu. Hrdinu a vyvolané vojáky neoslabují, víc oslabovačů se nesčítá.
  Po dvou ve vlnách 12 a 19 (Succubus Temptress) a 23 a 25 (Wailing Wraith).
- **Minibossové omračují.** Doomguardi (vlna 14), San'layn (28) a kolos vlny 29: jednou za 10 s
  kolem sebe na zemi červený kruh (8 yd), po 1,2 s omráčí na 1 s jednotky i hrdinu, kteří v něm stojí.
  Omráčená jednotka má nad hlavou hvězdičky a nad ukazatelem života ikonu War Stomp. Zasáhne jen
  jednotky do 8 yd od minibosse, tedy první řadu; střelci stojí dál. Po omráčení má jednotka i hrdina
  4 s imunitu, i proti jinému minibossovi (jinak by jednotky u tří minibossů stály skoro pořád).
- **Minibossové vybuchují.** Abyssalové (18), Mraziví přízraci (24) a kolos vlny 29: jednou za 8 s
  stejný kruh, po 1,2 s dá každému v něm 60 % své rány (oheň, u nemrtvých led). Menší kusy po
  rozpadu už nevybuchují.
- **Ohlášení vlny** má dvě nové ikony s popisky (Střelci, Oslabovači) a jména vln o schopnostech
  mluví („Impove (hejno, strili)“, „Doomguardi (minibossove, odolni magii, omracuji)“).

### Jak to funguje

- **Vlastnosti** `ranged`, `weaken`, `stun` a `blast` (`HdEnemyTrait`, `hd_defs.h`) jsou další hodnoty
  sloupce `trait` v `hd_wave` a `hd_wave_group`. Čísla (dostřel, poloměry, časy, procenta) jsou
  konstanty `HD_RANGED_*`, `HD_WEAKEN_*`, `HD_ELITE_*` a `HD_STUN_GRACE_MS` tamtéž.
- **Střelec** (`hd_enemyAI::UpdateFight`, `Shoot`, `LandShot`): nemá místo u cíle (`HdClaimSlot`),
  zastaví se, jakmile je cíl na dostřel. Střela je kouzlo jen pro vizuál, podle nepřítele z nové
  tabulky `hd_enemy_shot`, jinak šíp; rána přijde, až střela doletí, a počítá se stejně jako rána
  zblízka (`HdDealMelee` se zásahem kouzlem v logu).
- **Oslabení a omráčení jednotky** drží `hd_towerAI` (`m_weakPct`, `m_stunMs`; `HdUnitWeaken`,
  `HdUnitStun`). Oslabení se uplatní v `hd_enemyAI::DamageTaken` po všech bonusech. Omráčená jednotka
  stojí a nebojuje, střely v letu a plochy na zemi doběhnou. Hrdina dostane skutečné omráčení
  (War Stomp zkrácený na 1 s).
- **Schopnosti minibossů** (`UpdateCasts`, `EliteCast`): časovače běží jen v boji a kruh se začne
  plnit, jen když v něm někdo stojí. Kruh je obrazec jako u bossů (`HdGame::Telegraph`), zůstává na
  místě, kde miniboss začal; když miniboss padne dřív, kruh zmizí bez účinku.
- **Ikony rolí** R a W: server `HdEnemyRole`, klient `hero_defense/bars.rs` (`ROLE_ICONS`), addon
  `ROLES` v `HeroDefense.lua`.
- **Debuffy na vlastních jednotkách.** Klient kreslil nad ukazatelem života spojence jen buffy
  (`bars.rs`); teď i debuffy, jinak by oslabení a omráčení jednotky nebylo vidět. Oslabení je Cripple
  v podobě pro NPC (11443, má vizuál po celou dobu aury), omráčení jednotky War Stomp 46026; obě aury
  jsou neškodné nosiče (`HD_VISUAL_AURAS`), účinek počítá server.
- **Log:** za každou vlnu, ve které nepřátelé schopnost použili, je v `HeroDefense.log` řádek
  „Vlna N schopnosti nepratel: omraceni 3x (jednotek 5, hrdinu 1), …“ (`HdGame::NoteEnemyCast`).
- **Data:** `data/sql/db-world/hd_25_nepratele_wotlk_25.sql` (jde spustit opakovaně). Nové šablony
  90067 Gnoll Hunter, 90068 Succubus Temptress a 90069 Wailing Wraith používají vzhledy, které hra už
  má, a luk Sentinelu: zmenšený klient se nemění (`pouziva_hra.json` má jen nové šablony a kouzla).
- Cíle nepřítele (jednotky, vojáci, hrdinové) prochází jedna funkce `hd_enemyAI::EachFoe`; používá ji
  hledání cíle (`FindTarget`, chování stejné jako dřív) i plošné schopnosti (`FoesAround`).

### Co udělat po stažení

1. Přeložit a nainstalovat server. Databázi si server upraví při startu sám
   (`hd_25_nepratele_wotlk_25.sql`).
2. Přeložit klienta (`benilla-wotlk`, ikony rolí) a zkopírovat addon; obojí dělá
   `Aktualizovat WotLK.bat`.

Změněné zdrojáky prošly kontrolou překladačem (clang, jen syntaxe; klient `cargo check`), SQL prošlo
dvakrát po sobě na zkušební databázi. Adam prošel 3. 12. vlny 1 až 20; oslabení ani omráčení nebylo
na jednotkách vidět (klient debuffy spojenců nekreslil a oslabení dosáhlo jen 15 yd). Tento záznam
už popisuje stav po opravě. **Opravy ve hře neověřeny**, balance nových vln je odhad.

### Co ve hře zkoušet

- Vlna 6: lovci s lukem zůstanou stát na dostřel a střílí šípy, u ukazatele života mají luk.
- Vlna 16 a 27: celé hejno střílí z dálky (Firebolt, zelené střely gargoyl); jestli se dá ubránit.
- Vlna 12 nebo 19: po seslání mají jednotky do 30 yd od sukuby fialový efekt a ikonu nad ukazatelem
  života a dávají méně; po zabití obou sukub oslabení do 5 s zmizí.
- Vlna 14: kruh kolem Doomguarda, jednotky v něm se na vteřinu zastaví (hvězdičky a ikona), hrdina
  také, když z kruhu neuteče. Dvě omráčení téže jednotky nejdou dřív než po 5 s.
- Po hře řádky „schopnosti nepratel“ v `server\HeroDefense.log`: kolik jednotek schopnosti zasáhly.
- Vlna 18 a 24: kruh s ohněm nebo ledem, zásah všem v něm; menší kusy po rozpadu kruhy nedělají.
- Jestli jsou kruhy minibossů dost vidět a 1,2 s na útěk hrdiny stačí.

## 3. 12. 2026 (24) – Adam: společná banka hráčů

### Co se změnilo

Bod 73 společného backlogu: předat spoluhráči předmět šlo jen obchodem (`/trade`), ke kterému musel
hráč doběhnout až k druhému hrdinovi.

- **Truhla na spodní liště** vedle batohu otevře okno Společná banka (40 míst). Číslo na truhle říká,
  kolik kusů v bance leží.
- **Vložit:** pravý klik na výbavu v batohu, dokud je okno banky otevřené, nebo kus z batohu
  přetáhnout do okna. **Vzít:** klik na kus v bance, objeví se v batohu.
- Banku mají všichni hráči hry společnou, funguje odkudkoli a kdykoli během hry a nezáleží na frakci
  postavy. Kus si drží své modifikátory. Popisek kusu v bance ukazuje, kdo ho vložil, a vedle něj
  porovnání s nasazeným kusem.
- Do chatu všem přijde „Banka: Adam vlozil [predmet]“ a „… si vzal …“, odkaz jde rozkliknout.
- Do banky jde jen výbava hry (zbraně, zbroj, prsteny, trinkety), ne knížky kouzel ani jiné
  předměty. Banka žije s hrou: start i konec hry ji vyprázdní, stejně jako se maže výbava hrdinů.
- `/trade` zůstává, jak byl.

### Jak to funguje

- Kus v bance není předmět WoW, jen záznam (šablona, modifikátory, kdo ho vložil) v `HdGame::m_bank`
  (`hd_game_bank.cpp`). Při vložení se kus v batohu zničí, při výběru vznikne nový se stejnými
  modifikátory (`HdItems::GiveRolled`). Banka je jen v paměti serveru: pád nebo restart serveru
  uprostřed hry ji smaže.
- Addon (`Bank.lua`) posílá `BK` (celý seznam), `BD;taška;slot` a `BW;id`; server posílá `BK;0;počet`,
  `BK;A;id;popis kusu;kdo` a `BK;R;id` všem hráčům hry. Popis kusu je `HdItems::LinkInfo`, stejný jako
  u odkazů v chatu (changelog 23), popisek v okně banky je popisek z odkazu.
- Pravý klik v batohu přebírá obal `UseContainerItem`: s otevřenou bankou jde výbava do banky, ostatní
  předměty se použijí jako vždy a u obchodníka se prodává. Přetažení pozná addon podle zamčeného slotu
  batohu (obal `PickupContainerItem`).
- Tlačítko je v `Layout.lua` (spodní lišta je o něj širší), okno je v rozložení oken (`Frames.lua`)
  vlevo vedle batohu a jde přesunout.

### Co udělat po stažení

1. Přeložit a nainstalovat server (nový soubor `hd_game_bank.cpp`; `Sestavit server.bat` si ho najde
   sám).
2. Zkopírovat addon (`Aktualizovat WotLK.bat`).

Zdrojáky prošly kontrolou překladačem (clang, jen syntaxe), soubory addonu kontrolou syntaxe Lua.
**Ve hře neověřeno**; okno banky jsem neměl jak spustit.

### Co ve hře zkoušet

- Truhla na liště: okno se otevře vedle batohu, bez chyby Lua (`server\HeroDefense.log`).
- Vložit kus pravým klikem i přetažením; zmizí z batohu, objeví se v bance u všech hráčů a v chatu.
- Vzít kus druhým hráčem, i postavou druhé frakce: má stejné modifikátory jako před vložením.
- Plný batoh při výběru: chyba WoW, kus zůstane v bance. Plná banka (40 kusů): hláška.
- Knížka kouzel s otevřenou bankou jde pravým klikem použít; u obchodníka pravý klik prodává.
- Po konci hry a startu další je banka prázdná.

## 3. 12. 2026 (23) – Adam: porovnání předmětů a modifikátory u předmětu z chatu

### Co se změnilo

Bod 77 společného backlogu.

- **Porovnání s nasazeným kusem (chyba).** Po najetí na předmět v batohu, v kořisti, u obchodníka
  nebo při hodu o kořist se vedle popisku zase ukáže, co má hrdina v tom slotu nasazené (s řádkem
  „Nasazeno“). Na WotLK se neukazovalo nikdy.
- **Předmět poslaný odkazem do chatu (chyba)** ukáže po kliknutí všechny své modifikátory. Dřív
  chyběly: odkaz sám jich umí nést jen část, třetí a čtvrtý nikdy.

### Jak to funguje

- `Compare.lua` bral slot předmětu z osmé hodnoty `GetItemInfo`, jak ji vrací 1.12. Ve 3.3.5a je slot
  devátá hodnota (osmá je velikost stacku), slot se tedy nenašel a porovnání skončilo dřív, než začalo.
- Odkaz předmětu nese jen enchanty slotů 0 a 2 až 4, modifikátory hry jsou ve slotech 2 až 6 a 0.
  Třetí a čtvrtý (sloty 5 a 6) se do odkazu nedostanou. Když hráč napíše zprávu s odkazem, server najde
  ten kus v jeho inventáři a pošle hráčům celý seznam: `IL;předmět:s0:s2:s3:s4;id,id…`
  (`HdItems::ShareLinks`, volá `HdChat`). Addon (`Links.lua`) si seznam pamatuje podle začátku odkazu
  a do popisku z odkazu doplní řádky, které v něm chybí (obal `SetHyperlink` a `OnTooltipSetItem`
  u `ItemRefTooltip` a `GameTooltip`).
- Odkaz ze systémové zprávy o kořisti („You receive loot“) modifikátory nenese a nedoplní se.

### Co udělat po stažení

1. Přeložit a nainstalovat server.
2. Zkopírovat addon (`Aktualizovat WotLK.bat`).

Zdrojáky prošly kontrolou překladačem (clang, jen syntaxe), soubory addonu kontrolou syntaxe Lua.
**Ve hře neověřeno.**

### Co ve hře zkoušet

- Najet na zbraň v batohu: vedle popisku je nasazená zbraň s řádkem „Nasazeno“; u prstenu a trinketu
  také.
- Shift + klik na kus se třemi a více modifikátory do chatu, druhý hráč na odkaz klikne: vidí úroveň
  i všechny modifikátory, žádný dvakrát. Druhý klik na stejný odkaz popisek zavře.

## 3. 12. 2026 (22) – Adam: nepřátelé nepustí hrdinu u skály vedle rampy

### Co se změnilo

Bod 72 společného backlogu: hrdina, který doběhl až ke skále, pro nepřátele „opustil arénu“, ztratili
o něj zájem a šli k hradu.

- Oblast arény, ve které nepřátelé hrdinu honí, teď začíná 10 yd před hranou plošiny (směrem k hradu)
  a do stran sahá o 4 yd dál. Pokrývá všechno, kam se z arény dá dojít, s rezervou aspoň 2,6 yd.

### Jak to funguje

- Oblast (`HdArenaInArea`, `hd_defs.h`) byla výseč mezi osami k sousedním arénám, ale až od hrany
  plošiny. Klient má přitom plochu ve výšce plošiny i před tou hranou: lem mřížky (4,2 yd od mřížky,
  hrana plošiny je 3 yd) po celé šířce vedle rampy a výklenek Černého trhu (9 yd před obchodníka).
  Hrdina, který tam stál, byl pro server mimo arénu.
- Spočítal jsem to na síti terénu klienta (`hd_terrain.rs`) pro všech 8 arén: jediná místa, kam se
  dalo dojít a která ležela mimo oblast, byla právě tahle před hranou plošiny. Po stranách a vzadu
  oblast pochozí zem pokrývala už dřív, s rezervou kolem 2 yd; přidal jsem tam 4 yd navíc.
- Přesah oblastí sousedních arén leží ve skále a ničemu nevadí: nepřítel v aréně bije jen jejího
  hrdinu (`CanEnemyAttackPlayer`).

### Co udělat po stažení

1. Přeložit a nainstalovat server (`hd_defs.h`). Klient ani databáze se nemění.

Zdrojáky prošly kontrolou překladačem (clang, jen syntaxe), nová oblast výpočtem na terénu klienta.
**Ve hře neověřeno.**

### Co ve hře zkoušet

- Ve vlně oběhnout arénu těsně u skal, hlavně u vchodu vedle rampy a u Černého trhu: nepřátelé jdou
  pořád za hrdinou. Sejít po rampě na nádvoří: pustí ho, jako dřív.
- Kdyby hrdinu u skály pustili i teď, potřebuju vědět, ve které aréně a u které strany.

## 3. 12. 2026 (21) – Adam: hráči obou frakcí si rozumí v chatu

### Co se změnilo

Bod 76 společného backlogu: hráč s postavou Hordy a hráč s postavou Aliance si nepřečetli chat.

- Say, yell, šeptání, chat skupiny i kanály jsou společné pro obě frakce. Text druhé frakce už není
  zkomolený a šeptání neskončí hláškou o špatné frakci.
- Společná banka mezi frakcemi je changelog 24. Obchod (`/trade`) mezi frakcemi dál nejde, jádro ho
  řídí oprávněním účtu; k výměně předmětů je banka.

### Jak to funguje

- Modul při startu serveru zapne nastavení jádra `AllowTwoSide.Interaction.Chat`, `Channel` a `Group`
  (`HdWorldBridge::OnAfterConfigLoad`, `hd_core_bridge.cpp`), bez ohledu na `worldserver.conf`. Jádro
  pak posílá chat v jazyce, kterému rozumí každý, a kanály vede jedny pro obě frakce.

### Co udělat po stažení

1. Přeložit a nainstalovat server. Do `worldserver.conf` se nic nepíše.

Zdroják prošel kontrolou překladačem (clang, jen syntaxe). **Ve hře neověřeno.**

### Co ve hře zkoušet

- Dva hráči s postavami různých frakcí: say, chat skupiny (`/p`) a šeptání jsou čitelné oběma směry.

## 3. 12. 2026 (20) – Adam: bossové mají větší plochy schopností a používají je častěji

### Co se změnilo

Bod 74 společného backlogu: schopnostem bossů se dalo moc snadno vyhnout.

- **Plochy o 20 % větší** v každém rozměru, kterému hrdina uhýbá: poloměr kruhu, dosah a úhel výseče,
  šířka pruhu. Délka pruhu zůstává (je to dráha, kterou boss proběhne nebo přeletí). Velký Slam
  Velkého koda má plochu jako dřív (30 yd).
- **Schopnosti o 20 % častěji** (pauza mezi použitími dělená 1,2). Přehřátí Fel Reavera ne, to bossovi
  škodí. První použití v boji přichází stejně jako dřív.
- **Fel Reaver pokládá 14 min** místo 7.

| Boss | Schopnost | Plocha | Pauza |
|---|---|---|---|
| Velký kodo | Charge | šířka pruhu 7 → 8,4 yd | 16 → 13,3 s |
| | Slam | 30 yd, beze změny | 20 → 16,7 s |
| | Boulder Shower | poloměr 5 → 6 yd | 24 → 20 s |
| Fel Reaver | Pekelná salva | poloměr 6 → 7,2 yd | 18 → 15 s |
| | Pekelný plamen | dosah 25 → 30 yd, úhel 60 → 72° | 22 → 18,3 s |
| | Pekelné miny | 7 → 14 min, výbuch 5 → 6 yd, spoušť 2,5 → 3 yd | 26 → 21,7 s |
| | Přehřátí | – | 45 s, beze změny |
| Sindragosa | Mrazivý dech | dosah 30 → 36 yd, úhel 60 → 72°, zmrzlá zem 4 → 4,8 yd | 14 → 11,7 s |
| | Hluboký dech | šířka pruhu 16 → 19,2 yd, zmrzlá zem 4 → 4,8 yd | 40 → 33,3 s |
| | Mláďata | – | 50 → 41,7 s |

### Jak to funguje

- Jen data: `data/sql/db-world/hd_24_bossove_wotlk_20.sql` přepíše hodnoty v `hd_boss_ability` (jde
  spustit opakovaně, hodnoty jsou celé, ne násobky). Kód bossů se nemění.
- „+20 %“ beru na rozměr, ne na obsah: kruh s poloměrem o 20 % větším má plochu o 44 % větší.
- Miny leží 30 s a nová dávka přijde za 21,7 s, na zemi jich tedy krátce může být až 28.

### Co udělat po stažení

1. Spustit server: databázi si upraví při startu sám. Překlad kvůli této změně není potřeba.

SQL prošlo dvakrát po sobě na zkušební databázi. **Ve hře neověřeno.**

### Co ve hře zkoušet

- Boss kolo nebo skok na vlnu 10, 20 a 30: jestli je uhýbání těžší tak akorát, hlavně miny
  Fel Reavera (14 kusů) a dech Sindragosy.

## 2. 12. 2026 (19) – Adam: kořist z nepřítele zabitého jednotkami jde vylootovat, Boss kolo bojuje

### Co se změnilo

Dvě chyby z první zkoušky po changelogu 18.

- **Kořist, která nešla sebrat (chyba).** Když předmět padl z nepřítele, kterého zabily jen jednotky
  a hrdina do něj nedal ani ránu, ozval se zvuk kořisti a do chatu přišla zpráva, ale mrtvola nesvítila
  a nešla otevřít. Teď jde vylootovat vždy. Stejná pojistka je u mrtvoly bosse s hodem o kořist.
- **Boss kolo ve vývojářském okně nebojoval (chyba).** Zkušební boss šel k hradu a dělal mechaniky, ale
  hrdinu si nevšímal a nebil ho. Teď bojuje jako boss ve hře: životy, ránu, rychlost útoku a brnění má
  z prvního bosse v tabulce vln (Velký kodo). Bossů ve hře a ve skoku na vlnu 10, 20 a 30 se chyba
  netýkala.

### Jak to funguje

- AzerothCore pustí hráče k mrtvole jen tehdy, když do ní hráči sami dali aspoň polovinu životů, se
  kterými vznikla, a aspoň jednu ránu (`Creature::IsDamageEnoughForLootingAndReward`
  v `Player::isAllowedToLoot`); jinak hráči příznak kořisti vůbec nepošle. Jednotky pro jádro hráči
  nejsou. Jádro 1.12 tu podmínku nemá, stejně jako u XP v bodu 66. `HdAllowLoot` (`hd_compat.cpp`)
  podmínku splní, volá ho `HdGame::RollLoot` a `BossLoot`.
- `HdGame::StartBossRun` bez vlny dával bossovi ránu 0 a nepřítel s ránou 0 nebojuje (jen jde k hradu).
  Teď si čísla boje vezme z první vlny s bossem v `hd_wave`; odměna a poškození hradu zůstávají
  zkušební.

### Co udělat po stažení

1. Přeložit a nainstalovat server (`hd_compat.cpp`, `hd_game_loot.cpp`, `hd_game_wave.cpp`). Klient ani
   databáze se nemění.

Změněné zdrojáky prošly kontrolou překladačem (clang, jen syntaxe). **Ve hře neověřeno.**

### Co ve hře zkoušet

- Nechat nepřátele zabíjet jen jednotkami, dokud nepadne předmět: mrtvola svítí a jde otevřít.
- Boss kolo: boss jde po hrdinovi, který stojí u hradu nebo na jeho cestě, a bije ho. Hrdinu, který
  stojí ve své aréně (plošina, rampa), si nevšímá a zasáhnou ho jen mechaniky; to je záměr
  z changelogu 13.

## 2. 12. 2026 (18) – Adam: data pro balíček hráčů (seznam vzhledů, zmenšený klient, Zmensit klienta.bat)

### Co se změnilo

Pátá fáze úprav vzhledu a zvuku (backlog 22): aby hráči s balíčkem viděli a slyšeli všechno nové
z changelogů 14 až 17.

- **Seznam toho, co hra z dat WoW používá** (`tools/klient/pouziva_hra.json`), je vygenerovaný znovu:
  376 vzhledů tvorů (nové modely jednotek, nepřátel a bossů místo starých), 8 nových předmětů (zbraně
  nepřátel) a dvě nové šablony (90053, 90066). Objekty a ostatní předměty jsou stejné.
- **Zmenšený klient je vyrobený znovu** v `klient\WoW` na Adamově počítači: 1,5 GB (dřív 1,4 GB). Má
  modely všech nových jednotek a nepřátel, jejich zbraně a hlasy, zvuky a hudbu bossů z addonu
  a efekty mechanik.
- **`Zmensit klienta.bat`** (nový, `tools/prostredi`): vyrobí zmenšeného klienta z plné instalace
  v `nastaveni.bat`. Potřebuje Node.js. Spouští se znovu po každé změně hry, která přidá model, zvuk
  nebo hudbu; archivy, kterých se změna netýká, přeskočí.
- **Oprava nástroje:** výroba spadla s chybou „blok za koncem souboru“, když disk při jednom čtení
  vrátil míň bajtů, než se chtělo (virtuální nebo síťový disk). `mpq.js` a `zmensit_klienta.js` teď
  čtou i zapisují vždy celou délku.
- V návodu, v `CTI_ME.txt` balíčku a v `Pripravit balicek.bat` je nová velikost dat (1,5 GB).

### Jak to funguje

- `pouziva_hra.js` bere vzhledy z databáze serveru. Tentokrát běžel nad kopií databáze světa
  postavenou ze SQL repozitáře (základ, aktualizace a SQL modulu) a nad tabulkami DBC serveru. Proti
  minulému seznamu se liší jen tím, co změnily changelogy 14 až 17.
- `zmensit_klienta.js` nechá v datech modely a textury vzhledů ze seznamu, hlasy a zvuky jejich
  tvorů, všechny modely efektů kouzel a soubory, jejichž celá cesta je v addonu nebo ve zdrojácích
  klienta: tak se do dat dostanou zvuky a hudba ze `Sounds.lua` i modely efektů z `telegraphs.rs`.
- Nově zůstávají celé složky ras NPC Fel Orc, Naga, Forest Troll, Ice Troll, Northrend Skeleton
  a Taunka (jednotky a nepřátelé s těmito postavami).

### Co udělat po stažení

1. Pro server ani klienta nic navíc.
2. **Balíček pro hráče:** až bude přeložený server i hráčský klient a hra vyzkoušená,
   `Pripravit balicek.bat` (s adresou serveru jako parametrem, nebo bez). Zmenšený klient v `klient\WoW`
   je připravený, znovu ho vyrábět není potřeba.
3. Kdyby se po zkoušce měnil některý model, zvuk nebo hudba, je potřeba zmenšeného klienta vyrobit
   znovu (`Zmensit klienta.bat`) a teprve pak balíček.

Výroba proběhla nad plnou instalací 3.3.5a: všech 376 vzhledů má model v datech, každý přestavěný
archiv nástroj porovnal s originálem a ve výsledku je všech 82 modelů nových jednotek a nepřátel (i se
soubory `.skin`) a namátkou 39 souborů (zvuky a hudba z addonu, modely efektů, zbraně nepřátel).
**Neověřeno:** hra spuštěná nad zmenšeným klientem. Na to je potřeba přeložený klient.

### Co ve hře zkoušet

- Spustit hru nad zmenšeným klientem (v `nastaveni.bat` dočasně `WOW_INSTALL` na `klient\WoW`, nebo
  rozbalený balíček) a projít jednotky všech ras, vlny 11 až 30 a oba nové bosse: žádný tvor není
  bez modelu nebo bílý (chybějící textura), zvuky a hudba hrají.
- Kontrola záznamem čtení (`tools/klient/CTI_ME.md`): klient s `WOW_READ_TRACE` zapíše, které soubory
  hledal, `node tools/klient/zmensit_klienta.js --chybi <záznam>` vypíše ty, které zmenšený klient
  nemá a plná instalace ano.

## 2. 12. 2026 (17) – Adam: nepřátelé podle datadisků, bossové Fel Reaver a Sindragosa

### Co se změnilo

Čtvrtá fáze úprav vzhledu z dat 3.3.5a (backlog 21). Mění se jen vzhled, jména, efekty, zvuky a hudba:
životy, poškození, počty, rychlosti a vlastnosti vln i mechaniky bossů mají stejná čísla jako dřív.

- **Vlny 1 až 10** zůstávají (tvorové Azerothu, boss Velký kodo).
- **Vlny 11 až 19 jsou démoni z Outlandu**, boss vlny 20 je **Fel Reaver**.
- **Vlny 21 až 29 jsou nemrtví z Northrendu**, boss vlny 30 je **Sindragosa**.

| Vlna | Dřív | Teď |
|---|---|---|
| 11 | Kentauři + léčitelé | Gan'argové + léčitelé (Gan'arg Tinkerer) |
| 12 | Harpyje (rychlé) | Pekelní psi (rychlí) |
| 13 | Bazilišci + assassini | Voidwalkeři + assassini |
| 14 | Škorpidi (minibossové, odolní magii) | Doomguardi |
| 15 | Satyrové + štítonoši | Wrathguardi + štítonoši (Eredar Warder) |
| 16 | Pavouci (hejno) | Impové (hejno) |
| 17 | Trollové (regenerace) + assassini | Sukuby (regenerace) + assassini |
| 18 | Zemní elementálové (minibossové, rozpad) | Abyssalové |
| 19 | Furbolgové (zuřivost) | Felguardi (zuřivost) |
| 20 | BOSS: Goblinský drtič | **BOSS: Fel Reaver** |
| 21 | Nagy + léčitelé + štítonoši | Vargulové + léčitelky (Val'kyr) + štítonoši (Vargul Runecaster) |
| 22 | Worgové (zuřivost, rychlí) + assassini | Geistové |
| 23 | Kostlivci (rozpad) | Kostění pavouci (rozpad) |
| 24 | Ohniví elementálové (minibossové, rozpad) | Mraziví přízraci (Cold Wraith) |
| 25 | Kamenní golemové (brnění, pomalí) | Kryptoví lordi |
| 26 | Kentauři: kontrolní mix | Pohroma: kontrolní mix (ghúlové z Northrendu, Val'kyr, vargulové, geistové) |
| 27 | Dráčci (hejno, rychlí) + assassini | Gargoyly |
| 28 | Ogří mágové (minibossové) | San'layn (princové krve) |
| 29 | Výběr ze všeho + kolos | totéž z nemrtvých: ghúlové, Val'kyr, vargulové, geistové, kostění pavouci a morový kolos |
| 30 | BOSS: Černý drak | **BOSS: Sindragosa** |

**Fel Reaver (vlna 20):** model Fel Reavera z Hellfire Peninsula, vysoký 13 yardů. Mechaniky jsou stejné,
jen pekelné: Raketová salva je **Pekelná salva** (z nebe padají zelené ohnivé koule a vybuchují zeleně),
Plamenomet je **Pekelný plamen** (zelené plameny), Miny jsou **Pekelné miny**, Přehřátí zůstává. Boj začne
rohem Fel Reavera a hraje bojová hudba Outlandu; salva má zvuk pekelného děla a při přehřátí houká
poplach Fel Reavera.

**Sindragosa (vlna 30):** model Sindragosy z Icecrown Citadel, rozpětí křídel 24 yardů. Ohnivý dech je
**Mrazivý dech** (dech frost wyrma, výseč na konci vybuchne ledem) a místo ohnivých louží po něm zůstává
zmrzlá zem; Hluboký dech zasype pruh ledem; Dráčata jsou **Mláďata** (malí frost wyrmové). Boj začne
hlasem Sindragosy, hudba z Icecrown Citadel zůstala.

**Ostatní:**

- Nepřátelé, jejichž model zbraň v sobě nemá, ji drží v ruce: Felguard obouruční sekeru, Wrathguard dva
  meče, Gan'argové kladiva, Vargul palcát, Val'kyr obouruční palici, vargulští štítonoši hole, Eredar
  Warder a princ San'layn meč.
- Tooltip nepřítele ukazuje typ Demon nebo Undead.
- Ogří mágové byli po převodu vysocí 9,5 yardu; minibossové jsou teď vysocí 4,2 až 5 yardů, kolos 6,5.
- V logu poškození mají mechaniky bossů jména Fel Cannon Blast, Fel Flames, Fel Explosion, Frost
  Breath, Frost Bomb a Freezing Ground.
- Tester, skok na vlnu: v nabídce jsou nová jména bossů.

### Jak to funguje

- **Data:** nový soubor `data/sql/db-world/hd_23_nepratele_wotlk_17.sql` přepíše jména, typ, vzhled
  a velikost šablon 90031 až 90065 a bossů 90011 a 90012, přidá jim zbraně, přejmenuje vlny a mechaniky
  bossů. Server si ho nahraje sám při startu; jde spustit opakovaně. `hd_01` a `hd_02` se nemění.
- **Dvě nové šablony:** 90053 Scourge Ghoul (hlavní nepřítel vln 26 a 29) a 90066 Frostbrood Spawn
  (mláďata Sindragosy). Vlny 26 a 29 dřív braly nepřátele z vln 9 až 19, teď mají skupiny jen
  z nemrtvých (`hd_wave_group`); počty, vlastnosti a procenta skupin jsou stejné.
- **Velikost** (`DisplayScale`) je dopočítaná z rozměrů modelu v `CreatureModelData.dbc` na výšku
  v yardech, která je u každé šablony v komentáři SQL. Žádný z modelů nepoužívá jednotka hráče.
- **Efekty mechanik na zemi** kreslí klient podle písmene u obrazce (`hd_boss.cpp` → `telegraphs.rs`).
  Přibyla čtyři: `G` pekelná střela z nebe, `E` pekelné plameny, `I` led po celém obrazci, `C` zmrzlá
  zem. Původní ohnivá (`R`, `F`, `D`, `P`) v klientovi zůstala.
- **Zvuky a hudba** bossů: tabulky `FILES` a `BOSS` v `addon/HeroDefense/Sounds.lua`.
- Čísla kouzel pro dech a jména v logu: `HD_SPELL_BOSS_*` v `hd_defs.h`.

### Co udělat po stažení

1. Přeložit a nainstalovat server (`hd_boss.cpp`, `hd_defs.h`, `hd_gossip.cpp`). Nepřátele si databáze
   přepíše při startu.
2. **Přeložit klienta.** Se starým klientem by Pekelná salva, Pekelný plamen, oba dechy a zmrzlá zem
   měly na zemi jen varovný obrazec bez efektu.
3. Addon se zkopíruje sám (`Spustit klienta.bat`).
4. Zmenšený klient s novými modely nepřátel: changelog 18.

SQL prošlo na zkušební databázi (MariaDB, po `hd_01`, `hd_02`, `hd_20` a `hd_22`, dvakrát po sobě): každá
vlna a skupina má šablonu se skriptem `hd_enemy` a každý vzhled řádek v `creature_model_info`. Zdrojáky
serveru prošly kontrolou překladačem (clang, jen syntaxe), addon `luac`, klient `cargo check`. Modely,
efekty a zvuky jsou ověřené v DBC 3.3.5a. **Ve hře neověřeno**, nikdo to neviděl ani neslyšel.

### Co ve hře zkoušet

- Tester, skok na vlny 11 až 19 a 21 až 29: nepřátelé se objeví, jdou po trase, mají přiměřenou
  velikost, zbraň v ruce a animaci chůze a útoku. Gargoyly a Val'kyr jdou po zemi (nelétají).
- Vlny s rozpadem (18, 23, 24): z padlého vzniknou menší kusy téhož modelu.
- Léčitelé (Gan'arg Tinkerer, Val'kyr) a štítonoši (Eredar Warder, Vargul Runecaster): léčení a štít
  jsou vidět jako dřív.
- Boss 20: velikost na dráze a v aréně, zelené koule a výbuchy salvy, zelené plameny, miny, hoření při
  přehřátí, roh na začátku a hudba (`/hdmusic 20`).
- Boss 30: velikost (křídla), dech z tlamy a led ve výseči, zmrzlá zem (ubírá jako dřív ohnivá louže),
  Hluboký dech a přelet, Mláďata, hlas na začátku a hudba (`/hdmusic 30`).
- Zvuky mechanik na zkoušku: `/hdsound BossRockets`, `BossFlame`, `BossOverheat`, `BossBreath`,
  `BossDeep`, `BossWhelps`.

## 2. 12. 2026 (16) – Adam: modely jednotek z TBC a WotLK, vylepšení je vidět

### Co se změnilo

Třetí fáze úprav vzhledu z dat 3.3.5a (backlog 20). Mění se jen vzhled a velikost jednotek: ceny,
poškození, životy, schopnosti ani zbraně v rukou se nemění.

- **V každé z 36 linií má každá úroveň (T1, T2, T3A, T3B) jiný model nebo jinou barvu modelu.**
  Dřív měly některé linie na všech úrovních stejný model a lišily se jen velikostí (wisp, chiméra,
  frost wyrm, wight).
- **Vylepšení je znát:** vyšší úroveň má těžší zbroj, jinou barvu, nebo jiný model, a je o něco větší
  (postavy T2 +8 %, T3 +16 %).
- Kde to šlo, je model z TBC nebo WotLK. Kopírovat model a přebarvovat ho v klientovi nebylo potřeba:
  pro každou úroveň se v datech 3.3.5a našel jiný model nebo jiná barva.
- **Dvě přejmenování** (jméno sedí k novému modelu): Mrazivá studna → **Mrazivá víla**, Jedová
  studna → **Jedovatá dryáda**.

**Opravené velikosti a modely** (rozbil je převod z 1.12, čísla vzhledů ukazují v 3.3.5a jinam nebo
mají jiné měřítko):

- Massive Abomination byla vysoká 18 yardů (vzhled Patchwerka má v datech měřítko 4), teď 5,4.
- Těžební stroj se ukazoval jako bažinná příšera a Krvavá pila jako vzdušný elementál. Teď sklízecí
  golem a shredder v jiné barvě.
- Bouřný a Jedový jezdec (wyverna široká 12,7 yardu, teď 8,5), Hadí stráž a Břitvoocas (naga vysoká
  5 až 6 yardů, teď 3,4), několik murloků (některé T2 a T3 byly menší než T1, jiné 3 yardy vysoké).

| Linie (T1 → T2 → T3A / T3B) | Vzhled |
|---|---|
| **Human** | |
| Puškař → Ostrostřelec → Odstřelovač / Kulometčík | trpaslík z Valiance Keep → lovec wyrmů 7. legie → střelec ze Skybreakeru / puškař ze Skybreakeru |
| Kněz → Biskup → Světice / Inkvizitor | léčitel Argent Crusade → vikář ze Skybreakeru → vikářka ze Skybreakeru / inkvizitor 7. legie |
| Mechano-tank → Parní tank → Obléhací stroj / Plamenomet | pavoučí tank z WotLK (zelený) → parní tank z Ironforge → obléhací stroj z Wintergraspu / pavoučí tank (červený) |
| Kapitán → Velitel → Ochránce / Generál | důstojník z Valiance Keep → velitel čety ze Skybreakeru → Vindicator ze Skybreakeru / vrchní velitel 7. legie |
| Mág bouře → Arcimág bouře → Kritický mág / Bouřlivec | mág Kirin Tor → bojový mág Kirin Tor → arcimág Pentarus / arcimág Koreln |
| Mrazivý mág → Ledový mág → Mrazík / Ledová bouře | čarodějka z Dalaranu → mágyně Kirin Tor → arcimágyně Modera / čarodějka ze Skybreakeru (celá linie jsou ženy, od mágů bouře se liší na první pohled) |
| Šermíř → Mistr meče → Duelant / Berserker | pěšák z Valiance Keep → pěšák 7. legie → Dreadblade ze Skybreakeru / seržant ze Skybreakeru |
| **Night Elf** | |
| Sentinel → Elitní Sentinel → Strážkyně měsíce / Stopařka | strážkyně ze Stars' Rest → strážkyně 7. legie → hierofantka ze Skybreakeru / hraničářka Aliance |
| Wisp → Pradávný wisp → Mrazivá víla / Jedovatá dryáda | wisp → červený wisp → ledová nymfa z Northrendu / zkažená dryáda |
| Lovkyně → Lovkyně s glévou → Dvojitá gléva / Rotující gléva | lovkyně → strážkyně z Northrendu → velitelka (Saia Azuresteel) / strážkyně vězení (Warden) |
| Moonkin → Moonkin bojovník → Zatmění / Hvězdný déšť | moonkin forma druida → moonkin forma taurena → divoký owlbeast / zuřivý owlbeast |
| Treant → Starý treant → Strážce háje / Jedovatý treant | treant → uschlý treant → krystalový prastarý ochránce z Crystalsong Forest / nemocný treant |
| Chiméra → Dospělá chiméra → Kyselinová chiméra / Bouřná chiméra | chiméra → fialová chiméra z Outlandu → zelená chiméra z Outlandu / ledová chiméra |
| Medvědí druid → Druid drápů → Zuřivý medvěd / Druid Cenaria | medvědí forma druida → černá → fialová / Keeper of the Grove |
| **Orc** | |
| Vrhač seker → Berserker vrhač → Krvavý vrhač / Jedovatý vrhač | troll → vrhač seker Kor'kronu → lesní troll Amani / ledový troll Drakkari |
| Šaman → Starší šaman → Šaman země / Šaman krve | věštkyně Kor'kronu → Far Seer → tauren Kor'kronu / šaman v Thrallově zbroji |
| Golem → Těžký golem → Lávový golem / Rozbíječ | kamenný golem → železný golem z Northrendu → lávový golem / železný golem s dělem |
| Temný mág → Mág stínů → Mág smrti / Pán duchů | černokněžník Blackrocku → fel ork (Shadowmoon Summoner) → nekrolyt Kor'kronu (nemrtvý) / velký černokněžník Nethekurse |
| Grunt → Blademaster → Mistr čepele / Krvavý berserker | strážce Warsongu → Mag'har → zbroj Garroshe / Kor'kron Reaver |
| Tauren → Tauren válečník → Náčelník / Ničitel | tauren → strážce karavan Warsongu → zbroj Cairna / taunka Kor'kronu |
| Wind Rider → Elitní jezdec → Bouřný jezdec / Jedový jezdec | wyverna → obrněná wyverna → modrá obrněná (Kor'kron) / žlutě obrněná |
| **Undead** | |
| Skeletal Warrior → Reaver → Commander / Berserker | kostlivec → kostlivec z Northrendu → kostěný strážce (model Lorda Marrowgara, zmenšený) / červený kostlivec |
| Necromancer → Elite Necromancer → Gul'dan / Kel'Thuzad | nekromant → nekromant z Northrendu (zelený) → Gul'dan / Kel'Thuzad |
| Banshee → Elite Banshee → Cursed Spirit / Vengeful Spirit | banshee → fialová banshee → krvavý stín (Soul Horror) / zelená banshee z Northrendu |
| Abomination → Huge → Massive / Rotting Abomination | abominace → modrošedá → šedá (Patchwerk) / černozelená |
| Flesh Hurler → Flesh Giant → Rotting Flesh Giant / Burning Flesh Titan | wight → masový obr (Grobbulus) → modrozelený masový obr / Thaddius |
| Dark Priest → Elite Dark Priest → Dark Cleric / Undead Bishop | tři nemrtví kněží, každý v jiném rouchu / nekrolord z Naxxramasu (fialový) |
| Young Frost Wyrm → Frost Wyrm → Dark Frost Wyrm / Chilling Frost Wyrm | mládě frost wyrma → wyrm bez ledu (Teribus) → červený wyrm z Northrendu / Sapphiron |
| **Murlok** | |
| Síťař → Lovec → Lovec do sítí / Ostnatá síť | murlok zelený → oranžový → modrý / bílý |
| Věštec → Starší věštec → Přílivový věštec / Věštec hlubin | murlok modrý → bílý → gorlok ze Sholazar Basin světle modrý / černý |
| Jedovatec → Plíživec → Paralyzér / Morový plíživec | murlok modrý → šedý → oranžový / šedý gorlok |
| Harpunář → Starý harpunář → Trojzubec / Lovec přílivu | murlok zelený → šedý → modrý / červený gorlok |
| Přivolávač přílivu → Přílivový šaman → Vodní smršť / Bouřný přivolávač | murlok zelený → bílý → modrý / žlutý gorlok |
| Naga Myrmidon → Naga bojovník → Hadí stráž / Břitvoocas | naga → naga → naga z TBC ve zbroji / Naga Lord |
| Naga Siréna → Naga čarodějka → Mořská čarodějnice / Siréna hlubin | siréna → siréna → naga z TBC ve zbroji / siréna |
| **The Venture Co.** | |
| Skřetí trhač → Těžký trhač → Těžební stroj / Krvavá pila | shredder → shredder z Wintergraspu → sklízecí golem / shredder z Wintergraspu v jiné barvě |

Přivolaní pomocníci (Soldier, Shield Soldier, Swordsman, Kodo, Ent, Skeletal Archer, Infernal, TNT)
mají vzhled jako dřív.

### Jak to funguje

- Každá varianta má v `tools/data/gen_units.js` vlastní `display` (číslo vzhledu
  z `CreatureDisplayInfo.dbc`) a `scale`; z generátoru je `hd_20_jednotky.sql`, které modely zapíše do
  `creature_template_model`. Server si soubor nahraje sám při startu.
- Velikost je dopočítaná z dat klienta, ne odhadnutá: u postav (lidé, elfové, orkové, nemrtví kněží)
  velikost rasy × 1 / 1,08 / 1,16 a děleno měřítkem, které má vzhled sám v datech; u tvorů a strojů
  tak, aby měl model zadanou výšku nebo šířku v yardech (rozměr z `CreatureModelData.dbc`). Proto
  jsou čísla `scale` nekulatá.
- Každý vzhled má řádek v `creature_model_info` (bez něj by se jednotka nepostavila). U tří vzhledů
  server náhodně střídá dvojici (`DisplayID_Other_Gender`): Tauren T1 je býk nebo kráva a Necromancer
  T1 má dvě tváře (obojí jako dřív), Krvavý vrhač dvě podoby téhož trolla. Mágové Kirin Tor mají
  vzhledy bez této vazby, jinak by si mág bouře a mrazivý mág T1 mohli být k nerozeznání.

### Co udělat po stažení

1. Server: stačí restart, jednotky si databáze přepíše při startu (`hd_20_jednotky.sql`). Překládat
   kvůli této fázi není potřeba (C++ se neměnilo); změny 14 a 15 překlad chtějí.
2. Klient: plný klient 3.3.5a všechny modely má. **Zmenšený klient** s novými modely jednotek:
   changelog 18.

Generátor proběhl a všech 144 vzhledů je ověřených v `CreatureDisplayInfo.dbc`, `CreatureModelData.dbc`
a v `creature_model_info`. **Ve hře neověřeno**, modely nikdo neviděl: vybrané jsou podle jmen
modelů, textur a NPC, která je nosí.

### Co ve hře zkoušet

- `DEV;build` nebo zátěžový test se všemi liniemi: každá jednotka se postaví, stojí na zemi (ne
  v ní ani nad ní), má zbraň v ruce a přiměřenou velikost vedle hrdiny. Vylepšení T1 → T2 → T3 je
  na první pohled znát.
- Zvlášť: Skeletal Commander (kostěný strážce), Burning Flesh Titan, Kel'Thuzad a frost wyrmové
  (velké modely, jestli nezakrývají sousední pole), Obléhací stroj, Mrazivá víla a Jedovatá dryáda.
- Jednotky s jiným typem modelu než dřív (gorlokové, víla, dryáda, kostěný strážce, sklízecí golem,
  obléhací stroj): animace útoku a sesílání. Když model animaci nemá, jednotka při útoku jen stojí;
  takový model vyměníme.
- Stopa jednotky na mřížce a výběr kliknutím u větších modelů.

## 2. 12. 2026 (15) – Adam: efekty kouzel z 3.3.5a (střely jednotek, léčení, zmrazení, Earth Shield)

### Co se změnilo

Druhá fáze úprav vzhledu z dat 3.3.5a (backlog 19). Mění se jen vzhled: poškození, léčení, dosahy
ani časy útoků se nemění. Kde 3.3.5a hezčí efekt nemá, zůstal původní.

**Střely jednotek** (dřív většinou šíp z Multi-Shot nebo balvan):

| Jednotky | Nová střela |
|---|---|
| Puškař, Ostrostřelec, Kulometčík | kulka (Shoot Gun) |
| Odstřelovač | Kill Shot |
| Strážkyně měsíce / Stopařka | ledový šíp / ohnivý šíp (Sentinel a Elitní Sentinel obyčejný šíp) |
| Lovkyně, Lovkyně s glévou, Rotující gléva | gléva nočních elfů (dřív sekera) |
| Dvojitá gléva | Illidanova válečná gléva |
| Mechano-tank, Parní tank | střela obléhacího tanku s oblakem prachu |
| Obléhací stroj, Lávový golem | hořící koule (Demolisher z Wintergraspu) |
| Plamenomet | střela goblinského děla s výbuchem |
| Golem, Těžký golem, Rozbíječ | kámen, který se při dopadu rozletí |
| Inkvizitor | světelná střela Penance (dřív záblesk Smite bez střely) |
| Mág smrti / Pán duchů | Death Coil / duch z Haunt |
| Gul'dan | Chaos Bolt |
| Banshee, Elite Banshee, Cursed Spirit, Vengeful Spirit | duch z Haunt (dřív Shadow Bolt) |
| Flesh Hurler, Flesh Giant, Rotting Flesh Giant | morový sud |
| Burning Flesh Titan | Pyroblast |
| Síťař a jeho vylepšení | oštěp (dřív kámen bez viditelné střely) |
| Harpunář a jeho vylepšení | harpuna |

**Ostatní:**

- **Starfall** (Strážkyně měsíce, Hvězdný déšť): padající hvězdy ze Starfall 3.3.5a (dřív záblesk
  Starfire).
- **Léčení léčitelů podle rasy:** Human Penance (světelná střela k léčenému), Night Elf Nourish, Orc
  Healing Wave, Undead duše z Haunt, Murlok Riptide. Dřív všichni Lesser Heal.
- **Zmrazení** (Frost Nova hrdiny i jednotek, pasti, talenty, Chilling Frost Wyrm): nepřítel je
  v ledovém bloku z Deep Freeze (dřív led u nohou).
- **Earth Shield Shamana:** kameny kroužící kolem cíle a správné jméno aury (dřív bublina a jméno
  Power Word: Shield).
- **Flesh explosion abominací:** Corpse Explosion z 3.3.5a.
- **Hrdinové:** Last Stand má efekt (v datech žádný neměl, bere Enraged Regeneration), Shield Wall
  štíty ze Shield Block místo záblesku obranného postoje. Ostatní kouzla hrdinů už efekty 3.3.5a
  mají: klient je bere z čísla kouzla a 3.3.5a je u všech ranků sjednotilo, takže hezčí verze
  téhož kouzla v datech není.

### Jak to funguje

- Střely a Starfall jsou čísla kouzel v `tools/data/gen_units.js` (`proj`, `spell` schopnosti), ze
  kterých klient bere jen vizuál; z generátoru je `hd_20_jednotky.sql`. Vybraná jsou jen kouzla bez
  řádku `SpellMissile` (balistická střela by chtěla v paketu míření, které server neposílá)
  a u fyzických jednotek fyzická (podle školy kouzla jednotka hází, nebo sesílá).
- Rychlost nových obléhacích střel a Illidanovy glévy je přepsaná na rychlost střel, které
  nahradily (`HD_SPELL_SPEEDS` v `hd_spells.cpp` a stejná tabulka v klientovi
  `benilla-formats/src/spells/hero_defense.rs`), aby zásah přišel stejně jako dřív. Ostatní nové
  střely mají rychlost z dat (kulka 30 jako šíp, Kill Shot, Penance a šípy 40, oštěp 18, harpuna 20).
- Léčení: `HdUnitHealSpell(linie)` v `hd_defs.h` (rasa = linie / 7), volá ho `hd_towerAI::Heal`.
- Zmrazení a Earth Shield jsou neškodné aury (`HD_VISUAL_FREEZE` 44572, `HD_VISUAL_EARTH_SHIELD`
  974, obě v `HD_VISUAL_AURAS` serveru); klient jim v `hero_defense.rs` dává jméno a popisek.
- Efekty kouzel hrdinů: tabulka `HD_SPELL_VISUALS` v klientovi (`hero_defense.rs`) přepíše řádek
  `SpellVisual` kouzla.

### Co udělat po stažení

1. Přeložit a nainstalovat server. Jednotky si databáze přepíše při startu (`hd_20_jednotky.sql`).
2. **Přeložit klienta** (`cargo build` nebo `Aktualizovat WotLK.bat`): tabulky rychlostí střel, aur
   a efektů hrdinů jsou v něm. Se starým klientem by obléhací střely a Illidanova gléva letěly jinak
   rychle, než počítá server (zásah dřív nebo později než dopad), a zmrazení a Earth Shield by měly
   původní jméno aury.
3. Zmenšený klient všechny modely efektů kouzel má, kvůli této fázi ho znovu vyrábět není potřeba.

Zdrojáky modulu prošly kontrolou překladačem (clang, jen syntaxe, všech 35 souborů), `benilla-formats`
prošel `cargo check`. Všechna čísla kouzel a jejich efekty jsou ověřené v `Spell.dbc`,
`SpellVisual.dbc` a `SpellVisualKit.dbc` 3.3.5a. **Ve hře neověřeno**, efekty nikdo neviděl.

### Co ve hře zkoušet

- Zátěžový test nebo stavba jednotek z tabulky výše: střela je vidět, letí od jednotky k cíli
  a zásah přijde s dopadem. Zvlášť tanky a golemové (přepsaná rychlost) a Síťař (dřív bez střely).
- Jednotka u střelby dělá stejnou animaci jako dřív (střelci hází nebo střílí, mágové sesílají).
- Léčitelé všech pěti ras: efekt léčení je vidět na léčeném.
- Zmrazení (Mrazík, Frost Nova mága, Frost Trap s talentem): ledový blok sedí na nepříteli a zmizí
  s koncem zmrazení. Velikost bloku u malých a velkých nepřátel.
- Earth Shield Shamana, Last Stand a Shield Wall Warriora.

## 2. 12. 2026 (14) – Adam: zvuky vlny a bossů, hudba při bossovi, Healing Wave jako Chain Heal

### Co se změnilo

První fáze úprav vzhledu a zvuku z dat 3.3.5a (backlog 19 až 22 popisuje zbytek).

- **Posledních 10 s stavební fáze:** zvuk kontroly připravenosti (ready check).
- **Začátek vlny:** válečný roh.
- **Začátek boje s bossem:** řev bosse a hudba boje, každému bossovi jiná. Hraje dokola, dokud boss
  nepadne nebo nedojde k hradu.

  | Vlna | Boss | Řev | Hudba |
  |---|---|---|---|
  | 10 | Velký kodo | kodo | Zul'Aman, bubny boje (`ZA_zulaman_BTL11`) |
  | 20 | Goblinský drtič | drtič | Ulduar, boj před branami (`ur_ulduarraidextaction01`) |
  | 30 | Černý drak | drak | Icecrown Citadel, Sindragosa (`ir_sindragosa`) |

- **Mechaniky bossů mají zvuk** na začátku varování: Charge (rozběh), Slam (otřes), Boulder Shower
  (dopad balvanu), Raketová salva, Plamenomet, Miny (výstřel moždíře), Přehřátí (parní píšťala),
  Ohnivý dech, Hluboký dech (dračí řev), Dráčata.
- **Healing Wave Restoration Shamana vypadá jako Chain Heal:** jeden léčivý paprsek od šamana na
  nejvíc zraněného a dál z cíle na cíl přes všechny léčené. Dřív měl každý cíl jen záblesk.
- `/hdsound jméno` zahraje zvuk na zkoušku (`Ready`, `Wave`, `BossCharge`…), `/hdmusic 10` (20, 30)
  pustí hudbu bosse, `/hdmusic` ji vypne.

### Jak to funguje

- Zvuky: server pošle `SND;jméno` (`HdGame::Sound` všem hráčům hry; mechaniky bossů hrdinům
  v dosahu, `HdBossSound` v `hd_boss.cpp`). Addon (`Sounds.lua`) má tabulku jméno → soubor v datech
  hry a přehraje ho `PlaySoundFile`; jméno mimo tabulku je dál vlastní WAV ze složky `Sounds`.
- Boss: addon čte stav hry (`S;…`, pole boss a číslo vlny). Když boss běží, pustí `PlayMusic`
  s hudbou podle čísla vlny a zahraje řev; když boss skončí, zavolá `StopMusic`. Server kvůli hudbě
  neposílá nic, takže ji vypne každý konec bosse (smrt, hrad, konec hry) i odchod z oblasti hry
  (5 s bez stavu hry). Hlasitost řídí posuvník Hudba.
- Healing Wave: `HdSendSpellGoChain` (`hd_compat.cpp`) pošle jeden `SMSG_SPELL_GO` kouzla Chain Heal
  (1064) se seznamem léčených v pořadí; klient mezi nimi nakreslí paprsek (kouzlo má v `SpellVisual`
  řetězový efekt). Léčení a jeho zápis v logu zůstávají Healing Wave.
- Cesty ke zvukům a hudbě jsou v `Sounds.lua` celé v jednom řetězci: nástroj zmenšeného klienta je
  tam hledá a soubory nechá v datech. Všech 20 cest je v `SoundEntries.dbc` 3.3.5a.

### Co udělat po stažení

1. Přeložit a nainstalovat server. Klient se nepřekládá, addon se zkopíruje při `Spustit klienta.bat`.
2. Hráči s balíčkem (11): bez nového addonu neuslyší nic z toho. S novým addonem a starým zmenšeným
   klientem uslyší zvuky z `Sound\Spells` a `Sound\Interface`, které má celé (ready check, roh,
   většina mechanik), a nejspíš i řev bossů (zvuky tvorů hry v něm jsou). Hudbu bossů, parní píšťalu
   a moždíř až se znovu vyrobeným zmenšeným klientem (backlog 22). Hráč s plnou instalací má vše.

Zdrojáky modulu prošly kontrolou překladačem (clang, jen syntaxe, všech 35 souborů), `Sounds.lua`
kontrolou `luac`. Celý server přeložený nebyl. **Ve hře neověřeno**, zvuky a hudbu nikdo neslyšel:
vybrané jsou podle názvů v datech.

### Co ve hře zkoušet

- `/hdmusic 10`, `/hdmusic 20`, `/hdmusic 30`, `/hdmusic`: hraje hudba, je slyšet a jde vypnout.
  `/hdsound Ready`, `/hdsound Wave` a `/hdsound BossCharge` až `BossWhelps`: zvuk se hodí a není moc
  hlasitý ani tichý.
- Hra: zvuk 10 s před vlnou, roh na začátku vlny. Po READY všech hráčů jen roh.
- Boss (vlna 10, 20, 30): řev a hudba na začátku, zvuky mechanik, hudba skončí se smrtí bosse
  i když boss dojde k hradu. Běžná hudba oblasti se pak vrátí.
- Restoration Shaman: Healing Wave kreslí paprsek přes všechny léčené, hodnoty léčení jako dřív.

## 2. 12. 2026 (13) – Adam: boss jde po nejbližším hrdinovi, Taunt Warriora platí i na bosse

### Co se změnilo

Bod 70 společného backlogu (`HERO_DEFENSE_BACKLOG.md` verze 1.12) podle Adamova upřesnění z 2. 12.:
boss nejde po hrdinovi s nejvyšším poškozením, ale vždy po nejbližším. Platí pro všechny tři bosse
(vlny 10, 20 a 30).

- **Boss jde vždy po nejbližším hrdinovi.** Do 60 yardů od sebe si vybere nejbližšího živého hrdinu
  a jde po něm. Když se k němu jiný hrdina dostane aspoň o 3 yardy blíž, přejde na něj. Když v dosahu
  žádný hrdina není, jde dál po cestě k hradu.
- **Boss už cíl „neresetuje“.** Dřív po každé své schopnosti (Charge, Slam, kameny…) cíl pustil
  a nový hledal jen do 15 yardů; hrdina, který stál dál (typicky střelec nebo ten, kdo uhnul ze
  značky), ho ztratil a boss odešel k hradu. Teď mu cíl po schopnosti zůstává.
- **Taunt Warriora platí i na bosse.** Challenging Shout drží bosse na Warriorovi 12 s bez ohledu na
  to, kdo je blíž (s vylepšením Trvání déle). Na bossovi je po tu dobu vidět ikona kouzla
  s odpočtem. Po skončení jde boss zase po nejbližším hrdinovi. Dřív výkřik na bosse neplatil vůbec.
- **Jednotek si boss nevšímá.** Do boje s bossem chodí jen hrdinové (od 17. 11.), v kódu ale zůstalo
  hledání jednotek a provokace tankových jednotek a vojáků. Boss teď útočí jen na hrdiny a jednotky
  ho nevyprovokují. Pomocníků bosse (dráčata) se změna netýká.
- **Hrdinu v aréně boss nechá být.** Hrdina na plošině nebo rampě kterékoli arény pro bosse není cíl:
  boss patří na pláň u hradu a na svou cestu, do arény by šel skálou. Dřív šel za hrdinou kamkoli.

### Jak to funguje

- `hd_enemyAI::BossTarget` (`hd_enemy.cpp`): hrdina, se kterým má boss právě bojovat. Nejdřív ten,
  kdo ho vyprovokoval (`m_bossTaunter`, dokud běží `m_bossTauntMs`), jinak nejbližší do
  `HD_BOSS_AGGRO` (60 yd, stejně jako dosah mechanik `HD_BOSS_MECH_RANGE`). Současný cíl pustí, až
  když je jiný hrdina aspoň o `HD_BOSS_SWITCH` (3 yd) blíž, jinak by si ho dva hrdinové u sebe
  přehazovali každým krokem. Hrdina musí být živý, ve hře, do 60 yd a mimo oblast všech arén
  (`HdArena::InArea`).
- `UpdateFight`: u bosse se cíl každý tik porovná s `BossTarget`; když vyjde jiný hrdina nebo nikdo,
  starý cíl pustí a nového převezme stejnou cestou jako po boji (`FindTarget` u bosse vrací
  `BossTarget`). Vodítko boss nemá (`HD_BOSS_LEASH` zrušeno, `HD_BOSS_AGGRO` 15 → 60).
- `HdBossMechanics::Finish` (`hd_boss.cpp`) už nemaže `m_fightTarget`; po cestě k hradu pošle bosse,
  jen když žádný cíl nemá.
- Taunt: `HD_HE_TAUNT` (`hd_enemy_effects.cpp`) u bosse volá `Taunt(hrdina, HD_BOSS_TAUNT_MS)`
  (12 000 ms, násobí se vylepšením Trvání) a auře kouzla na bossovi nastaví stejnou dobu, aby
  ikona s odpočtem seděla. Čas provokace běží i během mechanik bosse. `HdEnemyTaunt` jednotek
  a vojáků předává dobu 0 a boss ji ignoruje.

### Co udělat po stažení

Přeložit a nainstalovat server. Databáze ani klient se nemění.

Popis kouzla Challenging Shout v klientovi dál říká „Nepratele do 10 yd utoci 6 s jen na tebe“;
o bossovi (12 s) v něm nic není. Popis je v `tools/data/spells.csv` a v generovaném souboru klienta,
změna znamená pustit generátor kouzel a přeložit klienta.

Server přeložil a změny ve hře vyzkoušel Adam 2. 12. („funguje to“). Které z bodů níže přesně
prošel, zapsané není.

### Co ve hře zkoušet

- Sólo: boss si hrdiny všimne z dálky (60 yd), po každé schopnosti jde dál po něm, i když hrdina
  stojí dál než 15 yd.
- Ve dvou: boss jde po bližším hrdinovi; když se hrdinové vymění (druhý přijde o víc než 3 yd blíž),
  přejde na druhého.
- Warrior: Challenging Shout do 10 yd od bosse ho na 12 s přetáhne, i když je druhý hrdina blíž; na
  bossovi je ikona kouzla s odpočtem 12 s. Po skončení jde boss po nejbližším.
- Hrdina, který vyběhne na rampu nebo do arény, přestane být cílem; když na pláni nikdo jiný není,
  boss jde k hradu.
- Dráčata Černého draka se chovají jako dřív.

## 2. 12. 2026 (12) – Adam: XP za zabití jednotkami, uprchlíci u hradu, návrat do arény, přestávka 60 s a READY

### Co se změnilo

Z prvních her na Adamově serveru (1. 12.): body 66 až 69 a 71 společného backlogu
(`HERO_DEFENSE_BACKLOG.md` verze 1.12). Bod 70 (aggro bosse) je v záznamu 13.

- **XP i za nepřátele, které zabily jen jednotky (66, chyba).** Hrdina dostával XP jen za nepřátele,
  které sám zasáhl, nebo ze kterých padl předmět. Za nepřítele, kterého zabily jen jeho jednotky,
  nedostal nic (ve verzi 1.12 to fungovalo).
- **Z uprchlíků nepadá kořist (67).** Nepřítel, který opustil arénu a jde k hradu, nedá žádný předmět
  ani žeton přehození karet, ať ho zabije kdokoli. Boss má vlastní kořist, toho se to netýká.
- **Po vlně zpět do arény (68).** Když padne poslední nepřítel vlny, hrdinové, kteří nejsou ve své
  aréně (dobíjeli uprchlíky u hradu), se přenesou k východu své arény. Kdo ve své aréně je, zůstane
  na místě. Padlý hrdina ožije ve své aréně jako dřív.
- **Přestávka 60 s a tlačítko READY (69).** Stavební fáze před první vlnou i mezi vlnami trvá 60 s
  (dřív 45 a 30 s). Pod lištou hradu je po dobu odpočtu tlačítko READY s počtem připravených
  („READY 1 / 2“). Když ho zmáčknou všichni hráči online ve hře, další vlna začne hned. Druhý stisk
  připravenost vezme zpět; jde to i příkazem `/hdready`. Ostatním se do chatu napíše, kdo je připraven.
- **Goldy za uprchlíky celé majiteli arény (71).** Uprchlíka, kterého u hradu zabije spoluhráč, má
  celého v goldech hráč, jehož aréně utekl (dřív napůl se zabijákem). Zabiják dostane jen XP.
  Hláška: „Spoluhraci zabili tvych uprchliku: N, goldy za ne mas ty: +X g“.

### Jak to funguje

- **XP:** `Player::GiveXP` v AzerothCore s obětí nic nedá, když oběť nemá majitele kořisti
  (`hasLootRecipient()`), tedy když do ní žádný hráč nedal poškození; jádro 1.12 tu podmínku nemá.
  `CreditKill` (`hd_game_combat.cpp`) proto volá `GiveXP(xp, nullptr)`. Bez oběti hláška o XP
  nejmenuje nepřítele a nepočítá se odpočatý bonus XP.
- **Uprchlík** = `CreditKill` s `fromArena` (nepřítel není v aréně, `hd_enemyAI::JustDied`). Pak se
  nevolá `RollLoot` a zabije-li ho hráč jiné arény, celé `bounty` jde majiteli arény a zabijákovi 0.
  Majiteli se započítají jeho bonusy goldů, které nezávisí na místě zabití (talent, Zlodějův měšec),
  Prosperity Spire a Hand of Midas ne. Kdo zabije svého uprchlíka sám, dostane goldy jako v aréně.
- **Návrat do arény:** `ReturnHeroes(true)` na konci obyčejné vlny (`HdGame::Update`), jen hrdinové
  mimo oblast své arény (`HdArena::InArea`). Po bossovi se dál vrací všichni (`ReturnHeroes()`).
- **READY:** addon pošle `RD`, server si hráče zapíše do `m_ready` (`ToggleReady`) a všem pošle stav
  `RD;ukázat;připraveno;hráčů;já` (`SendReady`, jinak každou sekundu s HUD). `HdGame::Update`
  v odpočtu zkouší `AllReady()` (všichni hráči online ve hře) a spustí `StartWaveAt` bez oznámení
  10 a 5 s. Se začátkem vlny se `m_ready` nuluje. Při pauze vlna nezačne. Addon: `Ready.lua`,
  tlačítko `HeroDefenseReady` je dítě lišty hradu a bannery oznámení se řadí pod něj.
- **60 s:** `hd_config` (`first_build_s`, `build_s`), soubor `hd_22_zmeny_wotlk_12.sql`; stejné jsou
  i výchozí hodnoty v kódu.

### Co udělat po stažení

1. Přeložit a nainstalovat server. Databázi si server upraví při startu sám (`hd_22_zmeny_wotlk_12.sql`).
2. Klienta není potřeba překládat. Addon se z modulu kopíruje při `Spustit klienta.bat`; hráči
   s balíčkem (11) potřebují nový balíček nebo aktualizaci, jinak tlačítko READY neuvidí (zbytek
   změn je na serveru a funguje i jim).

Server přeložil a změny ve hře vyzkoušel Adam 2. 12. („funguje to“). Které z bodů níže přesně
prošel, zapsané není.

### Co ve hře zkoušet

- Hrdina dostává XP i za nepřátele, které zabily jen jeho jednotky (stát stranou a nebít).
- Nepřítel zabitý po opuštění arény nedá předmět; v aréně kořist padá jako dřív.
- Uprchlík zabitý spoluhráčem: goldy celé majiteli arény (hláška po chvíli), zabiják jen XP.
  Vlastní uprchlík zabitý u hradu: goldy jako v aréně.
- Konec vlny: hrdina u hradu se přenese k východu své arény, hrdina ve své aréně zůstane stát.
- Přestávka 60 s před první vlnou i mezi vlnami. Tlačítko READY je vidět jen při odpočtu, ukazuje
  počet, druhý stisk ho vrátí; sólo spustí vlnu hned, ve dvou až po stisku obou.
- Banner oznámení vlny se s tlačítkem READY nepřekrývá.

## 30. 11. 2026 (11) – František: balíček hry pro hráče

### Co se změnilo

- **`Pripravit balicek.bat`** (`tools/prostredi`, kopíruje se do kořene pracovní složky jako ostatní)
  složí z hotového hráčského klienta, modulu a zmenšeného klienta (10) složku
  `<kořen>\balicek\HeroDefense` a z ní dva samorozbalovací archivy 7-Zip (bez 7-Zipu jen celý zip):
  - `HeroDefense_WotLK.exe` (asi 1,4 GB): vše včetně dat hry, na první instalaci,
  - `HeroDefense_WotLK_aktualizace.exe` (asi 60 MB): bez složky `WoW`, rozbalí se přes předchozí
    verzi.
  - V balíčku: `benilla.exe` (hráčské sestavení), modely (`hd_assets`), menu (`glue`), addon
    i se zvuky (`benilla-config\Interface\AddOns\HeroDefense`), zmenšený klient (`WoW`),
    `Hrat.bat`, návod pro hráče `CTI_ME.txt`, `vychozi_Config.wtf`, `verze.txt` (commity serveru
    a klienta). Zdroje: `tools/balicek`. Jsou v něm data Blizzardu: jen pro kamarády, nikam
    veřejně a nikdy do gitu.
  - `Pripravit balicek.bat ADRESA` přidá `adresa_serveru.txt`: hra se připojí rovnou tam
    (`WOW_HOST`). Bez ní hráč zadá adresu tlačítkem „LAN hra“.
- **`Hrat.bat`** nastaví klientovi cesty do vlastní složky (`HD_ASSETS`, `HD_GLUE`, `BENILLA_HOME`,
  `WOW_INSTALL`), takže nic nezávisí na cestách vývojářského počítače, a vynuluje `WOW_DATA`
  z jiného prostředí. Bez složky `WoW` se jednou zeptá na vlastní instalaci 3.3.5a (`Wow.exe`
  a `Data\lichking.MPQ`) a uloží ji do `wow_cesta.txt`. Před startem maže uložené šablony serveru
  (`benilla-config\Cache\WDB\*.wdb`, klient se na ně jinak serveru znovu neptá), ne když už jedna
  hra běží.
- **Výchozí nastavení nového hráče** (`vychozi_Config.wtf`, `Hrat.bat` ho nakopíruje jen při
  prvním spuštění): `realmName "AzerothCore"`. Bez něj klient po prvním přihlášení ukázal výběr
  realmu WoW („Choosing a Realm“) místo výběru hrdiny. A `movie "0"` (filmy zmenšený klient nemá).
- `realmlist.wtf` z instalace, ze které zmenšený klient vznikl, do balíčku nejde: míří na cizí
  server a klient by tam poslal jméno a heslo.

**Vyzkoušeno:** `Hrat.bat` naprázdno (místo klienta výpis proměnných) ve složce s mezerou
a závorkou v cestě: data vedle, vlastní instalace zadaná s uvozovkami a `\Data` po špatné cestě,
uložená cesta, adresa s mezerami na konci, smazání mezipaměti. Klient (vývojové sestavení, skryté
okno) s daty, modely, menu a addonem z balíčku a s čistým nastavením: přihlašovací obrazovka Hero
Defense bez okna podmínek, přihlášení, vstup do hry, hrad vykreslený modelem z balíčku, záznam
čtení bez chybějícího souboru. Hráčské `benilla.exe` je sestavení klienta `19a951194`. Archivy:
kontrola 7-Zipem (`7z t`) bez chyb, archiv aktualizace rozbalený 7-Zipem se shoduje se složkou
balíčku (78 souborů). Server nastavený do sítě podle návodu pro Adama (Hra po síti: `BindIP`
0.0.0.0, v `realmlist` adresa Radmin VPN a adresa v domácí síti), klient s daty z balíčku na tomtéž
počítači: přes adresu Radmin VPN dostal herní server na adrese Radmin VPN, přes adresu v domácí síti
i přes localhost na adrese v domácí síti, pokaždé vstoupil do hry. Účet bez práv správce, jaký
dostanou hráči (`hdtest` dočasně s gmlevel 0, `zkouska.sh`): přihlášení, lobby, start hry, první
vlna, chyby v logu serveru žádné a addon neumlčela ochrana proti zahlcení chatu (na účty správců
neplatí). Nevyzkoušené: samorozbalovací okno archivu, hra z jiného počítače.

### Co udělat po stažení

1. Nic povinného, server ani klient se nemění.
2. Kdo hostí hru pro další hráče: zkopírovat `tools\prostredi\Pripravit balicek.bat` do kořene
   pracovní složky, sestavit hráčského klienta, mít zmenšeného klienta (10) a spustit
   `Pripravit balicek.bat ADRESA`. Server musí poslouchat do sítě: v návodu pro Adama část
   Hra po síti.

## 29. 11. 2026 (10) – František: zmenšený klient 3.3.5a

### Co se změnilo

- **Zmenšený klient: 1,4 GB místo 17 GB.** Nástroj `tools/klient/zmensit_klienta.js` udělá
  z plné instalace 3.3.5a kopii jen s daty, která hra používá (jako `trim_client.js` u verze 1.12,
  pravidla jsou ale přísnější): krajina kolem Shimmering Flats, modely a zvuky tvorů, objektů
  a předmětů hry, všechny efekty kouzel, postavy ras hráčů, rozhraní, hudba a zvuky prostředí
  v dosahu hráče, `Wow.exe` kvůli Wardenu. Plná instalace zůstane beze změny, kopie vznikne
  v `klient\WoW` vedle `azerothcore`. Návod: [tools/klient/CTI_ME.md](../tools/klient/CTI_ME.md).
- Co hra z dat používá (vzhledy tvorů, objektů a předmětů, kouzla), sepíše z databáze serveru
  `tools/klient/pouziva_hra.js` do `pouziva_hra.json`. Patří k tomu i lodě a zeppeliny, které
  jezdí přes Kalimdor (server je hráči posílá, ať jsou kdekoli), i s posádkou, a vzhled opačného
  pohlaví, který server jednotkám náhodně dává (`creature_model_info`).
- Klient umí zapsat, které soubory z dat hledal (`WOW_READ_TRACE=<soubor>`, benilla `chain.rs`).
  Na zkouškách se zmenšeným klientem tak je vidět, co mu chybí
  (`zmensit_klienta.js --chybi <soubor>`).
- Návod pro Adama: zmenšený klient místo plné instalace.

**Vyzkoušeno (skryté okno klienta, zmenšený klient se záznamem čtení):**

- Hra: start, stavba jednotek, vlny 1, 9, 19 a 29, boss, ukázka varování na zemi, zátěžový test
  (112 jednotek všech linií), smrt a duch; kouzla všech 5 class (`zkouska_kouzel.js`, žádné kouzlo
  bez účinku); menu (přihlášení, výběr a tvorba hrdiny). Po opravách klient nehledal nic, co by
  plná instalace měla a zmenšený klient ne.
- Zkoušky našly, co rozbor dat nezachytil: lodě a zeppeliny (server je posílá z celé mapy), ženské
  varianty jednotek a modely místní fauny (Saltstone, Scorpid, Salt Flats Vulture). Fauna má
  v oblasti hry vypnutý spawn (`hd_14_oblast_hry.sql`), klient její modely ve dvou bězích přesto
  načítal a příčinu jsem nedohledal; zmenšený klient ji obsahuje.
- Zvuky zkoušky neověří (běží bez zvuku), u nich platí rozbor tabulek.

### Co udělat po stažení

1. Nic povinného: s plnou instalací hra běží jako dřív.
2. Kdo chce zmenšeného klienta: vezme si od Františka složku `WoW` a v `nastaveni.bat` nastaví
   `WOW_INSTALL` na ni. Po změně hry s novými modely je potřeba nová kopie (řekne changelog).
3. Klient s `WOW_READ_TRACE` je potřeba jen na zkoušky (vývojové sestavení `cargo build -p benilla`).

## 29. 11. 2026 (9) – František: oživení u Spirit Healera, tábor vykopávek za Game masterem, písmo rozhovoru

### Co se změnilo

- **Duch, kterému skončila hra, nemohl ožít.** Při odhlášení mrtvé postavy AzerothCore ducha uvolní
  sám a hra ho v běžící hře nechá u hřbitova za hradem; ožije na konci kola. Konec hry ale oživuje jen
  hráče, kteří jsou online: kdo byl při konci hry (nebo restartu serveru) offline, přihlásil se jako
  duch. Okno Release Spirit duch nemá a Spirit Healer neměl rozhovor, takže ožít nešlo.
- **Spirit Healer má standardní rozhovor Spirit Healera WoW** (menu „Return me to life.“, potvrzovací
  okno, oživení dělá jádro) a mluví i s duchem (`hd_02_npc.sql`, skript `hd_spirit_healer`). Hrdinovi
  v běžící hře neoživí: ten ožije na konci kola ve své aréně, rozhovor mu to jen řekne (server
  odmítne i samotné potvrzení oživení).
- **Bez nemoci z oživení.** Hra Resurrection Sickness nedává nikdy (háček `OnPlayerResurrect`,
  `hd_core_bridge.cpp`) a potvrzovací okno Spirit Healera ji nehlásí (addon, `GetResSicknessDuration`).
- **Tábor vykopávek je za Game masterem a otočený k hráčům.** Game master stojí 24 yd od hradu
  a dívá se od hradu ven, odkud hráči přicházejí; tábor je za ním, mezi ním a hradem
  (`hd_scenery.rs`, `HD_GAME_MASTER_DIST`). Stan má vchod s přístřeškem ke Game masterovi (model
  stanu má vchod proti své ose, napoprvé byl otočený k hradu), před vchodem je ohniště místo
  svítící lucerny, kolečko stojí u boku stanu a praporec má znak k hráčům.
- Skript NPC bez vlastního výběru v rozhovoru (Spirit Healer) už před volbou nemaže menu, takže volbu
  z menu NPC vyřídí jádro (`hd_compat.cpp`).
- **Návod pro Adama** (`docs/NAVOD_PRO_ADAMA.md`): klient a hra po síti, vlastní server od nuly
  (databáze, sestavení, nastavení, data map), postup po stažení novinek. Spouštěcí soubory pracovní
  složky jsou nově v gitu (`tools/prostredi/`, i vzor `my.ini`); zvuky addonu zůstávají mimo
  veřejný fork (`.gitignore` modulu), kopírují se z verze 1.12.
- **Volby v okně rozhovoru jsou čitelné** (zlaté, pod myší bílé). Ve 3.3.5a jsou volby tlačítka
  s černým písmem pro pergamen (`QuestFontLeft`) a tlačítko nemá `SetTextColor`, kterým je addon
  na 1.12 zesvětloval; na tmavém panelu byly černé. Addon jim dává vlastní písmo stejné velikosti
  (`Blizzard.lua`).

**Vyzkoušeno (skryté okno klienta):**

- Tvůj případ: Hdmag padl v běžící hře a odhlásil se, hru pak ukončil jiný hrdina. Hdmag se
  přihlásil jako duch u hřbitova, klik na Spirit Healera otevřel rozhovor, „Return me to life.“
  ukázalo potvrzovací okno bez nemoci (u levelu do 10 i bez ztráty trvanlivosti) a po potvrzení
  je živý s polovinou životů a bez debuffu.
- Mrtvá postava, která se odhlásí mimo běžící hru, je při dalším přihlášení živá (uvolnění při
  odhlášení ji u hřbitova oživí hned).
- Rozhovor s Game masterem (snímek): volby zlatě; nástroj bez okna: písmo voleb zlaté, pod myší
  bílé, velikost jako dřív (13), celý scénář addonu bez chyby.
- Tábor (snímky zepředu a z boku): Game master stojí před vchodem stanu, za ním hoří ohniště,
  kolečko je u boku stanu, praporec a sud po straně, v pozadí hrad; testy klienta hlídají, že tábor
  je za ním, mimo hrad a mimo cesty.

**Poznámka:** oživení u Spirit Healera dává jako ve WoW polovinu životů a bere 25 % trvanlivosti
výbavy (`DurabilityLoss.OnSpiritResurrect` ve `worldserver.conf`; potvrzovací okno to u levelu do 10
nehlásí). Hra jinak oživuje s plnými životy; když to má být i tady, stačí říct.

### Co udělat po stažení

1. Sestavit server a klienta (tábor je v klientu) a restartovat herní server: změněný
   `hd_02_npc.sql` si server při startu nahraje znovu sám.
2. Klienta spouštět přes `Spustit klienta.bat` (addon).

## 29. 11. 2026 (8) – František: chyby z hraní (backlog 5 a 9 až 18)

### Co se změnilo

- **Menu: oddělovací čáry na svém místě** (backlog 11). Funkce čáry (`HDG.Divider`, `HdCommon.lua`)
  přičítala ke svislému posunu 14 px, zbytek po staré textuře oddělovače. Čáry kotvené vrškem tak
  byly asi o 30 px výš: pod „Jiný vzhled“ ležela v tlačítku, u vybraného hrdiny šla přes ikonu
  a název class, v Žebříčku nad nadpisy sloupců. Teď leží jako se starou texturou (16 px pod horním
  a 16 px nad spodním kotvením), čára pod kartami class a v panelu LAN hry je mezi prvky.
- **Tvorba hrdiny: role na kartě Shaman se vejde** (backlog 12): „Role: boj zblizka, podpora“ místo
  delšího textu, který přetékal přes okraj karty.
- **Tvorba hrdiny: tlačítko Náhodné jméno je vedle pole Jméno** se stejným středem a výškou
  (backlog 13), dřív bylo o 6 px níž.
- **Epidemic a dalších osm kouzel se po výběru karty nedostalo na lištu** (backlog 16). Server
  posílal addonu jméno kouzla ze `Spell.dbc` 3.3.5a, tedy jméno nosiče (Epidemic je tam Death Coil),
  a addon ho v knize kouzel, kde je jméno hry, nenašel. Server teď posílá číslo kouzla (`KB;číslo`)
  a addon hledá podle něj; týkalo se to i Jedové střely, Rychlých útoků, Earth Shield, Fiery
  Weapon, Ice Shock, Totem of Power, Aspect of the Eagle a Quick Strike.
- **Boss sólo: schopnosti bosse berou hrdinovi méně životů** (backlog 17). Schopnosti bosse berou
  procenta maximálních životů (Velký kodo: Charge 45 %, Slam 50 %) a sám hráč dostane každý zásah;
  dva nevyhnuté zásahy a jeden úder zblízka ho zabily na jakémkoli levelu. Když je ve hře jen jeden
  hráč, zásahy schopností bosse (i ohnivé louže a kameny) mají jen 60 % (`HD_BOSS_SOLO_PCT`,
  `hd_defs.h`). Úder zblízka a hra více hráčů se nemění.
- **Game master už nestojí v modelu hradu** (backlog 14). Server ho stavěl 12 yd od středu hradu,
  klient ale kreslí hrad modelem širokým asi 25 yd. Stojí teď 20 yd od hradu (stejný směr, mezi cestou
  bosse a cestou z arény 8) a kolem něj je tábor vykopávek z modelů hry: stan, praporec Explorers'
  League, bedny, sud, krumpáč, lopata, lucerna, kolečko a pytle (`hd_scenery.rs`, `DIG_SITE`).
- **Černý trh už nestojí ve skále** (backlog 15). Obchodník stál 1,5 yd od přední hrany plošiny,
  za kterou stoupá skála; trojúhelníky terénu ho v některých arénách (aréna 4) zvedaly do svahu.
  Klient mu teď kolem dělá rovný výklenek ve skále ve výšce plošiny (`hd_terrain.rs`, `MARKET`),
  obchodník stojí o 6 yd dál od rampy (`HD_MARKET_LEFT` 20) a za ním jsou bedny, sudy, pytle
  a pochodeň.
- **Banner hlášek už nezakrývá tlačítko Investovat** (backlog 5). Je nejvýš tak široký jako lišta
  hradu, delší text se zalomí; dřív měl řádek až 820 px a zasahoval pod panel Goldy.
- **Okno výsledků minulé hry se zavře, když začne nová hra** (backlog 10). V lobby zůstane.
- **Na spodní liště už neprosvítá původní lišta** (backlog 18). Byla to mikro tlačítka Achievement,
  PVP a LFD, která má jen 3.3.5a: jsou ukotvená řetězem za Knihou kouzel, takže po jejím přesunu stála
  na liště hry vpravo za batohem. Addon je schovává (`Layout.lua`).
- **Curse of Weakness zůstane na nepříteli** (backlog 9). 3.3.5a dovolí na cíli jen jednu kletbu od
  jednoho sesilatele. Automatický boj sesílá obě kletby hrdiny DoT a Curse of the Elements přepsala
  Curse of Weakness hned po seslání: aura na nepříteli nezůstala a bojový log ji neukázal. Oslabení
  o 25 % fungovalo dál, dává ho modul sám při zásahu. Obě kletby teď nemají typ kletba WoW a stojí
  vedle sebe (`hd_spells.cpp`); automatický boj je tak nesesílá pořád dokola. Klient zapisoval
  správně: ručně seslaná Curse of Weakness je v logu i na cíli.
- Klient: testovací kód terénu (`hd_zone.rs`) znal starší podobu `ChunkMesh`, testy terénu se
  nepřeložily. Nové testy hlídají rovný výklenek trhu na síti terénu a rekvizity u postav serveru;
  porovnání s prototypem terénu vynechává okolí výklenků, které prototyp nezná.

**Vyzkoušeno:**

- Menu (snímky skrytého klienta): tvorba a výběr hrdiny, Žebříček a panel LAN hry. Čáry leží mezi
  prvky, role Shamana se vejde do karty, pole Jméno a tlačítko Náhodné jméno jsou zarovnané.
- Addon bez okna: okno výsledků po konci hry zůstane v lobby a zavře se, když začne nová hra;
  tlačítka Achievement, PVP a LFD nejsou vidět, batoh ano.
- Hra (skryté okno): banner konce vlny se zalomil do dvou řádků v šířce lišty hradu a nezasahuje pod
  panel Goldy; za batohem na liště nic není.
- Game master stojí uprostřed tábora vykopávek mimo model hradu; obchodník Černého trhu v aréně 4
  stojí na rovné zemi ve výklenku, za ním zboží (snímky).
- Kouzla na lištu: šaman dostal z pěti karet Quick Strike, Lightning Shield, Ice Shock, Windfury
  Weapon a Fiery Weapon, všech pět je na liště (tři z nich mají nosič s jiným jménem a dřív by na
  lištu nepřišly).
- Boss sólo (vlna 10, hrdina s 30000 životy stojí na dráze bosse): Slam ubral 9000 (30 % místo 50 %),
  každý kámen z Boulder Shower 5400 (18 % místo 30 %), úder zblízka 60 jako dřív. Hrdina stál a nechal
  se zasáhnout čtyřmi kameny, takže padl; před kameny se dá uhnout (varování 1,5 s).
- Kletby: po Curse of the Elements a Curse of Weakness má nepřítel obě aury a obě jsou v bojovém
  logu. Na starém serveru Curse of Weakness přepsala Curse of the Elements.
- Klient: 18 testů terénu a prostředí; snímky světa bez serveru: tábor vykopávek a zboží ve
  výklenku trhu na rovné zemi.

**Uzavřené body backlogu:** 5, 9 až 18 (všechny).

### Co udělat po stažení

1. Stáhnout obě větve `hero-defense`.
2. Sestavit server (`worldserver`) a restartovat herní server: Game master, Černý trh, boss sólo,
   kouzla na lištu a kletby jsou v modulu.
3. Sestavit klienta (výklenek trhu v terénu, rekvizity u Game mastera a trhu).
4. Klienta spouštět přes `Spustit klienta.bat` (nakopíruje addon); menu klient čte přímo z modulu.

## 29. 11. 2026 (7) – František: celá hra vyzkoušená (kouzla, kořist, trh, výhra, prohra), pád serveru, totemy, ikony v batohu

### Co se změnilo

Zkoušky se skrytým oknem klienta prošly všech 58 kouzel z knížek u všech pěti class, kořist, Černý
trh i s nákupem, bosse, výhru a prohranou hru. Našly šest chyb převodu a jeden zastaralý text,
všechno je opravené.

- **Pád serveru při střelbě lovce.** Vylepšení kouzel z knížek, karty a předměty hry dělají
  modifikátory kouzel bez aury. AzerothCore u modifikátoru, který se uplatní na právě letící kouzlo,
  četl jeho auru bez kontroly a server spadl. Oprava je v jádře (dávka `tools/vyvoj/j4.js`,
  `Player::ApplyModToSpell` a `HasSpellModApplied`): modifikátor bez aury platí vždy a kouzlo si ho
  nezaznamenává, stejně jako ve vmangos.
- **Totemy šamana nešly seslat** („Requires Earth Totem“, „Requires Air Totem“): 3.3.5a má kromě
  předmětu totemu i kategorii totemu, převod rušil jen předmět. Generátory kouzel teď ruší obojí,
  na serveru (`hd_hero_spell_patches.cpp`) i v klientovi (`hero_defense_heroes.rs`).
- **Z mrtvol nešlo nic sebrat.** Kořist hry se do mrtvoly vkládá ručně a AzerothCore takovou kořist
  počítá jako nesebranou, jen když má vlastníka. Bez něj mrtvola kořist měla, ale klient ji neukázal
  jako prohledatelnou a okno kořisti se neotevřelo. Opraveno u nepřátel, bosse i truhly (`HdLootAdd`
  v `hd_compat.h`).
- **Demoralizing a Challenging Shout padaly do prázdna.** Automatický boj sesílal výkřik, když byl
  nepřítel v dosahu i s velikostí hrdiny, ale kouzlo velikost hrdiny nepočítá. Výkřik tak šel
  o 1,5 yd dřív, než na někoho dosáhl. Podmínka teď měří stejně jako kouzlo.
- **Předměty hry měly v batohu červený otazník místo ikony.** Klient 3.3.5a bere ikonu v batohu
  z `Item.dbc` podle čísla předmětu a předměty hry (90200 až 91335) tam nejsou. Klient teď v tom
  případě vezme ikonu ze šablony předmětu, kterou mu posílá server (dávka `k32.js`). Na postavě,
  v popisku a v okně obchodu byla ikona v pořádku už dřív.
- **Okno obchodu (Černý trh) mělo prázdný nadpis.** Ve 3.3.5a je nadpis obchodníka ve spodnější
  vrstvě (BORDER), než do které addon kreslí štítek nadpisu, a štítek ho zakryl. Nadpisy všech oken
  WoW, které addon upravuje (obchod, rozhovor s NPC, kniha kouzel, batohy), jsou teď vždy nad
  štítkem (`Skin.lua`).
- **Panel Před hrou v lobby psal „10 vln, boss ve vlně 10“**, hra má 30 vln a bosse ve vlnách 10,
  20 a 30 (`Lobby.lua`). Text zůstal z doby, kdy hra měla 10 vln; ve verzi 1.12 je zastaralý stejně.
- **Zkouška všech kouzel jedné class:** `node tools/vyvoj/zkouska_kouzel.js <postava>` naučí postavu
  všechna kouzla její class, zapne automatický boj, pustí vlnu, ubere hrdinovi život (kouzla obrany)
  a vypíše z bojového logu klienta, kolikrát které kouzlo prošlo, zasáhlo, kriticky zasáhlo, léčilo
  nebo dalo auru, plus chybové hlášky. Postavy na účtu `hdtest`: `Hdvalecnik`, `Hdlovec`, `Hdmag`,
  `Hdcarodej`, `Hdsaman`.

**Vyzkoušeno (skryté okno klienta, snímky):**

- Kouzla: válečník 12/12, lovec 12/12, mág 12/12, čaroděj 11/11, šaman 11/11. Plošná kouzla na zem
  (Volley, Blizzard, Flamestrike, Rain of Fire) klade automatický boj správně. Kouzla na nízké
  životy jdou po ztrátě života. Kouzla na podporu jednotek (Battle Shout, Trueshot Aura, Arcane
  Brilliance, Blood Pact) potřebují živou jednotku u hrdiny; ručně seslaná fungují.
- Jmenovky WoW zůstanou vypnuté, i když je nastavení zapíná.
- Kořist: sloup světla nad mrtvolou, okno kořisti, sebrání předmětu; modifikátory předmětu server
  posílá už při vzniku kořisti (zpráva `LR`).
- Černý trh: okno s nadpisem, ceny, popisek předmětu s úrovní (modře) a modifikátory (zeleně).
  Nákup strhne goldy (200g → 189g) a předmět je v batohu s ikonou; Nová nabídka strhne 30g
  a pošle jiné kusy.
- Boss (`DEV;boss`): ukazatel bosse, hláška „Všichni k hradu“, po zabití „Boss poražen“, hod
  o kořist a předmět v batohu.
- Výhra (`DEV;jump;30`, `DEV;kill`): poslední boss Černý drak padne, hod o dva předměty, hláška
  „Boss poražen! VÝHRA!“, okno Vítězství, návrat do lobby, výsledek `vyhra` v žebříčku.
- Prohraná hra: hrad padne, okno Porážka, hrdina ožije u hradu, výsledek se zapíše do žebříčku.

**Nevyzkoušeno:** více hráčů, stavba kliknutím do světa (zkouška ji bez skutečného kurzoru
neudělá), vylepšení kouzel z knížek.

**Drobnosti, které zůstaly:** bojový log klienta nehlásí auru Curse of Weakness (účinek na
nepříteli je, ověřeno příkazem `.list auras`), viz backlog 9. Šest střel hrdiny v něm nemá záznam
o seslání, jen zásahy; tak se chová i původní klient 3.3.5a u kouzel ze slotu zbraně na dálku.

**Uzavřené body backlogu:**

- 3 (okna addonu psaná pro 1.12): okna kořisti a Černého trhu fungují ve hře, zbytek prošla zkouška
  bez okna (changelog 6).
- 7 (hrdina na první vlně rychle padne): rozdíl proti 1.12 to není. Základní životy a staty class
  (`player_class_stats`) i poškození nepřátel (`hd_wave`) jsou stejné jako ve verzi 1.12; hrdina ve
  zkoušce jen stál a nestavěl jednotky.
- 8 (mrtvola hrdiny, který se odhlásil mrtvý): každé oživení ve hře (konec kola, konec a start hry)
  mrtvolu změní v kosti. Zůstane jen u hry, která zanikla restartem serveru; nechává se tak.

### Co udělat po stažení

1. Stáhnout obě větve `hero-defense`.
2. Sestavit server: dávka `j4.js` je už ve zdrojácích jádra, sestavení `worldserver` stačí.
3. Sestavit klienta (nový katalog kouzel kvůli totemům, ikony v batohu) a restartovat herní server.
4. Klienta spouštět přes `Spustit klienta.bat`: nakopíruje addon s opravenými nadpisy a textem lobby.

## 29. 11. 2026 (6) – František: oprava Quick Strike, generátory dat, zkouška addonu bez okna, jmenovky vypnuté

### Co se změnilo

Práce bez spuštěného klienta (na počítači se hrálo): kontroly úplnosti převodu, nástroje a jedna oprava.

- **Quick Strike šamana měl staré hodnoty:** cooldown 1,5 s a +2 poškození místo 1 s a +8, jak
  říká jeho popisek (změna z changelogu 126 verze 1.12). Úpravy kouzel se při převodu četly z místní
  databáze 1.12, kam změny 125 až 127 nebyly nasazené. Generátor teď bere hodnoty z tabulky kouzel,
  ne z databáze.
- **Generátor kouzel hrdinů** je převedený (`tools/data/gen_spells.js` a po něm
  `tools/prevod/gen_hero_spells.js`): změna kouzla už nepotřebuje nasazenou verzi 1.12.
- **Jmenovky WoW nad jednotkami jsou vypnuté.** Hra kreslí vlastní ukazatele životů; klávesa V
  nebo uložené nastavení by k nim zapnuly i původní jmenovky a nad každou jednotkou by byly dva
  ukazatele. Ve verzi 1.12 to klient řešil stejně, při převodu tahle úprava vypadla.
- **Generátor jednotek** je převedený na schéma AzerothCore: `tools/data/gen_units.js` píše
  `data/sql/db-world/hd_20_jednotky.sql`. Data linií a výpočty jsou beze změny, jiné jsou jen
  šablony NPC (model, zbraně). Nová jednotka nebo změna balancu se teď dá udělat stejně jako
  ve verzi 1.12: upravit tabulku v generátoru, spustit ho a restartovat server.
- **Generátor předmětů** stejně: `tools/data/gen_items.js` píše `hd_21_predmety.sql`, texty
  modifikátorů pro addon a (s cestou ke klientovi) pro klienta.
- **Zkouška addonu bez okna:** `tools/vyvoj/addon_bez_okna.js` načte addon do rozhraní klienta bez
  okna a bez vykreslování, podle scénáře mu posílá zprávy serveru, otevírá okna a kliká na tlačítka
  a vypíše chyby Lua. Scénář `addon_scenar.txt` projde lobby, karty, stavbu, vlnu, bosse, panel
  jednotky, talenty, pauzu, okno postavy, vývojářské okno a konec hry. Klient kvůli tomu umí
  v nástroji `addon_harness` poslat událost (`--event`).
- **Ověření vygenerovaných dat bez hry:** `tools/data/porovnej.js` pustí SQL nad zkušební kopií
  tabulek a porovná je řádek po řádku s databází serveru.
- Pravidlo „střely hrdiny bez půlvteřinového natažení“ je teď přímo ve vygenerovaných úpravách
  kouzel (generátor zná příznak z 1.12), seznam šesti čísel v `hd_spells.cpp` zmizel. Chování stejné.
- Při startu serveru zmizelo upozornění na `spell_proc` kouzla Lightning Shield.

**Kontrola úplnosti převodu:** prošel jsem všech 173 míst, kde bylo jádro 1.12 upravené, a seznam
kousků klienta, které při slučování s `benilla-wotlk` vypadly. Na serveru nechybí nic (talentová
kouzla z knížek se do utracených talentů nepočítají, enchanty s modifikátory jádro při sundání
zbraně nemaže, dosah kořisti je v AzerothCore delší než v klientovi). V klientovi chyběly jen jmenovky.

**Vyzkoušeno (bez klienta):** generátory jednotek a předmětů dávají stejná data, jaká má server:
jednotky shodně ve všech 7 tabulkách, předměty shodně v `hd_item` a `hd_affix` a v šablonách až na
sloupce, které se bez kouzla předmětu nepoužívají. Generátor kouzel dává stejné soubory jako dřív až
na dva řádky Quick Strike. Server se sestaví, při startu nahraje nové soubory SQL, upraví 126 kouzel
a postaví hrad, v logu chyb nic nového. Scénář addonu (168 kroků) proběhne bez chyby Lua.

**Nevyzkoušeno:** nic z toho na obrazovce. Vypnuté jmenovky a nové hodnoty Quick Strike nikdo ve hře
neviděl. Zkouška addonu bez okna nevidí vykreslení ani okna, která plní server (kořist, obchod).

### Co udělat po stažení

1. Stáhnout obě větve `hero-defense`, sestavit server i klienta.
2. Restartovat herní server; soubory `hd_20_jednotky.sql` a `hd_21_predmety.sql` si nahraje sám
   (obsah dat se jimi nemění).
3. Kdo chce generovat kouzla bez databáze 1.12, jednou pustí
   `node tools/prevod/gen_hero_spells.js zaloha` na počítači, kde databáze 1.12 běží.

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
