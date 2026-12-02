@echo off
setlocal
title HD WotLK - balicek pro hrace
set "HDW=%~dp0"

@rem Balicek hry pro hrace (kamaradi na LAN nebo pres Radmin VPN): <pracovni slozka>\balicek\HeroDefense
@rem (benilla.exe, modely, menu, addon, zmenseny klient WoW, Hrat.bat, CTI_ME.txt) a z nej dva
@rem samorozbalovaci archivy 7-Zip (bez 7-Zipu zip):
@rem   HeroDefense_WotLK.exe              vse vcetne dat hry, pro prvni instalaci,
@rem   HeroDefense_WotLK_aktualizace.exe  bez dat hry (slozka WoW), rozbali se pres predchozi verzi.
@rem Volitelne: Pripravit balicek.bat ADRESA  -> adresa_serveru.txt, hra se pripoji rovnou na ADRESA.
@rem Klient se bere hotovy (hracske sestaveni, cargo build --profile play), data hry ze zmenseneho
@rem klienta v klient\WoW (tools\klient v modulu). V balicku jsou data Blizzardu: jen pro kamarady,
@rem nikam verejne a nikdy do gitu.

set "HDW_MODUL=%HDW%azerothcore\modules\mod-hero-defense"
set "HDW_EXE=%HDW%benilla-wotlk\target\x86_64-pc-windows-msvc\play\benilla.exe"
set "HDW_WOW=%HDW%klient\WoW"
if not exist "%HDW_EXE%" (
    echo Klient neni prelozeny: chybi %HDW_EXE%
    goto :chyba
)
if not exist "%HDW_WOW%\Data\lichking.MPQ" (
    echo Chybi zmenseny klient: %HDW_WOW%
    echo Vyrobi ho node tools\klient\zmensit_klienta.js v modulu.
    goto :chyba
)
if not exist "%HDW_WOW%\Wow.exe" (
    echo Ve zmensenem klientovi chybi Wow.exe: %HDW_WOW%
    goto :chyba
)
set "HDW_OUT=%HDW%balicek"
set "HDW_PKG=%HDW_OUT%\HeroDefense"
echo Balicek: %HDW_PKG%
if exist "%HDW_PKG%" rmdir /s /q "%HDW_PKG%"
if exist "%HDW_PKG%" (
    echo Starou slozku balicku nejde smazat, neco ji drzi otevrenou: %HDW_PKG%
    goto :chyba
)
mkdir "%HDW_PKG%" || goto :chyba

copy /y "%HDW_EXE%" "%HDW_PKG%\" >nul || goto :chyba
robocopy "%HDW_MODUL%\assets" "%HDW_PKG%\hd_assets" /E /XD tools /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto :chyba
robocopy "%HDW_MODUL%\glue" "%HDW_PKG%\glue" /E /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto :chyba
robocopy "%HDW_MODUL%\addon\HeroDefense" "%HDW_PKG%\benilla-config\Interface\AddOns\HeroDefense" /E /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto :chyba
@rem Data hry bez realmlist.wtf: ten z instalace, ze ktere zmenseny klient vznikl, miri na cizi server.
@rem Adresu serveru urcuje adresa_serveru.txt nebo tlacitko "LAN hra" v menu.
echo Kopiruji zmenseny klient (1,5 GB)...
robocopy "%HDW_WOW%" "%HDW_PKG%\WoW" /E /XF realmlist.wtf /NJH /NJS /NFL /NDL /NP >nul
if errorlevel 8 goto :chyba
copy /y "%HDW_MODUL%\tools\balicek\Hrat.bat" "%HDW_PKG%\" >nul || goto :chyba
copy /y "%HDW_MODUL%\tools\balicek\CTI_ME.txt" "%HDW_PKG%\" >nul || goto :chyba
copy /y "%HDW_MODUL%\tools\balicek\vychozi_Config.wtf" "%HDW_PKG%\" >nul || goto :chyba
if not "%~1"=="" (
    >"%HDW_PKG%\adresa_serveru.txt" echo %~1
    echo Adresa serveru v balicku: %~1
)
for /f %%V in ('git -C "%HDW%azerothcore" rev-parse --short HEAD') do set "HDW_VER_SERVER=%%V"
for /f %%V in ('git -C "%HDW%benilla-wotlk" rev-parse --short HEAD') do set "HDW_VER_KLIENT=%%V"
>"%HDW_PKG%\verze.txt" echo server %HDW_VER_SERVER%, klient %HDW_VER_KLIENT%, balicek %DATE% %TIME%

set "HDW_7Z=%ProgramFiles%\7-Zip\7z.exe"
for %%F in (HeroDefense_WotLK.exe HeroDefense_WotLK_aktualizace.exe HeroDefense_WotLK.zip) do (
    if exist "%HDW_OUT%\%%F" del /q "%HDW_OUT%\%%F"
)
if not exist "%HDW_7Z%" goto :zip
echo Balim archiv bez dat hry...
"%HDW_7Z%" a -sfx7z.sfx -mx=7 "%HDW_OUT%\HeroDefense_WotLK_aktualizace.exe" "%HDW_PKG%" -x!HeroDefense\WoW >nul || goto :chyba
echo Balim cely archiv vcetne dat hry, trva to par minut...
"%HDW_7Z%" a -sfx7z.sfx -mx=7 "%HDW_OUT%\HeroDefense_WotLK.exe" "%HDW_PKG%" >nul || goto :chyba
echo.
echo Hotovo:
echo   %HDW_OUT%\HeroDefense_WotLK.exe              vse, pro prvni instalaci
echo   %HDW_OUT%\HeroDefense_WotLK_aktualizace.exe  bez dat hry, pro dalsi verze
goto :konec

:zip
echo 7-Zip neni nainstalovany, balim jen cely archiv do zip.
powershell -NoProfile -Command "Compress-Archive -Path '%HDW_PKG%' -DestinationPath '%HDW_OUT%\HeroDefense_WotLK.zip'" || goto :chyba
echo.
echo Hotovo: %HDW_OUT%\HeroDefense_WotLK.zip

:konec
echo.
echo Hracum poslat archiv + ucet a heslo (account create JMENO HESLO v okne herniho serveru)
echo + adresu serveru, kdyz neni v balicku. Navod pro hrace je v CTI_ME.txt v balicku.
echo Server musi byt otevreny do site (BindIP, adresa realmu), viz docs\NAVOD_PRO_ADAMA.md, Hra po siti.
pause
exit /b 0

:chyba
echo.
echo Balicek se nepovedl (vypis vyse).
pause
exit /b 1
