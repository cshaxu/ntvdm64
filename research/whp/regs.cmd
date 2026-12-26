@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
python regs.py || exit /b 1
cd pass11
cl @binding.rsp || exit /b 1
cd ..\pass6
cl @mon.rsp regs_test.c regs.c whp_cpu.c ..\whp_memory.c >regs_test.log 2>&1 || exit /b 1
link /nologo /out:regs_test.exe regs_test.obj regs.obj whp_cpu.obj whp_memory.obj monitor.obj ..\outer\279_lease.obj ..\ivt.obj ..\mem_size.obj WinHvPlatform.lib kernel32.lib ntdll.lib >>regs_test.log 2>&1 || exit /b 1
cd ..
pass6\regs_test.exe
