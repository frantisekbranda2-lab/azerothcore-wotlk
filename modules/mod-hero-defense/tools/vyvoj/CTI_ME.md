# Pomocné skripty pro vývoj modulu

Cesty jsou psané pro pracovní prostředí `E:\Git_projects\HeroDefenseWotlk`.

| Skript | K čemu je |
|---|---|
| `build.ps1` | sestaví modul (cíl `modules`) a vypíše souhrn chyb překladače |
| `errs.js`, `ctx.js` | souhrn chyb z logu sestavení; `ctx.js` i s řádkem zdrojáku |
| `redeploy.ps1` | vypne zkušební server, sestaví `worldserver` a nainstaluje ho do `server\` |
| `worldserver_runner.ps1` | pustí herní server bez okna; řádky připsané do `server\prikazy.txt` mu pošle jako příkazy konzole |
| `probe.sh` | krátký automatický běh klienta proti místnímu serveru se snímkem (otevírá okno, které bere fokus) |
| `p.js` | přesné náhrady textu ve zdrojácích modulu se zachováním konců řádků |
