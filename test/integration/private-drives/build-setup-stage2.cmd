@echo off
setlocal
if not exist build\private-drives\setup-addon mkdir build\private-drives\setup-addon
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\version-wrapper-control.asm -o build\private-drives\setup-addon\INIT95.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\setup-boot.asm -o build\private-drives\setup-addon\BOOT95.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DNO_INIT test\integration\private-drives\setup-boot.asm -o build\private-drives\setup-addon\AGAIN95.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DSETVER_ONLY test\integration\private-drives\setup-boot.asm -o build\private-drives\setup-addon\SETTEST.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DDIRECT_INIT test\integration\private-drives\setup-boot.asm -o build\private-drives\setup-addon\DIRECT.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -I test/integration/observation/ test\integration\private-drives\setup-desktop.asm -o build\private-drives\setup-addon\DESKTOP.EXE
if errorlevel 1 exit /b %errorlevel%
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /TC /MT /W4 /WX /wd4201 /std:c11 /D_CRT_SECURE_NO_WARNINGS /I src /I src/ntcon-exe /I src/lib-nxvm test/integration/observation/setup_window_control.c /Fobuild/private-drives/setup-addon/setup-window-control.obj /Febuild/private-drives/setup-addon/setup-window-control.exe /link user32.lib dbghelp.lib
exit /b %errorlevel%