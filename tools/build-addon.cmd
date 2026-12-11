@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%~dp0..") do set "NTVDM_ROOT=%%~fI"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
if not "%~2"=="" exit /b 2
set "component=%~1"
if not defined component set "component=all"
set "selected="
for %%I in (all winlogo locale nlsset cab grp hash ini lnk winpath reg pif szdd pehook16 krnlexec sftcon compat95 compat95-control compat95-tests compat95-logo-tests compat95-jft-tests mouse mouse101-tests mouse30-tests insignia mltitask rmmcmp95 ioscmp95 pdbcmp95 tmrcmp98 tmrcmp98-vdd lfncmp95 lfncmp95-vdd lfncmp95-tests fatcmp95 fatcmp95-sys fatcmp95-dll fatcmp95-tests) do if "%component%"=="%%I" set "selected=1"
if not defined selected (
  echo Unknown addon target: "%component%" 1>&2
  exit /b 2
)
call "%NTVDM_VSDEVCMD%" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cmake -S "%NTVDM_ROOT%\tools\build\addon" -B "%NTVDM_ROOT%\build\.ninja\addon" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNTVDM_USE_CCACHE=ON
if errorlevel 1 exit /b %errorlevel%
cmake --build "%NTVDM_ROOT%\build\.ninja\addon" --target %component%
exit /b %errorlevel%
