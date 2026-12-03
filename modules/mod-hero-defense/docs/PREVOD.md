# Hero Defense – převod na WotLK (AzerothCore 3.3.5a)

Stav převodu z verze pro WoW 1.12 (vmangos, repozitář `Andersadam/hero-defense-core`, větev
`hero-defense`). Výchozí stav zdrojáků: commit `42d248657` (changelog 127).

Původní verze se dál vyvíjí zvlášť. Co do ní přibude po changelogu 127, se sem musí přenést ručně.

Jak verzi zprovoznit na dalším počítači (klient, vlastní server, hra po síti, aktualizace):
[NAVOD_PRO_ADAMA.md](NAVOD_PRO_ADAMA.md). Spouštěcí soubory pracovní složky jsou
v `tools/prostredi/`.

## Stav k 29. 11. 2026

| Část | Kde | Stav |
|---|---|---|
| Serverové skripty hry (19 800 řádků) | `src/` | přeložené a sestavené; ve hře vyzkoušen start, vlny, stavba jednotek, kouzla všech pěti class, kořist, Černý trh, boss a prohraná hra |
| Most na jádro | `src/hd_compat.*`, `src/hd_core_hooks.*`, `src/hd_core_bridge.cpp` | hotový, všechny háčky napojené (7 z nich volá přímo jádro forku) |
| Úpravy jádra ve forku | `src/server/game/` (dávky `tools/vyvoj/j1.js` až `j4.js`) | háčky bez skriptové události a pravidla hry z jádra 1.12, viz Úpravy jádra ve forku |
| Kouzla stavby, vizuální aury, svitek | `src/hd_spells.cpp` | hotovo, úprava v paměti při startu serveru |
| Kouzla hrdinů (knížky kouzel) | `src/hd_hero_spell_patches.cpp` (generuje `tools/prevod/gen_hero_spells.js`) | 63 kouzel převedeno; všech 58 kouzel z knížek vyzkoušeno ve hře (`tools/vyvoj/zkouska_kouzel.js`) |
| Databáze – základ | `data/sql/db-world/`, `data/sql/db-characters/` | hotovo: 14 tabulek hry, 256 šablon NPC, 191 předmětů, 4 objekty, hrad, start nových postav před hradem |
| Databáze – tvorba hrdinů | `hd_12_tvorba_hrdinu.sql`, `hd_13_startovni_vybava.sql` (generuje `tools/prevod/gen_start_gear.js`) | hotovo: startovní kouzlo class, lišta, stejné staty ras, startovní výbava jako v 1.12 |
| Databáze – oblast hry a obchodníci | `hd_14_oblast_hry.sql`, `hd_15_obchodnici.sql` | hotovo: 373 cizích NPC v oblasti hry a 11 objektů u hradu vypnuto, nabídka zkušebních obchodníků (nákup vyzkoušen) |
| Menu (přihlášení, hlavní menu, tvorba hrdiny) | `glue/HeroDefenseGlue/` | převedené na GlueXML 3.3.5a, vyzkoušené se snímky |
| Addon (rozhraní ve hře) | `addon/HeroDefense/` | převedený na Lua 5.1 a API 3.3.5a; ve hře vyzkoušené lobby, horní lišty, panel jednotek, kořist, Černý trh i s nákupem, ukazatel bosse a výsledky hry (Vítězství i Porážka), ostatní okna prošla zkouška bez okna |
| Modely a obrázky | `assets/` | hrad, načítací obrazovka |
| Klient | fork `benilla-wotlk`, větev `hero-defense` | viz tabulka níže |
| Generátory dat | `tools/data/`, `tools/prevod/gen_hero_spells.js` | jednotky, předměty i kouzla hrdinů převedené; výstupy ověřené proti databázi a proti dosavadním souborům (viz Jak vznikla data) |
| Nástroje pro terén a balíček pro hráče | – | nezačato |

### Klient (`benilla-wotlk`)

