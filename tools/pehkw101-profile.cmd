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
"%SystemRoot%\System32\findstr.exe" /i /r /c:"^PEHKW101[.]EXE$" /c:"^PEHKW101[.]EXE " /c:" PEHKW101[.]EXE " /c:" PEHKW101[.]EXE$" "%WORK%\run.txt" >nul && goto alias
:add_run
setlocal EnableDelayedExpansion
if defined RUN (set "RUN=!RUN! PEHKW101.EXE") else set "RUN=PEHKW101.EXE"
"%INI%" "%PROFILE%" "%WORK%\win.ini" %OP% windows run "!RUN!"
endlocal & if errorlevel 1 goto done
:alias
rem The byte-identical original COMMAND uses a different basename for PIF CloseOnExit.
copy /b /y "%RUNTIME%COMMAND.COM" "%WORK%\PEHKCMD.COM" >nul || goto done
"%MEDIA%PIF.EXE" create "%WORK%\PEHKCMD.PIF" --title "Host PE launch" --program "%ROOT%\PEHKCMD.COM" --directory "%ROOT%" --arguments "" --config "%PATCH%\CONFIG.NT" --autoexec "%PATCH%\AUTOEXEC.NT" --close-on-exit --min-memory 128 --max-memory 256 || goto done
copy /b /y "%MEDIA%pehkw101.exe" "%ROOT%\pehkw101.exe" >nul || goto done
move /y "%WORK%\PEHKCMD.COM" "%ROOT%\PEHKCMD.COM" >nul || goto done
move /y "%WORK%\PEHKCMD.PIF" "%ROOT%\PEHKCMD.PIF" >nul || goto done
if exist "%ROOT%\PIF\" copy /b /y "%ROOT%\PEHKCMD.PIF" "%ROOT%\PIF\PEHKCMD.PIF" >nul || goto done
if exist "%WORK%\win.ini" move /y "%WORK%\win.ini" "%PROFILE%" >nul || goto done
set "RESULT=0"
:done
for %%F in (entries.txt run.txt win.ini PEHKCMD.COM PEHKCMD.PIF) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
if not "%RESULT%"=="0" echo Could not prepare the PE EXEC startup profile.
exit /b %RESULT%
