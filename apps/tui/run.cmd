@echo off
mode con cols=120 lines=40
cd /d "%~dp0"
tui.exe
if errorlevel 1 pause
