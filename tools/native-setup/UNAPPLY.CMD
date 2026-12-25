@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "input="
set "output="
set /p "input=Source folder: "
set /p "output=New destination folder: "
if not defined input exit /b 64
if not defined output exit /b 64
cmake -Daction=restore "-Dsource=%input%" "-Doutput=%output%" -P "%~dp0media.cmake"
exit /b %errorlevel%
