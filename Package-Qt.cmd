@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Use Windows PowerShell so teammates can package without installing PowerShell 7.
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0scripts\Package-Qt.ps1"
set "packageExit=%errorlevel%"
echo.
if not "%packageExit%"=="0" echo Packaging failed. See the error above.
pause
exit /b %packageExit%
