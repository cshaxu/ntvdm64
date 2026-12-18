@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%NTVDM_TEST_INPUTS_READY%"=="1" goto prepared
call "%~dp0..\..\..\tools\build\bootstrap.cmd" >nul
if errorlevel 1 exit /b %errorlevel%
:prepared
call "%~dp0..\..\..\build\.ninja\build-tools\prepare-test-inputs.cmd" %*
exit /b %errorlevel%
