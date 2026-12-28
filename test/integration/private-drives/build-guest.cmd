@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
set "fixtures=%NTVDM_TEMP%\private-drives"
node "%~dp0..\..\support\output-path.mjs" output "%fixtures%" || exit /b 2
call tools\build-fixtures.cmd x64 drive-guest
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\drive_paths.asm -o "%fixtures%\DRVTEST.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DLFN_PATH_CHECK -f bin test\integration\private-drives\drive_paths.asm -o "%fixtures%\DRVLFN.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DLFN_PATH_CHECK -DLFN_FILE_CHECK -f bin test\integration\private-drives\drive_paths.asm -o "%fixtures%\DRVLFIO.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DADDED_DRIVE_CHECK -f bin test\integration\private-drives\drive_paths.asm -o "%fixtures%\DRVADD.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DSUBST_CHECK -f bin test\integration\private-drives\drive_paths.asm -o "%fixtures%\DRVSUB.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -DOPEN_CREATE_ONLY -f bin test\integration\private-drives\drive_paths.asm -o "%fixtures%\DRVOPEN.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\drive_win31.asm -o "%fixtures%\W31MAP.EXE"
exit /b %errorlevel%
