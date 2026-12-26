@echo off
setlocal
set "TEMP=%CD%\build\c40"
set "TMP=%CD%\build\c40"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%CD%"
python build/p34a/cut.py
