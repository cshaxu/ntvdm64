@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cl.exe /nologo /c /MT /O2 /DWHP_WORKER_ARENA /I..\..\src /Folinktest\gdt.obj gdt.c || exit /b 1
pushd pass6
cl.exe @engine.rsp || exit /b 1
popd
link.exe @linktest/final.rsp || exit /b 1
python verify.py --default
