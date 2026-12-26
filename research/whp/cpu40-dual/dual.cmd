@echo off
setlocal
set "TEMP=%CD%\build\p89"
set "TMP=%CD%\build\p89"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%CD%"
cmake -G Ninja -S tools/build/win32 -B build/.ninja/win32 -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=OFF -DNTVDM_COMPONENT=launcher -DCMAKE_C_COMPILER=cl -DCMAKE_C_COMPILER_FORCED=TRUE -DCMAKE_SIZEOF_VOID_P=8 >build/p89/provider.log 2>&1 || exit /b 1
cmake -G Ninja -S tools/build/native-family -B build/.ninja/p89launch -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=OFF -DNTVDM_COMPONENT=launcher -DCMAKE_C_COMPILER=cl -DCMAKE_C_COMPILER_FORCED=TRUE -DCMAKE_SIZEOF_VOID_P=8 >build/p89/cfg.log 2>&1 || exit /b 1
ninja -C build/.ninja/p89launch -t commands run16.exe >build/p89/launch.commands
python build/p89/project.py || exit /b 2
ninja -C build/.ninja/p89launch -f dual.ninja -j4 run16.exe >build/p89/launch.log 2>&1 || exit /b 3
copy /y build\.ninja\p89launch\run16.exe build\p89\run16.exe
python build/p89/make.py || exit /b 4
