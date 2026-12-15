@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 64
for %%T in (w9xfat-sys w9xfat-dll) do (
  call "%~dp0..\..\..\..\tools\build-addon.cmd" %%T || exit /b 1
)
exit /b 0
