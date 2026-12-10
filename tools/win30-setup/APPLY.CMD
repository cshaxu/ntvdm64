@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
set "RESULT=1"
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
set /p "TARGET=Target Windows 3.0 installation-media copy: "
if not defined TARGET (set "RESULT=64"& goto done)
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%F in (SETUP.EXE SETUP.INF KERNEL.EXE DOSX.EXE KRNL286.EXE KRNL386.EXE WIN386.EXE MOUSE.DRV) do if not exist "%TARGET%\%%F" (echo Missing media file: %%F& set "RESULT=2"& goto done)
if not exist "%~dp0..\common\drvcfg.cmd" (set "RESULT=3"& goto done)
for %%F in (SETUP.CMD WIN.CMD) do if not exist "%~dp0%%F" (echo Missing tool file: %%F& set "RESULT=3"& goto done)
for %%F in (PIF.EXE INI.EXE MOUSE.DRV INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS SZDD.EXE) do if not exist "%RELEASE%\%%F" (echo Missing release file: %%F& set "RESULT=3"& goto done)
set "PATCH=%TARGET%\PATCH"
if exist "%PATCH%\" (echo PATCH already exists. Unapply this package before applying again.& set "RESULT=5"& goto done)
for %%F in (MOUSE.DRV) do if exist "%TARGET%\%%F.BAK" (echo Preserve existing %%F.BAK.& set "RESULT=5"& goto done)
mkdir "%PATCH%" || (set "RESULT=4"& goto done)
set "WORK=%PATCH%\W30STAGE"
mkdir "%WORK%" || goto rollback
rem Graphical Setup runs Windows in real mode, before installed WIN.CMD exists.
"%RELEASE%\SZDD.EXE" "%RELEASE%\MOUSE.DRV" "%WORK%\MOUSE.DRV" || goto rollback
expand.exe "%WORK%\MOUSE.DRV" "%WORK%\MOUSE.CHECK" >nul || goto rollback
fc /b "%WORK%\MOUSE.CHECK" "%RELEASE%\MOUSE.DRV" >nul || goto rollback
for %%F in (SETUP.CMD WIN.CMD) do copy /y "%~dp0%%F" "%PATCH%\%%F" >nul || goto rollback
copy /b /y "%~dp0..\common\drvcfg.cmd" "%PATCH%\DRVCFG.CMD" >nul || goto rollback
for %%F in (PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS) do copy /y "%RELEASE%\%%F" "%PATCH%\%%F" >nul || goto rollback
>"%PATCH%\WIN30-PACKAGE.ID" echo win30-setup-v1
if errorlevel 1 goto rollback
for %%F in (MOUSE.DRV) do move /y "%TARGET%\%%F" "%TARGET%\%%F.BAK" >nul || goto restore
copy /y "%WORK%\MOUSE.DRV" "%TARGET%\MOUSE.DRV" >nul || goto restore
rmdir /s /q "%WORK%"
set "RESULT=0"
echo Prepared %PATCH%\SETUP.CMD
goto done
:restore
for %%F in (MOUSE.DRV) do if exist "%TARGET%\%%F.BAK" move /y "%TARGET%\%%F.BAK" "%TARGET%\%%F" >nul || (echo Restore failed: %%F.BAK preserved.& set "RESULT=6"& goto done)
:rollback
rem Only remove the files created by this invocation.
if exist "%WORK%\" rmdir /s /q "%WORK%"
for %%F in (SETUP.CMD WIN.CMD DRVCFG.CMD PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS WIN30-PACKAGE.ID) do if exist "%PATCH%\%%F" del /q "%PATCH%\%%F"
rmdir "%PATCH%" 2>nul
set "RESULT=6"
:done
echo Patch preparation exit code: %RESULT%
if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
exit /b %RESULT%