| Funkce | Stav |
|---|---|
| Terén oblasti hry (srovnaná plocha, povrch, voda, schované objekty) | hotovo, vyzkoušeno; od changelogu 8 rovný výklenek pro Černý trh před plošinou každé arény (testy klienta, snímek bez serveru) |
| Rekvizity u postav serveru: tábor vykopávek u Game mastera, zboží Černého trhu (`hd_scenery.rs`, `npc_props`) | hotovo, vyzkoušeno (snímky bez serveru i ve hře s postavami na novém místě) |
| Vlastní modely GLB (hrad) přes zdroj `hd://` | hotovo, vyzkoušeno |
| Datový kanál `SMSG_DBLOOKUP` → událost `HD_GLUE_DATA` | hotovo |
| Načtení menu `HeroDefenseGlue` nad původním GlueXML, CVary `hd*` | hotovo, vyzkoušeno |
| Hlavní menu s vlastním obrázkem místo scény výběru postavy | hotovo, vyzkoušeno |
| Kamera: oddálení 100 yd, válečný pohled (`HeroDefense_CameraPose`) | hotovo, vyzkoušeno |
| Kamera diváka (`HeroDefense_Spectate`) | přeložené, nevyzkoušené |
| Ukazatele životů nad jednotkami | hotovo, vyzkoušeno (rozestup, text životů, ikona role); klik na ukazatel nevyzkoušený |
| Varování na zemi, šipka nad jednotkou, rotující gleva | přeložené, nevyzkoušené |
| Přepis kouzel v katalogu klienta (stavba, aury, kouzla hrdinů), názvy class | hotovo; ikony a ceny stavebních kouzel v panelu jednotek a startovní kouzlo na liště jsou vidět |
| Přechod barev textury (`SetGradientAlpha`, `SetGradient`) | hotovo, vyzkoušeno (bannery vlny, konce vlny a bosse); klient ho kreslí jako 16 pruhů |
| Addon HeroDefense jako součást rozhraní (smí sesílat kouzla) | hotovo, vyzkoušeno (viz Menu a addon) |
| Popis kouzla v tooltipu (`{zbran}`, rozpis poškození), strop zkrácení cooldownu | přeložené, nevyzkoušené |
| Mřížka arén, vzdálený log | hotovo, vyzkoušeno |
| Jmenovky WoW vypnuté (kreslí se jen ukazatele životů hry) | hotovo, vyzkoušeno (vypnuté i se zapnutým nastavením) |
| Sloup světla nad kořistí | hotovo, vyzkoušeno |
| Ikona předmětu hry v batohu (předměty hry nejsou v `Item.dbc`, ikona ze šablony od serveru) | hotovo, vyzkoušeno |
| Karty knížek, načítací obrazovka, hudba | přeložené beze změn z 1.12, nevyzkoušené |
| Model v okně podle `SetDisplayInfo` (model nepřítele v banneru vlny) | hotovo, vyzkoušeno (okno `HeroDefenseNoticeModel` si půjčuje „budku“ stránky společníků) |
| Akční lišta: nová kouzla se na ni sama nedávají (skládá ji hra) | hotovo, vyzkoušeno (na liště je jen startovní kouzlo hrdiny) |
| Názvy a barvy modifikátorů předmětů v tooltipu | hotovo, vyzkoušeno na meči od zkušebního obchodníka: úroveň kusu modře, modifikátory zeleně, v kterémkoli slotu enchantu |
| Červená kvalita 6 (žeton na nový výběr karet), plovoucí čísla poškození jen od hrdiny, ne od jednotek | přeložené, nevyzkoušené |
| Opravy střel z 1.12 (znovuzaměření na jednotku postavenou v témže snímku, strop doby letu 12 s) | **nepřevedeno**: kód střel je v `benilla-wotlk` jiný. Převést, až když se chyba projeví (střela visí ve vzduchu) |

Úpravy klienta se dělaly dávkami `tools/vyvoj/k1.js` až `k32.js` (přesné náhrady textu, záznam
postupu); seznam kousků z 1.12, které při slučování vypadly, je v pracovním prostředí v
`hd112_konflikty.txt`.

**Co je ověřeno:**

- server se s modulem sestaví a spustí, SQL modulu si nahraje sám, při startu upraví 126 kouzel,
- hrad se po startu postaví na své místo a vyvolá Game mastera a Spirit Healera,
- nová postava začíná před hradem,
- příkazy addonu dojdou ke hře (lobby `join` a `start`, vývojářské `DEV;…`),
- průběh hry do třetí vlny: připojení do lobby, start, výběr rasy stavby a startovního kouzla kartou
  (příkaz `P;0`), startovní výbava, přesun do arény, odpočet, vlny, nepřátelé útočí na hrdinu nebo
  dojdou k hradu, postavená jednotka střílí a počítá se jí poškození,
- stavba jednotek všech 36 linií (příkaz `DEV;build;<linie>`: správná jednotka, usazení na mřížku,
  odmítnutí obsazeného pole a stavby během vlny),
- kouzlo hrdiny: Cleave se naučí kartou, sešle se a zasáhne (`tools/vyvoj/zkouska_kouzlo.sh`),
- startovní kouzla Melee, Ranged a Spell (`tools/vyvoj/zkouska_hrdina.sh`): Ranged střílí bez munice
  a bez půlvteřinového natažení; 60 střel po sobě dalo 60 zásahů bez minutí a resistu a 4 kritické
  zásahy s násobkem 1,5×; Fireball mága zasáhne a nechá hořet,
- všech 58 kouzel z knížek u všech pěti class (`tools/vyvoj/zkouska_kouzel.js`): automatický boj je
  sesílá, plošná kouzla klade na zem, kouzla obrany jdou po ztrátě života, totemy šamana stojí;
  kouzla na podporu jednotek jdou ručně (automatický boj je sesílá jen u živé jednotky),
- kořist z nepřátel: sloup světla, okno kořisti, sebrání předmětu, modifikátory předmětu v okně,
- Černý trh: okno obchodu, ceny, popisek s úrovní a modifikátory, nákup (strhne goldy, předmět
  v batohu s ikonou), Nová nabídka (strhne 30g, pošle jiné kusy),
- boss (`DEV;boss`): ukazatel bosse, hlášky, hod o kořist bosse a předmět v batohu,
- výhra (`DEV;jump;30`, `DEV;kill`): poslední boss, hod o kořist, okno Vítězství, návrat do lobby,
  zápis `vyhra` do žebříčku,
- prohraná hra: hrad padne, okno výsledků Porážka, oživení u hradu, zápis do žebříčku (`hd_game`,
  `hd_game_player`),
