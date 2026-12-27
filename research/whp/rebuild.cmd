@echo off
setlocal
cd /d "%~dp0..\.." || exit /b 1
if not exist build mkdir build
set "TEMP=%CD%\build"
set "TMP=%TEMP%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
if not defined VCToolsInstallDir call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
python -B research\whp\rebuild.py %*
exit /b %errorlevel%
