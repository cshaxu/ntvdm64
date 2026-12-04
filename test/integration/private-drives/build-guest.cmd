@echo off
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /MT /W4 /WX test\integration\private-drives\worker_exit.c /Fobuild\private-drives\worker-exit.obj /Febuild\private-drives\worker-exit.exe
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\drive_paths.asm -o build\private-drives\DRVTEST.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DLFN_PATH_CHECK -f bin test\integration\private-drives\drive_paths.asm -o build\private-drives\DRVLFN.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DLFN_PATH_CHECK -DLFN_FILE_CHECK -f bin test\integration\private-drives\drive_paths.asm -o build\private-drives\DRVLFIO.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DADDED_DRIVE_CHECK -f bin test\integration\private-drives\drive_paths.asm -o build\private-drives\DRVADD.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DSUBST_CHECK -f bin test\integration\private-drives\drive_paths.asm -o build\private-drives\DRVSUB.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DOPEN_CREATE_ONLY -f bin test\integration\private-drives\drive_paths.asm -o build\private-drives\DRVOPEN.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\drive_win31.asm -o build\private-drives\W31MAP.EXE
exit /b %errorlevel%
