@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "NTVDM_ENTRY_CLOCK=%time%"
if defined NTVDM_TRACE_ENTRY echo entry-start %NTVDM_ENTRY_CLOCK%
call "%~dp0build\select-cmake.cmd" binaries
if errorlevel 1 exit /b 2
if defined NTVDM_TRACE_ENTRY echo entry-cmake %time%
set "NTVDM_LAYER_ARG="
set "NTVDM_SKIP_ADDONS="
set "first=%~1"
if "%first:~0,5%"=="only-" (
  set "NTVDM_LAYER_ARG=%~1"
  shift /1
) else if "%first:~0,5%"=="from-" (
  set "NTVDM_LAYER_ARG=%~1"
  shift /1
)
set "first="
if "%~1"=="" goto usage
if not "%~4"=="" goto usage
pushd "%~dp0.."
if errorlevel 1 exit /b 2
cmake "-DENTRY_CLOCK=%NTVDM_ENTRY_CLOCK%" "-DTEST_SCOPE=%NTVDM_LAYER_ARG%" "-DLEVEL=%~1" "-DRUN=%~2" "-DGATES=%~3" -P tools/build/Test.cmake
set "result=%errorlevel%"
popd
exit /b %result%
:usage
echo Usage: tools\test.cmd only-LAYER L0 1>&2
echo Usage: tools\test.cmd [from-LAYER] small^|medium^|large^|L0..L5 [RUN] 1>&2
echo        tools\test.cmd [from-LAYER] "L0,L1" [RUN] 1>&2
echo        tools\test.cmd [from-LAYER] targeted RUN "gate,gate" 1>&2
exit /b 2
