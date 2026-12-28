@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
set "fixtures=%NTVDM_TEMP%\private-drives"
node "%~dp0..\..\support\output-path.mjs" output "%fixtures%" || exit /b 2
nasm -f bin test\integration\private-drives\nested-map.asm -o "%fixtures%\NESTCHK.COM"
exit /b %errorlevel%
