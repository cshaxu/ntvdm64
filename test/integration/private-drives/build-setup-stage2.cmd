@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
set "fixtures=%NTVDM_TEMP%\private-drives"
node "%~dp0..\..\support\output-path.mjs" output "%fixtures%\setup-addon" || exit /b 2
if not exist "%fixtures%\setup-addon" mkdir "%fixtures%\setup-addon"
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -I test/integration/observation/ test\integration\private-drives\setup-desktop.asm -o "%fixtures%\setup-addon\DESKTOP.EXE"
if errorlevel 1 exit /b %errorlevel%
call tools\build-fixtures.cmd x64 drive-setup-stage2
exit /b %errorlevel%
