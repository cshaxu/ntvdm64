@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0build\select-layer.cmd" "%~1"
if errorlevel 1 exit /b 2
if "%~1"=="%NTVDM_LAYER_ARG%" if defined NTVDM_LAYER_ARG shift /1
if "%~2"=="" goto usage
if not "%~5"=="" goto usage
pushd "%~dp0.."
if errorlevel 1 exit /b 2
cmake "-DACTION=%~1" "-DRUN=%~2" "-DREVIEW=%~3" "-DLEVEL=%~4" -P tools/build/Delivery.cmake
set "result=%errorlevel%"
popd
exit /b %result%
:usage
echo Usage: tools\delivery.cmd [from-LAYER] build^|publish^|test^|full^|inspect^|clean RUN [review-file-or-inventory-hash] [small^|medium^|large] 1>&2
echo        tools\delivery.cmd [from-LAYER] restore-runtime^|retry^|rollback RUN [rollback-report-sha256] 1>&2
exit /b 2
