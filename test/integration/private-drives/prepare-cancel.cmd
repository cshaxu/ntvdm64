@echo off
setlocal
if not exist "%~1\.ntvdm64-test-stage.json" exit /b 2
if not exist "%~1\system32\monitor-rpc-test.exe" exit /b 2
if not exist "%~1\tests" mkdir "%~1\tests"
if errorlevel 1 exit /b %errorlevel%
if exist "%~1\tests\%~nx2" exit /b 2
copy /b "%~2" "%~1\tests\%~nx2" >nul
if errorlevel 1 exit /b %errorlevel%
fc /b "%~2" "%~1\tests\%~nx2" >nul
exit /b %errorlevel%
