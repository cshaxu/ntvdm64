@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~2"=="" exit /b 64
for %%I in ("%~dp0..\..\..\..") do set "NTVDM_ROOT=%%~fI"
rem The default publication path updates the shared addon manifest with build receipts.
if "%~1"=="" goto publish
call "%NTVDM_ROOT%\tools\build-addon.cmd" ioscmp95-sys
if errorlevel 1 exit /b %errorlevel%
copy /b /y "%NTVDM_ROOT%\build\.ninja\addon\ioscmp95-sys\ioscmp95.sys" "%~f1" >nul
exit /b %errorlevel%

:publish
call "%NTVDM_ROOT%\tools\publish-addons.cmd"
exit /b %errorlevel%
