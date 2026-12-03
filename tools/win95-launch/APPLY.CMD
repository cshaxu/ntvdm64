@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "TARGET="
set /p "TARGET=Target installed Windows 95 directory: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%I in ("%TARGET%") do set "TARGET=%%~sI"
if not "%TARGET: =%"=="%TARGET%" (
  echo Win95 root needs a short path without spaces for DOS device configuration.
  exit /b 5
)
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
set "SYSTEM=%TARGET%\SYSTEM"
set "PATCH=%TARGET%\PATCH"

for %%F in ("%TARGET%\WIN.COM" "%SYSTEM%\VMM32.VXD" "%SYSTEM%\KRNL386.EXE" "%SYSTEM%\IOSUBSYS\RMM.PDR" "%TARGET%\SYSTEM.INI") do if not exist "%%~F" (
  echo Missing Win95 installation file: %%~F
  exit /b 2
)
for %%F in (HASH.EXE rmmcmp95.386 patch95.exe compat95.sys KRNLEXEC.SYS PIF.EXE INI.EXE MOUSE.DRV SETVER.EXE INSIGNIA.386 NTVDM64.386) do if not exist "%RELEASE%\%%F" (
  echo Missing released component: %RELEASE%\%%F
  exit /b 3
)
for %%F in (PIF.EXE INI.EXE KRNLEXEC.SYS CONFIG.NT AUTOEXEC.NT WIN.PIF WIN.CMD compat95.sys SETVER.EXE VMM32.W95NEW MULTITASK.LAUNCH MULTITASK.INI.BAK MULTITASK.INI.NEW MULTITASK.HASH INSIGNIA.386 NTVDM64.386 rmmcmp95.386 RMMCOMP.386 TEMP) do if exist "%PATCH%\%%F" (
  echo Refusing to overwrite pre-existing PATCH content: %%F
  exit /b 5
)
findstr /i /l /c:"INSIGNIA.386" /c:"NTVDM64.386" /c:"NTVDM64.VXD" /c:"rmmcmp95.386" /c:"RMMCOMP.386" "%TARGET%\SYSTEM.INI" >nul && (echo Existing multitask entries require inspection.& exit /b 5)
if not exist "%~dp0WIN.CMD" (echo Missing dynamic launcher.& exit /b 3)

set "RUN16="
for /f "delims=" %%I in ('where run16.exe 2^>nul') do if not defined RUN16 set "RUN16=%%I"
if not defined RUN16 (
  echo Missing run16.exe on PATH.
  exit /b 3
)
call :find_active_mouse || exit /b 5
set "TARGET_PREFIX=%TARGET%\"
call set "MOUSE_SUFFIX=%%MOUSE_PATH:%TARGET_PREFIX%=%%"
if /i "%MOUSE_SUFFIX%"=="%MOUSE_PATH%" (
  echo SYSTEM.INI mouse.drv escapes the selected Windows tree.
  exit /b 5
)
if not exist "%MOUSE_PATH%" (
  echo SYSTEM.INI [boot] mouse.drv does not name an existing driver: %MOUSE_PATH%
  exit /b 5
)
if exist "%MOUSE_PATH%.BAK" (
  echo Existing mouse recovery copy; refusing to take over a prior preparation.
  exit /b 5
)

if exist "%SYSTEM%\VMM32.VXD.BAK" (
  echo Existing VMM32 recovery copy; refusing to take over a prior preparation.
  exit /b 5
)
rem Only this original RMM revision has a verified query ABI. Never rewrite it.
set "RMM_HASH="
for /f "delims=" %%H in ('""%RELEASE%\HASH.EXE" "%SYSTEM%\IOSUBSYS\RMM.PDR""') do set "RMM_HASH=%%H"
if /i not "%RMM_HASH%"=="209F29406247807C4193BFC443661A003B69F9391C11BB0B4E4F8A60AEFBE2B0" (
  echo Unsupported or modified RMM.PDR; this package requires the verified original.
  exit /b 5
)

