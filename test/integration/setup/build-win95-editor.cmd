@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~5"=="" exit /b 2
if "%~2"=="" exit /b 2
for %%I in ("%~dp0..\..\..") do set "ROOT=%%~fI"
set "OUTPUT=%~f1"
if exist "%OUTPUT%" exit /b 2
node "%~dp0..\..\support\output-path.mjs" build "%OUTPUT%" || exit /b 2
call "%~dp0..\..\..\tools\build\select-cmake.cmd"
if errorlevel 1 exit /b %errorlevel%
cmake -DFIXTURE_TARGET=win31-editor "-DEDITOR_OUTPUT=%OUTPUT%" "-DEDITOR_DEST=%~2" "-DEDITOR_FEATURES=%~3" "-DEDITOR_WELCOME_HEX=%~4" -P "%ROOT%\tools\build\BuildFixtureGraph.cmake"
exit /b %errorlevel%
