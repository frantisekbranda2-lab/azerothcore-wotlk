@echo off
setlocal
title HD WotLK - databaze (MySQL 8.4, port 3307)
set "HDW=%~dp0"
set "HDW_MYSQL=%HDW%nastroje\mysql-8.4.9-winx64\bin"
if not exist "%HDW_MYSQL%\mysqld.exe" (
    echo Chybi %HDW_MYSQL%\mysqld.exe
    pause
    exit /b 1
)
"%HDW_MYSQL%\mysqladmin.exe" "--defaults-file=%HDW%databaze\my.ini" -uroot ping >nul 2>nul
if not errorlevel 1 (
    echo Databaze uz bezi.
    exit /b 0
)
echo Spoustim databazi WotLK na portu 3307. Toto okno nech otevrene, zavrenim se databaze zastavi.
echo Stavajici verze 1.12 pouziva MariaDB na portu 3306 a tohle se ji nijak nedotkne.
"%HDW_MYSQL%\mysqld.exe" "--defaults-file=%HDW%databaze\my.ini" --console
