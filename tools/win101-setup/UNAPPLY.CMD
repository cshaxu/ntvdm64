@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "target="
set /p "target=Prepared Windows 1.01 or 2.03 media copy: "
if not defined target exit /b 64
cd /d "%target%" || exit /b 1
if not exist MOUSE.DRV.BAK exit /b 2
if exist SETUP.NEW exit /b 2
set "key=run"
if exist SETUP.INF set "key=load"
"%~dp0..\..\assets\release\INI.EXE" WIN.INI WIN.NEW set windows %key% "" || exit /b 1
move /y WIN.NEW WIN.INI >nul || exit /b 1
if exist SETUP.INF (
    findstr /v /x /l /c:"	(8:pehook16.exe)" SETUP.INF >SETUP.NEW || exit /b 1
    move /y SETUP.NEW SETUP.INF >nul || exit /b 1
)
del PEHOOK16.EXE
if exist PEHOOK16.EXE exit /b 1
move /y MOUSE.DRV.BAK MOUSE.DRV >nul || exit /b 1
echo Windows media restored.
