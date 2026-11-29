@echo off
setlocal
title HD WotLK - spusteni serveru
rem Spusti databazi, authserver (realm) a worldserver WotLK, pokud jeste nebezi.
set "HDW=%~dp0"
set "HDW_MYSQL=%HDW%nastroje\mysql-8.4.9-winx64\bin"
set "FIND=%SystemRoot%\System32\find.exe"
if not exist "%HDW%server\worldserver.exe" (
    echo Server neni sestaveny: chybi %HDW%server\worldserver.exe
    pause
    exit /b 1
)
rem Porty 3724 a 8085 pouziva i server verze 1.12 (realmd, mangosd); oba najednou bezet nemuzou.
tasklist /FI "IMAGENAME eq mangosd.exe" 2>nul | "%FIND%" /I "mangosd.exe" >nul && goto :bezi112
tasklist /FI "IMAGENAME eq realmd.exe" 2>nul | "%FIND%" /I "realmd.exe" >nul && goto :bezi112

call :databaze || goto :chyba

tasklist /FI "IMAGENAME eq authserver.exe" 2>nul | "%FIND%" /I "authserver.exe" >nul
if errorlevel 1 (
    echo Spoustim authserver...
    start "HD WotLK - authserver" /min /d "%HDW%server" "%HDW%server\authserver.exe"
) else (
    echo authserver uz bezi.
)

tasklist /FI "IMAGENAME eq worldserver.exe" 2>nul | "%FIND%" /I "worldserver.exe" >nul
if errorlevel 1 (
    echo Spoustim worldserver. Do jeho okna se pisou prikazy, napr.:
    echo     account create JMENO HESLO
    echo     account set gmlevel JMENO 3 -1
    start "HD WotLK - worldserver" /d "%HDW%server" "%HDW%server\worldserver.exe"
) else (
    echo worldserver uz bezi.
)
ping -n 4 127.0.0.1 >nul
exit /b 0

:databaze
"%HDW_MYSQL%\mysqladmin.exe" "--defaults-file=%HDW%databaze\my.ini" -uroot ping >nul 2>nul
if not errorlevel 1 exit /b 0
echo Spoustim databazi...
start "HD WotLK - databaze" /min "%HDW%Spustit databazi.bat"
for /l %%i in (1,1,30) do (
    "%HDW_MYSQL%\mysqladmin.exe" "--defaults-file=%HDW%databaze\my.ini" -uroot ping >nul 2>nul
    if not errorlevel 1 exit /b 0
    ping -n 3 127.0.0.1 >nul
)
echo Databaze nenabehla, viz %HDW%databaze\mysql.err
exit /b 1

:bezi112
echo Bezi server verze 1.12 (mangosd nebo realmd). Pouziva stejne porty, nejdriv ho zastav.
:chyba
pause
exit /b 1
