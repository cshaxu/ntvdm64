@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "TARGET=%~1"
if not defined TARGET set /p "TARGET=Target Windows 95 installation-media copy: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
set "PAYLOAD=%~2"
if not defined PAYLOAD set "PAYLOAD=%~dp0..\..\assets\release"
for %%I in ("%PAYLOAD%") do set "PAYLOAD=%%~fI"
set "FATCONFIG=%~3"
if not defined FATCONFIG set /p "FATCONFIG=FATADD INI describing guest volumes and private storage: "
if not defined FATCONFIG exit /b 64
for %%I in ("%FATCONFIG%") do set "FATCONFIG=%%~fI"
if not exist "%FATCONFIG%" (echo Missing FATADD configuration.& exit /b 2)
if not "%~4"=="" exit /b 64
for %%F in (SETUP.EXE MINI.CAB PRECOPY1.CAB WIN95_03.CAB) do if not exist "%TARGET%\%%F" (echo Missing media file: %%F& exit /b 2)
set "FILES=HASH.EXE MOUSE.DRV PIF.EXE INI.EXE KRNLEXEC.SYS compat95.sys INSIGNIA.386 NTVDM64.386 rmmcmp95.386 ioscmp95.386 pdbcmp95.386 FATADD.SYS FATADD.DLL"
for %%F in (CAB.EXE %FILES%) do if not exist "%PAYLOAD%\%%F" (echo Missing payload: %%F& exit /b 2)
for %%F in (SETUP.CMD UNAPPLY.CMD) do if not exist "%~dp0%%F" exit /b 2
for %%F in ("%~dp0INSTALL.CMD" "%~dp0WIN.CMD" "%~dp0..\common\DRVCFG.CMD") do if not exist "%%~F" exit /b 2
set "PATCH=%TARGET%\PATCH"
if exist "%PATCH%" (echo Existing PATCH directory requires inspection.& exit /b 3)
mkdir "%PATCH%" || exit /b 3
set "WORK=%PATCH%\CABWORK"
call "%~dp0PREPARE-CABS.CMD" "%TARGET%" "%WORK%" "%PAYLOAD%\CAB.EXE" "%PAYLOAD%\MOUSE.DRV" "%PAYLOAD%\INI.EXE" || goto fail
for %%F in (%FILES%) do copy /b "%PAYLOAD%\%%F" "%PATCH%\%%F" >nul || goto fail
for %%F in (SETUP.CMD UNAPPLY.CMD) do copy /b "%~dp0%%F" "%PATCH%\%%F" >nul || goto fail
copy /b "%~dp0INSTALL.CMD" "%PATCH%\INSTALL.CMD" >nul || goto fail
copy /b "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
copy /b "%~dp0..\common\DRVCFG.CMD" "%PATCH%\DRVCFG.CMD" >nul || goto fail
copy /b "%FATCONFIG%" "%PATCH%\FATADD.INI" >nul || goto fail
>"%PATCH%\CABORIG.TXT" type nul
>"%PATCH%\CABNEW.TXT" type nul
>"%WORK%\CHANGED.TXT" type nul
rem Plan and validate every replacement before changing any cabinet.
for %%G in (mini main precopy) do for %%F in ("%WORK%\%%G\*.CAB") do call :record "%%~fF" || goto fail
for /f "usebackq delims=" %%F in ("%WORK%\CHANGED.TXT") do (
  move "%TARGET%\%%~nxF" "%TARGET%\%%~nxF.BAK" >nul || goto rollback
  copy /b "%%~fF" "%TARGET%\%%~nxF" >nul || goto rollback
  fc /b "%%~fF" "%TARGET%\%%~nxF" >nul || goto rollback
)
call :clean_work || exit /b 5
echo Cabinet media prepared. Original cabinets are preserved beside each file as .BAK.
echo Run PATCH\SETUP.CMD with the guest media path; it prepares the installed PATCH after file copying.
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
