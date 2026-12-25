@echo off
rem Owned install, evidence owner, 30|31|95, DOSONLY, test fixture multitask, install|select, optional Win3.x mode 1|2 and selection label
setlocal EnableExtensions DisableDelayedExpansion
set "WIN3="
if "%~3"=="30" set "WIN3=1"
if "%~3"=="31" set "WIN3=1"
if not "%~9"=="" exit /b 2
if not "%~8"=="" if not "%~6"=="select" exit /b 2
for /f "delims=abcdefghijklmnopqrstuvwxyz0123456789-" %%L in ("%~8") do exit /b 2
if not "%~7"=="" if not defined WIN3 exit /b 2
if not "%~7"=="" if not "%~7"=="1" if not "%~7"=="2" exit /b 2
if "%~7"=="1" if not "%~5"=="0" exit /b 2
set "MODE=0"
if "%~7"=="1" set "MODE=1"
if not "%~6"=="install" if not "%~6"=="select" exit /b 2
if not defined WIN3 if not "%~3"=="95" exit /b 2
for %%V in ("%~4" "%~5") do if not "%%~V"=="0" if not "%%~V"=="1" exit /b 2
set "DEST=%~f1"
set "TASK=%~f2"
for %%I in ("%DEST%\..") do if /i not "%%~fI"=="O:\tmp\n64" node "%~dp0..\..\support\output-path.mjs" guest "%DEST%" || exit /b 2
if not exist "%DEST%\.ntvdm64-guest-owner" exit /b 2
set "OWNER="
set /p "OWNER="<"%DEST%\.ntvdm64-guest-owner"
if /i not "%OWNER%"=="%TASK%" exit /b 2
if not exist "%TASK%\" exit /b 2
set "SELECTOR=%TASK%\selector"
set "INPUT=%TASK%\select-input.txt"
if not "%~8"=="" set "SELECTOR=%TASK%\selector-%~8"
if not "%~8"=="" set "INPUT=%TASK%\select-%~8.txt"
if exist "%SELECTOR%" exit /b 2
if exist "%INPUT%" exit /b 2
if defined WIN3 goto legacy
if "%~6"=="install" call "%~dp0prepare-test-inputs.cmd" -GuestPatch "%DEST%" "%TASK%" "%~dp0..\..\..\tools\win95-setup\WIN.CMD" WIN.CMD "%~dp0..\..\..\tools\common\drvcfg.cmd" DRVCFG.CMD "%~dp0..\..\..\assets\release\PIF.EXE" PIF.EXE "%~dp0..\..\..\assets\release\INI.EXE" INI.EXE "%~dp0..\..\..\assets\release\KRNLEXEC.SYS" KRNLEXEC.SYS
if errorlevel 1 exit /b 1
if "%~6"=="install" if "%~3"=="95" call "%~dp0prepare-test-inputs.cmd" -GuestPatch "%DEST%" "%TASK%" "%~dp0..\..\..\assets\release\w9xcore.386" w9xcore.386 "%~dp0..\..\..\assets\release\w9xcore.sys" w9xcore.sys "%~dp0..\..\..\assets\release\w9xlfn.386" w9xlfn.386 "%~dp0..\..\..\assets\release\W9XLFN.DLL" W9XLFN.DLL "%~dp0..\..\..\assets\release\w9xtimer.386" w9xtimer.386 "%~dp0..\..\..\assets\release\W9XTIMER.DLL" W9XTIMER.DLL "%~dp0..\..\..\assets\release\LOCALE.EXE" LOCALE.EXE "%~dp0..\..\..\assets\release\NLSSET.COM" NLSSET.COM "%~dp0..\..\..\assets\release\W9XFAT.SYS" W9XFAT.SYS "%~dp0..\..\..\assets\release\W9XFAT.DLL" W9XFAT.DLL
if errorlevel 1 exit /b 1
set "INSTALL_GUEST=%DEST%"
if "%~3"=="95" set "INSTALL_DRIVERS=on=w9xlfn.386;on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386;on=w9xtimer.386"
if "%~3"=="95" if exist "%DEST%\PATCH\ROOT.DOS" set /p "INSTALL_GUEST="<"%DEST%\PATCH\ROOT.DOS"
if "%~6"=="install" (
  call "%DEST%\PATCH\DRVCFG.CMD" "%DEST%\SYSTEM.INI" "%TASK%\install-system.ini" "%DEST%\PATCH\INI.EXE" install "%INSTALL_GUEST%" "%INSTALL_DRIVERS%" || exit /b 1
  move /y "%TASK%\install-system.ini" "%DEST%\SYSTEM.INI" >nul || exit /b 1
)
if errorlevel 1 exit /b 1
mkdir "%SELECTOR%" || exit /b 1
(
 echo @echo off
 echo exit /b 0
) >"%SELECTOR%\run16.cmd"
if errorlevel 1 exit /b 1
(
 echo %~4
) >"%INPUT%"
if errorlevel 1 exit /b 1
set "PATH=%SELECTOR%;%PATH%"
call "%DEST%\PATCH\WIN.CMD" <"%INPUT%"
if errorlevel 1 exit /b %errorlevel%
if "%~5"=="1" exit /b 0
rem Exercise driver-disabled scheduling only in this owned copy, after the launcher stub exits.
set "GUEST_ROOT=%DEST%"
if "%~3"=="95" if exist "%DEST%\PATCH\ROOT.DOS" set /p "GUEST_ROOT="<"%DEST%\PATCH\ROOT.DOS"
set "DRIVER_OUTPUT=%SELECTOR%\SYSTEM.INI"
call "%DEST%\PATCH\DRVCFG.CMD" "%DEST%\SYSTEM.INI" "%DRIVER_OUTPUT%" "%DEST%\PATCH\INI.EXE" select "%GUEST_ROOT%" "off=MLTITASK.386" || exit /b 1
move /y "%DRIVER_OUTPUT%" "%DEST%\SYSTEM.INI" >nul
exit /b %errorlevel%

