@echo off
setlocal
title HD WotLK - klient v prohlizeci
rem Spusti mistni server stranky (jen pro tento pocitac) a otevre klienta Hero Defense v prohlizeci.
rem Stranka i server se predem sestavi ve slozce benilla-wotlk-web (vetev web_client), viz
rem benilla-wotlk-web\docs\WEB_KLIENT.md. Server stranky bezi ve vlastnim okne "HD WotLK - web";
rem jeho zavrenim se vypne. S promennou HDW_BEZ_PROHLIZECE=1 se prohlizec neotevre.
set "HDW=%~dp0"
if not exist "%HDW%nastaveni.bat" (
    echo Chybi %HDW%nastaveni.bat
    echo Zkopiruj nastaveni.vzor.bat jako nastaveni.bat a dopln cestu k instalaci 3.3.5a.
    goto :chyba
)
call "%HDW%nastaveni.bat"
if not exist "%WOW_INSTALL%\Data" (
    echo Ve WOW_INSTALL neni slozka Data: %WOW_INSTALL%
    echo Oprav cestu v %HDW%nastaveni.bat
    goto :chyba
)
set "HDW_WEB=%HDW%benilla-wotlk-web"
set "HDW_HOST=%HDW_WEB%\target\debug\benilla-web-host.exe"
if not exist "%HDW_HOST%" (
    echo Server stranky neni prelozeny: chybi %HDW_HOST%
    echo Ve slozce benilla-wotlk-web spust: cargo build -p benilla-web-host
    goto :chyba
)
if not exist "%HDW_WEB%\web\dist\benilla_web_bg.wasm" (
    echo Stranka neni sestavena: chybi %HDW_WEB%\web\dist\benilla_web_bg.wasm
    echo V Git Bash ve slozce benilla-wotlk-web spust: web/build.sh
    goto :chyba
)
set "HDW_MODUL=%HDW%azerothcore\modules\mod-hero-defense"
set "HDW_ADRESA=http://127.0.0.1:8090/"
rem Slozka stavu: server si do ni pise soubory, ktere klient chtel a v zasobe je nemel
rem (hd-web-nauceno.txt); do seznamu stranky je prenese web\zasoba_pridej.sh. Je to stejna slozka,
rem jakou pouziva server pro kamarady.
set "HDW_STAV=%HDW%web_kamaradi"
rem Stranka se k hernimu serveru pripojuje pres server stranky. Ten vytoci stejny pocitac jako
rem klient pro Windows: adresu z WOW_HOST v nastaveni.bat (bez portu), jinak tento pocitac.
set "HDW_SERVER=127.0.0.1"
if defined WOW_HOST for /f "tokens=1 delims=:" %%h in ("%WOW_HOST%") do set "HDW_SERVER=%%h"
if /i "%HDW_SERVER%"=="localhost" set "HDW_SERVER=127.0.0.1"
echo Instalace hry: %WOW_INSTALL%
echo Herni server:  %HDW_SERVER%
echo Stranka:       %HDW_ADRESA%
start "HD WotLK - web" /min "%HDW_HOST%" --state "%HDW_STAV%" --www "%HDW_WEB%\web\dist" --data "%WOW_INSTALL%\Data" --upstream "%HDW_SERVER%" --hd-assets "%HDW_MODUL%\assets" --hd-glue "%HDW_MODUL%\glue" --addons "%HDW_MODUL%\addon"
ping -n 3 127.0.0.1 >nul
if defined HDW_BEZ_PROHLIZECE exit /b 0
rem Klient potrebuje WebGPU: Chrome nebo Edge. Kdyz Chrome neni, otevre se vychozi prohlizec.
set "HDW_CHROME=%ProgramFiles%\Google\Chrome\Application\chrome.exe"
if exist "%HDW_CHROME%" (
    start "" "%HDW_CHROME%" "%HDW_ADRESA%"
) else (
    start "" "%HDW_ADRESA%"
)
exit /b 0

:chyba
pause
exit /b 1
