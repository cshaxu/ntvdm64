@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Internal media preparation: all outputs belong to a new staging directory.
if "%~4"=="" goto usage
if "%~5"=="" goto usage
if "%~6"=="" goto usage
if not "%~7"=="" goto usage
for %%I in ("%~1") do set "MEDIA=%%~fI"
for %%I in ("%~2") do set "WORK=%%~fI"
for %%I in ("%~3") do set "CAB=%%~fI"
for %%I in ("%~4") do set "MOUSE=%%~fI"
for %%I in ("%~5") do set "INI=%%~fI"
for %%I in ("%~6") do set "COMMAND=%%~fI"
for %%F in (MINI.CAB PRECOPY1.CAB PRECOPY2.CAB WIN95_03.CAB) do if not exist "%MEDIA%\%%F" (echo Missing media file: %%F& exit /b 2)
for %%F in ("%CAB%" "%MOUSE%" "%INI%" "%COMMAND%") do if not exist "%%~F" (echo Missing input: %%~F& exit /b 2)
if exist "%WORK%" (echo Staging destination must not exist.& exit /b 3)
mkdir "%WORK%" || exit /b 3
rem Read the entire original chain; a later cabinet may start with a continuation.
"%CAB%" extract "%MEDIA%\PRECOPY1.CAB" "%WORK%\catalog" || goto fail
if not exist "%WORK%\catalog\files\LAYOUT.INF" goto fail
"%CAB%" replace "%MEDIA%\MINI.CAB" "%WORK%\mini" --replace mouse.drv "%MOUSE%" || goto fail
"%CAB%" replace "%MEDIA%\WIN95_03.CAB" "%WORK%\main" --replace mouse.drv "%MOUSE%" || goto fail
copy /b "%WORK%\catalog\files\LAYOUT.INF" "%WORK%\main\layout.inf" >nul || goto fail
for /f "usebackq tokens=1-7 delims=	" %%A in ("%WORK%\main\members.tsv") do call :layout "%%B" "%%C" "%%E" "%%F" "%%G" || goto fail
rem COMMAND is in the first PRECOPY cabinet of this qualified media.
for %%F in ("%COMMAND%") do call :layout "command.com" "%%~zF" "0" "0" "1" || goto fail
"%CAB%" replace "%MEDIA%\PRECOPY1.CAB" "%WORK%\precopy" --replace layout.inf "%WORK%\main\layout.inf" --replace command.com "%COMMAND%" || goto fail
echo Prepared CAB sets in %WORK%
exit /b 0
:fail
echo Preparation failed. Original media is unchanged; staging is retained for inspection.
exit /b 4
:usage
echo Usage: PREPARE-CABS media-directory new-staging-directory cab.exe mouse.drv ini.exe command.com
exit /b 64

:layout
rem Win95 SourceDisksFiles uses one-based cabinet indices. CAB knows none of this.
if "%~3"=="%~4" if "%~5"=="0" exit /b 0
set /a NEW=%~3+1, OLD=%~4+1
"%INI%" get "%WORK%\main\layout.inf" SourceDisksFiles "%~1" >"%WORK%\value.txt" || exit /b 1
set "VALUE="
set /p "VALUE="<"%WORK%\value.txt"
if not defined VALUE exit /b 1
for /f "tokens=1 delims=," %%D in ("%VALUE%") do if not "%%D"=="%OLD%" exit /b 1
set "TAIL=%VALUE:*,=%"
if "%TAIL%"=="%VALUE%" exit /b 1
if "%~5"=="0" goto write_layout
rem Qualified replacement entries have no subdirectory; clear the old checksum.
if /i not "%~1"=="mouse.drv" if /i not "%~1"=="command.com" exit /b 1
if not "%TAIL:~0,1%"=="," exit /b 1
set "SIZECHECK=%TAIL:~1%"
set "CHECK=%SIZECHECK:*,=%"
if "%CHECK%"=="%SIZECHECK%" exit /b 1
set "SUFFIX=%CHECK:*,=%"
if "%SUFFIX%"=="%CHECK%" (set "SUFFIX=") else set "SUFFIX=,%SUFFIX%"
set "TAIL=,%~2,%SUFFIX%"
:write_layout
"%INI%" "%WORK%\main\layout.inf" "%WORK%\main\layout.next" set SourceDisksFiles "%~1" "%NEW%,%TAIL%" || exit /b 1
move /y "%WORK%\main\layout.next" "%WORK%\main\layout.inf" >nul
exit /b %errorlevel%
