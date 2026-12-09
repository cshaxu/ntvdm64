@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="x86" if not "%~1"=="x64" exit /b 2
set "arch=%~1"
set "graph=%~2"
set "product=msvc-%arch%-release"
set "preset=%product%-ccache"
if defined NTVDM_UNIT_CPU_PROFILE if not "%NTVDM_UNIT_CPU_PROFILE%"=="spc386" if not "%NTVDM_UNIT_CPU_PROFILE%"=="spc486" exit /b 2
if "%arch%"=="x86" if "%NTVDM_UNIT_CPU_PROFILE%"=="spc486" (
  set "product=msvc-x86-spc486-release-ccache"
  set "preset=msvc-x86-spc486-release-ccache"
)
set "cache="
if "%graph%"=="ctest" set "cache=build\.ninja\%product%"
if "%graph%"=="fixtures" set "cache=build\.ninja\fixtures-%arch%"
if "%graph%"=="worker" set "cache=build\.ninja\%product%\worker"
if "%arch%"=="x64" if "%graph%"=="frontend" set "cache=build\.ninja\msvc-x64-release\frontend"
if "%arch%"=="x64" if "%graph%"=="monitor" set "cache=build\.ninja\msvc-x64-release\monitor"
if "%arch%"=="x64" if "%graph%"=="launcher" set "cache=build\.ninja\msvc-x64-release\launcher"
if "%arch%"=="x64" if "%graph%"=="service" set "cache=build\.ninja\msvc-x64-release\service"
if "%arch%"=="x86" if "%graph%"=="wow32" set "cache=build\.ninja\%product%\wow32"
if "%arch%"=="x86" if "%graph%"=="controls" set "cache=build\.ninja\msvc-x86-release\call-boundaries-native"
if not defined cache exit /b 2
shift /1
shift /1
if "%~1"=="" exit /b 2
set "first=%~1"
set "targets="
:target
if "%~1"=="" goto configure
set "targets=%targets% %~1"
shift /1
goto target
:configure
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
call "%NTVDM_VSDEVCMD%" -arch=%arch% -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0..\..\.." || exit /b 2
if exist "%cache%\build.ninja" goto build
if "%graph%"=="ctest" goto configure_product
if "%graph%"=="worker" goto configure_product
if "%graph%"=="frontend" goto configure_product
if "%graph%"=="monitor" goto configure_product
if "%graph%"=="launcher" goto configure_product
if "%graph%"=="service" goto configure_product
if "%arch%"=="x86" if "%graph%"=="wow32" if "%NTVDM_UNIT_CPU_PROFILE%"=="spc486" (
  call tools\build.cmd x86 spc486
  if errorlevel 1 exit /b 1
  goto build
)
call tools\build-fixtures.cmd %arch% %first%
if errorlevel 1 exit /b 1
goto build
:configure_product
cmake --preset %preset%
if errorlevel 1 exit /b 1
:build
cmake --build "%cache%" --target %targets%
set "result=%errorlevel%"
popd
exit /b %result%
