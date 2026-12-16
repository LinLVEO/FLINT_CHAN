@echo off
setlocal
if "%~1"=="" (
  echo Drag a file or a folder onto this .bat
  echo.
  pause
  exit /b 2
)
if exist "%~1\" (
  "%~dp0fhash.exe" -d "%~1"
) else (
  "%~dp0fhash.exe" "%~1"
)
echo.
pause
