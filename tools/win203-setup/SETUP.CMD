@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PATCH=%~dp0"
set "PATCH=%PATCH:~0,-1%"
for %%I in ("%PATCH%\..") do set "MEDIA=%%~fI"
set "RESULT=1"
set "TEMP=%PATCH%\TEMP"
set "TMP=%TEMP%"
if not exist "%TEMP%\" mkdir "%TEMP%" || goto work_failure

for %%F in (PIF.EXE HASH.EXE SETVER.EXE) do if not exist "%PATCH%\%%F" goto missing_tool
if not defined RUN16 (
  where /q run16
  if errorlevel 1 (
    echo Cannot find run16 in PATH.
    set "RESULT=2"
    goto cleanup
  )
  for /f "delims=" %%I in ('where run16.exe') do if not defined RUN16 set "RUN16=%%I"
)
for %%I in ("%RUN16%") do set "RUNTIME=%%~dpI"
set "RUNTIME=%RUNTIME:~0,-1%"
set "PATH=%MEDIA%;%RUNTIME%"
for %%F in (SETUP.EXE SETUP.INF KERNEL.EXE USER.EXE GDI.EXE MOUSE.DRV MOUSE.DRV.BAK) do (
  if not exist "%MEDIA%\%%F" (
    echo Missing prepared media file: %%F
    set "RESULT=2"
    goto cleanup
  )
)
>"%PATCH%\CONFIG.NT" (
  echo REM Windows 2.03 dedicated DOS profile
  echo dos=high, umb
  echo device=%%SystemRoot%%\system32\himem.sys
  echo files=20
  echo device=%PATCH%\SETVER.EXE
) || goto work_failure
>"%PATCH%\AUTOEXEC.NT" (
  echo @echo off
  echo SET TEMP=%PATCH%\TEMP
  echo SET TMP=%PATCH%\TEMP
  echo SET PATH=%MEDIA%;%%SystemRoot%%\system32
) || goto work_failure
"%PATCH%\PIF.EXE" create "%PATCH%\SETUP.PIF" --title "Windows 2.03 Setup" --program "%MEDIA%\SETUP.EXE" --directory "%MEDIA%" --arguments "" --config "%PATCH%\CONFIG.NT" --autoexec "%PATCH%\AUTOEXEC.NT" --close-on-exit || goto work_failure
pushd "%MEDIA%" || goto work_failure
call :run_setup "%RUN16%" "%PATCH%\SETUP.PIF" "%SystemRoot%" "%MEDIA%;%RUNTIME%" "%TEMP%"
set "RESULT=%errorlevel%"
popd
echo Original Setup returned %RESULT%
if not "%RESULT%"=="0" goto cleanup
set "INSTALL_ROOT=%~1"
if not defined INSTALL_ROOT set /p "INSTALL_ROOT=If installation completed, enter its actual directory; otherwise press Enter to finish: "
if not defined INSTALL_ROOT goto cleanup
call :configure_installed "%INSTALL_ROOT%" || set "RESULT=1"
goto cleanup

:run_setup
rem Original Setup fails with the large inherited host environment.
rem Restrict only this child; the caller's environment is restored on return.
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
:configure_installed
set "ROOT=%~f1"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
for %%F in (WIN.COM WIN200.BIN WIN200.OVL) do if not exist "%ROOT%\%%F" (
  echo Setup has not produced %ROOT%\%%F
  exit /b 1
)
if not exist "%ROOT%\PATCH\" mkdir "%ROOT%\PATCH" || exit /b 1
copy /y "%PATCH%\SETVER.EXE" "%ROOT%\PATCH\SETVER.EXE" >nul || exit /b 1
call "%RUN16%" "%ROOT%\PATCH\SETVER.EXE" "%ROOT%\PATCH" WIN200.BIN 3.20
if errorlevel 1 exit /b 1
>"%ROOT%\PATCH\CONFIG.NT" (
  echo REM Windows 2.03 dedicated DOS profile
  echo dos=high, umb
  echo device=%%SystemRoot%%\system32\himem.sys
  echo files=20
  echo device=%ROOT%\PATCH\SETVER.EXE
) || exit /b 1
>"%ROOT%\PATCH\AUTOEXEC.NT" (
  echo @echo off
  echo SET TEMP=%ROOT%\PATCH\TEMP
  echo SET TMP=%ROOT%\PATCH\TEMP
  echo SET PATH=%ROOT%;%%SystemRoot%%\system32
) || exit /b 1
"%PATCH%\PIF.EXE" create "%ROOT%\PATCH\WIN203.PIF" --title "Windows 2.03" --program "%ROOT%\WIN.COM" --directory "%ROOT%" --arguments "" --config "%ROOT%\PATCH\CONFIG.NT" --autoexec "%ROOT%\PATCH\AUTOEXEC.NT" --close-on-exit || exit /b 1
copy /y "%ROOT%\PATCH\CONFIG.NT" "%ROOT%\CONFIG.NT" >nul || exit /b 1
copy /y "%ROOT%\PATCH\AUTOEXEC.NT" "%ROOT%\AUTOEXEC.NT" >nul || exit /b 1
copy /y "%ROOT%\PATCH\WIN203.PIF" "%ROOT%\WIN.PIF" >nul || exit /b 1
if exist "%ROOT%\SETUP.EXE" "%PATCH%\PIF.EXE" create "%ROOT%\SETUP.PIF" --title "Windows 2.03 Setup" --program "%ROOT%\SETUP.EXE" --directory "%ROOT%" --arguments "" --config "%ROOT%\PATCH\CONFIG.NT" --autoexec "%ROOT%\PATCH\AUTOEXEC.NT" --close-on-exit || exit /b 1
>"%ROOT%\PATCH\WIN.CMD" (
  echo @echo off
  echo setlocal EnableExtensions DisableDelayedExpansion
  echo where /q run16
  echo if errorlevel 1 ^(echo Cannot find run16 in PATH.^& exit /b 2^)
  echo set "TEMP=%%~dp0TEMP"
  echo set "TMP=%%TEMP%%"
  echo if not exist "%%TEMP%%\" mkdir "%%TEMP%%" ^|^| exit /b 4
  echo pushd "%%~dp0.." ^|^| exit /b 3
  echo set "RUN16="
  echo for /f "delims=" %%%%I in ^('where run16.exe'^) do if not defined RUN16 set "RUN16=%%%%I"
  echo set "PATH=%%~dp0..;%%SystemRoot%%\system32"
  echo call "%%RUN16%%" "%%~dp0WIN203.PIF"
  echo set "WIN203_RESULT=%%errorlevel%%"
  echo popd
  echo exit /b %%WIN203_RESULT%%
)
echo Installed PATCH profile is ready: %ROOT%\PATCH\WIN.CMD
exit /b 0

:missing_tool
echo PATCH is incomplete: PIF.EXE, HASH.EXE and SETVER.EXE are required.
set "RESULT=2"
goto cleanup

:work_failure
echo Could not prepare the Setup launch profile.
set "RESULT=1"

:cleanup
del /q "%PATCH%\SETUP.PIF" "%PATCH%\CONFIG.NT" "%PATCH%\AUTOEXEC.NT" 2>nul
rmdir "%PATCH%\TEMP" 2>nul
echo Setup exit code: %RESULT%
if not defined WIN203_UNATTENDED pause
exit /b %RESULT%
