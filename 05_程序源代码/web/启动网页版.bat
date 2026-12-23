@echo off
chcp 65001 >nul 2>&1
title Campus Errand - Web Edition
cd /d "%~dp0"

if not exist server.py (
    echo [ERROR] server.py was not found in this folder.
    echo Please keep this script in the same folder as server.py.
    pause
    exit /b 1
)

echo.
echo   Campus Errand Task Scheduler - Web Edition
echo   The browser will open http://127.0.0.1:8080 automatically.
echo   If it does not open, visit that address manually.
echo   Same LAN (phone / tablet):
echo       http://[your-ip]:8080
echo   Press Ctrl+C to stop the server.
echo.
python server.py --open

echo.
pause
