@echo off
setlocal
cd /d "%~dp0"
if not exist "..\..\build\whp-probe" mkdir "..\..\build\whp-probe"
set "TEMP=%CD%\..\..\build\whp-probe"
set "TMP=%TEMP%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
python probe.py
