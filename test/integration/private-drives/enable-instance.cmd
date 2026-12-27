@echo off
node "%~dp0..\..\support\output-path.mjs" output "%~f1" || exit /b 2
if not exist "%~1\.private-drives-test-owner" exit /b 2
copy /b /y assets\release\INSIGNIA.386 "%~1\PATCH\INSIGNIA.386" >nul
if errorlevel 1 exit /b 1
rem Fix the intended VM-only profile regardless of the source install's last selection.
call tools\common\drvcfg.cmd "%~1\SYSTEM.INI" "%~1\SYSTEM.INSTANCE" build\.ninja\addon\ini\ini.exe install "%~1" "on=INSIGNIA.386;off=MLTITASK.386"
if errorlevel 1 exit /b 1
copy /b /y "%~1\SYSTEM.INSTANCE" "%~1\SYSTEM.INI" >nul
exit /b %errorlevel%
