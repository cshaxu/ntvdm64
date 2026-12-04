@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~3"=="" exit /b 64
set "TARGET=%~1"
if not defined TARGET set /p "TARGET=Target Windows 95 directory: "
if not defined TARGET exit /b 64
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
if not exist "%RELEASE%\WINPATH.EXE" (echo Missing WINPATH.EXE.& exit /b 3)
if "%~2"=="" goto default_codepage
"%RELEASE%\WINPATH.EXE" apply 95 "%TARGET%" --codepage "%~2"
exit /b %errorlevel%
:default_codepage
"%RELEASE%\WINPATH.EXE" apply 95 "%TARGET%"
exit /b %errorlevel%
