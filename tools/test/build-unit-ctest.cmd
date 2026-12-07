@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~2"=="" exit /b 2
if not "%~1"=="x86" if not "%~1"=="x64" exit /b 2
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
call "%NTVDM_VSDEVCMD%" -arch=%~1 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0..\.." || exit /b 2
if not exist "build\.ninja\msvc-%~1-release\build.ninja" (
  cmake --preset msvc-%~1-release-ccache
  if errorlevel 1 exit /b 1
)
cmake --build "build\.ninja\msvc-%~1-release" --target unit-test-binaries
set "result=%errorlevel%"
popd
exit /b %result%
