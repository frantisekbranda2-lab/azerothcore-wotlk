@echo off
setlocal
title HD WotLK - restart serveru
rem Restart worldserveru (napr. po zmene databaze nebo po prekladu).
rem worldserver se ukonci natvrdo. Postavy se ukladaji prubezne, ale posledni
rem minuty hry se muzou ztratit. Setrnejsi je v okne worldserveru napsat
rem "server shutdown 1" a pak spustit "Spustit server.bat".
set "FIND=%SystemRoot%\System32\find.exe"
tasklist /FI "IMAGENAME eq worldserver.exe" 2>nul | "%FIND%" /I "worldserver.exe" >nul
if not errorlevel 1 (
    echo Ukoncuji worldserver...
    taskkill /F /IM worldserver.exe >nul
    ping -n 3 127.0.0.1 >nul
)
call "%~dp0Spustit server.bat"
