@echo off
setlocal EnableExtensions EnableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "RESULT=1"
set "TARGET="
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
set /p "TARGET=Target Windows 3.1 installation-media copy: "
if not defined TARGET (set "RESULT=64"& goto done)
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%F in (SETUP.EXE DOSX.EX_ KRNL386.EX_ WIN386.EX_ MOUSE.DR_) do if not exist "%TARGET%\%%F" (echo Missing media file: %%F& set "RESULT=2"& goto done)
if not exist "%~dp0..\common\drvcfg.cmd" (set "RESULT=3"& goto done)
for %%F in (SETUP.CMD WIN.CMD) do if not exist "%~dp0%%F" (echo Missing tool file: %%F& set "RESULT=3"& goto done)
for %%F in (HASH.EXE MOUSE.DRV PIF.EXE INI.EXE SZDD.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS) do if not exist "%RELEASE%\%%F" (echo Missing release file: %%F& set "RESULT=3"& goto done)
set "PATCH=%TARGET%\PATCH"
set "WORK=%PATCH%\W31STAGE"
if exist "%WORK%\" (echo Preserve existing staging directory: %WORK%& set "RESULT=5"& goto done)
if not exist "%PATCH%\" mkdir "%PATCH%" || (set "RESULT=4"& goto done)
mkdir "%WORK%" || (set "RESULT=4"& goto done)
for %%F in (SETUP.CMD WIN.CMD) do if exist "%PATCH%\%%F" (
  fc /b "%PATCH%\%%F" "%~dp0%%F" >nul || (echo Preserve unrecognised PATCH\%%F& set "RESULT=5"& goto cleanup)
)
if exist "%PATCH%\DRVCFG.CMD" fc /b "%PATCH%\DRVCFG.CMD" "%~dp0..\common\drvcfg.cmd" >nul || (echo Preserve unrecognised PATCH\DRVCFG.CMD& set "RESULT=5"& goto cleanup)
if exist "%PATCH%\MOUSE.DRV" fc /b "%PATCH%\MOUSE.DRV" "%RELEASE%\MOUSE.DRV" >nul || (echo Preserve unrecognised PATCH\MOUSE.DRV& set "RESULT=5"& goto cleanup)
if exist "%PATCH%\PIF.EXE" fc /b "%PATCH%\PIF.EXE" "%RELEASE%\PIF.EXE" >nul || (echo Preserve unrecognised PATCH\PIF.EXE& set "RESULT=5"& goto cleanup)
for %%F in (HASH.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS) do if exist "%PATCH%\%%F" fc /b "%PATCH%\%%F" "%RELEASE%\%%F" >nul || (echo Preserve unrecognised PATCH\%%F& set "RESULT=5"& goto cleanup)
copy /y "%TARGET%\MOUSE.DR_" "%WORK%\MOUSE-CURRENT.DR_" >nul || (set "RESULT=6"& goto cleanup)
if exist "%TARGET%\MOUSE.DR_.BAK" (
  expand.exe "%TARGET%\MOUSE.DR_.BAK" "%WORK%\MOUSE-RETAIL.DRV" >nul || (set "RESULT=6"& goto cleanup)
  expand.exe "%TARGET%\MOUSE.DR_" "%WORK%\MOUSE-CURRENT.DRV" >nul || (set "RESULT=6"& goto cleanup)
  fc /b "%WORK%\MOUSE-CURRENT.DRV" "%RELEASE%\MOUSE.DRV" >nul || fc /b "%TARGET%\MOUSE.DR_" "%TARGET%\MOUSE.DR_.BAK" >nul || (echo Preserve unrecognised MOUSE.DR_& set "RESULT=5"& goto cleanup)
) else (
  expand.exe "%TARGET%\MOUSE.DR_" "%WORK%\MOUSE-RETAIL.DRV" >nul || (set "RESULT=6"& goto cleanup)
)
set "MH="
for /f "delims=" %%H in ('call "%RELEASE%\HASH.EXE" "%WORK%\MOUSE-RETAIL.DRV"') do set "MH=%%H"
if /i not "!MH!"=="B4F0B9DE8043071FA2B82B16373BF5188BBE8162C3EF24C8C3D1B01F86B96B07" (echo Missing or unrecognised original mouse driver.& set "RESULT=6"& goto cleanup)
"%RELEASE%\SZDD.EXE" "%RELEASE%\MOUSE.DRV" "%WORK%\MOUSE.DR_" || (set "RESULT=6"& goto cleanup)
expand.exe "%WORK%\MOUSE.DR_" "%WORK%\MOUSE-CHECK.DRV" >nul || (set "RESULT=6"& goto cleanup)
fc /b "%WORK%\MOUSE-CHECK.DRV" "%RELEASE%\MOUSE.DRV" >nul || (set "RESULT=6"& goto cleanup)
if not exist "%TARGET%\MOUSE.DR_.BAK" move /y "%TARGET%\MOUSE.DR_" "%TARGET%\MOUSE.DR_.BAK" >nul || (set "RESULT=6"& goto rollback)
copy /y "%WORK%\MOUSE.DR_" "%TARGET%\MOUSE.DR_" >nul || (set "RESULT=6"& goto rollback)
for %%F in (SETUP.CMD WIN.CMD) do copy /y "%~dp0%%F" "%PATCH%\%%F" >nul || (set "RESULT=6"& goto rollback)
copy /b /y "%~dp0..\common\drvcfg.cmd" "%PATCH%\DRVCFG.CMD" >nul || (set "RESULT=6"& goto rollback)
copy /y "%RELEASE%\PIF.EXE" "%PATCH%\PIF.EXE" >nul || (set "RESULT=6"& goto rollback)
for %%F in (HASH.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS) do copy /y "%RELEASE%\%%F" "%PATCH%\%%F" >nul || (set "RESULT=6"& goto rollback)
set "RESULT=0"
echo Prepared %PATCH%\SETUP.CMD
goto cleanup
:rollback
if exist "%WORK%\MOUSE-CURRENT.DR_" copy /y "%WORK%\MOUSE-CURRENT.DR_" "%TARGET%\MOUSE.DR_" >nul
:cleanup
if exist "%WORK%\" rmdir /s /q "%WORK%"
:done
echo Patch preparation exit code: %RESULT%
if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
exit /b %RESULT%
