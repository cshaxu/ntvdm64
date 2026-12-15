@echo off
rem INPUT OUTPUT INI.EXE install|select|remove ROOT on=NAME;off=NAME
rem Package policy only. All INI parsing and byte edits belong to INI.EXE.
setlocal EnableExtensions DisableDelayedExpansion
if not "%~7"=="" exit /b 2
set "SOURCE=%~f1"
set "OUTPUT=%~f2"
set "EDITOR=%~f3"
set "ACTION=%~4"
set "GUEST=%~5"
set "SETTINGS=%~6"
if not defined SETTINGS exit /b 2
if not "%ACTION%"=="install" if not "%ACTION%"=="select" if not "%ACTION%"=="remove" exit /b 2
if exist "%OUTPUT%" exit /b 2
set "WORK=%OUTPUT%.work"
mkdir "%WORK%" 2>nul || exit /b 2
set "CURRENT=%SOURCE%"
set "RESULT=1"
set /a STEP=0 >nul
rem Reverse installation traversal preserves the caller's requested top-of-section order.
set "REVERSED="
set ITEMS="%SETTINGS:;=" "%"
for %%D in (%ITEMS%) do call :remember "%%~D"
if not "%ACTION%"=="install" set "REVERSED=%ITEMS%"
for %%D in (%REVERSED%) do (
  for /f "tokens=1,2 delims==" %%A in ("%%~D") do call :driver "%%A" "%%B"
  if errorlevel 1 goto cleanup
)
set "OUTPUT_ATTEMPTED=1"
copy /b "%CURRENT%" "%OUTPUT%" >nul || goto cleanup
set "RESULT=0"
:cleanup
if not "%RESULT%"=="0" if defined OUTPUT_ATTEMPTED if exist "%OUTPUT%" del /q "%OUTPUT%"
rem Only names created by this invocation are removed; never recurse into input paths.
for %%F in ("%WORK%\*.ini" "%WORK%\listing" "%WORK%\matches") do if exist "%%~F" del /q "%%~F"
rmdir "%WORK%" 2>nul
exit /b %RESULT%

:remember
set REVERSED="%~1" %REVERSED%
exit /b 0

:driver
set "STATE=%~1"
set "LEAF=%~2"
if not "%STATE%"=="on" if not "%STATE%"=="off" exit /b 2
if not defined LEAF exit /b 2
set "VALUE=%GUEST%\PATCH\%LEAF%"
"%EDITOR%" list "%CURRENT%" >"%WORK%\listing" || exit /b 1
>"%WORK%\matches" type nul
rem Disable expansion while capturing arbitrary original values. Enable it only
rem after capture, so !, percent signs and shell metacharacters stay data.
for /f "usebackq tokens=1,2,3,4,* delims=	" %%A in ("%WORK%\listing") do (
  set "SECTION=%%C"
  set "KEY=%%D"
  set "OLD_VALUE=%%E"
  setlocal EnableDelayedExpansion
  if /i "!SECTION!"=="386Enh" if /i "!KEY!"=="device" (
    set "OLD_VALUE=!OLD_VALUE:"=!"
    set "OLD_VALUE=!OLD_VALUE:/=\!"
    for %%N in ("!OLD_VALUE!") do (
      if /i "%%~nxN"=="!LEAF!" >>"!WORK!\matches" echo %%A
      if /i "!ACTION!"=="install" (
        if /i "!LEAF!"=="W9XCORE.386" for %%L in (RMMCMP95.386 IOSCMP95.386 PDBCMP95.386) do if /i "%%~nxN"=="%%L" >>"!WORK!\matches" echo %%A
        if /i "!LEAF!"=="W9XLFN.386" if /i "%%~nxN"=="LFNCMP95.386" >>"!WORK!\matches" echo %%A
        if /i "!LEAF!"=="W9XTIMER.386" if /i "%%~nxN"=="TMRCMP98.386" >>"!WORK!\matches" echo %%A
      )
      if /i "!LEAF!"=="MLTITASK.386" if /i "%%~nxN"=="NTVDM64.386" >>"!WORK!\matches" echo %%A
      if /i "!LEAF!"=="MLTITASK.386" if /i "%%~nxN"=="MULTITSK.386" >>"!WORK!\matches" echo %%A
    )
  )
  endlocal
)
set /a MATCHES=0,REMOVED=0 >nul
for /f "usebackq delims=" %%A in ("%WORK%\matches") do set /a MATCHES+=1 >nul
if "%ACTION%"=="select" if not "%MATCHES%"=="1" exit /b 2
for /f "usebackq delims=" %%A in ("%WORK%\matches") do (
  call :matched %%A
  if errorlevel 1 exit /b 1
)
if not "%ACTION%"=="install" exit /b 0
call :append || exit /b 1
if "%STATE%"=="off" call :toggle comment 1
exit /b %errorlevel%

:matched
set /a OCCURRENCE=%~1-REMOVED >nul
if "%ACTION%"=="select" goto select
set /a STEP+=1 >nul
"%EDITOR%" "%CURRENT%" "%WORK%\%STEP%.ini" delete 386Enh device --occurrence %OCCURRENCE% || exit /b 1
set "CURRENT=%WORK%\%STEP%.ini"
set /a REMOVED+=1 >nul
exit /b 0
:select
set /a STEP+=1 >nul
"%EDITOR%" "%CURRENT%" "%WORK%\%STEP%.ini" set 386Enh device "%VALUE%" --occurrence %OCCURRENCE% || exit /b 1
set "CURRENT=%WORK%\%STEP%.ini"
if "%STATE%"=="on" call :toggle uncomment %OCCURRENCE%
if "%STATE%"=="off" call :toggle comment %OCCURRENCE%
exit /b %errorlevel%
:append
set /a STEP+=1 >nul
"%EDITOR%" "%CURRENT%" "%WORK%\%STEP%.ini" append 386Enh device "%VALUE%" || exit /b 1
set "CURRENT=%WORK%\%STEP%.ini"
exit /b 0
:toggle
set /a STEP+=1 >nul
"%EDITOR%" "%CURRENT%" "%WORK%\%STEP%.ini" %~1 386Enh device --occurrence %~2 || exit /b 1
set "CURRENT=%WORK%\%STEP%.ini"
exit /b 0
