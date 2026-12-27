@echo off
call tools\build-fixtures.cmd x64 drive-guest
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\drive_paths.asm -o Z:\ntvdm64\private-drives\DRVTEST.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DLFN_PATH_CHECK -f bin test\integration\private-drives\drive_paths.asm -o Z:\ntvdm64\private-drives\DRVLFN.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DLFN_PATH_CHECK -DLFN_FILE_CHECK -f bin test\integration\private-drives\drive_paths.asm -o Z:\ntvdm64\private-drives\DRVLFIO.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DADDED_DRIVE_CHECK -f bin test\integration\private-drives\drive_paths.asm -o Z:\ntvdm64\private-drives\DRVADD.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DSUBST_CHECK -f bin test\integration\private-drives\drive_paths.asm -o Z:\ntvdm64\private-drives\DRVSUB.COM
if errorlevel 1 exit /b %errorlevel%
nasm -DOPEN_CREATE_ONLY -f bin test\integration\private-drives\drive_paths.asm -o Z:\ntvdm64\private-drives\DRVOPEN.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\drive_win31.asm -o Z:\ntvdm64\private-drives\W31MAP.EXE
exit /b %errorlevel%
