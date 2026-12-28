@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0..\..\..\tools\build\select-cmake.cmd" || exit /b 2
call tools\build-addon.cmd w9xfat
exit /b %errorlevel%