- jmenovky WoW zůstanou vypnuté i se zapnutým nastavením,
- nová postava: na liště jen startovní kouzlo class, žádná původní kouzla class, výbava jen do slotů
  hry (mág: róba, kalhoty, boty, hůl), bez úvodního filmu rasy,
- po vstupu do světa už klient nehlásí chybu Lua (serverový Warden je vypnutý),
- klient: přihlašovací obrazovka, hlavní menu, tvorba hrdiny (karta class vybere správnou class),
  terén hry, model hradu, rozhraní addonu ve hře (lišta hradu, goldy, arény, panel jednotek s cenami,
  měřič poškození, statistiky), mřížka arény, ukazatele životů, válečný pohled kamery, bannery
  (ohlášení vlny, konec vlny, boss) s přechodem do ztracena.

**Co ověřeno není:** rozhovor s Game masterem, vylepšení kouzel z knížek, pravidla kořisti pro více
hráčů („jen pro jednoho hráče“, truhla vlastníka), talenty, více hráčů, stavba kliknutím v klientovi
(ověřena jen serverová cesta příkazem
`DEV;build;<linie>`; zkouška se skrytým oknem kliknutí do světa neumí), varování na zemi, kamera
diváka, strop zkrácení cooldownu, koeficient síly kouzel s předměty, odmítnutí jiné class při tvorbě
postavy.

Zkoušky bez ručního hraní (`tools/vyvoj/`):

- `zkouska.sh <jméno> <vteřin> "<čas>:<příkaz>" …` přihlásí zkušební postavu, pošle příkazy addonu
  a vypíše logy serveru. Okno klienta je skryté (`WOW_PROBE_PARK=hidden`), snímek jde udělat i tak;
  `HD_PARK=off` okno ukáže,
- řádek `lua:<kód>` v příkazech `zkouska.sh` spustí kód v klientovi; `zkouska_kouzlo.sh [kouzlo]` jím
  sešle kouzlo hrdiny a vypíše zásahy z bojového logu,
- `zkouska_hrdina.sh [postava] [počet]` opakovaně sesílá kouzlo z prvního tlačítka lišty a vypíše
  zásahy, kritické zásahy, minutí, resisty, začátky sesílání a poslední chybovou hlášku. Zkušební
  postavy na účtu `hdtest`: `Hdvalecnik` (Melee), `Hdlovec` (Ranged), `Hdmag` (Spell), `Hdcarodej`
  (DoT), `Hdsaman` (Shaman). Jinou postavu jde zkoušet až po skončení rozehrané hry (příkaz `DEV;end`),
- `node zkouska_kouzel.js <postava>` naučí postavu všechna kouzla její class, zapne automatický boj,
  pustí vlnu, ubere hrdinovi život a vypíše pro každé kouzlo seslání, zásahy, kritické zásahy,
  léčení, aury a minutí z bojového logu klienta a chybové hlášky,
- `menu.sh <jméno> <čas> [lua] [proměnné]` vyfotí obrazovku menu; kódem jde i založit postavu
  (`HdCreate_SelectClass(2); CharacterCreateNameEdit:SetText("Jmeno"); CharacterCreate_Okay()`),
- `node addon_bez_okna.js [scénář]` zkouší addon úplně bez okna, bez vykreslování a bez serveru:
  načte ho do rozhraní klienta, podle scénáře posílá zprávy serveru, otevírá okna, kliká a vypíše
  chyby Lua. Výchozí scénář `addon_scenar.txt` projde celou hru od lobby po výsledky.

## Jak vznikl serverový kód

1. Soubory `hd_*` a `hero_defense*` z `src/scripts/custom/` (20 400 řádků) se zkopírovaly do `prevod/`.
2. `tools/prevod/translate.js` je mechanicky přeložil do `src/` (jména metod, hlavičky, makra;
   asi 1 350 náhrad). Skript se už **nesmí pouštět znovu**, přepsal by ruční úpravy.
3. Zbytek se opravil ručně. Rozdíly mezi jádry, které se opakují, řeší jedno místo: `hd_compat.h`
   (logování a dotazy ve stylu printf, registrace skriptů ve stylu vmangos, vizuály kouzel, bojový
   log, cooldowny, modifikátory kouzel, kořist, pohyb bez hledání cesty).

Složka `prevod/` (původní soubory) a překladový skript jsou jen pracovní, po dokončení převodu se smažou.

## Jak vznikla data

`tools/prevod/export_db.js` přečetl hotové řádky Hero Defense z databáze verze 1.12 (stav k
changelogu 124) a zapsal je ve schématu AzerothCore. Změny dat z changelogu 125 až 127 jsou ručně
v `hd_09_zmeny_125_127.sql`. Soubory jdou spustit opakovaně; server je nahrává sám při startu.

Zdrojem pravdy jsou od teď soubory v `data/sql/`. Ruční SQL verze 1.12 (`sql/hero_defense/`)
převedené není.

**Generátory dat** (`tools/data/`) jsou převedené všechny tři. Jednotky a předměty:

- `gen_units.js` (strom jednotek: útoky, schopnosti, role, staty, modely, zbraně) píše
  `hd_20_jednotky.sql`,
- `gen_items.js` (předměty a modifikátory) píše `hd_21_predmety.sql`, `addon/HeroDefense/ItemAffixes.lua`
  a s cestou ke klientovi i jeho `hero_defense/item_names.rs`.

