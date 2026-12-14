@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
set /p "TARGET=Target prepared Windows 2.03 installation-media directory: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
if not exist "%TARGET%\MOUSE.DRV.BAK" (echo Missing MOUSE.DRV.BAK.& exit /b 2)
copy /y "%TARGET%\MOUSE.DRV.BAK" "%TARGET%\MOUSE.DRV" >nul || exit /b 5
del /q "%TARGET%\MOUSE.DRV.BAK" || exit /b 5
for %%F in (SETUP.CMD WIN.CMD PIF.EXE HASH.EXE SETVER.EXE INI.EXE pehook16.exe ph16hlpr.cmd CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%TARGET%\PATCH\%%F" del /q "%TARGET%\PATCH\%%F" || exit /b 5
if exist "%TARGET%\PATCH\TEMP\" rmdir "%TARGET%\PATCH\TEMP" 2>nul
if exist "%TARGET%\PATCH\" rmdir "%TARGET%\PATCH" 2>nul
echo Windows 2.03 media restored.
exit /b 0
