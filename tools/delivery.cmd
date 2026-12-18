@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~2"=="" goto usage
if not "%~5"=="" goto usage
set "NTVDM_CMAKE_BIN="
call "%~dp0build\select-cmake.cmd"
if errorlevel 1 exit /b 2
pushd "%~dp0.."
if errorlevel 1 exit /b 2
cmake "-DACTION=%~1" "-DRUN=%~2" "-DREVIEW=%~3" "-DLEVEL=%~4" -P tools/build/Delivery.cmake
set "result=%errorlevel%"
popd
exit /b %result%
:usage
echo Usage: tools\delivery.cmd build^|publish^|test^|full^|inspect^|clean RUN [review-file-or-inventory-hash] [large^|small^|gate-list] 1>&2
exit /b 2
