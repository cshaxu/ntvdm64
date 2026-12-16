@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-ordered-command
exit /b %errorlevel%
