@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
python live.py || exit /b 1
cl.exe /nologo /c /MT /O2 /DWHP_WORKER_ARENA /I..\..\src /Folinktest\gdt.obj gdt.c || exit /b 1
cl.exe @outer/monitor_vga.rsp || exit /b 1
pushd pass16
cl.exe @mouse64.rsp || exit /b 1
popd
pushd xp64\softpc.new\base\video
cl.exe @flat.rsp || exit /b 1
popd
pushd pass8
cl.exe @timed.rsp || exit /b 1
popd
pushd pass16
cl.exe @hbt64.rsp || exit /b 1
popd
pushd pass15
cl.exe @event64.rsp || exit /b 1
popd
pushd pass12
cl.exe @irq64.rsp || exit /b 1
popd
pushd pass6
cl.exe @live.rsp || exit /b 1
popd
link.exe @linktest/live.rsp || exit /b 1
python guest.py dp irq xmsprobe || exit /b 1
python verify.py --default || exit /b 1
python interactive.py input tty edit || exit /b 1
