@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 64
call "%~dp0APPLY.CMD" :restore
exit /b %errorlevel%
