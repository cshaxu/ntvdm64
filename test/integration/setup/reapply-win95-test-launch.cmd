@echo off
rem Reapply the current launcher to an owned test copy.
rem Arguments: INSTALL OWNER PACKAGE DOSONLY MULTITASK
setlocal EnableExtensions DisableDelayedExpansion
if not "%~6"=="" exit /b 2
for %%V in ("%~4" "%~5") do if not "%%~V"=="0" if not "%%~V"=="1" exit /b 2
set "DEST=%~f1"
set "TASK=%~f2"
set "PACKAGE=%~f3"
for %%I in ("%DEST%\..") do if /i not "%%~fI"=="O:\tmp\n64" node "%~dp0..\..\support\output-path.mjs" guest "%DEST%" || exit /b 2
if not exist "%DEST%\.ntvdm64-guest-owner" exit /b 2
set "OWNER="
set /p "OWNER="<"%DEST%\.ntvdm64-guest-owner"
if /i not "%OWNER%"=="%TASK%" exit /b 2
if not exist "%TASK%\" exit /b 2
if not exist "%PACKAGE%\system32\run16.exe" exit /b 2
if exist "%TASK%\launch-apply.log" exit /b 2
set "PATH=%PACKAGE%\system32;%PATH%"
call "%~dp0prepare-win95-patch.cmd" "%DEST%" "%TASK%" "%PACKAGE%" >"%TASK%\launch-apply.log" 2>&1
if errorlevel 1 exit /b 1
call "%~dp0select-guest-launch.cmd" "%DEST%" "%TASK%" 95 %4 %5 select
exit /b %errorlevel%
