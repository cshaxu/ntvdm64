@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT test\integration\private-drives\native-launch.c /Fobuild\private-drives\native-launch.obj /Febuild\private-drives\HOST.EXE
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\native-launch.asm -o build\private-drives\DRVNAT.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DOBSERVE_RETURN -f bin test\integration\private-drives\native-launch.asm -o build\private-drives\DRVNOBS.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DHOST_PATH_CONTROL -f bin test\integration\private-drives\native-launch.asm -o build\private-drives\DRVNHST.COM
exit /b %errorlevel%
