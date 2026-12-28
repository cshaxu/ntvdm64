@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0build\select-layer.cmd" "%~1"
if errorlevel 1 exit /b 2
if "%~1"=="%NTVDM_LAYER_ARG%" if defined NTVDM_LAYER_ARG shift /1
if "%~2"=="" goto usage
if not "%~4"=="" goto usage
pushd "%~dp0.."
if errorlevel 1 exit /b 2
cmake "-DLEVEL=%~1" "-DRUN=%~2" "-DGATES=%~3" -P tools/build/Test.cmake
set "result=%errorlevel%"
popd
exit /b %result%
:usage
echo Usage: tools\test.cmd [from-LAYER] small^|medium^|large^|L0..L5 RUN 1>&2
echo        tools\test.cmd [from-LAYER] "L0,L1" RUN 1>&2
echo        tools\test.cmd [from-LAYER] targeted RUN "gate,gate" 1>&2
exit /b 2
