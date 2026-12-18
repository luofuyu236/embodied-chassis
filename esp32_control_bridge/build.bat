@echo off
rem 在 ESP-IDF 终端中运行（或先执行 export.bat）
cd /d "%~dp0"
idf.py set-target esp32s3
idf.py build
