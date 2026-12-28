@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
set "fixtures=%NTVDM_TEMP%\private-drives"
node "%~dp0..\..\support\output-path.mjs" output "%fixtures%" || exit /b 2
call tools\build-fixtures.cmd x86 drive-native-launch
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\native-launch.asm -o "%fixtures%\DRVNAT.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DOBSERVE_RETURN -f bin test\integration\private-drives\native-launch.asm -o "%fixtures%\DRVNOBS.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DHOST_PATH_CONTROL -f bin test\integration\private-drives\native-launch.asm -o "%fixtures%\DRVNHST.COM"
exit /b %errorlevel%
