@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~1"=="" exit /b 2
if "%~2"=="" exit /b 2
if not "%~3"=="" exit /b 2
if not "%~2"=="rmm" if not "%~2"=="ios" if not "%~2"=="compat" if not "%~2"=="krnl" if not "%~2"=="pdb" exit /b 2
for %%R in ("%~dp0..\..\..") do set "REPO=%%~fR"
set "BUILD=%REPO%\build\.ninja\win95-machine-tests"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
call "%REPO%\tools\build\msvc.cmd" x64 "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
cmake -S "%REPO%\tools\build\win95-machine" -B "%BUILD%" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DUNICORN_ARCHIVE=%~f1"
if errorlevel 1 exit /b %errorlevel%
set "PAYLOAD="
if "%~2"=="rmm" set "PAYLOAD=rmm-payload"
if "%~2"=="ios" set "PAYLOAD=ios-payload"
if "%~2"=="pdb" set "PAYLOAD=pdb-payload"
cmake --build "%BUILD%" --target win95-machine-tests %PAYLOAD%
exit /b %errorlevel%
