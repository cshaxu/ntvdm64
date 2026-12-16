@echo off
setlocal
call tools\build-fixtures.cmd x86 drive-native-pair
exit /b %errorlevel%
