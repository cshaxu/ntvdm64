@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "TARGET="
set /p "TARGET=Target installed Windows 95 directory: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%I in ("%TARGET%") do set "TARGET=%%~sI"
if not "%TARGET: =%"=="%TARGET%" (echo Win95 requires a short root without spaces.& exit /b 5)
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
set "SYSTEM=%TARGET%\SYSTEM"
set "PATCH=%TARGET%\PATCH"
for %%F in ("%TARGET%\WIN.COM" "%TARGET%\SYSTEM.INI") do if not exist "%%~F" (echo Missing %%~F.& exit /b 2)
for %%F in (rmmcmp95.386 ioscmp95.sys ioscmp95.386 pdbcmp95.386 compat95.sys KRNLEXEC.SYS PIF.EXE INI.EXE MOUSE.DRV SETVER.EXE INSIGNIA.386 NTVDM64.386) do if not exist "%RELEASE%\%%F" (echo Missing released %%F.& exit /b 3)
if not exist "%~dp0WIN.CMD" exit /b 3
if not exist "%~dp0..\common\drvcfg.cmd" exit /b 3
set "RUN16="
for /f "delims=" %%I in ('where run16.exe 2^>nul') do if not defined RUN16 set "RUN16=%%I"
if not defined RUN16 (echo Missing run16.exe on PATH.& exit /b 3)
call :find_active_mouse || exit /b 5
if not exist "%MOUSE_PATH%" (echo Active mouse driver is missing.& exit /b 5)
if not exist "%PATCH%\" mkdir "%PATCH%" || exit /b 5
set "WORK=%PATCH%\PREPARE"
mkdir "%WORK%" 2>nul || (echo Existing preparation directory requires inspection.& exit /b 5)
rem Candidate files are new outputs, never backup copies of the installation.
copy /b /y "%RELEASE%\SETVER.EXE" "%WORK%\SETVER.EXE" >nul || goto fail
call "%RUN16%" "%WORK%\SETVER.EXE" "%WORK%" WIN.COM 7.0 || goto fail
call "%RUN16%" "%WORK%\SETVER.EXE" "%WORK%" VMM32.VXD 7.0 || goto fail
"%RELEASE%\INI.EXE" "%TARGET%\SYSTEM.INI" "%WORK%\SYSTEM.INI" set boot mouse.drv "%PATCH%\MOUSE.DRV" --occurrence %MOUSE_OCCURRENCE% || goto fail
rem Store only the original INI value, not a backup of any file.
if not exist "%PATCH%\MOUSE.REF" (
  if /i "%MOUSE_PATH%"=="%PATCH%\MOUSE.DRV" (echo Missing mouse reference metadata.& goto fail)
  >"%PATCH%\MOUSE.REF" echo %MOUSE_REF%
  if errorlevel 1 goto fail
)
for %%F in (PIF.EXE INI.EXE INSIGNIA.386 NTVDM64.386 rmmcmp95.386 ioscmp95.sys ioscmp95.386 pdbcmp95.386 KRNLEXEC.SYS compat95.sys MOUSE.DRV) do copy /b /y "%RELEASE%\%%F" "%PATCH%\%%F" >nul || goto fail
copy /b /y "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
copy /b /y "%~dp0..\common\drvcfg.cmd" "%PATCH%\DRVCFG.CMD" >nul || goto fail
move /y "%WORK%\SETVER.EXE" "%PATCH%\SETVER.EXE" >nul || goto fail
move /y "%WORK%\SYSTEM.INI" "%TARGET%\SYSTEM.INI" >nul || goto fail
call "%PATCH%\WIN.CMD" --install || goto fail
if not exist "%PATCH%\TEMP\" mkdir "%PATCH%\TEMP" || goto fail
rmdir "%WORK%" || goto fail
echo External adapters prepared: %PATCH%\WIN.CMD
exit /b 0

:find_active_mouse
set "MOUSE_REF="
set "MOUSE_OCCURRENCE="
set "MOUSE_COUNT=0"
set "MOUSE_LIST_OK="
rem Generic INI occurrences include commented entries; policy selects one active row.
for /f "tokens=1,2,3,4 delims=	" %%A in ('call "%RELEASE%\INI.EXE" list "%TARGET%\SYSTEM.INI" 2^>nul ^&^& echo INI_LIST_OK') do (
  if "%%A"=="INI_LIST_OK" set "MOUSE_LIST_OK=1"
  if /i "%%B"=="active" if /i "%%C"=="boot" if /i "%%D"=="mouse.drv" (
    set "MOUSE_OCCURRENCE=%%A"
    set /a MOUSE_COUNT+=1 >nul
  )
)
if not defined MOUSE_LIST_OK exit /b 1
if not "%MOUSE_COUNT%"=="1" (
  echo SYSTEM.INI has no unique active [boot] mouse.drv setting; refusing to select a driver.
  exit /b 1
)
for /f "delims=" %%L in ('call "%RELEASE%\INI.EXE" get "%TARGET%\SYSTEM.INI" boot mouse.drv --occurrence %MOUSE_OCCURRENCE% 2^>nul') do set "MOUSE_REF=%%L"
if not defined MOUSE_REF exit /b 1
if /i "%MOUSE_REF:~0,7%"=="SYSTEM\" (
  set "MOUSE_PATH=%TARGET%\%MOUSE_REF%"
) else if "%MOUSE_REF:\=%"=="%MOUSE_REF%" (
  set "MOUSE_PATH=%SYSTEM%\%MOUSE_REF%"
) else (
  for %%I in ("%MOUSE_REF%") do set "MOUSE_PATH=%%~fI"
)
exit /b 0

:fail
echo Preparation failed. No backups were created; completed changes are retained for inspection.
for %%F in (SETVER.EXE SYSTEM.INI) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
exit /b 5
