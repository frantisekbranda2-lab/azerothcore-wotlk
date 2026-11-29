@echo off
setlocal
set "HDW=%~dp0"
echo Zastavuji herni a prihlasovaci server WotLK...
taskkill /im worldserver.exe >nul 2>nul
taskkill /im authserver.exe >nul 2>nul
ping -n 6 127.0.0.1 >nul
taskkill /f /im worldserver.exe >nul 2>nul
taskkill /f /im authserver.exe >nul 2>nul
call "%HDW%Zastavit databazi.bat"
