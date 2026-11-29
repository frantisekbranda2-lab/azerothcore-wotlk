@echo off
setlocal
set "HDW=%~dp0"
"%HDW%nastroje\mysql-8.4.9-winx64\bin\mysqladmin.exe" "--defaults-file=%HDW%databaze\my.ini" -uroot shutdown
if errorlevel 1 (
    echo Databaze nebezela, nebo se ji nepodarilo zastavit.
    pause
    exit /b 1
)
echo Databaze WotLK zastavena.
