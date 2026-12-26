@echo off
setlocal
set "TEMP=%CD%\build\p57a"
set "TMP=%CD%\build\p57a"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%CD%"
ninja -C build/.ninja/p34a obj/ntvdmd/ntvdmd.res obj/version.res || exit /b 1
cd build/whp/pass18
link.exe @../../p57a/dll.rsp
