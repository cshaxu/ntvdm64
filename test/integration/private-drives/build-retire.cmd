@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-retire
if errorlevel 1 exit /b %errorlevel%
nasm -f obj test\integration\ntvdm64-386\retire-vm.asm -o Z:\ntvdm64\private-drives\retire.obj
if errorlevel 1 exit /b %errorlevel%
copy /y test\integration\private-drives\retire-vm.lnk Z:\ntvdm64\private-drives\retire.lnk >nul
if errorlevel 1 exit /b %errorlevel%
pushd Z:\ntvdm64\private-drives
..\.tools\openwatcom\binnt64\wlink.exe @retire.lnk
set "retire_build_result=%errorlevel%"
popd
exit /b %retire_build_result%
