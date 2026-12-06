@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "PATCH=%~dp0"
set "PATCH=%PATCH:~0,-1%"
for %%I in ("%PATCH%\..") do set "MEDIA=%%~fI"
set "RESULT=1"
set "TEMP=%PATCH%\TEMP"
set "TMP=%TEMP%"
if not exist "%TEMP%\" mkdir "%TEMP%" || goto work_failure

for %%F in (WIN.CMD PIF.EXE HASH.EXE SETVER.EXE INI.EXE W1LAUNCH.EXE) do if not exist "%PATCH%\%%F" goto missing_tool
if not defined RUN16 (
  where /q run16
  if errorlevel 1 (
    echo Cannot find run16 in PATH.
    set "RESULT=2"
    goto cleanup
  )
  set "RUN16=run16"
)
for %%F in (SETUP.EXE SETUP.LBL KERNEL.EXE USER.EXE GDI.EXE DISK1 DISK2 DISK3 DISK4 DISK5 MOUSE.DRV MOUSE.DRV.BAK) do (
  if not exist "%MEDIA%\%%F" (
    echo Missing prepared media file: %%F
    set "RESULT=2"
    goto cleanup
  )
)
>"%PATCH%\CONFIG.NT" (
  echo REM Windows 1.01 dedicated DOS profile
  echo dos=high, umb
  echo device=%%SystemRoot%%\system32\himem.sys
  echo files=128
  echo device=%PATCH%\SETVER.EXE
) || goto work_failure
>"%PATCH%\AUTOEXEC.NT" (
  echo @echo off
  echo SET TEMP=%PATCH%\TEMP
  echo SET TMP=%PATCH%\TEMP
  echo SET PATH=%MEDIA%;%%SystemRoot%%\system32
) || goto work_failure
"%PATCH%\PIF.EXE" create "%PATCH%\SETUP.PIF" --title "Windows 1.01 Setup" --program "%MEDIA%\SETUP.EXE" --directory "%MEDIA%" --arguments "" --config "%PATCH%\CONFIG.NT" --autoexec "%PATCH%\AUTOEXEC.NT" --close-on-exit || goto work_failure
pushd "%MEDIA%" || goto work_failure
call "%RUN16%" "%PATCH%\SETUP.PIF"
set "RESULT=%errorlevel%"
popd
echo Original Setup returned %RESULT%.
set "INSTALL_ROOT="
set /p "INSTALL_ROOT=If installation completed, enter its actual directory; otherwise press Enter to finish: "
if not defined INSTALL_ROOT goto cleanup
call :configure_installed "%INSTALL_ROOT%" || set "RESULT=1"
goto cleanup

:configure_installed
set "ROOT=%~f1"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"
for %%F in (WIN.COM WIN100.BIN WIN100.OVL) do if not exist "%ROOT%\%%F" (
  echo Setup has not produced %ROOT%\%%F
  exit /b 1
)
if not exist "%ROOT%\PATCH\" mkdir "%ROOT%\PATCH" || exit /b 1
copy /y "%PATCH%\SETVER.EXE" "%ROOT%\PATCH\SETVER.EXE" >nul || exit /b 1
call "%RUN16%" "%ROOT%\PATCH\SETVER.EXE" "%ROOT%\PATCH" WIN100.BIN 3.30
if errorlevel 1 exit /b 1
>"%ROOT%\PATCH\CONFIG.NT" (
  echo REM Windows 1.01 dedicated DOS profile
  echo dos=high, umb
  echo device=%%SystemRoot%%\system32\himem.sys
  echo files=128
  echo SWITCHES=/K
  echo device=%ROOT%\PATCH\SETVER.EXE
) || exit /b 1
>"%ROOT%\PATCH\AUTOEXEC.NT" (
  echo @echo off
  echo SET TEMP=%ROOT%\PATCH\TEMP
  echo SET TMP=%ROOT%\PATCH\TEMP
  echo SET PATH=%ROOT%;%ROOT%\PATCH;%%SystemRoot%%\system32
) || exit /b 1
"%PATCH%\PIF.EXE" create "%ROOT%\PATCH\WIN101.PIF" --title "Windows 1.01" --program "%ROOT%\WIN.COM" --directory "%ROOT%" --arguments "" --config "%ROOT%\PATCH\CONFIG.NT" --autoexec "%ROOT%\PATCH\AUTOEXEC.NT" --close-on-exit || exit /b 1
copy /y "%ROOT%\PATCH\CONFIG.NT" "%ROOT%\CONFIG.NT" >nul || exit /b 1
copy /y "%ROOT%\PATCH\AUTOEXEC.NT" "%ROOT%\AUTOEXEC.NT" >nul || exit /b 1
copy /y "%ROOT%\PATCH\WIN101.PIF" "%ROOT%\WIN.PIF" >nul || exit /b 1
if exist "%ROOT%\SETUP.EXE" "%PATCH%\PIF.EXE" create "%ROOT%\SETUP.PIF" --title "Windows 1.01 Setup" --program "%ROOT%\SETUP.EXE" --directory "%ROOT%" --arguments "" --config "%ROOT%\PATCH\CONFIG.NT" --autoexec "%ROOT%\PATCH\AUTOEXEC.NT" --close-on-exit || exit /b 1
copy /y "%PATCH%\WIN.CMD" "%ROOT%\PATCH\WIN.CMD" >nul || exit /b 1
copy /y "%PATCH%\PIF.EXE" "%ROOT%\PATCH\PIF.EXE" >nul || exit /b 1
call :configure_launch_adapter || exit /b 1
echo Installed PATCH profile is ready: %ROOT%\PATCH\WIN.CMD
exit /b 0

