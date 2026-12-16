@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-guest-paths
exit /b %errorlevel%
