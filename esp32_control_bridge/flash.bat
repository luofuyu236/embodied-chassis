@echo off
if "%~1"=="" (
    echo usage: flash.bat COMx
    exit /b 1
)
rem 在 ESP-IDF 终端中运行（或先执行 export.bat）
cd /d "%~dp0"
idf.py -p %1 flash monitor
