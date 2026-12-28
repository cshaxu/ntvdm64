@echo off
rem Keep selection local to the calling build or test process.
if defined NTVDM_CMAKE_BIN if exist "%NTVDM_CMAKE_BIN%\cmake.exe" (
  for %%C in (cmake.exe) do if /i "%%~$PATH:C"=="%NTVDM_CMAKE_BIN%\cmake.exe" goto ready
)
set "NTVDM_CMAKE_BIN="
for %%C in (cmake.exe) do if not "%%~$PATH:C"=="" call :check "%%~$PATH:C"
if not defined NTVDM_CMAKE_BIN for /f "delims=" %%C in ('where.exe $PATH:cmake.exe 2^>nul') do if not defined NTVDM_CMAKE_BIN call :check "%%C"
if not defined NTVDM_CMAKE_BIN (
  echo CMake 4.4.1 and matching CTest are required on PATH. 1>&2
  exit /b 2
)
set "PATH=%NTVDM_CMAKE_BIN%;%PATH%"
:ready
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
if "%~1"=="print" echo(%NTVDM_CMAKE_BIN%
exit /b 0
:check
if not exist "%~dp1ctest.exe" exit /b 1
rem Capture both version banners in one command interpreter.
set "candidate="
for /f "tokens=1-3" %%A in ('""%~1" --version && "%~dp1ctest.exe" --version"') do (
  if "%%A %%B %%C"=="cmake version 4.4.1" set "candidate=1"
  if "%%A %%B %%C"=="ctest version 4.4.1" if defined candidate set "candidate=pair"
)
if not "%candidate%"=="pair" exit /b 1
set "candidate="
for %%B in ("%~dp1.") do set "NTVDM_CMAKE_BIN=%%~fB"
exit /b 0
