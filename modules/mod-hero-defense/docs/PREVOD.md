# Hero Defense – převod na WotLK (AzerothCore 3.3.5a)

Stav převodu z verze pro WoW 1.12 (vmangos, repozitář `Andersadam/hero-defense-core`, větev
`hero-defense`). Výchozí stav zdrojáků: commit `42d248657` (changelog 127).

Původní verze se dál vyvíjí zvlášť. Co do ní přibude po changelogu 127, se sem musí přenést ručně.

## Stav k 29. 11. 2026

| Část | Kde | Stav |
|---|---|---|
| Serverové skripty hry (19 800 řádků) | `src/` | přeložené a sestavené; ve hře vyzkoušen start, první tři vlny, stavba jednotek a startovní kouzla tří class |
| Most na jádro | `src/hd_compat.*`, `src/hd_core_hooks.*`, `src/hd_core_bridge.cpp` | hotový, všechny háčky napojené (7 z nich volá přímo jádro forku) |
| Úpravy jádra ve forku | `src/server/game/` (dávky `tools/vyvoj/j1.js` až `j3.js`) | háčky bez skriptové události a pravidla hry z jádra 1.12, viz Úpravy jádra ve forku |
| Kouzla stavby, vizuální aury, svitek | `src/hd_spells.cpp` | hotovo, úprava v paměti při startu serveru |
| Kouzla hrdinů (knížky kouzel) | `src/hd_hero_spell_patches.cpp` (generuje `tools/prevod/gen_hero_spells.js`) | 63 kouzel převedeno; vyzkoušena tři (Cleave, Arcane Shot, Fireball) |
| Databáze – základ | `data/sql/db-world/`, `data/sql/db-characters/` | hotovo: 14 tabulek hry, 256 šablon NPC, 191 předmětů, 4 objekty, hrad, start nových postav před hradem |
| Databáze – tvorba hrdinů | `hd_12_tvorba_hrdinu.sql`, `hd_13_startovni_vybava.sql` (generuje `tools/prevod/gen_start_gear.js`) | hotovo: startovní kouzlo class, lišta, stejné staty ras, startovní výbava jako v 1.12 |
| Databáze – oblast hry a obchodníci | `hd_14_oblast_hry.sql`, `hd_15_obchodnici.sql` | hotovo: 373 cizích NPC v oblasti hry a 11 objektů u hradu vypnuto, nabídka zkušebních obchodníků (nákup vyzkoušen) |
| Menu (přihlášení, hlavní menu, tvorba hrdiny) | `glue/HeroDefenseGlue/` | převedené na GlueXML 3.3.5a, vyzkoušené se snímky |
| Addon (rozhraní ve hře) | `addon/HeroDefense/` | převedený na Lua 5.1 a API 3.3.5a, načte se a kreslí; jednotlivá okna vyzkoušená nejsou |
| Modely a obrázky | `assets/` | hrad, načítací obrazovka |
| Klient | fork `benilla-wotlk`, větev `hero-defense` | viz tabulka níže |
| Nástroje (generátory dat, terén, balíček) | – | nezačato |

### Klient (`benilla-wotlk`)

| Funkce | Stav |
|---|---|
| Terén oblasti hry (srovnaná plocha, povrch, voda, schované objekty) | hotovo, vyzkoušeno |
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
| Karty knížek, sloup světla nad kořistí, načítací obrazovka, hudba | přeložené beze změn z 1.12, nevyzkoušené |
| Model v okně podle `SetDisplayInfo` (model nepřítele v banneru vlny) | hotovo, vyzkoušeno (okno `HeroDefenseNoticeModel` si půjčuje „budku“ stránky společníků) |
| Akční lišta: nová kouzla se na ni sama nedávají (skládá ji hra) | hotovo, vyzkoušeno (na liště je jen startovní kouzlo hrdiny) |
| Názvy a barvy modifikátorů předmětů v tooltipu | hotovo, vyzkoušeno na meči od zkušebního obchodníka: úroveň kusu modře, modifikátory zeleně, v kterémkoli slotu enchantu |
| Červená kvalita 6 (žeton na nový výběr karet), plovoucí čísla poškození jen od hrdiny, ne od jednotek | přeložené, nevyzkoušené |
| Opravy střel z 1.12 (znovuzaměření na jednotku postavenou v témže snímku, strop doby letu 12 s) | **nepřevedeno**: kód střel je v `benilla-wotlk` jiný. Převést, až když se chyba projeví (střela visí ve vzduchu) |

