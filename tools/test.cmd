@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~1"=="" exit /b 2
if "%~2"=="" exit /b 2
if not "%~4"=="" exit /b 2
set "NTVDM_CMAKE_BIN="
call "%~dp0build\select-cmake.cmd"
if errorlevel 1 exit /b 2
pushd "%~dp0.."
if errorlevel 1 exit /b 2
cmake "-DLEVEL=%~1" "-DRUN=%~2" "-DGATES=%~3" -P tools/build/Test.cmake
set "result=%errorlevel%"
popd
exit /b %result%
