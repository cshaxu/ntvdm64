@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT /I src test\integration\private-drives\niddb-drive-context.c src\compat\guest_drives.c src\compat\guest_files.c src\compat\guest_fs.c /Fo:build\private-drives\ /Fe:build\private-drives\niddb-drive-context.exe build\.ninja\msvc-x86-release\worker\obj\bios\virtual.obj
exit /b %errorlevel%
