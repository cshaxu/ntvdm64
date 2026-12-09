@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT test\integration\observation\ccpu_worker_snapshot.c /Fobuild\private-drives\ccpu-snapshot.obj /Febuild\private-drives\ccpu-snapshot.exe
exit /b %errorlevel%
