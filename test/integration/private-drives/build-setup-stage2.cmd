@echo off
setlocal
if not exist Z:\ntvdm64\private-drives\setup-addon mkdir Z:\ntvdm64\private-drives\setup-addon
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\version-wrapper-control.asm -o Z:\ntvdm64\private-drives\setup-addon\INIT95.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\setup-boot.asm -o Z:\ntvdm64\private-drives\setup-addon\BOOT95.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DNO_INIT test\integration\private-drives\setup-boot.asm -o Z:\ntvdm64\private-drives\setup-addon\AGAIN95.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DSETVER_ONLY test\integration\private-drives\setup-boot.asm -o Z:\ntvdm64\private-drives\setup-addon\SETTEST.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DDIRECT_INIT test\integration\private-drives\setup-boot.asm -o Z:\ntvdm64\private-drives\setup-addon\DIRECT.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -I test/integration/observation/ test\integration\private-drives\setup-desktop.asm -o Z:\ntvdm64\private-drives\setup-addon\DESKTOP.EXE
if errorlevel 1 exit /b %errorlevel%
call tools\build-fixtures.cmd x64 drive-setup-stage2
exit /b %errorlevel%