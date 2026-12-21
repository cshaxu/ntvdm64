@echo off
setlocal
if "%~1"=="" exit /b 64
set "target=wow-timeline-probe"
if /i "%~2"=="detail" set "target=wow-timeline-detail"
for %%I in ("%~dp0..\..\..") do set "PERF_REPO=%%~fI"
for %%I in ("%~1") do set "PERF_BUILD=%%~fI"
call "%PERF_REPO%\tools\build-fixtures.cmd" x86 %target%
if errorlevel 1 exit /b %errorlevel%
if not exist "%PERF_BUILD%" mkdir "%PERF_BUILD%"
copy /y "%PERF_REPO%\build\.ninja\fixtures-x86\%target%.exe" "%PERF_BUILD%\timeline-probe.exe" >nul
exit /b %errorlevel%
