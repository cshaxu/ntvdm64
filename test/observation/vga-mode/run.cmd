@echo off
setlocal
for %%I in ("%~dp0../../..") do set "NTVDM_ROOT=%%~fI"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/Tools/VsDevCmd.bat"
call "%NTVDM_VSDEVCMD%" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b 1
cmake -S "%~dp0." -B "%NTVDM_ROOT%/build/t491-display-contract/cache" -G Ninja -DCMAKE_BUILD_TYPE=Release
if errorlevel 1 exit /b 1
cmake --build "%NTVDM_ROOT%/build/t491-display-contract/cache"
if errorlevel 1 exit /b 1
"%NTVDM_ROOT%/build/t491-display-contract/cache/vga-mode-contract.exe"
if errorlevel 1 exit /b 1
"%NTVDM_ROOT%/build/t491-display-contract/cache/graphics-tick-contract.exe"
exit /b %errorlevel%
