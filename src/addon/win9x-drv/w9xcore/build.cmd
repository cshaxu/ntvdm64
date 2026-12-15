@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 64
for %%T in (w9xcore-sys w9xcore) do (
  call "%~dp0..\..\..\..\tools\build-addon.cmd" %%T || exit /b 1
)
exit /b 0
