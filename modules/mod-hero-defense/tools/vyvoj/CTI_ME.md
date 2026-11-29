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
| `menu.sh <jméno> <čas> [lua] [proměnné]` | vyfotí obrazovku menu (přihlášení, výběr a tvorba hrdiny); kódem Lua jde i založit postavu |
| `probe.sh` | starší krátký běh klienta se snímkem (otevírá viditelné okno) |

Zkušební postavy na účtu `hdtest`: `Hdvalecnik` (Melee), `Hdlovec` (Ranged), `Hdmag` (Spell).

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
