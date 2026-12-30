@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0build\select-cmake.cmd" binaries
if errorlevel 1 exit /b 2
set "scope="
set "first=%~1"
if "%first:~0,5%"=="from-" (
  set "scope=%~1"
  shift /1
)
pushd "%~dp0.."
cmake "-DREQUEST=%scope%" "-DLEVEL=%~1" -P tools/build/TestInputs.cmake
set "rc=%errorlevel%"
popd
exit /b %rc%
