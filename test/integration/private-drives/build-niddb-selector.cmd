@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-niddb-selector
exit /b %errorlevel%
