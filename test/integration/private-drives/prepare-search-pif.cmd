@echo off
setlocal
if not exist "%~1\ntvdm64.ini" exit /b 2
if not exist "%~1\tests\DRVTEST.COM" exit /b 2
mkdir "%~1\drivec\BIN" || exit /b 1
mkdir "%~1\drivec\EMPTY" || exit /b 1
copy /b "%~1\tests\DRVTEST.COM" "%~1\drivec\BIN\DRVTEST.COM" >nul || exit /b 1
del "%~1\tests\DRVTEST.COM" || exit /b 1
copy /b test\integration\observation\fixtures\memory-profile.pif "%~1\tests\DRVSRCH.PIF" >nul || exit /b 1
assets\release\PIF.EXE update "%~1\tests\DRVSRCH.PIF" --program DRVTEST.COM --directory C:\EMPTY --config "%~1\system32\config.nt" --autoexec "%~1\system32\autoexec.nt" --close-on-exit
if errorlevel 1 exit /b %errorlevel%
assets\release\PIF.EXE show "%~1\tests\DRVSRCH.PIF"
exit /b %errorlevel%
