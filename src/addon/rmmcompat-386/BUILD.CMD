@echo off
setlocal
call "%~dp0..\..\..\tools\build-addon.cmd" rmmcompat
if errorlevel 1 exit /b %errorlevel%
if not "%~1"=="" copy /y "%~dp0..\..\..\build\.ninja\addon\rmmcompat\RMMCOMP.386" "%~1" >nul
exit /b %errorlevel%