Oba vznikly z generátorů verze 1.12 ve stavu changelogu 127; tabulky dat a výpočty jsou beze změny,
jiné jsou jen sloupce šablon NPC a předmětů. Server vygenerovaný soubor nahraje při startu, a znovu
pokaždé, když se změní. `tools/data/porovnej.js <soubor.sql> <tabulky>` pustí soubor nad zkušební
kopií tabulek a porovná je s databází serveru: oba generátory dávají data shodná s tím, co server
měl (předměty až na nepoužité sloupce ke kouzlům předmětu).

**Generátor kouzel hrdinů** má dva kroky, protože kouzla jsou dál popsaná sloupci tabulky kouzel
verze 1.12 (stavba efektů vychází z kouzel 1.12):

1. `node tools/data/gen_spells.js` z tabulky `tools/data/spells.csv` napíše katalog serveru
   `src/hd_hero_spells.h`, soubor klienta `hero_defense_heroes.rs` (názvy, popisy, čísla) a mezikrok
   `tools/data/kouzla_hrdinu_112.sql`: co které kouzlo mění, ve tvaru SQL verze 1.12. Mezikrok se do
   databáze nepouští.
2. `node tools/prevod/gen_hero_spells.js` složí výsledné hodnoty 1.12 (základní řádek kouzla +
   přiřazení z mezikroku), napíše z nich úpravy kouzel serveru `src/hd_hero_spell_patches.cpp`
   a v souboru klienta dosadí přesnou masku rodiny kouzla.

Základní řádky kouzel 1.12 bere druhý krok z tabulky `hd_spell_backup` v databázi 1.12, a když
databáze 1.12 není po ruce, z místní kopie `tools/data/mistni/kouzla_zaklad_112.json` (zapíše ji
`node tools/prevod/gen_hero_spells.js zaloha`; necommituje se, jsou to hodnoty z dat hry). Na tom,
co je zrovna nasazené v databázi 1.12, výsledek nezávisí. Nové kouzlo, které v kopii není, potřebuje
jednou databázi 1.12 kvůli základnímu řádku.

Oba kroky dávají stejné soubory jako dřív, až na Quick Strike: jeho úprava byla na hodnotách
z changelogu 124, protože se původně četla z místní databáze 1.12 bez změn 125 až 127.

Co se při převodu dat změnilo:

- modely NPC jsou v `creature_template_model`, zbraně v `creature_equip_template` podle čísla NPC,
- příznaky NPC: obchodník a další bity `npc_flags` mají v 3.3.5a jiné hodnoty,
- „je vidět na velkou dálku“ je `creature_template_addon.visibilityDistanceType = 4`,
- „bez regenerace“ je `RegenHealth = 0`, „bez XP“ `flags_extra` 64,
- nepřevedeno: imunity vůči mechanikám (9 šablon) a způsob pohybu `inhabit_type` (40 šablon),
- 4 šablony mají nulovou rychlost pohybu, server je při načtení opraví a ohlásí.

## Kouzla

Klient zná jen kouzla ze svého `Spell.dbc`. Hra proto používá existující NPC kouzla jako „nosiče“:
server jim dá jiný účinek, klient jiný název, ikonu a míření. Čísla musí sedět na obou stranách.

| | Verze 1.12 | Verze 3.3.5a |
|---|---|---|
| Server | SQL nad `spell_template` (`hero_defense_towers.sql`, `hero_defense_loot.sql`) | `src/hd_spells.cpp`: úprava `SpellInfo` v paměti po načtení (`GlobalScript::OnLoadSpellCustomAttr`), do databáze ani DBC se nic nepíše |
| Klient | `benilla-formats` `spells/hero_defense.rs` | stejný soubor ve forku `benilla-wotlk` |

Server při startu napíše do logu „upraveno 126 kouzel“: 36 kouzel stavby, 24 vizuálních aur,
2 rychlosti střel, svitek zkušenosti a 63 kouzel hrdinů. Menší číslo znamená, že některé kouzlo
v `Spell.dbc` chybí.

Deset nosičů z 1.12 ve verzi 3.3.5a neexistuje a má **jiná čísla**:

| K čemu | 1.12 | 3.3.5a |
|---|---|---|
| stavba Necromancer | 20734 | 42585 |
| stavba Banshee | 26620 | 42605 |
| stavba Abomination | 16771 | 48764 |
| stavba Jedovatec | 28218 | 45277 |
| stavba Harpunář | 28535 | 42321 |
| aura zpomalení | 6388 | 3600 |
| aura nemoc | 28356 | 12627 |
| aura kořínky | 24152 | 11922 |
| aura posílení od hrdiny | 2189 | 22805 |
| aura ochrana od hrdiny | 2194 | 26563 |

Náhrady se hledaly skripty `tools/vyvoj/najdi_nosice.js` a `najdi_aury.js`; `spell335.js` vypíše
stavbu kouzla ze `Spell.dbc` serveru.

Stavba jednotky: kouzlo má efekt vyvolání (`SPELL_EFFECT_SUMMON`, vlastnosti 64) na místo kliknutí,
vyvolaná jednotka je dočasné vyvolání hráče a `hd_tower.cpp` ji usadí na mřížku arény nebo odmítne
(obojí zapíše do `Server.log`).

