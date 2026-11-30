# Pomocné skripty pro vývoj modulu

Cesty jsou psané pro pracovní prostředí `E:\Git_projects\HeroDefenseWotlk`.

## Sestavení a zkušební server

| Skript | K čemu je |
|---|---|
| `build.ps1` | sestaví modul (cíl `modules`) a vypíše souhrn chyb překladače |
| `errs.js`, `ctx.js` | souhrn chyb z logu sestavení; `ctx.js` i s řádkem zdrojáku |
| `redeploy.ps1` | vypne zkušební server, sestaví `worldserver` a nainstaluje ho do `server\` |
| `worldserver_runner.ps1` | pustí herní server bez okna; řádky připsané do `server\prikazy.txt` mu pošle jako příkazy konzole (`server shutdown 1` ho vypne) |

Zkušební server potřebuje běžící databázi (port 3307) a `authserver`. Po zkoušení se vše zase vypíná.

## Zkoušky bez ručního hraní

Klient při nich běží se skrytým oknem (`WOW_PROBE_PARK=hidden`), snímky fungují i tak. Proměnná
`HD_PARK=off` okno ukáže. Běží vývojové sestavení klienta (`cargo run`), po změně zdrojáků klienta se
proto před zkouškou nejdřív několik minut překládá.

| Skript | K čemu je |
|---|---|
| `zkouska.sh <jméno> <vteřin> "<čas>:<příkaz>" …` | přihlásí zkušební postavu, v daných časech pošle příkazy a vypíše logy klienta a serveru. Příkaz je příkaz addonu (`join`, `start`, `P;0`, `DEV;wave`…), řádek začínající tečkou je GM příkaz, `lua:<kód>` spustí kód v klientovi. Snímky: `HD_SHOT_AT`, `HD_SHOT_COUNT`, `HD_SHOT_EVERY`; postava: `HD_CHAR` |
| `zkouska_kouzlo.sh [kouzlo] [postava]` | sešle kouzlo hrdiny na nejbližšího nepřítele a vypíše zásahy z bojového logu |
| `zkouska_hrdina.sh [postava] [počet]` | opakovaně sesílá kouzlo z prvního tlačítka lišty a vypíše zásahy, kritické zásahy, minutí, resisty, začátky sesílání a poslední chybovou hlášku |
| `node zkouska_kouzel.js <postava> [--snimek]` | zkouška všech kouzel class: `.learn` všech kouzel z knížek, automatický boj, vlna, ubrání života (kouzla obrany), ruční pokus o kouzla, která se nesesla; vypíše tabulku z bojového logu klienta (seslání, zásahy, poškození, kritické zásahy, léčení, aury, minutí) a chybové hlášky |
| `menu.sh <jméno> <čas> [lua] [proměnné]` | vyfotí obrazovku menu (přihlášení, výběr a tvorba hrdiny); kódem Lua jde i založit postavu |
| `probe.sh` | starší krátký běh klienta se snímkem (otevírá viditelné okno) |
| snímek světa bez serveru | ve složce `benilla-wotlk`: `WOW_MAP=1 WOW_CAPTURE=vista WOW_VISTA_AT=x,y,z WOW_VISTA_FACE=<stupně, 0 = +X> WOW_VISTA_PITCH=<stupně> WOW_CAPTURE_OUT=<png> WOW_PROBE_PARK=hidden cargo run -q -p benilla` (plus `WOW_INSTALL`, `WOW_DATA`, `HD_ASSETS` jako v `menu.sh`). Vykreslí terén, rekvizity a trávu, ne hrad a postavy (ty posílá server). Hrad je v (-6180, -3710, -58,75), plošina arény o 5 yd výš, osa arény k míří pod úhlem 270° + 40°·k |
| výpis souborů z dat hry | `cargo build -p benilla-formats --example list_chain` a pak `target/debug/examples/list_chain.exe <text> [přípona]` (s `WOW_DATA`): cesty k modelům pro rekvizity. Výpis je z dat Blizzardu, necommitovat |
| zkouška zmenšeného klienta | `HD_ENV="WOW_INSTALL=<klient\WoW> WOW_READ_TRACE=<soubor>"` u `zkouska.sh` a `zkouska_kouzel.js` (u `menu.sh` jako proměnné na konci): klient zapíše každý soubor dat, který hledal (`+` našel, `-` nenašel), a `node tools/klient/zmensit_klienta.js --chybi <soubor>` vypíše, co zmenšenému klientovi chybí. Viz `tools/klient/CTI_ME.md` |

Zkušební postavy na účtu `hdtest`: `Hdvalecnik` (Melee), `Hdlovec` (Ranged), `Hdmag` (Spell),
`Hdcarodej` (DoT), `Hdsaman` (Shaman).

Na co si dát pozor:

- **Addon je v klientovi kopie.** Vývojový klient (`cargo run`) čte addon ze složky
  `benilla-wotlk/benilla-config/Interface/AddOns/HeroDefense`, hratelný z
  `target/play/benilla-config/…` (tu plní `Spustit klienta.bat`). Po úpravě addonu v modulu ji
  zkopírovat do vývojové kopie, jinak zkouška běží se starým addonem.
- **Čas příkazů:** kód `lua:` začne běžet 8 s po startu klienta (`WOW_PROBE_LUA_AT=8`), příkaz v čase t
  tedy proběhne v čase klienta t + 8. Konec běhu (`WOW_PROBE_EXIT_AT`) a snímky (`HD_SHOT_AT`) se
  počítají v čase klienta; snímek po konci běhu nevznikne.
- **Apostrofy v kódu Lua zmizí** (Windows je při předání z node do bash odstraní). Řetězce psát jako
  `[[player]]`, ne `'player'`.
- **GM příkazy na hráče** (`.modify hp`, `.damage`, `.die`) potřebují vybraný cíl:
  `lua:TargetUnit([[player]])`, po nich `lua:ClearTarget()`.
- **Klik na NPC:** `HD_ENV="WOW_PROBE_INTERACT=<příznak NPC>"` klikne po vstupu do světa na nejbližší
  NPC s daným příznakem (128 obchodník, 16384 Spirit Healer); když je daleko, přesune se k němu.
  Okno, které se otevře, jde číst a ovládat kódem `lua:` (`SelectGossipOption(1)`, `AcceptXPLoss()`).
- **Postava přihlášená mrtvá:** při odhlášení ji AzerothCore uvolní sám; mimo běžící hru ji hra
  u hřbitova hned oživí, v běžící hře z ní je duch (zkouška `.die` pak další přihlášení).
- **Postava zůstává ve světě 60 s po konci zkoušky** (`DisconnectToleranceInterval`). Další zkouška
  do minuty se vrátí ke stejné postavě i s GM změnami (třeba 30000 životů z `.modify hp`).
- **Chyba `UIPanelTemplates.lua:365 … 'cursorOffset'` v `HeroDefense.log`** přijde po dvou chybách Lua
  v jednom běhu. Je to chyba okna chyb původního rozhraní 3.3.5a, klient ji opakuje věrně
  (`benilla-wotlk`, `layer_tests.rs`). Ve zkouškách ji vyvolá hlášení výsledků přes `error()`; s hrou
  nesouvisí.

### Addon úplně bez okna

`node addon_bez_okna.js [scénář] [--vse]` nepotřebuje server, okno ani grafickou kartu: načte addon do
rozhraní klienta (původní FrameXML 3.3.5a a addon), podle scénáře mu posílá zprávy serveru, otevírá
okna a kliká na tlačítka a vypíše chyby Lua. Výchozí scénář je `addon_scenar.txt` (formát kroků je
popsaný v hlavičce `addon_bez_okna.js`). Nevidí vykreslení ani okna, která plní server (kořist,
obchod). Nástroj se sestavuje ve složce klienta: `cargo build -p benilla-app --example addon_harness`.

## Data hry

Generátory dat jsou ve složce `tools/data/` (popis v `docs/PREVOD.md`, část Jak vznikla data):
`gen_units.js` (jednotky), `gen_items.js` (předměty), `gen_spells.js` (kouzla hrdinů; po něm se
pouští `tools/prevod/gen_hero_spells.js`) a `porovnej.js`, který vygenerované SQL ověří proti databázi
serveru bez hry.

Vývojářské příkazy užitečné ve zkouškách (účet s právy GM): `DEV;wave` pustí další vlnu, `DEV;kill`
zabije nepřátele vlny, `DEV;boss` pustí bosse, `DEV;build;<linie>` postaví jednotku před hrdinou,
`DEV;vendor;<druh>` vyvolá zkušebního obchodníka, `DEV;end` ukončí rozehranou hru bez zápisu do
žebříčku (jinak se jiná postava do hry nepřipojí).

## Úpravy cizích zdrojáků (jádro a klient)

Úpravy jádra AzerothCore a klienta `benilla-wotlk` se dělají dávkami přesných náhrad textu. Dávka je
zároveň záznam, co a proč se změnilo; po sloučení s novější verzí cizího kódu ukáže, co se má nanést
znovu (náhrada, která nenajde svůj text, skončí chybou).

| Skript | K čemu je |
|---|---|
| `pj.js`, dávky `j1.js` … | jádro AzerothCore (`src/server/game/…`); dávku jde pustit znovu, hotové náhrady přeskočí |
| `pk.js`, dávky `k1.js` … | klient `benilla-wotlk` (zachovává konce řádků souboru) |
| `p.js` | přesné náhrady textu ve zdrojácích modulu |
| `klient_konflikty.js` | výpis kousků klienta z verze 1.12, které při slučování s `benilla-wotlk` vypadly |

## Kouzla

| Skript | K čemu je |
|---|---|
| `spell335.js <čísla>` | vypíše stavbu kouzla ze `Spell.dbc` serveru |
| `najdi_nosice.js`, `najdi_aury.js` | hledá v `Spell.dbc` kouzla vhodná jako nosiče stavby a vizuálních aur |
| `porovnej_kouzla.js` | porovná kouzla hrdinů mezi verzí 1.12 a 3.3.5a |