Úpravy klienta se dělaly dávkami `tools/vyvoj/k1.js` až `k28.js` (přesné náhrady textu, záznam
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
- nová postava: na liště jen startovní kouzlo class, žádná původní kouzla class, výbava jen do slotů
  hry (mág: róba, kalhoty, boty, hůl), bez úvodního filmu rasy,
- po vstupu do světa už klient nehlásí chybu Lua (serverový Warden je vypnutý),
- klient: přihlašovací obrazovka, hlavní menu, tvorba hrdiny (karta class vybere správnou class),
  terén hry, model hradu, rozhraní addonu ve hře (lišta hradu, goldy, arény, panel jednotek s cenami,
  měřič poškození, statistiky), mřížka arény, ukazatele životů, válečný pohled kamery, bannery
  (ohlášení vlny, konec vlny, boss) s přechodem do ztracena.

**Co ověřeno není:** rozhovor s Game masterem, konec hry a zápis výsledku, ostatních 60 kouzel
hrdinů a jejich vylepšení z knížek, kořist (i pravidla „jen pro jednoho hráče“ a truhla vlastníka),
talenty, itemy, obchodník, více hráčů, stavba kliknutím v klientovi (ověřena jen serverová cesta
příkazem `DEV;build;<linie>`), varování na zemi, kamera diváka, strop zkrácení cooldownu, koeficient
síly kouzel s předměty, odmítnutí jiné class při tvorbě postavy.

Zkoušky bez ručního hraní (`tools/vyvoj/`):

- `zkouska.sh <jméno> <vteřin> "<čas>:<příkaz>" …` přihlásí zkušební postavu, pošle příkazy addonu
  a vypíše logy serveru. Okno klienta je skryté (`WOW_PROBE_PARK=hidden`), snímek jde udělat i tak;
  `HD_PARK=off` okno ukáže,
- řádek `lua:<kód>` v příkazech `zkouska.sh` spustí kód v klientovi; `zkouska_kouzlo.sh [kouzlo]` jím
  sešle kouzlo hrdiny a vypíše zásahy z bojového logu,
- `zkouska_hrdina.sh [postava] [počet]` opakovaně sesílá kouzlo z prvního tlačítka lišty a vypíše
  zásahy, kritické zásahy, minutí, resisty, začátky sesílání a poslední chybovou hlášku. Zkušební
  postavy na účtu `hdtest`: `Hdvalecnik` (Melee), `Hdlovec` (Ranged), `Hdmag` (Spell). Jinou postavu
  jde zkoušet až po skončení rozehrané hry (příkaz `DEV;end`),
- `menu.sh <jméno> <čas> [lua] [proměnné]` vyfotí obrazovku menu; kódem jde i založit postavu
  (`HdCreate_SelectClass(2); CharacterCreateNameEdit:SetText("Jmeno"); CharacterCreate_Okay()`).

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

Zdrojem pravdy jsou od teď soubory v `data/sql/`. Ruční SQL verze 1.12 (`sql/hero_defense/`) a
generátory `gen_units.js`, `gen_items.js`, `gen_spells.js` převedené nejsou.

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
  jádra; tady to čeká na úpravu jádra ve forku.
- Šance na kritický zásah, koeficienty síly kouzel a „kouzlo nemine“ jsou podle jádra (nenapojené háčky).
- Skripty jádra `spell_warr_rend`, `spell_pri_power_word_shield` a `spell_sha_lightning_shield` jsou
  od kouzel odpojené (`data/sql/db-world/hd_10_kouzla_hrdinu.sql`), přepočítávaly by naše hodnoty
  nebo by při každém seslání psaly chybu.
- Při startu serveru přibylo v `Errors.log` několik varování tabulek `spell_proc` a `spell_group`
  (pravidla jádra pro původní podobu kouzel 324, 5570, 51726, 60431); na hru nemají vliv.
- Tabulka `spell_bonus_data` jádra dál přidává našim kouzlům bonus ze síly kouzel a útoku.

## Úpravy jádra ve forku

Většinu pravidel řeší modul skriptovými událostmi. Co AzerothCore událostí nenabízí, je změněno přímo
v jádře. Každá úprava má u sebe komentář začínající `Hero Defense:` a je zapsaná v dávce
`tools/vyvoj/j1.js` až `j3.js` (přesné náhrady textu; při slučování s novější verzí AzerothCore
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
| `Entities/Player/Player.cpp` | Truhla s hráčem jako vlastníkem je jen jeho. Zkrácení cooldownu schopnosti hrdiny má strop 80 %. Kouzla class a schopnosti rasy se z dovedností neučí (`learnSkillRewardedSpells`): jádro je jinak vrací při každém přihlášení. |
| `Server/WorldSession.cpp` | Návody WoW (vykřičníky nad lištou) klient dostane všechny jako přečtené. |

Co modul řeší bez úpravy jádra, i když to ve vmangos úprava jádra byla:

- **Nastavení serveru** (`HdWorldBridge::OnAfterConfigLoad`), bez ohledu na `worldserver.conf`: Warden
  vypnutý (kontroluje původního klienta a jeho kontrola Lua v našem klientovi končila chybou), rage
  jen ze hry (příjem i úbytek z jádra na nule), bez úvodního filmu rasy.
- **Střelba bez munice:** Ranged hrdina má pasivní auru „Requires No Ammo“ (46699), kterou jádro
  3.3.5a zná (`HdEnsureClassSkills`).
- **Střely hned:** jádro kouzlům ze slotu zbraně na dálku přidává 0,5 s natažení; šest střel hrdiny
  má proto prázdný záznam doby sesílání (`HD_INSTANT_SHOTS` v `hd_spells.cpp`).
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
- **Kořist z nepřátel a bosse:** vlajka „už vygenerováno“ z vmangos tu není, je potřeba ověřit, že
  server kořist při otevření nepřepíše.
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
- **Dosah kořisti:** ve vmangos měl hráč o 4 yardy delší dosah na mrtvolu (klient a server ji
  měřily jinak). Tady se nepřeváděl; AzerothCore počítá dosah i s velikostí obou jednotek. Když
  hrdina u mrtvoly jen poklekne bez okna, je potřeba dosah přidat.
- **Talenty WoW:** vmangos měl vypnutý reset talentů při změně levelu (kouzla z knížek jsou i
  talentová). AzerothCore počítá utracené talenty jen z tabulky talentů postavy, naučené kouzlo je
  nezvyšuje; reset by tedy nastat neměl, ale ověřené to není.

## Další kroky

1. Vyzkoušet ve hře rukou: stavbu kliknutím, kouzla hrdinů všech class a jejich vylepšení z knížek,
   bosse a konec hry, kořist, varování na zemi, kameru diváka, okna addonu.
2. Klient: opravy střel z 1.12 jen pokud se chyba projeví (střela visí ve vzduchu).
3. Generátory dat a nástroje na schéma AzerothCore.
