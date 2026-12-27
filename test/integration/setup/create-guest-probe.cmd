@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~2"=="" exit /b 2
if not "%~4"=="" exit /b 2
if not "%~3"=="" exit /b 2
for %%I in ("%~dp0..\..\..") do set "repo=%%~fI"
set "target=%~f1"
set "owner=%~f2"
node "%~dp0..\..\support\output-path.mjs" create "%target%" "%owner%" || exit /b 2
set "invalid="
for /f "delims=abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-." %%I in ("%~nx1") do set "invalid=1"
if defined invalid exit /b 2
if exist "%target%" exit /b 2
if not exist "%owner%\" exit /b 2
:create
mkdir "%target%" || exit /b 1
<nul set /p "=%owner%">"%target%\.ntvdm64-guest-owner"
if not exist "%target%\.ntvdm64-guest-owner" exit /b 1
exit /b 0
