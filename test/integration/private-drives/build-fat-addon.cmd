@echo off
setlocal
if not exist build\private-drives\setup-addon mkdir build\private-drives\setup-addon
if errorlevel 1 exit /b %errorlevel%
call tools\build-addon.cmd fatcmp95-tests
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTIDOS.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DLAUNCH_WINDOWS test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTIWIN.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -I test/integration/observation/ test\integration\private-drives\multivol-win.asm -o build\private-drives\setup-addon\MULTIPM.EXE
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DEXPECT_NO_DRIVER test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTINOD.COM
if errorlevel 1 exit /b %errorlevel%
exit /b 0
