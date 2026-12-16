@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-retire
if errorlevel 1 exit /b %errorlevel%
nasm -f obj test\integration\ntvdm64-386\retire-vm.asm -o build\private-drives\retire.obj
if errorlevel 1 exit /b %errorlevel%
copy /y test\integration\private-drives\retire-vm.lnk build\private-drives\retire.lnk >nul
if errorlevel 1 exit /b %errorlevel%
pushd build\private-drives
..\.tools\openwatcom\binnt64\wlink.exe @retire.lnk
set "retire_build_result=%errorlevel%"
popd
exit /b %retire_build_result%
