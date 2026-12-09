@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~2"=="" exit /b 64
for %%I in ("%~dp0..\..\..\..") do set "NTVDM_ROOT=%%~fI"
call "%NTVDM_ROOT%\tools\build-addon.cmd" krnlexec
if errorlevel 1 exit /b %errorlevel%
if "%~1"=="" exit /b 0
copy /b /y "%NTVDM_ROOT%\build\.ninja\addon\krnlexec\KRNLEXEC.SYS" "%~f1" >nul
exit /b %errorlevel%
