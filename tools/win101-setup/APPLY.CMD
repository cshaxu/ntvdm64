@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "target="
set /p "target=Writable Windows 1.01 or 2.03 media copy: "
if not defined target exit /b 64
cd /d "%target%" || exit /b 1
set "bin=%~dp0..\..\assets\release"
for %%F in (SETUP.EXE WIN.INI MOUSE.DRV) do if not exist %%F exit /b 2
for %%F in (MOUSE.DRV PEHOOK16.EXE) do if not exist "%bin%\%%F" exit /b 2
if exist MOUSE.DRV.BAK exit /b 2
if exist PEHOOK16.EXE exit /b 2
if exist SETUP.NEW exit /b 2
set "key=run"
if exist SETUP.INF (
    findstr /x /l "[apps]" SETUP.INF >nul || exit /b 2
    set "key=load"
) else if not exist SETUP.LBL exit /b 2
findstr /r /i /x /c:" *%key%=" WIN.INI >nul || exit /b 2
"%bin%\INI.EXE" WIN.INI WIN.NEW set windows %key% PEHOOK16.EXE || exit /b 1
ren MOUSE.DRV MOUSE.DRV.BAK || exit /b 1
copy /y "%bin%\MOUSE.DRV" . >nul || exit /b 1
copy /y "%bin%\PEHOOK16.EXE" . >nul || exit /b 1
move /y WIN.NEW WIN.INI >nul || exit /b 1
if exist SETUP.INF (
    >SETUP.NEW (
        for /f "delims=" %%L in ('findstr /n "^" SETUP.INF') do (
            set "row=%%L"
            setlocal EnableDelayedExpansion
            echo(!row:*:=!
            if "!row:*:=!"=="[apps]" echo(	(8:pehook16.exe^)
            endlocal
        )
    )
    move /y SETUP.NEW SETUP.INF >nul || exit /b 1
)
echo Windows media prepared.
