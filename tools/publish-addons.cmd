@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0build\select-cmake.cmd"
if errorlevel 1 exit /b 2
for %%I in ("%~dp0..") do set "repo=%%~fI"
call "%repo%\tools\build\addon\check-destination.cmd" "%~1"
if errorlevel 1 exit /b %errorlevel%
call "%repo%\tools\build\bootstrap.cmd"
if errorlevel 1 exit /b %errorlevel%
call "%repo%\tools\build-addon.cmd" all
if errorlevel 1 exit /b %errorlevel%
call "%repo%\build\.ninja\addon\publish-addons.cmd" %*
exit /b %errorlevel%
