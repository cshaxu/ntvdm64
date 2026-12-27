@echo off
setlocal
cd /d "%~dp0..\..\.." || exit /b 1
if not defined VCToolsInstallDir call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
cmake -G Ninja -S research/whp/nxvm -B build/p138 -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=cl || exit /b 1
cmake --build build/p138 -j4 || exit /b 1
ctest --test-dir build/p138 --output-on-failure --no-tests=error
if errorlevel 1 exit /b 1
if "%~1"=="observe" python research\whp\nxvm\observe.py
if errorlevel 1 exit /b 1
if "%~1"=="compare" python research\whp\nxvm\compare.py
exit /b %errorlevel%
