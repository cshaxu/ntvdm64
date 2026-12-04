@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT test\integration\ntvdm64-386\ordered-command.c /Fobuild\private-drives\ordered-command.obj /Febuild\private-drives\ORDER.EXE
exit /b %errorlevel%
