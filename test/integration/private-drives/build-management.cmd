@echo off
setlocal
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cmake --build build/.ninja/msvc-x64-release/monitor --target monitor-rpc-test.exe
exit /b %errorlevel%
