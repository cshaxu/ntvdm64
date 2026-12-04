@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /O2 /MT test\integration\private-drives\path-boundary-probe.c /Fo:build\private-drives\path-boundary-probe.obj /Fe:build\private-drives\path-boundary-probe.exe winmm.lib
exit /b %errorlevel%
