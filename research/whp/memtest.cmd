@echo off
setlocal
set "TEMP=%CD%"
set "TMP=%CD%"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd pass6
cl @mon.rsp regs_test.c ..\whp_memory.c || exit /b 1
link /nologo /out:regs_test.exe regs_test.obj regs.obj whp_cpu.obj whp_memory.obj monitor.obj ..\outer\279_lease.obj ..\ivt.obj ..\mem_size.obj WinHvPlatform.lib kernel32.lib ntdll.lib || exit /b 1
cd ..
pass6\regs_test.exe || exit /b 1
python current.py || exit /b 1
python trace.py
