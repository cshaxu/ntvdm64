@echo off
setlocal
call tools\build-fixtures.cmd x64 drive-snapshot
exit /b %errorlevel%
