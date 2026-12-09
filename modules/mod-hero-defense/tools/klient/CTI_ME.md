# Zmenšený klient 3.3.5a

Hra potřebuje z dat WoW (17 GB) jen malou část: krajinu kolem Shimmering Flats, modely
a zvuky tvorů, objektů a předmětů, které hra používá, efekty kouzel, postavy a rozhraní.
Nástroje v této složce z plné instalace udělají kopii jen s tím (asi 1,5 GB), podobně jako
`core/tools/region/trim_client.js` u verze 1.12. Plná instalace zůstane, jak byla.

Zmenšený klient obsahuje data Blizzardu: do gitu nepatří, předává se mimo něj (kopie složky).
Hráčům se dává v balíčku spolu s hrou: `Pripravit balicek.bat` (`tools/prostredi`, changelog 11).

## Stav: balíček pro Windows je neaktuální (od 9. 12. 2026, changelog 51)

Changelog 51 přidal goblinský tank (vzhled 26403), jehož model ve starším zmenšeném klientovi
není. Proti stavu ze 7. 12. 2026 se změnil jediný archiv, `Data\lichking.MPQ`.

- **Hosting (klient v prohlížeči): aktuální.** Archiv je vyměněný, původní leží vedle jako
  `lichking.MPQ.stare`.
- **`klient\WoW` a balíček pro hráče (`balicek\HeroDefense_WotLK.exe`): neaktuální.** Hráč s tímto
  klientem neuvidí správně goblinský tank na závodišti; všechno ostatní funguje.
- Nový zmenšený klient leží v `klient\WoW_51`. Náprava: vyměnit v `klient\WoW` soubor
  `Data\lichking.MPQ` za ten z `klient\WoW_51` (nebo složku nahradit celou) a znovu pustit
  `Pripravit balicek.bat`. Hráčům, kteří balíček už mají, stačí poslat jen `lichking.MPQ`.

Až bude balíček znovu vyrobený, tento oddíl smazat.

## Výroba

Na Windows v pracovní složce: `Zmensit klienta.bat` (z `tools/prostredi`; vezme plnou instalaci
z `nastaveni.bat` a zapíše `klient\WoW`). Jinak ve složce modulu
(`azerothcore/modules/mod-hero-defense`), s Node.js:

```
node tools/klient/pouziva_hra.js          (jen po změně hry, potřebuje běžící databázi)
node tools/klient/zmensit_klienta.js --zkouska
node tools/klient/zmensit_klienta.js
```

- `pouziva_hra.js` zapíše do `pouziva_hra.json`, co hra z dat WoW používá: vzhledy tvorů (šablony
  90000+, vlny, jednotky, bossové, totemy, podoby, opačné pohlaví z `creature_model_info`, tvorové
  do 600 yd od hradu i s vypnutým spawnem, lodě a zeppeliny přes Kalimdor i s posádkou), objektů
  a předmětů (předměty hry, startovní výbava, obchodníci, výbava tvorů, výbava v menu tvorby
  postavy) a kouzla hry s navazujícími kouzly. Bere je z databáze serveru a ze `Spell.dbc` plné
  instalace. `pouziva_hra.json` je v gitu.
- `zmensit_klienta.js --zkouska` jen vypíše, kolik z kterého archivu vypadne a proč co zůstává
  (`--detail`). Bez `--zkouska` zapíše klienta do `klient\WoW` vedle `azerothcore` (`--out` jinam).
  Plnou instalaci bere z `WOW_INSTALL` (nebo `--wow`). Každý přestavěný archiv porovná
  s originálem; přerušenou výrobu stačí spustit znovu. Čte a zapisuje vždy celou délku, takže
  funguje i na síťovém nebo virtuálním disku, kde jedno čtení vrátí míň, než se chtělo.

**Po každé změně hry, která přidá nový vzhled** (jednotka, nepřítel, boss, předmět, kouzlo
s přivoláním nebo proměnou), je potřeba `pouziva_hra.js`, znovu zmenšit klienta a novou kopii
rozdat. Jinak hráč se zmenšeným klientem nový model neuvidí (u hráče s plnou instalací je vše).

## Seznam zásoby pro klienta v prohlížeči

Klient v prohlížeči (`benilla-wotlk-web`, větev `web_client`) si soubory hry stahuje předem podle
seznamu `web/zasoba.txt`. Co v seznamu není, čte za hry po jednom a u každého takového souboru se
hra na okamžik zastaví. Po každém zmenšení klienta proto ve složce modulu:

```
node tools/klient/zasoba_webu.js --zkouska    (jen vypíše, co by přibylo a co vynechá)
node tools/klient/zasoba_webu.js
```

Přidá na pozadí (pod čáru `---`) všechny soubory zmenšeného klienta kromě těch, které hra skoro
jistě nečte: shadery a tabulky DBC, hlasy ras hráčů, zvuky kouzel, která hra nemá (bere jen zvuky
kouzel z `pouziva_hra.json`), menu, mapy světa a `.wdt` a `.wdl` jiných map. Složku `Character`
bere celou (od changelogu 36): hrdina má náhodnou rasu, pohlaví i vzhled a nepřátelé používají
i modely ras, které hráč hrát nemůže. Dokud se textury postav a „nepoužité“ rasy vynechávaly,
četl je klient ze serveru po jednom a hra se zasekla, když se takový hrdina nebo nepřítel poprvé
ukázal. Co už v seznamu je, nechá, kde bylo. S `--nauceno <soubor>` přidá
i soubory, které se naučil server stránky (`hd-web-nauceno.txt` ze složky stavu; na hostingu
`/srv/hd/web_stav`). Změněný seznam patří do gitu klienta a ke stránce (`web/build.sh`, na
hostingu `hd aktualizovat`).

