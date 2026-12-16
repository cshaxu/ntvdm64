@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-path-boundary
exit /b %errorlevel%
