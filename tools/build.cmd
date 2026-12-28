@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "check_budget="
if not defined NTVDM_TEMP_SCOPE set "check_budget=1"
call "%~dp0build\select-layer.cmd" "%~1"
if errorlevel 1 exit /b 2
if "%~1"=="%NTVDM_LAYER_ARG%" if defined NTVDM_LAYER_ARG shift /1
for %%I in ("%~dp0..") do set "NTVDM_ROOT=%%~fI"
node "%NTVDM_ROOT%\tools\audit\verify-component-symmetry.mjs"
if errorlevel 1 exit /b %errorlevel%
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
if not "%~3"=="" exit /b 2
if not "%~2"=="" (
  if not "%~1"=="x86" exit /b 2
  if not "%~2"=="spc386" if not "%~2"=="spc486" exit /b 2
)
if "%~1"=="" (
  call :architecture x64
  if errorlevel 1 exit /b
  rem The x64 graph just checked the shared native build tools.
  call :architecture x86 default "-DBOOTSTRAPPED=ON"
  if errorlevel 1 exit /b
  node "%NTVDM_ROOT%\tools\audit\verify-library-build-boundary.mjs"
  if errorlevel 1 exit /b
  if not defined NTVDM_SKIP_ADDONS call "%~dp0build-addon.cmd" all
  if errorlevel 1 exit /b
  goto finish
)
if not "%~1"=="x64" if not "%~1"=="x86" (
  echo Usage: build.cmd [from-LAYER] [x64^|x86 [spc386^|spc486]] 1>&2
  exit /b 2
)
call :architecture "%~1" "%~2"
if errorlevel 1 exit /b
:finish
if defined check_budget cmake -DFINAL_CHECK=ON -P "%~dp0build\TempPolicy.cmake"
exit /b %errorlevel%
:architecture
setlocal
set "preset=msvc-%~1-release-ccache"
if "%~2"=="spc486" set "preset=msvc-x86-spc486-release-ccache"
if "%~2"=="spc386" set "preset=msvc-x86-spc386-release-ccache"
call "%~dp0build\msvc.cmd" %~1 "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
pushd "%NTVDM_ROOT%"
if errorlevel 1 exit /b %errorlevel%
cmake -DPRESET=%preset% %~3 -P tools/build/ConfigureProduct.cmake
if errorlevel 1 goto failed
if "%~1"=="x64" (
  cmake --build --preset %preset% --target native-worker native-frontend native-monitor native-launcher native-service hook64
) else (
  cmake --build --preset %preset% --target wow32
)
:failed
set "result=%errorlevel%"
popd
exit /b %result%
