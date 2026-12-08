@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=%~f1"
set "RUNTIME=%~dp2"
set "MEDIA=%~dp0"
set "PATCH=%ROOT%\PATCH"
set "PROFILE=%ROOT%\WIN.INI"
set "WORK=%PATCH%\PEHKCFG"
set "INI=%MEDIA%INI.EXE"
if not exist "%PROFILE%" exit /b 1
if not exist "%RUNTIME%COMMAND.COM" (
  echo Missing guest COMMAND.COM next to the selected Run16.
  exit /b 1
)
mkdir "%WORK%" 2>nul || exit /b 1
set "RESULT=1"
if /i "%~3"=="refresh" goto pif
"%INI%" list "%PROFILE%" >"%WORK%\entries.txt" || goto done
set "RUN_COUNT=0"
for /f "usebackq tokens=2,3,4 delims=	" %%A in ("%WORK%\entries.txt") do if /i "%%A|%%B|%%C"=="active|windows|run" set /a RUN_COUNT+=1 >nul
if %RUN_COUNT% GTR 1 goto done
set "OP=append"
set "RUN="
if %RUN_COUNT% EQU 0 goto add_run
set "OP=set"
"%INI%" get "%PROFILE%" windows run >"%WORK%\run.txt" || goto done
>>"%WORK%\run.txt" echo(
set /p "RUN="<"%WORK%\run.txt"
:add_run
setlocal EnableDelayedExpansion
set "STARTUP="
for %%I in (!RUN!) do if /i not "%%~nxI"=="PEHKW101.EXE" if /i not "%%~nxI"=="PEHOOK16.EXE" (
  if defined STARTUP (set "STARTUP=!STARTUP! %%I") else set "STARTUP=%%I"
)
if defined STARTUP (set "RUN=!STARTUP! PEHOOK16.EXE") else set "RUN=PEHOOK16.EXE"
"%INI%" "%PROFILE%" "%WORK%\win.ini" %OP% windows run "!RUN!"
endlocal & if errorlevel 1 goto done
:pif
"%MEDIA%PIF.EXE" create "%WORK%\PEHOST.PIF" --title "Host PE launch" --program "%RUNTIME%COMMAND.COM" --directory "%ROOT%" --arguments "" --config "%PATCH%\CONFIG.NT" --autoexec "%PATCH%\AUTOEXEC.NT" --close-on-exit --min-memory 128 --max-memory 256 || goto done
move /y "%WORK%\PEHOST.PIF" "%ROOT%\PEHOST.PIF" >nul || goto done
if exist "%ROOT%\PIF\" copy /b /y "%ROOT%\PEHOST.PIF" "%ROOT%\PIF\PEHOST.PIF" >nul || goto done
if /i "%~3"=="refresh" goto success
copy /b /y "%MEDIA%pehook16.exe" "%ROOT%\pehook16.exe" >nul || goto done
copy /b /y "%~f0" "%PATCH%\PEHOOK16.CMD" >nul || goto done
if exist "%WORK%\win.ini" move /y "%WORK%\win.ini" "%PROFILE%" >nul || goto done
for %%F in (PEHKCMD.COM PEHKCMD.PIF PIF\PEHKCMD.PIF PATCH\PEHKW101.CMD) do if exist "%ROOT%\%%F" del /q "%ROOT%\%%F" || goto done
:success
set "RESULT=0"
:done
for %%F in (entries.txt run.txt win.ini PEHOST.PIF) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
if not "%RESULT%"=="0" echo Could not prepare the PE EXEC startup profile.
exit /b %RESULT%
