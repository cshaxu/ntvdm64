@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "ROOT=%~1"
if not defined ROOT exit /b 64
for %%I in ("%ROOT%") do set "ROOT=%%~fI"
set "FIXTURE=%ROOT%\WINDOWS"
if exist "%ROOT%" exit /b 64
mkdir "%FIXTURE%\SYSTEM" "%FIXTURE%\PATCH" || exit /b 2
>"%FIXTURE%\SYSTEM\VMM32.VXD" echo fixture-vmm
>"%FIXTURE%\SYSTEM\KRNL386.EXE" echo fixture-kernel
>"%FIXTURE%\SYSTEM\MOUSE.DRV" echo fixture-mouse
>"%FIXTURE%\SYSTEM.INI" echo [boot]
>>"%FIXTURE%\SYSTEM.INI" echo mouse.drv=MOUSE.DRV
>>"%FIXTURE%\SYSTEM.INI" echo [386Enh]
>>"%FIXTURE%\SYSTEM.INI" echo device=*vmd
>"%FIXTURE%\PATCH\WIN.CMD" echo owner content

echo %FIXTURE%| call "%~dp0..\..\tools\win95-setup\SETUP.CMD" --install
if not errorlevel 1 exit /b 3
findstr /x /c:"owner content" "%FIXTURE%\PATCH\WIN.CMD" >nul || exit /b 4
rem Missing metadata must not authorize removal of owner content.
echo %FIXTURE%| call "%~dp0..\..\tools\win95-setup\REMOVE.CMD"
if not errorlevel 1 exit /b 5
findstr /x /c:"owner content" "%FIXTURE%\PATCH\WIN.CMD" >nul || exit /b 4
>"%FIXTURE%\WIN.COM" echo fixture
echo %FIXTURE%| call "%~dp0..\..\tools\win95-setup\SETUP.CMD" --install
if errorlevel 1 exit /b 5
echo %FIXTURE%| call "%~dp0..\..\tools\win95-setup\REMOVE.CMD"
if errorlevel 1 exit /b 5
if exist "%FIXTURE%\PATCH\" exit /b 6
findstr /x /c:"fixture-mouse" "%FIXTURE%\SYSTEM\MOUSE.DRV" >nul || exit /b 7
echo WIN95_LAUNCH_COMMAND_SAFETY_OK
exit /b 0