Stav 7. 12. 2026 (changelog 36): 3871 souborů před startem a 41 972 na pozadí; v prohlížeči
1,5 GB, po síti 115 MB před startem a 695 MB na pozadí (složka `Character` z toho dělá 297 MB
v prohlížeči a 154 MB po síti). Rozbor zvuků kouzel našel 33 z 37 zvuků, které hra
prokazatelně četla; zbylé čtyři (zvuk nové úrovně, otřes kamery a dva efekty, které pouští klient
sám) doplnilo učení serveru.

### Co hráči po novém zmenšení stahují znovu

Prohlížeč pozná změněný soubor podle otisku archivu, ze kterého je. Když se archiv změní (přibude
nebo ubude v něm soubor), stáhnou si hráči znovu všechny soubory zásoby z toho archivu. Archiv,
ve kterém se výběr souborů nezměnil, vyjde z nového zmenšení bajt po bajtu stejný a nestahuje se
z něj nic (ověřeno 7. 12. 2026: druhé zmenšení se stejným `pouziva_hra.json` dalo všech 15 archivů
shodných). Kolik zásoby je ze kterého archivu (7. 12. 2026, po rozbalení):

| Archiv | Souborů | MB |
|---|---|---|
| `common.MPQ` | 17 111 | 297 |
| `common-2.MPQ` | 2 191 | 236 |
| `patch.MPQ` | 3 163 | 175 |
| `patch-2.MPQ` | 1 793 | 102 |
| `enUS/patch-enUS-3.MPQ` | 431 | 84 |
| `enUS/locale-enUS.MPQ` | 6 040 | 61 |
| `patch-3.MPQ` | 318 | 52 |
| `enUS/speech-enUS.MPQ` | 679 | 42 |
| `lichking.MPQ` | 589 | 31 |
| zbylých 6 archivů | 2 960 | 73 |

Jeden nový model z původní hry tak hráče stojí stažení zásoby ze všech archivů, ve kterých leží
jeho soubory: u `common.MPQ` je to čtvrtina zásoby. Po síti je to o něco víc než polovina uvedené
velikosti.

## Co zůstává

Celé: tabulky DBC, rozhraní, písma, shadery, postavy 10 ras hráčů a jejich zvuky, kouzla
(`Spells`, `Sound\Spells`), `World\Generic`, zvuky předmětů a rozhraní, hudba menu.

Jen to, co hra používá:

- **Krajina**: dlaždice Kalimdoru v oblasti hry (`region.json`) s okrajem 1 dlaždice, jejich
  budovy, dekorace a textury, minimapa oblasti, obloha Kalimdoru; `.wdt` a `.wdl` všech map.
- **Tvorové, objekty, předměty** podle `pouziva_hra.json`: model s `.skin` a `.anim`, textury,
  varianty textur, tváře NPC (`BakedNpcTextures`), u ras NPC (Goblin…) celá složka rasy.
- **Efekty**: všechny modely efektů kouzel (`SpellVisualEffectName`) a předmětů.
- **Zvuky**: hudba a zvuky prostředí oblastí do 480 yd od hradu (a hudba Elwynn Forest, kterou
  klient v oblasti hry hraje), interiéry budov do 450 yd, duch, hlasy a zvuky tvorů a objektů hry,
  zvukové události ponechaných modelů, emitory v oblasti, zvuky efektů kouzel, emocí a materiálů.
  Počasí ne (zóna hry žádné nemá).
- Cesty napsané natvrdo v klientovi (zdrojáky `benilla-wotlk` bez testů), v rozhraní WoW
  a v addonu a menu hry, ve `Wow.exe`, a soubory z `navic.txt`.
- Volné soubory: `Wow.exe` (server s Wardenem se na něj ptá), `realmlist.wtf`. Úvodní filmy ne
  (`--s-filmy` je nechá).

## Kontrola na zkouškách

Klient umí zapisovat, které soubory z dat hledal (`WOW_READ_TRACE=<soubor>`, `+` našel, `-`
nenašel). Zkoušky v `tools/vyvoj` s ním a se zmenšeným klientem:

```
HD_ENV="WOW_INSTALL=E:/Git_projects/HeroDefenseWotlk/klient/WoW WOW_READ_TRACE=E:/…/zaznam.txt" bash tools/vyvoj/zkouska.sh …
node tools/klient/zmensit_klienta.js --chybi E:/…/zaznam.txt
```

`--chybi` vypíše soubory, které klient hledal, zmenšený klient je nemá a plná instalace ano. Takový
soubor patří do pravidla v `zmensit_klienta.js`, nebo aspoň do `navic.txt`. Zvuky tím ověřit nejde
(zkoušky běží bez zvuku), u nich platí rozbor tabulek.

## Soubory

| Soubor | K čemu je |
|---|---|
| `zmensit_klienta.js` | výroba zmenšeného klienta, `--zkouska`, `--detail`, `--chybi` |
| `pouziva_hra.js`, `pouziva_hra.json` | co hra z dat WoW používá (z databáze serveru) |
| `zasoba_webu.js` | seznam zásoby klienta v prohlížeči (`web/zasoba.txt`) ze zmenšeného klienta |
| `retez.js` | archivy instalace v pořadí, v jakém je připojuje klient (`chain.rs`), čtení souborů a DBC |
| `mpq.js` | čtení a přepis archivů MPQ (převzato z verze 1.12) |
| `region.json` | oblast hry na mapě (stejná jako ve verzi 1.12) |
| `navic.txt` | soubory navíc, které rozbor nenajde |
