@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-native-launch
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\native-launch.asm -o build\private-drives\DRVNAT.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DOBSERVE_RETURN -f bin test\integration\private-drives\native-launch.asm -o build\private-drives\DRVNOBS.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DHOST_PATH_CONTROL -f bin test\integration\private-drives\native-launch.asm -o build\private-drives\DRVNHST.COM
exit /b %errorlevel%
