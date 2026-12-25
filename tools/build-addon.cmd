@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%~dp0..") do set "NTVDM_ROOT=%%~fI"
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
if not "%~2"=="" exit /b 2
set "component=%~1"
if not defined component set "component=all"
set "selected="
for %%I in (all vdmboot vdmfat winlogo locale nlsset cab grp hash ini lnk winpath reg pif szdd pehook16 krnlexec sftcon w9xcore-sys w9xcore-sys-control w9xcore-sys-tests w9xcore-sys-logo-tests w9xcore-sys-jft-tests mouse mouse101-tests mouse30-tests insignia mltitask mltitask-diagnostic w9xcore w9xtimer w9xtimer-vdd w9xlfn w9xlfn-vdd w9xlfn-tests w9xfat w9xfat-sys w9xfat-dll w9xfat-tests) do if "%component%"=="%%I" set "selected=1"
if not defined selected (
  echo Unknown addon target: "%component%" 1>&2
  exit /b 2
)
call "%~dp0build\msvc.cmd" x64 "%NTVDM_VSDEVCMD%"
if errorlevel 1 exit /b %errorlevel%
cmake "-DFIXTURE_BUILD=%NTVDM_ROOT%\build\.ninja\addon" "-DFIXTURE_TARGET=%component%" -DADDON_GRAPH=ON -P "%NTVDM_ROOT%\tools\build\BuildFixtureGraph.cmake"
exit /b %errorlevel%
