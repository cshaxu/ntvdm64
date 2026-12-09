@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~5"=="" exit /b 64
if not "%~6"=="" exit /b 64
set "MEDIA=%~f1"
set "WORK=%~f2"
set "CAB=%~f3"
set "MOUSE=%~f4"
set "INI=%~f5"
if exist "%WORK%" exit /b 3
mkdir "%WORK%" || exit /b 3
"%CAB%" extract "%MEDIA%\PRECOPY1.CAB" "%WORK%\catalog" || goto fail
"%CAB%" replace "%MEDIA%\MINI.CAB" "%WORK%\mini" --replace mouse.drv "%MOUSE%" || goto fail
"%CAB%" replace "%MEDIA%\BASE5.CAB" "%WORK%\main" --replace mouse.drv "%MOUSE%" || goto fail
rem Match this release's catalog and retain the existing cabinet assignment.
set "ROW="
for /f "delims=" %%D in ('call "%INI%" get "%WORK%\catalog\files\LAYOUT2.INF" SourceDisksFiles mouse.drv') do set "ROW=%%D"
if not "%ROW%"=="6,,7712" (echo Unexpected Windows 98 mouse catalog entry: %ROW%& goto fail)
for %%F in ("%MOUSE%") do "%INI%" "%WORK%\catalog\files\LAYOUT2.INF" "%WORK%\layout2.inf" set SourceDisksFiles mouse.drv "6,,%%~zF" || goto fail
"%CAB%" replace "%MEDIA%\PRECOPY1.CAB" "%WORK%\precopy" --replace layout2.inf "%WORK%\layout2.inf" || goto fail
exit /b 0
:fail
echo Cabinet preparation failed. Original cabinets are unchanged.
exit /b 4
