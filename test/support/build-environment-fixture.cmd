@echo off
if "%~1" neq "-arch" exit /b 2
if "%NTVDM_TEST_SETUP_TAG%"=="fail" exit /b 3
set "VSCMD_ARG_TGT_ARCH=%~2"
set "VSCMD_ARG_HOST_ARCH=x64"
set "NTVDM_TEST_COMPILER=%NTVDM_TEST_SETUP_TAG%-%~2"
exit /b 0
