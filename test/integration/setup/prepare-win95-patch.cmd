@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Apply the actual released patch only to an owned disposable installation.
if not "%~4"=="" exit /b 2
set "DEST=%~f1"
set "TASK=%~f2"
set "PACKAGE=%~f3"
for %%I in ("%DEST%\..") do if /i not "%%~fI"=="O:\tmp" exit /b 2
if not exist "%DEST%\.ntvdm64-guest-owner" exit /b 2
set "OWNER="
set /p "OWNER="<"%DEST%\.ntvdm64-guest-owner"
if /i not "%OWNER%"=="%TASK%" exit /b 2
if not exist "%PACKAGE%\SYSTEM32\run16.exe" exit /b 2
if exist "%TASK%\apply-input.txt" exit /b 2
>"%TASK%\apply-input.txt" echo %DEST%
if errorlevel 1 exit /b 1
set "PATH=%PACKAGE%\SYSTEM32;%SystemRoot%\System32;%SystemRoot%"
call "%~dp0..\..\..\tools\win95-setup\SETUP.CMD" --install <"%TASK%\apply-input.txt"
exit /b %errorlevel%
