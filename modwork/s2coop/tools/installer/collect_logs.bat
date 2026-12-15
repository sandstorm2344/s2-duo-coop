@echo off
rem NOLA Sandstorm: collect logs.
rem This only starts nola_install.ps1 (next to this file) with PowerShell.
rem It puts the bug reports (Ctrl+F10 in the game), the last session logs and
rem the text of the newest game crash reports into one zip on your Desktop.
rem They are masked (no IP addresses, Steam ids, user or PC names). Nothing is
rem sent anywhere: you send the zip yourself.
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0nola_install.ps1" -Action collect %*
set "NOLA_EXIT=%ERRORLEVEL%"
echo.
pause
exit /b %NOLA_EXIT%
