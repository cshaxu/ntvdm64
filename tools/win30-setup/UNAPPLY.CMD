@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
set /p "TARGET=Target prepared Windows 3.0 installation-media copy: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%F in (MOUSE.DRV) do if not exist "%TARGET%\%%F.BAK" (echo Missing backup: %%F.BAK& exit /b 2)
for %%F in (MOUSE.DRV) do copy /y "%TARGET%\%%F.BAK" "%TARGET%\%%F" >nul || exit /b 5
for %%F in (MOUSE.DRV) do del /q "%TARGET%\%%F.BAK" || exit /b 5
for %%F in (SETUP.CMD WIN.CMD DRVCFG.CMD PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 NTVDM64.386 MULTITSK.386 KRNLEXEC.SYS SFTCON.SYS WIN30-PACKAGE.ID) do if exist "%TARGET%\PATCH\%%F" del /q "%TARGET%\PATCH\%%F" || exit /b 5
if exist "%TARGET%\PATCH\TEMP\" rmdir "%TARGET%\PATCH\TEMP" 2>nul
if exist "%TARGET%\PATCH\" rmdir "%TARGET%\PATCH" 2>nul
echo Windows 3.0 media restored.
exit /b 0
