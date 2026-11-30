@echo off
setlocal
title Hero Defense
cd /d "%~dp0"

@rem Hero Defense (WoW 3.3.5a) - spusteni hry z balicku pro hrace. Balicek vyrabi "Pripravit balicek.bat"
@rem (modul mod-hero-defense, tools\prostredi). Klient, modely, menu, addon a nastaveni jsou vedle tohoto
@rem souboru. Data hry: slozka WoW vedle (zmenseny klient), jinak vlastni instalace World of Warcraft
@rem 3.3.5a (cestu se zepta jednou a ulozi do wow_cesta.txt).

set "HD_ASSETS=%~dp0hd_assets"
set "HD_GLUE=%~dp0glue"
set "BENILLA_HOME=%~dp0benilla-config"
@rem Promenne z jineho prostredi (treba vyvojarskeho) by klienta poslaly k jinym datum nebo serveru.
set "WOW_DATA="
set "WOW_INSTALL="
set "WOW_HOST="

@rem Prvni spusteni: vychozi nastaveni. Pozdeji uz nastaveni hrace nikdy neprepise.
if exist "%BENILLA_HOME%\WTF\Config.wtf" goto :data
if not exist "%~dp0vychozi_Config.wtf" goto :data
if not exist "%BENILLA_HOME%\WTF" mkdir "%BENILLA_HOME%\WTF"
copy /y "%~dp0vychozi_Config.wtf" "%BENILLA_HOME%\WTF\Config.wtf" >nul

:data
if exist "%~dp0WoW\Data\lichking.MPQ" set "WOW_INSTALL=%~dp0WoW"
if defined WOW_INSTALL goto :server

if exist "%~dp0wow_cesta.txt" set /p WOW_INSTALL=<"%~dp0wow_cesta.txt"

:hledej
if defined WOW_INSTALL if exist "%WOW_INSTALL%\Data\lichking.MPQ" if exist "%WOW_INSTALL%\Wow.exe" goto :nalezeno
echo.
echo Potrebuju slozku s World of Warcraft 3.3.5a (ta, ve ktere je Wow.exe a slozka Data).
echo Muzes ji sem pretahnout mysi a dat Enter.
set "WOW_INSTALL="
set /p "WOW_INSTALL=Slozka WoW: "
if not defined WOW_INSTALL goto :hledej
set "WOW_INSTALL=%WOW_INSTALL:"=%"
if "%WOW_INSTALL:~-1%"=="\" set "WOW_INSTALL=%WOW_INSTALL:~0,-1%"
if /I "%WOW_INSTALL:~-5%"=="\Data" set "WOW_INSTALL=%WOW_INSTALL:~0,-5%"
if exist "%WOW_INSTALL%\Data\lichking.MPQ" if exist "%WOW_INSTALL%\Wow.exe" goto :nalezeno
echo Ve slozce "%WOW_INSTALL%" neni Wow.exe a Data\lichking.MPQ - tohle neni WoW 3.3.5a, zkus to znovu.
set "WOW_INSTALL="
goto :hledej

:nalezeno
>"%~dp0wow_cesta.txt" echo %WOW_INSTALL%

:server
@rem Adresa serveru: kdyz je vedle adresa_serveru.txt, hra se pripoji rovnou tam (a tlacitko "LAN hra"
@rem v menu ji nezmeni). Jinak se adresa zada na prihlasovaci obrazovce tlacitkem "LAN hra" a hra si ji
@rem pamatuje.
if exist "%~dp0adresa_serveru.txt" set /p WOW_HOST=<"%~dp0adresa_serveru.txt"
if defined WOW_HOST for /f "tokens=1" %%A in ("%WOW_HOST%") do set "WOW_HOST=%%A"
if defined WOW_HOST echo Server:   %WOW_HOST%
echo Data hry: %WOW_INSTALL%

@rem Sablony tvoru, predmetu a objektu, ktere si hra ulozila minule (Cache\WDB): hra je bere z disku
@rem a serveru se na ne uz nepta, takze by po aktualizaci serveru ukazovala stara jmena a ceny. Pred
@rem spustenim je smazat, hra si je vyzada znovu. Ne, kdyz uz jedna hra bezi (ulozila by je zpet).
tasklist /FI "IMAGENAME eq benilla.exe" 2>nul | findstr /I /C:"benilla.exe" >nul
if errorlevel 1 if exist "%BENILLA_HOME%\Cache\WDB" del /q /s "%BENILLA_HOME%\Cache\WDB\*.wdb" >nul 2>nul

echo Spoustim Hero Defense...
start "Hero Defense" /D "%~dp0" "%~dp0benilla.exe"
timeout /t 3 >nul
exit /b 0