:legacy
rem Only the preinstalled NTDOS regression images use this fixture.
set "P=%DEST%\PATCH"
set "BIN=%~dp0..\..\..\assets\release"
if "%~6"=="install" call "%~dp0prepare-test-inputs.cmd" -GuestPatch "%DEST%" "%TASK%" "%BIN%\PIF.EXE" PIF.EXE "%BIN%\KRNLEXEC.SYS" KRNLEXEC.SYS "%BIN%\SFTCON.SYS" SFTCON.SYS
if errorlevel 1 exit /b 1
set "ARG=/3"
set "INSTANCE=on"
set "MT=on"
if "%~5"=="0" set "MT=off"
if "%MODE%"=="1" set "ARG=/S"
if "%MODE%"=="1" set "INSTANCE=off"
mkdir "%SELECTOR%" || exit /b 1
call "%~dp0..\..\..\tools\common\drvcfg.cmd" "%DEST%\SYSTEM.INI" "%SELECTOR%\SYSTEM.INI" "%BIN%\INI.EXE" %~6 "%DEST%" "%INSTANCE%=INSIGNIA.386;%MT%=MLTITASK.386" || exit /b 1
move /y "%SELECTOR%\SYSTEM.INI" "%DEST%\SYSTEM.INI" >nul || exit /b 1
if not exist "%P%\TEMP\" mkdir "%P%\TEMP" || exit /b 1
>"%P%\CONFIG.NT" (
 echo dos=high, umb
 echo device=%%SystemRoot%%\system32\himem.sys
 echo files=128
 echo device=%P%\KRNLEXEC.SYS
 echo device=%P%\SFTCON.SYS
 if "%~3"=="30" echo switches=/w
 if "%~4"=="1" echo dosonly
)
>"%P%\AUTOEXEC.NT" (
 echo @echo off
 echo SET TEMP=%P%\TEMP
 echo SET TMP=%P%\TEMP
 echo SET PATH=%DEST%;%DEST%\SYSTEM;%%SystemRoot%%\system32
)
"%BIN%\PIF.EXE" create "%SELECTOR%\WIN.PIF" --title "Windows 3.x" --program "%DEST%\WIN.COM" --directory "%DEST%" --arguments %ARG% --config "%P%\CONFIG.NT" --autoexec "%P%\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1 || exit /b 1
move /y "%SELECTOR%\WIN.PIF" "%P%\WIN.PIF" >nul || exit /b 1
exit /b 0
