@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
if not defined TARGET set /p "TARGET=Target prepared Windows media directory: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
set "PATCH=%TARGET%\PATCH"
for %%F in (HASH.EXE CABORIG.TXT CABNEW.TXT) do if not exist "%PATCH%\%%F" (echo Missing recovery metadata: %%F& exit /b 2)
rem Reject empty, malformed or unpaired lists before moving any cabinet.
for %%F in (CABORIG.TXT CABNEW.TXT) do (
  for %%I in ("%PATCH%\%%F") do if %%~zI==0 goto fail
  findstr /i /r /v /x "[0-9a-f][0-9a-f]*|[a-z0-9_.-][a-z0-9_.-]*\.cab" "%PATCH%\%%F" >nul
  if errorlevel 2 goto fail
  if not errorlevel 1 goto fail
)
set /a COUNT=0 >nul
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABORIG.TXT") do call :check "%%I" "%%H" || goto fail
for /f "usebackq tokens=2 delims=|" %%I in ("%PATCH%\CABNEW.TXT") do set /a COUNT-=1 >nul
if not "%COUNT%"=="0" goto fail
rem A single same-volume move restores the original and consumes its backup.
rem Already restored or never reached rows are verified but need no move.
for /f "usebackq tokens=2 delims=|" %%I in ("%PATCH%\CABORIG.TXT") do (
  if exist "%TARGET%\%%I.BAK" move /y "%TARGET%\%%I.BAK" "%TARGET%\%%I" >nul || goto fail
  if exist "%PATCH%\%%I" del /q "%PATCH%\%%I" || goto fail
)
for %%F in (VMD.VXD LOGO.SYS PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM KRNLEXEC.SYS compat95.sys INSIGNIA.386 MLTITASK.386 rmmcmp95.386 ioscmp95.386 pdbcmp95.386 lfncmp95.386 LFNCMP95.DLL tmrcmp98.386 TMRCMP98.DLL FATCMP95.SYS FATCMP95.DLL SETUP.CMD WIN.CMD DRVCFG.CMD CABORIG.TXT CABNEW.TXT HASH.EXE) do if exist "%PATCH%\%%F" (
  del /q "%PATCH%\%%F"
  if exist "%PATCH%\%%F" exit /b 5
)
echo Windows cabinets restored. Unrelated PATCH contents are retained.
rem Deleting this deployed script is the final operation; do not recurse into TEMP.
(del /q "%PATCH%\UNAPPLY.CMD" & rmdir "%PATCH%" 2>nul & exit /b 0)

:check
set "NEW="
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABNEW.TXT") do if /i "%%I"=="%~1" (
  if defined NEW exit /b 1
  set "NEW=%%H"
)
if not defined NEW exit /b 1
set "OLD=%~2"
if "%OLD:~63,1%"=="" exit /b 1
if "%NEW:~63,1%"=="" exit /b 1
if not "%OLD:~64%%NEW:~64%"=="" exit /b 1
set "FOUND="
for /f "usebackq tokens=2 delims=|" %%I in ("%PATCH%\CABORIG.TXT") do if /i "%%I"=="%~1" (
  if defined FOUND exit /b 1
  set "FOUND=1"
)
set /a COUNT+=1 >nul
if exist "%PATCH%\%~1" call :verify "%PATCH%\%~1" "%NEW%" || exit /b 1
if not exist "%TARGET%\%~1.BAK" goto original
call :verify "%TARGET%\%~1.BAK" "%~2" || exit /b 1
if not exist "%TARGET%\%~1" exit /b 0
call :verify "%TARGET%\%~1" "%NEW%" "%~2"
exit /b %errorlevel%
:original
call :verify "%TARGET%\%~1" "%~2"
exit /b %errorlevel%

:verify
set "DIGEST="
for /f "delims=" %%H in ('""%PATCH%\HASH.EXE" "%~1""') do set "DIGEST=%%H"
if not defined DIGEST exit /b 1
if /i "%DIGEST%"=="%~2" exit /b 0
if /i "%DIGEST%"=="%~3" exit /b 0
echo File changed or backup invalid: %~1
exit /b 1
:fail
echo Restore failed. Keep the remaining backups and recovery metadata for retry.
exit /b 4
