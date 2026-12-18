@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0build\select-layer.cmd" "%~1"
if errorlevel 1 exit /b 2
if "%~1"=="%NTVDM_LAYER_ARG%" if defined NTVDM_LAYER_ARG shift /1
if "%~1"=="" exit /b 2
if "%~2"=="" exit /b 2
if not "%~4"=="" exit /b 2
pushd "%~dp0.."
if errorlevel 1 exit /b 2
cmake "-DLEVEL=%~1" "-DRUN=%~2" "-DGATES=%~3" -P tools/build/Test.cmake
set "result=%errorlevel%"
popd
exit /b %result%
