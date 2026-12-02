# Hero Defense na WotLK: backlog

Otevřené úkoly a nahlášené chyby verze pro WotLK (AzerothCore 3.3.5a, klient `benilla-wotlk`). Hotové
věci se odsud mažou a zapisují do [CHANGELOG.md](CHANGELOG.md). Čísla bodů zůstávají stejná, i když se
jiné body smažou. Co zbývá z převodu samotného, je v [PREVOD.md](PREVOD.md) (Další kroky).

Backlog hry společný s verzí 1.12 (nové funkce, balance) je dál v `HERO_DEFENSE_BACKLOG.md` verze 1.12.

Stav k 2. 12. 2026: body 3 až 18 jsou uzavřené a vyzkoušené (body 3, 7 a 8 changelog 7, body 5 a 9
až 18 changelog 8). Otevřený je bod 22 (vzhled a zvuk z dat 3.3.5a, Adam 2. 12.; bod 19, efekty
kouzel, je changelog 15, bod 20, modely jednotek, changelog 16, bod 21, nepřátelé a bossové, changelog
17, první část bodu 22 changelog 18). Další nové číslo bodu je 23.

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

## Chyby

Žádné otevřené.
