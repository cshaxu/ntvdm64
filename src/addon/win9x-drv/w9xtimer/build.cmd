@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 64
for %%T in (w9xtimer w9xtimer-vdd) do (
  call "%~dp0..\..\..\..\tools\build-addon.cmd" %%T || exit /b 1
)
exit /b 0
