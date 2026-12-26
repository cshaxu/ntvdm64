@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
python pass6.py
python pass12.py
python pass13.py
python current.py
python issues.py
