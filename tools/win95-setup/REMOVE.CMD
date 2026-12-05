@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "TARGET="
set /p "TARGET=Target prepared Windows 95 directory: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%I in ("%TARGET%") do set "TARGET=%%~sI"
set "SYSTEM=%TARGET%\SYSTEM"
set "PATCH=%TARGET%\PATCH"
set "DOSROOT=%TARGET%"
if exist "%PATCH%\ROOT.DOS" set /p "DOSROOT="<"%PATCH%\ROOT.DOS"
if not exist "%TARGET%\SYSTEM.INI" exit /b 2
for %%F in (INI.EXE WIN.CMD DRVCFG.CMD MOUSE.REF) do if not exist "%PATCH%\%%F" (echo Missing package metadata: %%F.& exit /b 5)
call :find_active_mouse || exit /b 5
if /i "%MOUSE_PATH%"=="%PATCH%\MOUSE.DRV" (
  set "ORIGINAL_MOUSE="
  set /p "ORIGINAL_MOUSE="<"%PATCH%\MOUSE.REF"
  call :restore_mouse || exit /b 5
)
call "%PATCH%\WIN.CMD" --remove || exit /b 5
rem This package owns no original-file backups. Never restore older backups.
rem Delete only its named payloads; keep user logo, logs and other PATCH files.
for %%F in (PIF.EXE INI.EXE INSIGNIA.386 NTVDM64.386 rmmcmp95.386 ioscmp95.sys ioscmp95.386 pdbcmp95.386 lfncmp95.386 LFNCMP95.DLL KRNLEXEC.SYS SETVER.EXE CONFIG.NT AUTOEXEC.NT WIN.PIF WIN.CMD DRVCFG.CMD compat95.sys MOUSE.DRV MOUSE.REF ROOT.DOS FATADD.SYS FATADD.DLL FATADD.INI) do if exist "%PATCH%\%%F" del /q "%PATCH%\%%F"
if exist "%PATCH%\TEMP\" rmdir "%PATCH%\TEMP" 2>nul
rmdir "%PATCH%" 2>nul
echo External Win95 adapters removed; original core files retained.
exit /b 0
:restore_mouse
if not defined ORIGINAL_MOUSE exit /b 5
if exist "%PATCH%\MOUSE.INI.NEW" exit /b 5
"%PATCH%\INI.EXE" "%TARGET%\SYSTEM.INI" "%PATCH%\MOUSE.INI.NEW" set boot mouse.drv "%ORIGINAL_MOUSE%" --occurrence %MOUSE_OCCURRENCE% || exit /b 5
move /y "%PATCH%\MOUSE.INI.NEW" "%TARGET%\SYSTEM.INI" >nul || exit /b 5
exit /b 0

:find_active_mouse
set "MOUSE_REF="
set "MOUSE_OCCURRENCE="
set "MOUSE_COUNT=0"
set "MOUSE_LIST_OK="
rem Generic INI occurrences include commented entries; policy selects one active row.
for /f "tokens=1,2,3,4 delims=	" %%A in ('call "%PATCH%\INI.EXE" list "%TARGET%\SYSTEM.INI" 2^>nul ^&^& echo INI_LIST_OK') do (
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
for /f "delims=" %%L in ('call "%PATCH%\INI.EXE" get "%TARGET%\SYSTEM.INI" boot mouse.drv --occurrence %MOUSE_OCCURRENCE% 2^>nul') do set "MOUSE_REF=%%L"
if not defined MOUSE_REF exit /b 1
if /i "%MOUSE_REF:~0,7%"=="SYSTEM\" (
  set "MOUSE_PATH=%TARGET%\%MOUSE_REF%"
) else if "%MOUSE_REF:\=%"=="%MOUSE_REF%" (
  set "MOUSE_PATH=%SYSTEM%\%MOUSE_REF%"
) else (
  for %%I in ("%MOUSE_REF%") do set "MOUSE_PATH=%%~fI"
)
if /i "%MOUSE_REF%"=="%DOSROOT%\PATCH\MOUSE.DRV" set "MOUSE_PATH=%PATCH%\MOUSE.DRV"
exit /b 0
