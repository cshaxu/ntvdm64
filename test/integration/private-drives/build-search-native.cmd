@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-search-native
exit /b %errorlevel%
