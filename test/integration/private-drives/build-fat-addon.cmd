@echo off
setlocal
if not exist build\private-drives\setup-addon mkdir build\private-drives\setup-addon
if errorlevel 1 exit /b %errorlevel%
call tools\build-addon.cmd w9xfat-tests
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTIDOS.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DLAUNCH_WINDOWS test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTIWIN.COM
if errorlevel 1 exit /b %errorlevel%
rem run-win95 assembles MULTIPM in its own output with the installed guest's startup contract.
nasm -f bin -DEXPECT_NO_DRIVER test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTINOD.COM
if errorlevel 1 exit /b %errorlevel%
exit /b 0
