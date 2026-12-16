@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-niddb-drives
exit /b %errorlevel%
