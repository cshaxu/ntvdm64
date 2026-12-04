@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT /I src test\integration\private-drives\guest-paths.c src\compat\guest_drives.c src\compat\guest_files.c src\compat\guest_oem.c src\compat\guest_fs.c src\compat\guest_nt_path.c src\compat\base_classifier_path.c ntdll.lib /Fo:build\private-drives\ /Fe:build\private-drives\guest-paths.exe
exit /b %errorlevel%
