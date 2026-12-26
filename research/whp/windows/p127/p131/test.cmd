@echo off
setlocal
set "VSCMD_SKIP_SENDTELEMETRY=1"
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
cd /d "%~dp0"
cl /nologo /W3 /O2 /MT ..\..\test\addon\win9x-drv\w9xfat\dll\fat-addon-contract.c /Fe:contract.exe >compile.log 2>&1 || exit /b 1
contract.exe --unit >%1.log 2>&1
exit /b %errorlevel%
