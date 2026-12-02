@echo off
setlocal
title HD WotLK - zmenseny klient pro balicek
set "HDW=%~dp0"

@rem Zmenseny klient WoW pro balicek hracu: z plne instalace 3.3.5a (WOW_INSTALL v nastaveni.bat) udela
@rem kopii jen s daty, ktera hra pouziva (asi 1,5 GB), do <pracovni slozka>\klient\WoW. Plna instalace
@rem zustane, jak byla. Spustit znovu po kazde zmene hry, ktera prida novy model nebo zvuk (seznam
@rem tools\klient\pouziva_hra.json v modulu, cesty zvuku a hudby v addonu); archivy, kterych se zmena
@rem netyka, se preskoci. Potrebuje Node.js. Podrobnosti: tools\klient\CTI_ME.md v modulu.
@rem Parametry se predaji dal, napr. "Zmensit klienta.bat" --zkouska jen vypise, co by zustalo.

if not exist "%HDW%nastaveni.bat" (
    echo Chybi %HDW%nastaveni.bat
    echo Zkopiruj nastaveni.vzor.bat jako nastaveni.bat a dopln cestu k instalaci 3.3.5a.
    goto :chyba
)
call "%HDW%nastaveni.bat"
if not exist "%WOW_INSTALL%\Data\lichking.MPQ" (
    echo Ve WOW_INSTALL neni plna instalace 3.3.5a: %WOW_INSTALL%
    echo Oprav cestu v %HDW%nastaveni.bat
    goto :chyba
)
where node >nul 2>nul
if errorlevel 1 (
    echo Chybi Node.js. Nainstaluj verzi LTS z https://nodejs.org a spust tento soubor znovu.
    goto :chyba
)
set "HDW_JS=%HDW%azerothcore\modules\mod-hero-defense\tools\klient\zmensit_klienta.js"
echo Plna instalace:  %WOW_INSTALL%
echo Zmenseny klient: %HDW%klient\WoW
echo Trva to nekolik minut.
node "%HDW_JS%" --wow "%WOW_INSTALL%" --out "%HDW%klient\WoW" --benilla "%HDW%benilla-wotlk" %*
if errorlevel 1 goto :chyba
echo.
echo Hotovo. Balicek pro hrace z nej udela "Pripravit balicek.bat".
pause
exit /b 0

:chyba
echo.
echo Zmenseny klient se nepovedl (vypis vyse).
pause
exit /b 1
