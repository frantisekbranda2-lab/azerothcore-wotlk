# Hero Defense na WotLK: backlog

Otevřené úkoly a nahlášené chyby verze pro WotLK (AzerothCore 3.3.5a, klient `benilla-wotlk`). Hotové
věci se odsud mažou a zapisují do [CHANGELOG.md](CHANGELOG.md). Čísla bodů zůstávají stejná, i když se
jiné body smažou. Co zbývá z převodu samotného, je v [PREVOD.md](PREVOD.md) (Další kroky).

Backlog hry společný s verzí 1.12 (nové funkce, balance) je dál v `HERO_DEFENSE_BACKLOG.md` verze 1.12.

Stav k 28. 11. 2026.

---

## Chyby

- **1 – Bannery: ověřit opravu a projít ostatní.** Bílé obdélníky po stranách banneru vlny a posunutý
  text jsou opravené v changelogu 4, ve hře to ale ještě nikdo neviděl. Prověřit i ostatní bannery
  (Lobby, odpočet, konec vlny, boss) a textury addonu, které 3.3.5a kreslí jinak než 1.12 (barevná
  textura `SetTexture(r, g, b, a)` s přechodem `SetGradientAlpha` se nekreslí).
- **4 – Model nepřítele v banneru vlny.** Ve verzi 1.12 banner ukazoval vlevo model nepřítele
  (`PlayerModel:SetDisplayInfo`, vlastní funkce našeho klienta). Klient `benilla-wotlk` ji nemá,
  banner je proto jen text. Potřebuje vykreslení modelu podle čísla zobrazení do okna addonu.
- **2 – Chyba Lua asi 10 s po vstupu do světa.** `attempt to call method 'GetMessageInfo' (a nil
  value)`, jednou za přihlášení (je v `HeroDefense.log` jako řádek `[L]`). Volá ji kód spuštěný ze
  vstupu, v addonu ani v menu ten název není; klient `benilla-wotlk` metodu okna chatu nemá. Zjistit,
  kdo ji volá, a jestli po ní něco v chatu nefunguje.
- **3 – Projít addon na další místa psaná pro 1.12.** Obsluhy a obaly, které nepředávají `self`
  a argumenty (jako obal schování tooltipu, changelog 3), se projeví až při použití dané části
  rozhraní: okna talentů, postavy, kořisti, obchodu, knížky kouzel, vývojářské okno. Chyby Lua teď
  chodí do `HeroDefense.log` (řádky `[L]`), stačí rozhraní proklikat a log přečíst.
