@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
python res.py || exit /b 1
python current.py || exit /b 1
findstr /c:"error LNK" linktest\link.log && exit /b 1
python launch.py
