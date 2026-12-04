@echo off
setlocal
title HD WotLK - web pro kamarady
rem Spusti server stranky pro kamarady: klient Hero Defense v prohlizeci, dostupny z domaci site
rem a z Radmin VPN. Kamaradi nic neinstaluji, otevrou adresu v Chromu nebo Edge.
rem
rem  - Prihlaseni hernim uctem. Bez prihlaseni server nevyda nic nez prihlasovaci stranku.
rem  - Provoz jde pres HTTPS s vlastnim certifikatem (bez HTTPS v prohlizeci mimo tento pocitac
rem    nebezi WebGPU). Prohlizec se kamarada jednou zepta, jestli strance veri.
rem  - Spojeni se prijimaji jen z domacich siti a z Radmin VPN. Verejny server to neni a byt
rem    nesmi: vydava data hry.
rem
rem Server bezi v tomto okne: jsou v nem videt prihlaseni a zavrenim okna se vypne. Herni server
rem z WOW_HOST v nastaveni.bat musi bezet taky (na tomto pocitaci ho pousti Spustit server.bat):
rem server stranky u nej overuje jmena a hesla a pripojuje k nemu hrace.
rem Navod vcetne brany firewall: benilla-wotlk-web\docs\WEB_KLIENT.md, cast "Server pro kamarady".
rem
rem Volitelne nastaveni, hlavne pro provoz na hostingu (radky set "..." do nastaveni.bat; navod je
rem v casti "Na hostingu" tehoz dokumentu):
rem   HDW_WEB_PORT   port stranky (vychozi 8443)
rem   HDW_WEB_CERT   certifikat, kteremu prohlizece veri, i s mezilehlymi (fullchain.pem), misto
rem   HDW_WEB_KEY    vlastniho, a jeho soukromy klic (privkey.pem). Kamaradi pak nevidi varovani
rem                  prohlizece. Po obnove certifikatu je potreba server stranky pustit znovu.
rem   HDW_WEB_ALLOW  odkud smi prijit klient, misto domacich siti a Radmin VPN: site VPN nebo
rem                  jednotlive adresy kamaradu, oddelene mezerou (napr. 100.64.0.0/10 nebo
rem                  88.1.2.3 90.4.5.6). Cely verejny rozsah server odmitne.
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
rem Hracske sestaveni stranky (web\dist-hraci) je bez ladicich kontrol; kdyz neni, pouzije se
rem vyvojove (web\dist). Po siti jdou obe zabalena, klient ma kolem 20 MB.
set "HDW_WWW=%HDW_WEB%\web\dist-hraci"
if not exist "%HDW_WWW%\benilla_web_bg.wasm" set "HDW_WWW=%HDW_WEB%\web\dist"
if not exist "%HDW_WWW%\benilla_web_bg.wasm" (
    echo Stranka neni sestavena: chybi %HDW_WWW%\benilla_web_bg.wasm
    echo V Git Bash ve slozce benilla-wotlk-web spust: web/build.sh play web/dist-hraci
    goto :chyba
)
set "HDW_MODUL=%HDW%azerothcore\modules\mod-hero-defense"
rem Herni server, na ktery server stranky hrace pripojuje a u ktereho overuje jmeno a heslo:
rem adresa z WOW_HOST v nastaveni.bat (bez portu), jinak tento pocitac.
set "HDW_SERVER=127.0.0.1"
if defined WOW_HOST for /f "tokens=1 delims=:" %%h in ("%WOW_HOST%") do set "HDW_SERVER=%%h"
if /i "%HDW_SERVER%"=="localhost" set "HDW_SERVER=127.0.0.1"
rem Port stranky; jiny jde nastavit promennou HDW_WEB_PORT.
set "HDW_PORT=8443"
if defined HDW_WEB_PORT set "HDW_PORT=%HDW_WEB_PORT%"
rem Slozka stavu serveru: vlastni certifikat se soukromym klicem (soubor hd-web.key nikomu
rem nedavej) a seznam souboru, ktere se server naucil davat klientum do zasoby
rem (hd-web-nauceno.txt, viz web\zasoba_pridej.sh).
set "HDW_STAV=%HDW%web_kamaradi"
rem Certifikat: dodany (HDW_WEB_CERT a HDW_WEB_KEY), jinak vlastni ze slozky stavu.
set "HDW_CERT="
set "HDW_CERT_POPIS=vlastni (prohlizec pred nim poprve varuje)"
if not defined HDW_WEB_CERT goto :certifikat_hotov
if not defined HDW_WEB_KEY echo K HDW_WEB_CERT chybi HDW_WEB_KEY, soukromy klic k certifikatu.& goto :chyba
if not exist "%HDW_WEB_CERT%" echo Certifikat z HDW_WEB_CERT neni: %HDW_WEB_CERT%& goto :chyba
if not exist "%HDW_WEB_KEY%" echo Soukromy klic z HDW_WEB_KEY neni: %HDW_WEB_KEY%& goto :chyba
set "HDW_CERT=--tls-cert "%HDW_WEB_CERT%" --tls-key "%HDW_WEB_KEY%""
set "HDW_CERT_POPIS=%HDW_WEB_CERT%"
:certifikat_hotov
rem Odkud smi prijit klient: vychozi jsou domaci site a VPN, HDW_WEB_ALLOW je nahradi.
set "HDW_ALLOW="
set "HDW_ALLOW_POPIS=domaci site a VPN"
if defined HDW_WEB_ALLOW for %%a in (%HDW_WEB_ALLOW%) do call set "HDW_ALLOW=%%HDW_ALLOW%% --allow %%a"
if defined HDW_WEB_ALLOW set "HDW_ALLOW_POPIS=%HDW_WEB_ALLOW%"
echo Instalace hry: %WOW_INSTALL%
echo Herni server:  %HDW_SERVER%
echo Stranka:       %HDW_WWW%
echo Certifikat:    %HDW_CERT_POPIS%
echo Klienti z:     %HDW_ALLOW_POPIS%
echo.
echo Adresy pro kamarady vypise server nize. Kdyz se Windows zepta, jestli ma server pustit
echo do site, povol to i pro verejne site (Radmin VPN mezi ne patri). Zavrenim tohoto okna
echo se server stranky vypne.
echo.
"%HDW_HOST%" --bind 0.0.0.0:%HDW_PORT% --auth --tls %HDW_CERT% %HDW_ALLOW% --state "%HDW_STAV%" --www "%HDW_WWW%" --data "%WOW_INSTALL%\Data" --upstream "%HDW_SERVER%" --hd-assets "%HDW_MODUL%\assets" --hd-glue "%HDW_MODUL%\glue" --addons "%HDW_MODUL%\addon"
echo.
echo Server stranky skoncil.
pause
exit /b 0

:chyba
pause
exit /b 1
