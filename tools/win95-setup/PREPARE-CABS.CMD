@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~6"=="" exit /b 64
if not "%~7"=="" exit /b 64
node "%~dp0prepare-cabs.mjs" "%~f1" "%~f2" "%~f3" "%~f4" "%~f5" "%~f6"
exit /b %errorlevel%
