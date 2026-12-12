@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
if not defined TARGET set /p "TARGET=Target Windows Setup media copy: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
set "PAYLOAD=%~dp0..\..\assets\release"
for %%I in ("%PAYLOAD%") do set "PAYLOAD=%%~fI"
for %%F in (SETUP.EXE) do if not exist "%TARGET%\%%F" (echo Missing media file: %%F& exit /b 2)
set "FILES=HASH.EXE PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM KRNLEXEC.SYS compat95.sys INSIGNIA.386 MLTITASK.386 rmmcmp95.386 ioscmp95.386 pdbcmp95.386 lfncmp95.386 LFNCMP95.DLL tmrcmp98.386 TMRCMP98.DLL FATCMP95.SYS FATCMP95.DLL"
for %%F in (winlogo.exe CAB.EXE COMMAND.COM MOUSE.DRV %FILES%) do if not exist "%PAYLOAD%\%%F" (echo Missing payload: %%F& exit /b 2)
for %%F in (SETUP.CMD UNAPPLY.CMD) do if not exist "%~dp0%%F" exit /b 2
for %%F in ("%~dp0WIN.CMD" "%~dp0..\common\DRVCFG.CMD") do if not exist "%%~F" exit /b 2
set "PATCH=%TARGET%\PATCH"
if exist "%PATCH%" (echo Existing PATCH directory requires inspection.& exit /b 3)
mkdir "%PATCH%" || exit /b 3
set "WORK=%PATCH%\CABWORK"
call "%~dp0PREPARE-CABS.CMD" "%TARGET%" "%WORK%" "%PAYLOAD%\CAB.EXE" "%PAYLOAD%\MOUSE.DRV" "%PAYLOAD%\INI.EXE" "%PAYLOAD%\COMMAND.COM" "%PAYLOAD%\winlogo.exe" || goto fail
if exist "%WORK%\LOGO.SYS" copy /b "%WORK%\LOGO.SYS" "%PATCH%\LOGO.SYS" >nul || goto fail
for %%F in (%FILES%) do copy /b "%PAYLOAD%\%%F" "%PATCH%\%%F" >nul || goto fail
for %%F in (SETUP.CMD UNAPPLY.CMD) do copy /b "%~dp0%%F" "%PATCH%\%%F" >nul || goto fail
copy /b "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
copy /b "%~dp0..\common\DRVCFG.CMD" "%PATCH%\DRVCFG.CMD" >nul || goto fail
>"%PATCH%\CABORIG.TXT" type nul
>"%PATCH%\CABNEW.TXT" type nul
>"%WORK%\CHANGED.TXT" type nul
rem Plan and validate every replacement before changing any cabinet.
for /d %%G in ("%WORK%\sets\*") do for %%F in ("%%~fG\*.CAB") do call :record "%%~fF" || goto fail
for /f "usebackq delims=" %%F in ("%WORK%\CHANGED.TXT") do (
  move "%TARGET%\%%~nxF" "%TARGET%\%%~nxF.BAK" >nul || goto rollback
  copy /b "%%~fF" "%TARGET%\%%~nxF" >nul || goto rollback
  fc /b "%%~fF" "%TARGET%\%%~nxF" >nul || goto rollback
)
call :clean_work || exit /b 5
echo Cabinet media prepared. Original cabinets are preserved beside each file as .BAK.
echo Run PATCH\SETUP.CMD without a media-path argument; it prepares the installed PATCH after file copying.
exit /b 0
:record
call :hash "%TARGET%\%~nx1" || exit /b 1
set "ORIGINAL=%DIGEST%"
call :hash "%~1" || exit /b 1
if /i "%ORIGINAL%"=="%DIGEST%" exit /b 0
if exist "%TARGET%\%~nx1.BAK" (echo Preserve existing %~nx1.BAK& exit /b 1)
>>"%WORK%\CHANGED.TXT" echo %~1
if errorlevel 1 exit /b 1
set "DIGEST=%ORIGINAL%"
>>"%PATCH%\CABORIG.TXT" echo %DIGEST%^|%~nx1
if errorlevel 1 exit /b 1
call :hash "%~1" || exit /b 1
>>"%PATCH%\CABNEW.TXT" echo %DIGEST%^|%~nx1
exit /b %errorlevel%
:hash
"%PAYLOAD%\HASH.EXE" "%~1" >"%WORK%\hash.txt" || exit /b 1
set "DIGEST="
set /p "DIGEST="<"%WORK%\hash.txt"
if not defined DIGEST exit /b 1
exit /b 0
:rollback
rem Only the names produced by this invocation can have been moved.
for /f "usebackq delims=" %%F in ("%WORK%\CHANGED.TXT") do if exist "%TARGET%\%%~nxF.BAK" (
  move /y "%TARGET%\%%~nxF.BAK" "%TARGET%\%%~nxF" >nul || goto fail
)
:fail
echo Preparation failed; remaining staging and records are retained in %PATCH%.
exit /b 4
:clean_work
rem PATCH was absent on entry and created here; delete only its fixed staging child.
for %%I in ("%WORK%") do if /i not "%%~fI"=="%TARGET%\PATCH\CABWORK" exit /b 1
rmdir /s /q "%WORK%"
if exist "%WORK%" exit /b 1
exit /b 0
