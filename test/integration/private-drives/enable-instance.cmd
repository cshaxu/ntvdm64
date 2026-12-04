@echo off
if not exist "%~1\.private-drives-test-owner" exit /b 2
copy /b /y assets\release\INSIGNIA.386 "%~1\PATCH\INSIGNIA.386" >nul
if errorlevel 1 exit /b 1
build\.ninja\addon\ini\ini.exe "%~1\SYSTEM.INI" "%~1\SYSTEM.INSTANCE" append 386Enh device "%~1\PATCH\INSIGNIA.386"
if errorlevel 1 exit /b 1
copy /b /y "%~1\SYSTEM.INSTANCE" "%~1\SYSTEM.INI" >nul
exit /b %errorlevel%
