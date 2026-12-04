@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT /I src test\integration\private-drives\device-map-query.c src\compat\guest_device_map.c src\compat\guest_drives.c src\compat\guest_files.c src\compat\guest_fs.c /Fo:build\private-drives\ /Fe:build\private-drives\device-map-query.exe
exit /b %errorlevel%
