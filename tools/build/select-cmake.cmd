@echo off
for %%C in (cmake.exe) do set "NTVDM_CMAKE_BIN=%%~dp$PATH:C"
if defined NTVDM_CMAKE_BIN for %%C in ("%NTVDM_CMAKE_BIN%.") do set "NTVDM_CMAKE_BIN=%%~fC"
if "%~1"=="binaries" exit /b 0
if defined NTVDM_TRACE_ENTRY if "%~1"=="" if not defined NTVDM_TEMP_SCOPE echo entry-cmake %time%
set "_temp_scope="
for /f "tokens=2,*" %%S in ('cmake -P "%~dp0OutputPath.cmake"') do (
  set "_temp_scope=%%S"
  set "NTVDM_TEMP=%%~fT"
)
if not defined _temp_scope exit /b 2
set "NTVDM_TEMP_SCOPE=%_temp_scope%"
set "TMP=%NTVDM_TEMP%\current"
set "TEMP=%TMP%"
set "TMPDIR=%TMP%"
set "_temp_scope="
exit /b 0
