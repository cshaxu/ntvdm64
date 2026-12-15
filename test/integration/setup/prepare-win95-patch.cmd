@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Prepare an owned installed-system fixture from released addons.
rem User Setup entrypoints are interactive; this helper does not simulate Setup acceptance.
if not "%~4"=="" exit /b 2
set "DEST=%~f1"
set "TASK=%~f2"
set "PACKAGE=%~f3"
for %%I in ("%DEST%\..") do if /i not "%%~fI"=="O:\tmp" exit /b 2
if not exist "%DEST%\.ntvdm64-guest-owner" exit /b 2
set "OWNER="
set /p "OWNER="<"%DEST%\.ntvdm64-guest-owner"
if /i not "%OWNER%"=="%TASK%" exit /b 2
if not exist "%PACKAGE%\SYSTEM32\run16.exe" exit /b 2
for %%I in ("%~dp0..\..\..") do set "REPO=%%~fI"
set "PATCH=%DEST%\PATCH"
if not exist "%PATCH%\" mkdir "%PATCH%" || exit /b 1
for %%F in (PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS w9xcore.sys w9xcore.386 w9xlfn.386 W9XLFN.DLL w9xtimer.386 W9XTIMER.DLL) do copy /b /y "%REPO%\assets\release\%%F" "%PATCH%\%%F" >nul || exit /b 1
copy /b /y "%REPO%\tools\win95-setup\WIN.CMD" "%PATCH%\WIN.CMD" >nul || exit /b 1
copy /b /y "%REPO%\tools\common\DRVCFG.CMD" "%PATCH%\DRVCFG.CMD" >nul || exit /b 1
>"%PATCH%\ROOT.DOS" echo %DEST%
call "%PATCH%\DRVCFG.CMD" "%DEST%\SYSTEM.INI" "%TASK%\installed-system.ini" "%PATCH%\INI.EXE" install "%DEST%" "on=w9xlfn.386;on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386;on=w9xtimer.386" || exit /b 1
move /y "%TASK%\installed-system.ini" "%DEST%\SYSTEM.INI" >nul
exit /b %errorlevel%
