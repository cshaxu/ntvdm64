@echo off
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%~dp0..\..\..") do set "SOUND_REPO=%%~fI"
if "%~1"=="" exit /b 2
set "SOUND_OUT=%~f1"
if not exist "%SOUND_OUT%" mkdir "%SOUND_OUT%"
if errorlevel 1 exit /b %errorlevel%
if not defined NTVDM_VSDEVCMD set "NTVDM_VSDEVCMD=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat"
call "%NTVDM_VSDEVCMD%" -arch=x64 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
nasm -f bin "%~dp0envcount.asm" -o "%SOUND_OUT%\ENVCOUNT.COM"
if errorlevel 1 exit /b %errorlevel%
nasm -f bin "%~dp0mci95-timed.asm" -o "%SOUND_OUT%\MCI95T.EXE"
if errorlevel 1 exit /b %errorlevel%
cl /nologo /O2 /MT /std:c11 "%~dp0audio-frequency-observer.c" /Fe:"%SOUND_OUT%\audio-frequency-observer.exe" /Fo:"%SOUND_OUT%\audio-frequency-observer.obj" ole32.lib
if errorlevel 1 exit /b %errorlevel%
cl /nologo /O2 /std:c11 /I "%SOUND_REPO%\src" /I "%SOUND_REPO%\src\lib-nxvm" "%SOUND_REPO%\test\observation\window_surface_snapshot.c" /Fe:"%SOUND_OUT%\surface.exe" /Fo:"%SOUND_OUT%\surface.obj" user32.lib
if errorlevel 1 exit /b %errorlevel%
copy /y "%~dp0TADA.WAV" "%SOUND_OUT%\TADA.WAV" >nul
exit /b %errorlevel%
