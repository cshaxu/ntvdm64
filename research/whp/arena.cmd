@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cl /nologo /c /MT /O2 /DWHP_WORKER_ARENA /I..\..\src /Folinktest\whp_arena.obj whp_memory.c || exit /b 1
python current.py || exit /b 1
python trace.py
