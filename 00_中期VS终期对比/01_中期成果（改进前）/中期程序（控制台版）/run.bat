@echo off
chcp 65001 >nul 2>&1
title Campus Errand Task Scheduler
mode con cols=110 lines=40 >nul 2>&1
cd /d "%~dp0"

if not exist campus_errand.exe (
    echo.
    echo   [ERROR] campus_errand.exe was not found in this folder.
    echo   Please keep this script in the same folder as the program.
    echo.
    pause
    exit /b 1
)

campus_errand.exe

echo.
echo   -- Program finished. Press any key to close this window. --
pause >nul
