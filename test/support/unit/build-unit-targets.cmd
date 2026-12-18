@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="x86" if not "%~1"=="x64" exit /b 2
set "arch=%~1"
set "graph=%~2"
set "product=msvc-%arch%-release"
set "preset=%product%-ccache"
if not defined NTVDM_UNIT_CPU_PROFILE set "NTVDM_UNIT_CPU_PROFILE=spc486"
if defined NTVDM_UNIT_CPU_PROFILE if not "%NTVDM_UNIT_CPU_PROFILE%"=="spc386" if not "%NTVDM_UNIT_CPU_PROFILE%"=="spc486" exit /b 2
if "%arch%"=="x86" if "%NTVDM_UNIT_CPU_PROFILE%"=="spc386" (
  set "product=msvc-x86-spc386-release"
  set "preset=msvc-x86-spc386-release-ccache"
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
call "%~dp0..\..\..\tools\build\msvc.cmd" %arch% "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
pushd "%~dp0..\..\.." || exit /b 2
if "%graph%"=="fixtures" (
  set "targets=%targets:~1%"
  goto fixtures
)
if exist "%cache%\build.ninja" (
  findstr /x /l /c:"CMAKE_CACHE_MAJOR_VERSION:INTERNAL=4" "%cache%\CMakeCache.txt" >nul || goto configure_graph
  findstr /x /l /c:"CMAKE_CACHE_MINOR_VERSION:INTERNAL=4" "%cache%\CMakeCache.txt" >nul || goto configure_graph
  findstr /x /l /c:"CMAKE_CACHE_PATCH_VERSION:INTERNAL=1" "%cache%\CMakeCache.txt" >nul || goto configure_graph
  findstr /r /x /c:"NTVDM_USE_CCACHE:.*=ON" "%cache%\CMakeCache.txt" >nul 2>nul
  if errorlevel 1 goto configure_graph
  if "%arch%"=="x64" goto build
  if "%graph%"=="controls" goto build
  if "%NTVDM_UNIT_CPU_PROFILE%"=="spc386" (set "cpu_option=OFF") else (set "cpu_option=ON")
  goto check_profile
)
goto configure_graph
:check_profile
findstr /x /c:"SPC486:BOOL=%cpu_option%" "build\.ninja\%product%\CMakeCache.txt" >nul 2>nul
if not errorlevel 1 goto build
:configure_graph
if "%graph%"=="ctest" goto configure_product
if "%graph%"=="worker" goto configure_product
if "%graph%"=="frontend" goto configure_product
if "%graph%"=="monitor" goto configure_product
if "%graph%"=="launcher" goto configure_product
if "%graph%"=="service" goto configure_product
if "%arch%"=="x86" if "%graph%"=="wow32" (
  cmake --preset %preset%
  if errorlevel 1 exit /b 1
  cmake --build --preset %preset% --target wow32
  if errorlevel 1 exit /b 1
  goto build
)
call tools\build-fixtures.cmd %arch% %first%
if errorlevel 1 exit /b 1
goto build
:fixtures
cmake "-DFIXTURE_BUILD=%CD%\%cache%" "-DFIXTURE_TARGET=%targets: =;%" -DNTVDM_ARCH=%arch% -P tools/build/BuildFixtureGraph.cmake
goto finish
:configure_product
cmake --preset %preset%
if errorlevel 1 exit /b 1
:build
cmake --build "%cache%" --target %targets%
:finish
set "result=%errorlevel%"
popd
exit /b %result%
