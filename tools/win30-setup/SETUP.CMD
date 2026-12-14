@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TEMP=%~dp0TEMP"
set "TMP=%TEMP%"
if not exist "%TEMP%\" mkdir "%TEMP%" || (
  echo Cannot create Setup temporary directory.
  if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
  exit /b 4
)
where run16 >nul 2>nul || (
  echo run16.exe must be available through PATH.
  rmdir "%TEMP%" 2>nul
  if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
  exit /b 2
)
set "RUN16="
for /f "delims=" %%I in ('where run16') do if not defined RUN16 set "RUN16=%%I"
for %%I in ("%RUN16%") do set "RUNTIME=%%~dpI"
pushd "%~dp0.." || (
  echo Cannot enter the original Setup media directory.
  rmdir "%TEMP%" 2>nul
  if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
  exit /b 3
)
for %%I in (".") do set "MEDIA=%%~fI"
for %%F in (PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS WIN.CMD DRVCFG.CMD) do if not exist "%~dp0%%F" (echo Missing setup component: %%F& popd& exit /b 3)
>"%TEMP%\CONFIG.NT" echo dos=high, umb
>>"%TEMP%\CONFIG.NT" echo device=%%SystemRoot%%\system32\himem.sys
>>"%TEMP%\CONFIG.NT" echo files=128
>>"%TEMP%\CONFIG.NT" echo device=%~dp0KRNLEXEC.SYS
>>"%TEMP%\CONFIG.NT" echo device=%~dp0SFTCON.SYS
>>"%TEMP%\CONFIG.NT" echo dosonly
>"%TEMP%\AUTOEXEC.NT" echo @echo off
>>"%TEMP%\AUTOEXEC.NT" echo SET PATH=%MEDIA%;%%SystemRoot%%\system32
>>"%TEMP%\AUTOEXEC.NT" echo SET TEMP=%TEMP%
>>"%TEMP%\AUTOEXEC.NT" echo SET TMP=%TEMP%
"%~dp0PIF.EXE" create "%TEMP%\SETUP.PIF" --title "Windows 3.0 Setup" --program "%MEDIA%\SETUP.EXE" --directory "%MEDIA%" --arguments "" --config "%TEMP%\CONFIG.NT" --autoexec "%TEMP%\AUTOEXEC.NT" --close-on-exit
if errorlevel 1 (
  echo Could not create the Setup PIF.
  set "setup_result=4"
  goto cleanup_profile
)
call :run_setup "%RUN16%" "%TEMP%\SETUP.PIF" "%SystemRoot%" "%MEDIA%;%RUNTIME%" "%TEMP%"
set "setup_result=%errorlevel%"
echo Original Setup/run16 exit code: %setup_result%
:cleanup_profile
popd
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%TEMP%\%%F" del /q "%TEMP%\%%F"
if not "%setup_result%"=="0" (
  echo Setup did not report success.  No installed PATCH has been generated.
  rmdir "%TEMP%" 2>nul
  if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
  exit /b %setup_result%
)
set /p "INSTALLROOT=Windows 3.0 directory selected in Setup: "
if "%INSTALLROOT%"=="" (
  echo No installation directory supplied.
  rmdir "%TEMP%" 2>nul
  if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
  exit /b 4
)
if not exist "%INSTALLROOT%\WIN.COM" (
  echo The selected directory does not contain WIN.COM. Setup may have been cancelled or is incomplete.
  echo No installed PATCH has been generated.
  rmdir "%TEMP%" 2>nul
  if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
  exit /b 5
)
for %%I in ("%INSTALLROOT%") do set "INSTALLROOT=%%~fI"
set "DEST=%INSTALLROOT%\PATCH"
if not exist "%~dp0PIF.EXE" (echo Missing PIF.EXE.& exit /b 3)
for %%F in (SYSTEM\MOUSE.DRV SYSTEM\DOSX.EXE SYSTEM\KRNL386.EXE SYSTEM\WIN386.EXE SYSTEM.INI) do if not exist "%INSTALLROOT%\%%F" (echo Missing installed file: %%F& exit /b 5)
for %%F in (WIN.CMD DRVCFG.CMD PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS) do if not exist "%~dp0%%F" (echo Missing setup component: %%F& exit /b 3)
if not exist "%DEST%\" mkdir "%DEST%" || exit /b 4
for %%F in (WIN.CMD DRVCFG.CMD PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS SFTCON.SYS) do copy /y "%~dp0%%F" "%DEST%\%%F" >nul || exit /b 5
set "WORK=%DEST%\PREPARE"
mkdir "%WORK%" 2>nul || exit /b 5
call "%DEST%\DRVCFG.CMD" "%INSTALLROOT%\SYSTEM.INI" "%WORK%\SYSTEM.INI" "%DEST%\INI.EXE" install "%INSTALLROOT%" "on=INSIGNIA.386;on=MLTITASK.386"
set "patch_result=%errorlevel%"
if "%patch_result%"=="0" move /y "%WORK%\SYSTEM.INI" "%INSTALLROOT%\SYSTEM.INI" >nul || set "patch_result=5"
if exist "%WORK%\SYSTEM.INI" del /q "%WORK%\SYSTEM.INI"
rmdir "%WORK%" 2>nul
if "%patch_result%"=="0" for %%F in (WINSTD.CMD WIN386.CMD WINSTD.PIF WIN386.PIF) do if exist "%DEST%\%%F" del /q "%DEST%\%%F" || exit /b 5
if "%patch_result%"=="0" echo Prepared %DEST%\WIN.CMD. Choose Windows mode and DOSONLY each time you launch.
rmdir "%TEMP%" 2>nul
if not defined NTVDM_SETUP_TEST_NO_PAUSE pause
exit /b %patch_result%

:run_setup
rem Match win203-setup: restrict only the original Setup child environment.
setlocal DisableDelayedExpansion
for /f "tokens=1 delims==" %%V in ('set') do set "%%V="
set "SystemRoot=%~3"
set "WINDIR=%~3"
set "COMSPEC=%~3\System32\cmd.exe"
set "PATH=%~4"
set "TEMP=%~5"
set "TMP=%~5"
call "%~1" "%~2"
endlocal & exit /b %errorlevel%
