@echo off
setlocal
title HD WotLK - spusteni realmu
rem Spusti jen databazi a authserver (prihlasovaci server, obdoba realmd), pokud jeste nebezi.
set "HDW=%~dp0"
set "HDW_MYSQL=%HDW%nastroje\mysql-8.4.9-winx64\bin"
set "FIND=%SystemRoot%\System32\find.exe"
rem Port 3724 pouziva i realmd verze 1.12; oba najednou bezet nemuzou.
tasklist /FI "IMAGENAME eq realmd.exe" 2>nul | "%FIND%" /I "realmd.exe" >nul
if not errorlevel 1 (
    echo Bezi realmd verze 1.12. Pouziva stejny port, nejdriv ho zastav.
    pause
    exit /b 1
)

"%HDW_MYSQL%\mysqladmin.exe" "--defaults-file=%HDW%databaze\my.ini" -uroot ping >nul 2>nul
if errorlevel 1 (
    echo Spoustim databazi...
    start "HD WotLK - databaze" /min "%HDW%Spustit databazi.bat"
    ping -n 9 127.0.0.1 >nul
)

tasklist /FI "IMAGENAME eq authserver.exe" 2>nul | "%FIND%" /I "authserver.exe" >nul
if errorlevel 1 (
    echo Spoustim authserver...
    start "HD WotLK - authserver" /d "%HDW%server" "%HDW%server\authserver.exe"
) else (
    echo authserver uz bezi.
)
ping -n 3 127.0.0.1 >nul
