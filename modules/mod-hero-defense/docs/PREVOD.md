# Hero Defense – převod na WotLK (AzerothCore 3.3.5a)

Stav převodu z verze pro WoW 1.12 (vmangos, repozitář `Andersadam/hero-defense-core`, větev
`hero-defense`). Výchozí stav zdrojáků: commit `42d248657` (changelog 127).

Původní verze se dál vyvíjí zvlášť. Co do ní přibude po changelogu 127, se sem musí přenést ručně.

## Stav k 28. 11. 2026

| Část | Kde | Stav |
|---|---|---|
| Serverové skripty hry (19 800 řádků) | `src/` | přeložené a sestavené; ve hře vyzkoušen jen start |
| Most na jádro | `src/hd_compat.*`, `src/hd_core_hooks.*`, `src/hd_core_bridge.cpp` | hotový, 7 háčků nenapojených (viz níže) |
| Databáze – základ | `data/sql/db-world/`, `data/sql/db-characters/` | hotovo: 14 tabulek hry, 256 šablon NPC, 191 předmětů, 4 objekty, hrad, start nových postav před hradem |
| Databáze – zbytek | – | chybí: úpravy kouzel (i kouzla stavby jednotek), zbytek tvorby postav, obchodníci, vypnuté spawny v oblasti hry |
| Addon | – | nezačato (Lua pro 1.12, API 3.3.5a se liší) |
| Klient (terén, mřížka, ukazatele, karty…) | fork `benilla-wotlk`, větev `hero-defense` | nezačato |
| Nástroje (generátory dat, terén, balíček) | – | nezačato |

**Co je ověřeno:**

- server se s modulem sestaví a spustí, SQL modulu si nahraje sám,
- hrad se po startu postaví na své místo a vyvolá Game mastera a Spirit Healera,
- nová postava začíná před hradem,
- příkazy addonu dojdou ke hře (lobby `join` a `start`, vývojářské `DEV;arenas;1`, `DEV;wave`),
- **průběh hry do první vlny** (zkouška s klientem i se snímky): připojení do lobby, start, hrdina
  dostane startovní výbavu a přesune se do své arény, hrad hlásí odpočet, vlna 14 zajíců se vyvolá
  a zajíci na hrdinu v aréně útočí; bez hrdiny v aréně dojdou po trase k hradu a server pošle souhrn
  vlny. Bez pádu a bez chyb v logu.

**Co ověřeno není:** rozhovor s Game masterem, další vlny a boss, konec hry a zápis výsledku, stavba
jednotek (chybí kouzla stavby), boj hrdiny kouzly, kořist, talenty, itemy, obchodník, více hráčů.
Klient zatím nemá terén hry, mřížku ani ukazatele, takže aréna vypadá jako holá solná pláň.

Zkouška bez addonu: `tools/vyvoj/zkouska.sh <jméno> <vteřin> "<čas>:<příkaz>" …` přihlásí zkušební
postavu, pošle příkazy a vypíše logy serveru.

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

## Háčky do jádra

Ve vmangos volalo háčky `HeroDefense_*` přímo upravené jádro (22 zásahů ve 20 souborech). Tady je
volá `hd_core_bridge.cpp` ze skriptových událostí AzerothCore, jádro se měnit nemuselo.

Napojené: `AddonCommand`, `Chat`, `CharEnum`, `Repop`, `BlockRepop`, `ItemUse`, `SpellCast`,
`SpellCastAt`, `DamageTaken`, `PeriodicTick`, `PlayerFaction`, `TeleportAllowed`, `VendorAllowed`,
`VendorList`, `VendorBuy`, `NoAutoAttack`.

**Nenapojené** (AzerothCore pro ně událost nemá, bude potřeba malá úprava jádra ve forku):
`HeroSpellCrit`, `HeroCritBonusPct`, `SpellCoeff`, `SureHit`, `SpellDamage`, `SpellHitDamage`, `MeleeHit`.
Dokud nejsou, kouzla hrdinů mají šanci na kritický zásah a koeficienty podle jádra, mohou minout a
účinky itemů a talentů navázané na zásah kouzlem se nespouštějí.

## Co se chová jinak než ve vmangos (hlídat při zkoušení)

- **Pohyb jednotek:** terén oblasti hry zná jen klient, navigační sítě serveru jsou z původního terénu.
  Všechny přesuny jdou přes `HdMovePoint` (přímo do bodu, výšku počítá hra).
- **Aury:** `SpellAuraHolder` → `Aura`, `Aura` jednoho efektu → `AuraEffect`. Místa aur 3.3.5a nedělí
  na buffy a debuffy; doby debuffů nepřátel se posílají jen pro škodlivé aury.
- **Modifikátory kouzel** (`HdNewSpellMod`): maska je 96bitová, hra používá dolních 64 bitů. Vlastní
  bity rodin kouzel hrdinů dával ve verzi 1.12 server z tabulky `spell_template`; tady ještě nejsou.
- **Kouzla hrdinů:** čísla kouzel jsou z 1.12; v 3.3.5a existují, ale část má jiné hodnoty a efekty.
  Úpravy kouzel z 1.12 (`spell_template`, 522 řádků `spell_mod`, 365 řádků `spell_effect_mod`)
  převedené nejsou.
- **Vlastní pakety:** `SMSG_DBLOOKUP` (řádky dat pro klienta) server posílá stejně, klient
  `benilla-wotlk` je ale zatím neumí. Seznam zboží Černého trhu má formát 3.3.5a.
- **Oblast hry:** pravidlo „přesun jen do oblasti hry“ platí i tady. Okolí hradu se nahrává hned po
  startu serveru, hrad nečeká na prvního hráče.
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

## Další kroky

1. První zkouška s klientem: připojení do hry u Game mastera, start, první vlna (příkazy
   vývojářského okna jdou poslat i bez addonu: `SendAddonMessage("HD", "DEV;wave", "WHISPER", jméno)`).
2. Databáze – zbytek: úpravy kouzel hrdinů, tvorba postav (rasy, classy, startovní výbava a kouzla),
   vypnuté spawny cizích NPC v oblasti hry.
3. Nenapojené háčky (úpravy jádra).
4. Klient: datový kanál `SMSG_DBLOOKUP`, terén, mřížka, ukazatele životů, karty, varování na zemi.
5. Addon na API 3.3.5a.
6. Generátory dat a nástroje na schéma AzerothCore.