:configure_launch_adapter
setlocal
set "INI=%PATCH%\INI.EXE"
set "PROFILE=%ROOT%\WIN.INI"
set "WORK=%ROOT%\PATCH\LAUNCHCF"
mkdir "%WORK%" 2>nul || exit /b 1
set "ADAPTER_RESULT=1"
"%INI%" list "%PROFILE%" >"%WORK%\settings.txt" || goto adapter_done
set "ASSOCIATION="
for /f "usebackq tokens=2,3,4,* delims=	" %%A in ("%WORK%\settings.txt") do if "%%A"=="active" if /i "%%B"=="extensions" if /i "%%C"=="exe" set "ASSOCIATION=1"
if defined ASSOCIATION (
  "%INI%" get "%PROFILE%" extensions exe >"%WORK%\exe.txt" || goto adapter_done
  >>"%WORK%\exe.txt" echo(
  findstr /i /l /x /c:"W1LAUNCH.EXE ^.exe" "%WORK%\exe.txt" >nul || (
    echo Existing WIN.INI EXE association retained.
    goto adapter_done
  )
  copy /y "%PROFILE%" "%WORK%\assoc.ini" >nul || goto adapter_done
) else (
  "%INI%" "%PROFILE%" "%WORK%\assoc.ini" append extensions exe "W1LAUNCH.EXE ^.exe" || goto adapter_done
)
rem At least 128 KiB lets XP COMMAND start its normal host-command route.
"%INI%" get "%PROFILE%" pif command.com >"%WORK%\pif.txt" || goto adapter_done
>>"%WORK%\pif.txt" echo(
findstr /r /x /c:"[0-9][0-9]*" "%WORK%\pif.txt" >nul || goto adapter_done
set "COMMAND_MEMORY="
set /p "COMMAND_MEMORY="<"%WORK%\pif.txt"
if not defined COMMAND_MEMORY goto adapter_done
if %COMMAND_MEMORY% LSS 128 (
  "%INI%" "%WORK%\assoc.ini" "%WORK%\launch.ini" set pif command.com 128 || goto adapter_done
) else (
  move /y "%WORK%\assoc.ini" "%WORK%\launch.ini" >nul || goto adapter_done
)
copy /y "%PATCH%\W1LAUNCH.EXE" "%ROOT%\PATCH\W1LAUNCH.EXE" >nul || goto adapter_done
move /y "%WORK%\launch.ini" "%PROFILE%" >nul || goto adapter_done
set "ADAPTER_RESULT=0"
:adapter_done
for %%F in (settings.txt exe.txt pif.txt assoc.ini launch.ini) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
if not "%ADAPTER_RESULT%"=="0" echo Could not configure the Win1.01 EXE launch adapter.
exit /b %ADAPTER_RESULT%

:missing_tool
echo PATCH is incomplete: WIN.CMD, PIF.EXE, HASH.EXE, SETVER.EXE, INI.EXE and W1LAUNCH.EXE are required.
set "RESULT=2"
goto cleanup

:work_failure
echo Could not prepare the Setup launch profile.
set "RESULT=1"

:cleanup
del /q "%PATCH%\SETUP.PIF" "%PATCH%\CONFIG.NT" "%PATCH%\AUTOEXEC.NT" 2>nul
rmdir "%PATCH%\TEMP" 2>nul
echo Setup exit code: %RESULT%
pause
exit /b %RESULT%
