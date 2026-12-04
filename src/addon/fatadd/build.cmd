@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 64
call "%~dp0..\..\..\tools\build-addon.cmd" fatadd
exit /b %errorlevel%
