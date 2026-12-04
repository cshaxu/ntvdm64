@echo off
if exist "%~2" exit /b 2
xcopy "%~1\*" "%~2\" /e /i /h /q >nul
exit /b %errorlevel%
