@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT test\integration\private-drives\retire-hold.c /Fobuild\private-drives\retire-hold.obj /Febuild\private-drives\HOLD.EXE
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
