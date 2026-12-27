@echo off
node "%~dp0..\..\support\output-path.mjs" output "%~f1" || exit /b 2
rem Only called for a test-owned installation copy.
rem Keep baseline guest writes inside its owned installation too.
set "swap_op=append"
findstr /i /b /c:"PagingFile=" "%~1\SYSTEM.INI" >nul
if not errorlevel 1 set "swap_op=set"
build\.ninja\addon\ini\ini.exe "%~1\SYSTEM.INI" "%~1\SYSTEM.SWAP" %swap_op% 386Enh PagingFile "%~1\PATCH\WIN386.SWP"
if errorlevel 1 exit /b 1
copy /b /y "%~1\SYSTEM.SWAP" "%~1\SYSTEM.INI" >nul
if errorlevel 1 exit /b 1
if /i not "%~2"=="nopaging" goto profile
set "paging_op=append"
findstr /i /b /c:"Paging=" "%~1\SYSTEM.INI" >nul
if not errorlevel 1 set "paging_op=set"
build\.ninja\addon\ini\ini.exe "%~1\SYSTEM.INI" "%~1\SYSTEM.TEST" %paging_op% 386Enh Paging Off
if errorlevel 1 exit /b 1
copy /b /y "%~1\SYSTEM.TEST" "%~1\SYSTEM.INI" >nul
if errorlevel 1 exit /b 1
:profile
assets\release\PIF.EXE create "%~1\PATCH\WIN.PIF" --title "Private drives Win31" --program "%~1\WIN.COM" --directory "%~1" --arguments /3 --config "%~1\PATCH\CONFIG.NT" --autoexec "%~1\PATCH\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1
exit /b %errorlevel%
