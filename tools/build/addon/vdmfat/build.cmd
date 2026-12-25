@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%~dp0../../../..") do set "repo=%%~fI"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
call "%~dp0..\..\msvc.cmd" x86 "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
set "out=%repo%\build\.ninja\addon-vdmfat-x86"
cmake -S "%~dp0." -B "%out%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=ON
if errorlevel 1 exit /b %errorlevel%
set "target=vdmfat"
if "%~1"=="vdmfat-contract" set "target=vdmfat-contract"
cmake --build "%out%" --target %target%
exit /b %errorlevel%