**Kouzla hrdinů** (63 kouzel: katalog z `tools/heroes/spells.csv` verze 1.12 a jejich pomocná kouzla):
čísla jsou kouzla class z 1.12, v 3.3.5a všechna existují, ale 26 z nich má jinou stavbu efektů
(Whirlwind spouští další kouzlo, Blizzard, Volley a Rain of Fire dávají poškození přes spouštěné
kouzlo, Stormstrike je úplně jiný…). Převod dělá `tools/prevod/gen_hero_spells.js`:

- co Hero Defense nastavuje, bere ze SQL verze 1.12 (`hero_defense_hero_spells.sql`), hodnoty
  z databáze verze 1.12 (jen čte),
- sloupce, které SQL nastavuje (cena, čas, cooldown, dosah, trvání, rodina a její bit, příznaky),
  převezme; **efekty nastaví celé podle 1.12** (typ, aura, cíle, hodnoty, polomer, perioda),
- ostatní (vizuál, škola, příznaky, které Hero Defense nemění) zůstává podle 3.3.5a,
- výsledek zapíše do `src/hd_hero_spell_patches.cpp` (ručně neupravovat). `node gen_hero_spells.js
  zprava` jen vypíše, co se u kterého kouzla mění.

Klient má tatáž kouzla v `hero_defense_heroes.rs` (vygenerováno ve verzi 1.12); bity rodiny kouzel
jsou srovnané se serverem dávkou `tools/vyvoj/k19.js`. `porovnej_kouzla.js` vypíše rozdíly stavby
kouzel mezi 1.12 a 3.3.5a.

Co je u kouzel hrdinů jinak než ve verzi 1.12:

- Střely (Arcane Shot, Serpent Sting, Multi-Shot, Aimed Shot, Volley, Jedová střela): AzerothCore
  přičítá kouzlům ze střelné zbraně 0,5 s sesílání a chce munici. Ve verzi 1.12 to vypínala úprava
  jádra; tady to řeší modul (viz Úpravy jádra ve forku, část „Co modul řeší bez úpravy jádra“).
- Šance na kritický zásah, koeficient síly kouzel a „kouzlo nemine“ jsou podle hry přes háčky
  v jádře forku (viz Háčky do jádra). Tabulka `spell_bonus_data` se pro Spell, DoT a Shamana
  nepoužívá, Ranged a Melee v ní mají bonus z útoku vynulovaný.
- **Požadavek totemu:** 3.3.5a má kromě předmětu totemu (`Totem`) i kategorii totemu
  (`TotemCategory`, Earth Totem, Air Totem). Generátor ruší obojí na serveru i v klientovi; dokud
  rušil jen předmět, totemy šamana nešly seslat.
- **Modifikátory kouzel hry jsou bez aury** (`HdNewSpellMod`). Jádro AzerothCore u modifikátoru čte
  auru, ze které vznikl; dávka `j4.js` to u modifikátoru bez aury přeskočí (jinak pád serveru).
- Skripty jádra `spell_warr_rend`, `spell_pri_power_word_shield` a `spell_sha_lightning_shield` jsou
  od kouzel odpojené (`data/sql/db-world/hd_10_kouzla_hrdinu.sql`), přepočítávaly by naše hodnoty
  nebo by při každém seslání psaly chybu.
- Při startu serveru zůstala v `Errors.log` tři varování tabulky `spell_group` (pravidla jádra pro
  původní podobu kouzel 5570, 51726, 60431); na hru nemají vliv.

## Úpravy jádra ve forku

Většinu pravidel řeší modul skriptovými událostmi. Co AzerothCore událostí nenabízí, je změněno přímo
v jádře. Každá úprava má u sebe komentář začínající `Hero Defense:` a je zapsaná v dávce
`tools/vyvoj/j1.js` až `j4.js` (přesné náhrady textu; při slučování s novější verzí AzerothCore
ukážou, co se má znovu nanést). Server je určený jen pro Hero Defense, úpravy platí pro všechny hráče.

| Soubor | Úprava |
|---|---|
| `Movement/MovementGenerators/PointMovementGenerator.cpp` | Pohyb do bodu s `generatePath = false` jde rovně do zadaného bodu. Původně se cesta hledala po navigační síti vždy a výška se brala z mapy serveru; jednotky pak chodily 5 yardů pod plošinou arény. |
| `Entities/Unit/HeroDefenseHooks.h`, `.cpp` (nové) | Sedm ukazatelů háčků, které volá jádro (viz Háčky do jádra). |
| `Entities/Unit/Unit.cpp` | Volání háčků: šance a síla kritického zásahu schopnosti hrdiny, koeficient síly kouzel, jistý zásah (bez resistu, bloku, glancing, schopnost zbraní nemine), poškození kouzla před pohlcením a po udělení, rána zbraní. |
| `Entities/Object/Object.cpp` | Jistý zásah: kouzlo do nepřítele hry nemine. |
| `Spells/Auras/SpellAuraEffects.cpp` | Tik poškození v čase hrdiny může být kritický. |
| `Entities/Player/PlayerUpdates.cpp` | Hráč útočí zbraní i zády k cíli. |
| `Entities/Player/PlayerStorage.cpp` | Sloty výbavy hrdiny: jen helma, hrudník, nohy, boty, jeden prsten, jeden trinket a jedna zbraň (Ranged na dálku, ostatní v pravé ruce; Warrior navíc štít, Shaman druhou sekeru). Kořist: mrtvola určená jednomu hráči patří jen jemu, i když je ve skupině hry. |
| `Entities/Player/Player.cpp` | Truhla s hráčem jako vlastníkem je jen jeho. Zkrácení cooldownu schopnosti hrdiny má strop 80 %. Kouzla class a schopnosti rasy se z dovedností neučí (`learnSkillRewardedSpells`): jádro je jinak vrací při každém přihlášení. Modifikátor kouzla bez aury (vylepšení, karty a předměty hry) platí vždy a kouzlo si ho nezaznamenává (`ApplyModToSpell`, `HasSpellModApplied`, dávka `j4.js`); jádro jinak četlo neexistující auru a server spadl. |
| `Server/WorldSession.cpp` | Návody WoW (vykřičníky nad lištou) klient dostane všechny jako přečtené. |

