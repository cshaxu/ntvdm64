@echo off
rem Intentionally inherit into the caller's SETLOCAL. Only reuse a setup
rem made by this invocation for the same VS script, host and target.
rem Node fixtures have already applied this checkout's temp policy.
if not "%~3"=="prepared" (
    call "%~dp0select-cmake.cmd"
    if errorlevel 1 exit /b 2
)
if /i "%NTVDM_ACTIVE_VS%"=="%~f2" if /i "%VSCMD_ARG_HOST_ARCH%"=="x64" if /i "%VSCMD_ARG_TGT_ARCH%"=="%~1" if defined VCToolsInstallDir if defined INCLUDE if defined LIB if defined NTVDM_CMAKE_BIN exit /b 0
call "%~f2" -arch=%~1 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
set "NTVDM_ACTIVE_VS=%~f2"
rem The prepared caller owns tool selection and scratch.
if "%~3"=="prepared" if /i "%TMP%"=="%NTVDM_TEMP%\current" if /i "%TEMP%"=="%TMP%" if /i "%TMPDIR%"=="%TMP%" exit /b 0
call "%~dp0select-cmake.cmd"
exit /b %errorlevel%
