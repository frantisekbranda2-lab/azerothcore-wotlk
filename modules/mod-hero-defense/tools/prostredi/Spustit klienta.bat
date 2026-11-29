@echo off
setlocal
title HD WotLK - klient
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
set "HDW_EXE=%HDW%benilla-wotlk\target\x86_64-pc-windows-msvc\play\benilla.exe"
if not exist "%HDW_EXE%" (
    echo Klient neni prelozeny: chybi %HDW_EXE%
    goto :chyba
)
@rem Nastaveni, cache, addony a snimky klienta (stejne misto pouziva "cargo play").
set "BENILLA_HOME=%HDW%benilla-wotlk\target\play\benilla-config"
@rem Hero Defense: modely (hrad), nacitaci obrazovka a menu z modulu na serveru, addon (rozhrani
@rem ve hre) z gitu do slozky addonu klienta, at bezi vzdy aktualni verze.
set "HDW_MODUL=%HDW%azerothcore\modules\mod-hero-defense"
set "HD_ASSETS=%HDW_MODUL%\assets"
xcopy /e /i /y /q "%HDW_MODUL%\addon\HeroDefense" "%BENILLA_HOME%\Interface\AddOns\HeroDefense" >nul
echo Instalace hry: %WOW_INSTALL%
echo Server:        %WOW_HOST%
start "" "%HDW_EXE%"
exit /b 0

:chyba
pause
exit /b 1
