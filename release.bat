@echo off
setlocal
cd /d "%~dp0"
powershell -NoProfile -ExecutionPolicy Bypass -File scripts\package-release.ps1 %*
exit /b %errorlevel%
