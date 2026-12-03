@echo off
setlocal
title Auto Deco Installer
echo.
echo ==========================================
echo           AUTO DECO INSTALLER
echo ==========================================
echo.

set "SCRIPT=%~dp0Install-AutoDeco.ps1"
if not exist "%SCRIPT%" (
    echo Installer script is missing.
    echo Extract Auto-Deco-Installer.zip before running this file.
    echo.
    pause
    exit /b 1
)

powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%SCRIPT%" %*
set "RESULT=%ERRORLEVEL%"

echo.
if not "%RESULT%"=="0" (
    echo Installation did not finish successfully.
) else (
    echo Installation finished. Restart Geometry Dash.
)
echo.
pause
exit /b %RESULT%
