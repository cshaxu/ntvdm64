@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT /I src test\integration\private-drives\application.c src\compat\guest_application.c src\compat\guest_drives.c src\compat\application_search.c /Fo:build\private-drives\ /Fe:build\private-drives\application.exe /link ntdll.lib
exit /b %errorlevel%
