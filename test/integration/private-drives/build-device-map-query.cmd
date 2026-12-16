@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-device-map-query
exit /b %errorlevel%