Co modul řeší bez úpravy jádra, i když to ve vmangos úprava jádra byla:

- **Nastavení serveru** (`HdWorldBridge::OnAfterConfigLoad`), bez ohledu na `worldserver.conf`: Warden
  vypnutý (kontroluje původního klienta a jeho kontrola Lua v našem klientovi končila chybou), rage
  jen ze hry (příjem i úbytek z jádra na nule), bez úvodního filmu rasy, chat, kanály a skupina
  společné pro obě frakce (changelog 21).
- **Střelba bez munice:** Ranged hrdina má pasivní auru „Requires No Ammo“ (46699), kterou jádro
  3.3.5a zná (`HdEnsureClassSkills`).
- **Střely hned:** jádro kouzlům ze slotu zbraně na dálku přidává 0,5 s natažení; šest střel hrdiny
  má proto prázdný záznam doby sesílání. Generátor kouzel to pozná z 1.12 a zapíše do
  `hd_hero_spell_patches.cpp`.
- **Hrdina nemusí být otočený k cíli:** kouzla hrdinů mají vynulované `FacingCasterFlags`.
- **Jen 5 class:** `AccountScript::CanAccountCreateCharacter` (`HdAccountBridge`).
- **Bonus z attack power** u pěti kouzel Ranged a Melee je v `spell_bonus_data` vynulovaný
  (`hd_11_kouzla_hrdinu_bonus.sql`); verze 1.12 ho neměla.

## Háčky do jádra

Ve vmangos volalo háčky `HeroDefense_*` přímo upravené jádro (22 zásahů ve 20 souborech). Tady většinu
volá `hd_core_bridge.cpp` ze skriptových událostí AzerothCore:

`AddonCommand`, `Chat`, `CharEnum`, `Repop`, `BlockRepop`, `ItemUse`, `SpellCast`, `SpellCastAt`,
`DamageTaken`, `PeriodicTick`, `PlayerFaction`, `TeleportAllowed`, `VendorAllowed`, `VendorList`,
`VendorBuy`, `NoAutoAttack`.

Sedm háčků událost nemá a volá je přímo jádro forku. Ukazatele jsou definované v jádře
(`HeroDefenseHooks.cpp`), aby šlo jádro sestavit i slinkovat bez modulu; modul je jen nastaví:

| Háček | Kde ho jádro volá | Co dělá |
|---|---|---|
| `HeroSpellCrit` | `Unit::SpellDoneCritChance`, `SpellTakenCritChance`, `AuraEffect::CalcPeriodicCritChance` | Schopnosti hrdiny mají jednu základní šanci na kritický zásah (i poškození v čase a kouzla, která ve WoW kriticky nezasahují), oběť ji nemění. |
| `HeroCritBonusPct` | `Unit::SpellCriticalDamageBonus`, `CalculateSpellDamageTaken` | Kritický zásah hrdiny je 1,5× (i střely a údery zbraní), s kartami víc. |
| `SpellCoeff` | `Unit::SpellDamageBonusDone` | Vlastní koeficient síly kouzel Spell, DoT a Shamana, bez tabulky `spell_bonus_data` a bez postihu nízkého ranku. |
| `SureHit` | `Unit::MeleeSpellHitResult`, `isSpellBlocked`, `CalcAbsorbResist`, `RollMeleeOutcomeAgainst`, `WorldObject::MagicSpellHitResult` | Útok na nepřítele hry nemine a nepřítel ho neodrazí, nevykryje ani zčásti neodolá. Rány zbraní řeší navíc most (`OnBeforeRollMeleeOutcomeAgainst`). |
| `SpellHitDamage` | `Unit::CalculateSpellDamageTaken` | Přímý zásah kouzlem po kritickém zásahu a před pohlcením; talenty ho mohou změnit. |
| `SpellDamage` | `Unit::DealSpellDamage` | Hráč udělil poškození kouzlem (legendární itemy, talenty). |
| `MeleeHit` | `Unit::AttackerStateUpdate` | Rána zbraní hráče (očarování zbraní Shamana). |

## Menu a addon

- **Menu** (`glue/HeroDefenseGlue/`): klient ho načte po původním GlueXML ze složky
  `<HD_ASSETS>/../glue` (nebo `HD_GLUE`). Obrázky pozadí jsou v addonu (`addon/HeroDefense/Login/`),
  proto musí být addon zkopírovaný ve složce addonů klienta.
