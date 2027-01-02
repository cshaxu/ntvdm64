@echo off
setlocal
set "TEMP=%CD%\scratch\p90"
set "TMP=%CD%\scratch\p90"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%CD%"
cd scratch\p90
set "ADD=..\..\src\addon\win9x-drv"
cl /nologo /MT /LD /O2 /I . /I ..\..\src %ADD%\w9xtimer\dll\w9xtimer.c /link /EXPORT:TmrInit /EXPORT:TmrRead >timer.log 2>&1 || exit /b 1
