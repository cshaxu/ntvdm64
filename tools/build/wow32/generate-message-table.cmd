@echo off
setlocal
"%~1" /nologo /EP /TC /DFE_SB "%~3\msgdef.lst" > "%~4\msgdef.lst"
if errorlevel 1 exit /b 1
"%~2" "%~4\msgdef.lst" "%~3\msgdef.tpl" > "%~4\msgdef.h"
if errorlevel 1 exit /b 1
"%~1" /nologo /EP /TC /DFE_SB "%~3\scf.lst" > "%~4\scf.lst"
if errorlevel 1 exit /b 1
"%~2" "%~4\scf.lst" "%~3\cscall.tpl" > "%~4\cscall.h"
exit /b %errorlevel%
