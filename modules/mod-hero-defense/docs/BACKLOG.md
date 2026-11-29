# Hero Defense na WotLK: backlog

Otevřené úkoly a nahlášené chyby verze pro WotLK (AzerothCore 3.3.5a, klient `benilla-wotlk`). Hotové
věci se odsud mažou a zapisují do [CHANGELOG.md](CHANGELOG.md). Čísla bodů zůstávají stejná, i když se
jiné body smažou. Co zbývá z převodu samotného, je v [PREVOD.md](PREVOD.md) (Další kroky).

Backlog hry společný s verzí 1.12 (nové funkce, balance) je dál v `HERO_DEFENSE_BACKLOG.md` verze 1.12.

Stav k 29. 11. 2026.

---

## Chyby

- **3 – Projít addon na další místa psaná pro 1.12.** Obsluhy a obaly, které nepředávají `self`
  a argumenty (jako obal schování tooltipu, changelog 3), se projeví až při použití dané části
  rozhraní. Okna talentů, postavy, statistik, knížky kouzel, batohu, měřiče a vývojářské okno se
  otevřou bez chyby; nevyzkoušené zůstávají kořist, obchod, klikání v talentech, panel jednotky
  (vylepšení, prodej) a okno výsledků. Chyby Lua chodí do `HeroDefense.log` (řádky `[L]`).
- **5 – Banner konce vlny překrývá tlačítko Investovat.** Dlouhý text („Vlna 2 poražena! Odměna…“)
  je širší než lišta hradu a banner na 5 s zakryje tlačítko pod panelem Goldy. Rozložení i šířka
  banneru jsou v addonu stejné jako ve verzi 1.12, nejspíš to tak bylo i tam; malá priorita
  (banner zúžit nebo text zalomit).
- **8 – Mrtvola hrdiny, který se odhlásil mrtvý, zůstane ležet v aréně.** Server při odhlášení
  mrtvého hráče udělá z těla mrtvolu a ducha pošle na hřbitov; mrtvola v aréně leží, dokud se
  nerozpadne (viděno u zkušební postavy). Ověřit, jak se zachová hrdina po novém přihlášení do
  rozehrané hry, a mrtvolu při oživení na konci kola nebo při startu hry odstranit.
- **7 – Hrdina na první vlně rychle padne.** Ve zkouškách (hrdina stojí a jen sesílá, žádné
  jednotky) mág i lovec na levelu 1 padli během pár vteřin první vlny. Nejspíš je to jen tím, že
  zkouška nestaví jednotky; ověřit proti verzi 1.12, jestli nesedí životy hrdiny nebo poškození
  nepřátel (staty class teď nemají opravu za rasu).
