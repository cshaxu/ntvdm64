@echo off
node "%~dp0..\..\support\output-path.mjs" build "%~f2" || exit /b 2
if exist "%~2" exit /b 2
xcopy "%~1\*" "%~2\" /e /i /h /q >nul
exit /b %errorlevel%
