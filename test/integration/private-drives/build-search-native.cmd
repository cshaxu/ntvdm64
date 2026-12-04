@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT test\integration\private-drives\search-native.c /Fo:build\private-drives\search-native.obj /Fe:build\private-drives\search-native.exe
exit /b %errorlevel%
