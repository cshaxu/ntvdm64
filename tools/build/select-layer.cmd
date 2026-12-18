@echo off
rem Called inside the public entry's setlocal. Never inherit a stale selection.
set "NTVDM_LAYER_SCOPE="
set "NTVDM_LAYER_ARG="
set "NTVDM_SKIP_ADDONS="
set "NTVDM_LAYER_OWNERS="
call "%~dp0select-cmake.cmd"
if errorlevel 1 exit /b 2
for /f "tokens=1,2" %%L in ('cmake "-DREQUEST=%~1" -P "%~dp0LayerScope.cmake"') do (
  set "NTVDM_LAYER_SCOPE=%%L"
  set "NTVDM_LAYER_OWNERS=%%M"
)
if not defined NTVDM_LAYER_SCOPE exit /b 2
if not "%NTVDM_LAYER_SCOPE%"=="all" set "NTVDM_LAYER_ARG=from-%NTVDM_LAYER_SCOPE%"
for %%L in (D E F) do if "%NTVDM_LAYER_SCOPE%"=="%%L" set "NTVDM_SKIP_ADDONS=1"
echo Layer scope: %NTVDM_LAYER_SCOPE%
exit /b 0