- Rozdíly proti 1.12: skripty dostávají `self` a argumenty události (ne `this`, `arg1`); menu má
  `GetCVar`/`SetCVar`; adresa serveru je CVar `realmList`; původní seznam class má 10 položek, karty
  se na něj mapují podle souboru class a rasa se losuje jen z těch, které class umí.
- **Addon** (`addon/HeroDefense/`): převod jazyka dělá `tools/prevod/lua51.js` (jde pouštět opakovaně).
- **Příkazy addonu jdou i bez skupiny.** Addon posílá všechno přes `SendAddonMessage("HD", text,
  "PARTY")`. Klient 3.3.5a zprávu na kanál skupiny mimo skupinu neodešle; `benilla-wotlk` proto zprávy
  `HD<TAB>…` pouští vždy (`ui_chat/input/mod.rs`). Zkoušky, které posílají příkazy šeptem sobě,
  tuhle cestu neověří: tlačítka zkoušet kliknutím (`lua:HeroDefenseLobbyMain:Click()`).
- **Addon smí sesílat kouzla.** Klient 3.3.5a hlídá, aby chráněné funkce (seslání kouzla, výběr cíle,
  akční tlačítka) nevolal kód addonu, a hlásí „Interface action failed because of an AddOn“. Naše
  rozhraní ale kouzla sesílá samo (stavba z panelu jednotek, míření, automatický boj). Klient
  `benilla-wotlk` proto addon se jménem `HeroDefense` načítá jako součást rozhraní (`ui_script/addons.rs`)
  a jeho `.toc` má `## Secure: 1` (kvůli uloženým proměnným). Jiných addonů se to netýká.

## Co se chová jinak než ve vmangos (hlídat při zkoušení)

- **Pohyb jednotek:** terén oblasti hry zná jen klient, navigační sítě serveru jsou z původního terénu.
  Všechny přesuny jdou přes `HdMovePoint` (přímo do bodu, výšku počítá hra); spoléhá na úpravu jádra
  výše. Mrtvolu vrací do výšky, kde jednotka padla, `HdKeepDeathHeight` (jádro ji jinak nechá spadnout
  na svou mapu). Co se dál řídí mapou serveru: skoky (`MoveJump`) a všechno, co by jednotky poslalo
  přes hledání cesty jádra (pronásledování cíle, návrat domů) – skripty hry to nepoužívají.
- **Aury:** `SpellAuraHolder` → `Aura`, `Aura` jednoho efektu → `AuraEffect`. Místa aur 3.3.5a nedělí
  na buffy a debuffy. Dobu aury posílá 3.3.5a klientovi samo; řádky `AD` ze serveru jsou jen záloha.
- **Modifikátory kouzel** (`HdNewSpellMod`): maska je 96bitová, hra používá dolních 64 bitů. Kouzla
  hrdinů mají z 1.12 dolní slovo bitů rodiny a vlastní bit v druhém slově, třetí slovo je nulové.
- **Oblast hry:** pravidlo „přesun jen do oblasti hry“ platí i tady. Okolí hradu se nahrává hned po
  startu serveru, hrad nečeká na prvního hráče. Klient i server mají celý svět (verze 1.12 jen výřez).
- **Skupina hry:** zakládá se přes `sGroupMgr`.
- **Kořist z nepřátel, bosse a truhly:** hra ji vkládá ručně. AzerothCore počítá vložené předměty
  jako nesebrané jen u kořisti s vlastníkem (`lootOwnerGUID`, jinak ho nastavuje jen `FillLoot`);
  bez něj mrtvola nebyla pro klienta prohledatelná. Předměty se proto vkládají přes `HdLootAdd`
  (`hd_compat.h`). Server kořist při otevření nepřepíše (ověřeno).
- **Plošné kouzlo kolem hrdiny** zasáhne nepřítele do poloměru plus velikosti nepřítele, velikost
  hrdiny se nepočítá. Podmínky automatického boje proto měří `IsWithinDist(…, true, false, true)`;
  s velikostí hrdiny šly výkřiky válečníka o 1,5 yd dřív a nikoho nezasáhly.
- **Odpojený hráč zůstává ve světě:** po zavření klienta bez odhlášení (pád, ALT+F4) nechá
  AzerothCore postavu 60 s ve hře (`DisconnectToleranceInterval`) a nové přihlášení se k ní vrátí
  i s rozehraným stavem. Ve zkouškách to znamená, že GM změny (`.modify hp`) přežijí do další
  zkoušky, když začne do minuty.
- **Ikona předmětu v batohu:** klient 3.3.5a ji bere z `Item.dbc` podle čísla předmětu, bez šablony
  ze serveru. Předměty hry (90200 až 91335) v něm nejsou, `benilla-wotlk` proto vezme ikonu ze
  šablony (dávka `k32.js`). Postava, popisek, obchod a kořist čtou šablonu i v původním klientovi.
  Klient 1.12 `Item.dbc` neměl. Nový předmět hry tedy nepotřebuje úpravu dat klienta.
- **Nadpisy oken WoW** jsou ve 3.3.5a v jiných vrstvách než v 1.12 (nadpis obchodníka v BORDER).
  Addon proto dává nadpis upravovaného okna vždy nad svůj štítek (`HeroDefense_SkinTitle`).
