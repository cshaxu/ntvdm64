@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Addons are never runtime-package contents, including nested destinations.
if "%~1"=="" exit /b 0
for %%I in ("%~1\.") do set "probe=%%~fI"
:parent
if /i "%probe%"=="O:\WINNT" (
  echo Addon publication into O:\WINNT is prohibited. Use assets\release. 1>&2
  exit /b 2
)
for %%I in ("%probe%\..") do set "parent=%%~fI"
if /i "%parent%"=="%probe%" exit /b 0
set "probe=%parent%"
goto parent
