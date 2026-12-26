@echo off
setlocal
set "TEMP=%CD%\build\p90"
set "TMP=%CD%\build\p90"
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%CD%"
cd build\p90
cmake -P lfn.cmake || exit /b 1
set "ADD=..\..\src\addon\win9x-drv"
cl /nologo /MT /LD /O2 /I . /I ..\..\src %ADD%\w9xfat\dll\w9xfat.c /link /EXPORT:FatInit /EXPORT:FatDispatch >fat.log 2>&1
cl /nologo /MT /LD /O2 /I . /I ..\..\src %ADD%\w9xlfn\dll\w9xlfn.c %ADD%\w9xlfn\dll\dem-local.c /link ntdll.lib /EXPORT:LfnInit /EXPORT:LfnDispatch >lfn.log 2>&1
cl /nologo /MT /LD /O2 /I . /I ..\..\src %ADD%\w9xtimer\dll\w9xtimer.c /link /EXPORT:TmrInit /EXPORT:TmrRead >timer.log 2>&1
