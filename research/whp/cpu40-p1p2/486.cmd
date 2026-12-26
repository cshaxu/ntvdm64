@echo off
setlocal
set "TEMP=%CD%\build\c40"
set "TMP=%CD%\build\c40"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsamd64_x86.bat" >nul || exit /b 1
cd /d "%CD%"
cmake -G Ninja -S build/c40 -B build/.ninja/p486 -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=OFF -DSPC486=ON >build/c40/config486.log 2>&1 || exit /b 1
ninja -C build/.ninja/p486 -t commands ntvdm.exe >build/c40/commands486.log || exit /b 2
ninja -C build/.ninja/p486 -j6 -k 8 ntvdm.exe >build/c40/build486.log 2>&1
