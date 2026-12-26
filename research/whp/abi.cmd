@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd pass9
cl @map.rsp || exit /b 1
cd ..\pass10
cl @dbg.rsp || exit /b 1
cd ..
python current.py || exit /b 1
python dbgdll.py || exit /b 1
python trace.py