if not exist "%PATCH%\" (
  mkdir "%PATCH%" || exit /b 4
  set "NEW_PATCH=1"
)
if not exist "%PATCH%\TEMP\" (
  mkdir "%PATCH%\TEMP" || goto fail
  set "NEW_TEMP=1"
)
"%RELEASE%\patch95.exe" prepare "%SYSTEM%\VMM32.VXD" "%PATCH%\VMM32.W95NEW" || goto fail
if not exist "%PATCH%\VMM32.W95NEW" goto fail
copy /b /y "%RELEASE%\SETVER.EXE" "%PATCH%\SETVER.EXE" >nul || goto fail
call "%RUN16%" "%PATCH%\SETVER.EXE" "%PATCH%" WIN.COM 7.0 || goto fail
call "%RUN16%" "%PATCH%\SETVER.EXE" "%PATCH%" VMM32.VXD 7.0 || goto fail
move /y "%SYSTEM%\VMM32.VXD" "%SYSTEM%\VMM32.VXD.BAK" >nul || goto fail
set "NEW_VMM_BACKUP=1"
move /y "%PATCH%\VMM32.W95NEW" "%SYSTEM%\VMM32.VXD" >nul || goto fail
copy /y "%RELEASE%\compat95.sys" "%PATCH%\compat95.sys" >nul || goto fail

move /y "%MOUSE_PATH%" "%MOUSE_PATH%.BAK" >nul || goto fail
set "NEW_MOUSE_BACKUP=1"
copy /y "%RELEASE%\MOUSE.DRV" "%MOUSE_PATH%" >nul || goto fail

for %%F in (PIF.EXE INI.EXE INSIGNIA.386 NTVDM64.386 rmmcmp95.386 KRNLEXEC.SYS) do copy /y "%RELEASE%\%%F" "%PATCH%\%%F" >nul || goto fail
copy /y "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
call "%PATCH%\WIN.CMD" --install || goto fail
echo Win95 launcher prepared: %PATCH%\WIN.CMD
exit /b 0

:find_active_mouse
set "IN_BOOT="
set "MOUSE_REF="
set "MOUSE_COUNT=0"
for /f "usebackq delims=" %%L in ("%TARGET%\SYSTEM.INI") do call :read_ini_line "%%L"
if not defined MOUSE_REF (
  echo SYSTEM.INI has no [boot] mouse.drv setting; refusing to select a driver.
  exit /b 1
)
if not "%MOUSE_COUNT%"=="1" (
  echo SYSTEM.INI has multiple [boot] mouse.drv settings; refusing to select a driver.
  exit /b 1
)
set "MOUSE_REF=%MOUSE_REF: =%"
if not defined MOUSE_REF exit /b 1
if /i "%MOUSE_REF:~0,7%"=="SYSTEM\" (
  set "MOUSE_PATH=%TARGET%\%MOUSE_REF%"
) else if "%MOUSE_REF:\=%"=="%MOUSE_REF%" (
  set "MOUSE_PATH=%SYSTEM%\%MOUSE_REF%"
) else (
  for %%I in ("%MOUSE_REF%") do set "MOUSE_PATH=%%~fI"
)
exit /b 0

:read_ini_line
set "INI_LINE=%~1"
set "INI_HEADER=%INI_LINE: =%"
if /i "%INI_HEADER%"=="[boot]" set "IN_BOOT=1"
if "%INI_HEADER:~0,1%"=="[" if /i not "%INI_HEADER%"=="[boot]" set "IN_BOOT="
if not defined IN_BOOT exit /b 0
for /f "tokens=1,* delims==" %%A in ("%INI_LINE%") do if /i "%%A"=="mouse.drv" (
  set "MOUSE_REF=%%B"
  set /a MOUSE_COUNT+=1
)
exit /b 0

:fail
echo Launch preparation failed; restoring only this run's replacements.
if defined NEW_MOUSE_BACKUP if exist "%MOUSE_PATH%.BAK" (
  del /q "%MOUSE_PATH%" >nul 2>nul
  move /y "%MOUSE_PATH%.BAK" "%MOUSE_PATH%" >nul
)
if defined NEW_VMM_BACKUP if exist "%SYSTEM%\VMM32.VXD.BAK" (
  del /q "%SYSTEM%\VMM32.VXD" >nul 2>nul
  move /y "%SYSTEM%\VMM32.VXD.BAK" "%SYSTEM%\VMM32.VXD" >nul
)
for %%F in (PIF.EXE INI.EXE INSIGNIA.386 NTVDM64.386 rmmcmp95.386 KRNLEXEC.SYS VMM32.W95NEW SETVER.EXE CONFIG.NT AUTOEXEC.NT WIN.PIF WIN.CMD compat95.sys) do if exist "%PATCH%\%%F" del /q "%PATCH%\%%F" >nul 2>nul
if defined NEW_TEMP rmdir "%PATCH%\TEMP" 2>nul
if defined NEW_PATCH rmdir "%PATCH%" 2>nul
exit /b 5
