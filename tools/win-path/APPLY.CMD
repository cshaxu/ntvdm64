@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~4"=="" exit /b 64
set "VERSION=%~1"
if not defined VERSION set /p "VERSION=Windows version [30, 31, 32, 95]: "
if not "%VERSION%"=="30" if not "%VERSION%"=="31" if not "%VERSION%"=="32" if not "%VERSION%"=="95" exit /b 64
set "TARGET=%~2"
if not defined TARGET set /p "TARGET=Target Windows directory: "
if not defined TARGET exit /b 64
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
if not exist "%RELEASE%\addon.tools\WINPATH.EXE" (echo Missing WINPATH.EXE.& exit /b 3)
if "%~3"=="" goto default_codepage
"%RELEASE%\addon.tools\WINPATH.EXE" apply %VERSION% "%TARGET%" --codepage "%~3"
exit /b %errorlevel%
:default_codepage
"%RELEASE%\addon.tools\WINPATH.EXE" apply %VERSION% "%TARGET%"
exit /b %errorlevel%
