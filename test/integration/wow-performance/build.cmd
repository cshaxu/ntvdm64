@echo off
setlocal
if "%~1"=="" exit /b 64
for %%I in ("%~dp0..\..\..") do set "PERF_REPO=%%~fI"
for %%I in ("%~1") do set "PERF_BUILD=%%~fI"
call "C:/Program Files (x86)/Microsoft Visual Studio/2022/BuildTools/Common7/Tools/VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
if not exist "%PERF_BUILD%" mkdir "%PERF_BUILD%"
if errorlevel 1 exit /b %errorlevel%
cl.exe /nologo /O2 /MT /W3 /D_CRT_SECURE_NO_WARNINGS /I "%~dp0." /I "%PERF_REPO%\test\integration\observation" /Fo"%PERF_BUILD%\timeline-probe.obj" /Fe"%PERF_BUILD%\timeline-probe.exe" "%~dp0timeline-probe.c" /link user32.lib gdi32.lib psapi.lib dbghelp.lib
exit /b %errorlevel%