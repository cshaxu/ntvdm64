@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
set "fixtures=%NTVDM_TEMP%\private-drives"
node "%~dp0..\..\support\output-path.mjs" output "%fixtures%" || exit /b 2
copy /b /y assets\test\host\HOLD.EXE "%fixtures%\HOLD.EXE" >nul
if errorlevel 1 exit /b %errorlevel%
nasm -f obj test\integration\ntvdm64-386\retire-vm.asm -o "%fixtures%\retire.obj"
if errorlevel 1 exit /b %errorlevel%
copy /y test\integration\private-drives\retire-vm.lnk "%fixtures%\retire.lnk" >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%fixtures%" || exit /b 2
..\.tools\openwatcom\binnt64\wlink.exe @retire.lnk
set "retire_build_result=%errorlevel%"
popd
exit /b %retire_build_result%
