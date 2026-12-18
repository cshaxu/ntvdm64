@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%~dp0../../../..") do set "repo=%%~fI"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
call "%~dp0..\..\msvc.cmd" x86 "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
cmake -S "%~dp0." -B "%repo%\build\.ninja\addon-w9xtimer-x86" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=ON
if errorlevel 1 exit /b %errorlevel%
cmake --build "%repo%\build\.ninja\addon-w9xtimer-x86" --target %1
exit /b %errorlevel%
