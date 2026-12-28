@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
set "fixtures=%NTVDM_TEMP%\private-drives\setup-addon"
if not "%~1"=="" set "fixtures=%~1\setup-addon"
node test\support\output-path.mjs output "%fixtures%"
if errorlevel 1 exit /b 1
if not "%~1"=="" if exist "%fixtures%" exit /b 2
if not exist "%fixtures%" mkdir "%fixtures%"
if errorlevel 1 exit /b %errorlevel%
call tools\build-addon.cmd w9xfat
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\multivol-dos.asm -o "%fixtures%\MULTIDOS.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DLAUNCH_WINDOWS test\integration\private-drives\multivol-dos.asm -o "%fixtures%\MULTIWIN.COM"
if errorlevel 1 exit /b %errorlevel%
rem run-win95 assembles MULTIPM in its own output with the installed guest's startup contract.
nasm -f bin -DEXPECT_NO_DRIVER test\integration\private-drives\multivol-dos.asm -o "%fixtures%\MULTINOD.COM"
if errorlevel 1 exit /b %errorlevel%
exit /b 0