- **Tlačítko 3.3.5a nemá `SetTextColor`** (1.12 ho mělo): kód addonu s `if b.SetTextColor` tiše nic
  neudělá. Barva textu tlačítka se mění písmem (`SetNormalFontObject`, `SetHighlightFontObject`);
  tak jsou zesvětlené volby rozhovoru (`Blizzard.lua`).
- **Jména kouzel hrdinů:** server zná jen jméno nosiče ze `Spell.dbc` 3.3.5a (Epidemic je tam Death
  Coil, Quick Strike Stormstrike), klient ukazuje jméno hry (`hero_defense_heroes.rs`). Kouzlo se proto
  mezi serverem a addonem předává číslem (`KB;číslo`, nové kouzlo na lištu), ne jménem; podle jména
  se devět kouzel na lištu nedostalo. Platí pro každou novou zprávu, která kouzlo jmenuje.
- **Odhlášení mrtvé postavy:** AzerothCore při odhlášení mrtvou postavu uvolní sám (`BuildPlayerRepop`,
  `RepopAtGraveyard` → háček hry `HdRepop`). Mimo běžící hru ji hra hned oživí u hřbitova, v běžící
  hře z ní je duch u hřbitova a hra ho oživí na konci kola. Konec hry oživuje jen hráče online; duch
  offline hráče se proto oživuje u Spirit Healera (standardní rozhovor, menu 83, skript
  `hd_spirit_healer`), bez nemoci z oživení (`OnPlayerResurrect`).
- **Kletby:** 3.3.5a dovolí na cíli jen jednu kletbu od jednoho sesilatele (typ kouzla
  `SPELL_SPECIFIC_CURSE` podle `Dispel`). Kletby hrdiny DoT (Curse of Weakness, Curse of the Elements)
  ho proto nemají (`hd_spells.cpp`, typ se po úpravě počítá znovu, jádro ho určí před háčkem modulu),
  jinak se při automatickém boji navzájem přepisovaly.
- **Spodní lišta 3.3.5a** má navíc mikro tlačítka Achievement, PVP a LFD, ukotvená řetězem za Knihou
  kouzel. Po přesunu Knihy na lištu hry stála vpravo za batohem; addon je schovává (`Layout.lua`).
- **Log:** řádky hry jdou do `Server.log` pod kategorií `server.herodefense`, vlastní
  `HeroDefense.log` zůstává.
- **Chyba dotazu do databáze shodí server:** AzerothCore při dotazu na neexistující tabulku nebo
  sloupec server ukončí (vmangos jen zapsal chybu). Všechny dotazy modulu jsou proti nové databázi
  zkontrolované; nový dotaz je potřeba vždy vyzkoušet.
- **Startovní předměty:** seznam věcí, které se hrdinovi na začátku hry uklízejí z batohu, se bere
  z `CharStartOutfit.dbc` a tabulky `playercreateinfo_item` (dřív ze zálohy tabulky z 1.12).
- **Tvorba postavy:** 3.3.5a nabízí 10 class včetně Death Knighta; menu ukazuje jen našich 5 karet
  a server jinou class odmítne. Rasa může být jen taková, kterou 3.3.5a pro danou class zná (menu
  losuje z nich); ve verzi 1.12 mohla být každá rasa každou z 5 class.
- **Kouzla a výbava nové postavy:** původní výbava class je v `CharStartOutfit.dbc`, tabulka
  `playercreateinfo_item` ji řádky s množstvím −1 vyřazuje a přidává výbavu hry
  (`hd_13_startovni_vybava.sql`). Modul bere startovní výbavu hrdiny z této tabulky; bez těch řádků
  hrdina po startu hry neměl nic. Startovní kouzlo class je v `playercreateinfo_spell_custom`.
- **XP za zabití:** `Player::GiveXP` s obětí nedá nic, když oběť nemá majitele kořisti (žádný hráč do
  ní nedal poškození); vmangos tu podmínku nemá. Nepřátele často zabijí jen jednotky, hra proto volá
  `GiveXP(xp, nullptr)` (changelog 12).
- **Dosah kořisti:** ve vmangos měl hráč o 4 yardy delší dosah na mrtvolu (klient a server ji
  měřily jinak). Tady se nepřeváděl; AzerothCore počítá dosah i s velikostí obou jednotek. Když
  hrdina u mrtvoly jen poklekne bez okna, je potřeba dosah přidat.
- **Talenty WoW:** vmangos měl vypnutý reset talentů při změně levelu (kouzla z knížek jsou i
  talentová). AzerothCore počítá utracené talenty jen z tabulky talentů postavy, naučené kouzlo je
  nezvyšuje (ověřeno čtením jádra: `Player::addTalent` se volá jen při učení talentu a při načtení
  tabulky talentů), reset tedy nenastane. Ve hře to vyzkoušené není.

## Další kroky

1. Vyzkoušet ve hře rukou: stavbu kliknutím, vylepšení kouzel z knížek, hru více hráčů (kořist
   jen pro jednoho, hod o kořist bosse mezi hráči), talenty, varování na zemi, kameru diváka.
2. Klient: opravy střel z 1.12 jen pokud se chyba projeví (střela visí ve vzduchu).
3. Nástroje pro terén a balíček pro hráče.
