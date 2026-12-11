@echo off
REM Double-click to update GT5 for PC to the newest version of its update channel (the same as the
REM launcher's Update button; the channel is the newest release unless you chose Stable or Weekly there,
REM or ran update.ps1 -Channel). Update.bat -Back goes back to the version you had before.
REM Saves, settings, game files and the shader cache are kept. Close the game first.
cd /d "%~dp0"
title Updating Gran Turismo 5 for PC
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0update.ps1" %*
echo.
pause
