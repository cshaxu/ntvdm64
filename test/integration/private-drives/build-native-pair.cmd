@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT test\integration\private-drives\native-pair.c /Fobuild\private-drives\native-pair.obj /Febuild\private-drives\HOSTPAIR.EXE
exit /b %errorlevel%
