@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
rem Intercept only these external boundaries in the selector test translation unit.
cl /nologo /W4 /WX /O2 /MT /I src /c /Dcompat_guest_drives_clone_context=fixture_clone /DNIDDB_Allocate_Instance_Data=fixture_register src\ntvdm-exe\softpc\guest_fs_instances.c /Fobuild\private-drives\selector-test.obj
if errorlevel 1 exit /b %errorlevel%
cl /nologo /W4 /WX /O2 /MT /I src test\integration\private-drives\niddb-selector.c src\compat\guest_drives.c src\compat\guest_files.c src\compat\guest_fs.c /Fo:build\private-drives\ /Fe:build\private-drives\niddb-selector.exe build\private-drives\selector-test.obj build\.ninja\msvc-x86-release\worker\obj\bios\virtual.obj
exit /b %errorlevel%
