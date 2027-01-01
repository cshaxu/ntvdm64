@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 64
rem Run from the host boot directory after the first Setup restart.
set "PATCH=%~dp0"
for %%F in (VDMBOOT.COM VDMFAT.DLL) do if not exist "%CD%\%%F" (
    echo Run this script from the directory containing VDMBOOT.COM and VDMFAT.DLL.
    exit /b 2
)
set "DISK="
set "GUEST="
set /p "DISK=Host directory used as drive C by VDMBOOT: "
set /p "GUEST=Windows installation directory as seen by guest DOS: "
if not defined DISK exit /b 2
if not defined GUEST exit /b 2
set "DISK=%DISK:"=%"
set "GUEST=%GUEST:"=%"
if not "%DISK:~1,2%"==":\" exit /b 2
if /i not "%GUEST:~0,3%"=="C:\" (echo Specify a Windows directory on guest drive C.& exit /b 2)
for %%I in ("%DISK%\.") do set "DISK=%%~fI"
if "%DISK:~3%"=="" exit /b 2
set "TARGET=%DISK%%GUEST:~2%"
for %%I in ("%TARGET%") do if /i not "%%~fI"=="%TARGET%" (echo Invalid guest directory.& exit /b 2)
rem Allow the boot directory to contain the disk but never the reverse.
for %%I in ("%CD%") do set "PARENT=%%~sI"
for %%I in ("%DISK%") do set "MOUNT=%%~sI"
:ancestor
if /i "%PARENT%"=="%MOUNT%" (echo The boot directory must be outside the DOS disk.& exit /b 2)
for %%I in ("%PARENT%\..") do if /i not "%%~fI"=="%PARENT%" (
    set "PARENT=%%~fI"
    goto ancestor
)
for %%F in (IO.SYS MSDOS.SYS COMMAND.COM) do if not exist "%DISK%\%%F" (echo Missing %%F on the DOS disk.& exit /b 3)
for %%F in (WIN.COM WININIT.EXE WININIT.INI SYSTEM.INI SYSTEM\) do if not exist "%TARGET%\%%F" (
    echo Incomplete first-stage installation: missing %%F.
    exit /b 3
)
set "WORK=%TARGET%\VDMSETUP"
mkdir "%WORK%" || exit /b 4
set "CREATED="
set "INI=%PATCH%INI.EXE"
set "SYSTEM=%TARGET%\SYSTEM"
copy /b "%TARGET%\SYSTEM.INI" "%WORK%\SYSTEM.INI" >nul || goto fail
"%INI%" list "%WORK%\SYSTEM.INI" >"%WORK%\listing" || goto fail
set "DRIVERS=MLTITASK.386 INSIGNIA.386 W9XLFN.386 W9XTIMER.386"
rem INI list uses LF. Parse fields instead of matching CRLF line endings.
for %%F in (%DRIVERS%) do set "BOUND_%%F="
for /f "usebackq tokens=2-5 delims=	" %%A in ("%WORK%\listing") do (
    if /i "%%A"=="active" if /i "%%B"=="386Enh" if /i "%%C"=="device" (
        for %%F in (%DRIVERS%) do if /i "%%D"=="%%F" set "BOUND_%%F=1"
    )
)
rem INI append places each entry immediately below the section header.
for %%F in (%DRIVERS%) do (
    call :deploy %%F || goto fail
    if not defined BOUND_%%F (
        "%INI%" "%WORK%\SYSTEM.INI" "%WORK%\next.ini" append 386Enh device %%F || goto fail
        move /y "%WORK%\next.ini" "%WORK%\SYSTEM.INI" >nul || goto fail
    )
)
call :prepare_mouse || goto fail
for %%F in (W9XLFN.DLL W9XTIMER.DLL) do call :deploy %%F || goto fail
move /y "%WORK%\SYSTEM.INI" "%TARGET%\SYSTEM.INI" >nul || goto fail
call :discard || exit /b 4
echo Continue Setup from this directory with the same VDMBOOT disk.
exit /b 0

:deploy
set "DEST=%SYSTEM%\%1"
if /i "%~x1"==".DLL" set "DEST=%CD%\%1"
if exist "%DEST%" (
    "%SystemRoot%\System32\fc.exe" /b "%PATCH%%1" "%DEST%" >nul && exit /b 0
    echo Conflicting file "%DEST%".
    exit /b 1
)
copy /b "%PATCH%%1" "%WORK%\%1" >nul || exit /b 1
move /-y "%WORK%\%1" "%DEST%" <nul >nul || exit /b 1
if exist "%WORK%\%1" exit /b 1
set "CREATED=%CREATED% %1"
exit /b 0

:fail
for %%F in (%CREATED%) do (
    if /i "%%~xF"==".DLL" (del /q "%CD%\%%F") else del /q "%SYSTEM%\%%F"
)
call :discard
exit /b 4

:discard
for %%F in ("%WORK%\*") do del /q "%%~F"
rmdir "%WORK%"
exit /b %errorlevel%

:prepare_mouse
rem Keep custom or ambiguous bindings. Me media can lack the VMD provider.
"%INI%" get "%WORK%\SYSTEM.INI" boot mouse.drv >"%WORK%\mouse.txt" 2>nul
if errorlevel 2 exit /b 0
if errorlevel 1 exit /b 1
>>"%WORK%\mouse.txt" echo(|| exit /b 1
"%SystemRoot%\System32\findstr.exe" /i /l /x /c:"mouse.drv" "%WORK%\mouse.txt" >nul || exit /b 0
"%INI%" get "%WORK%\SYSTEM.INI" 386Enh mouse >"%WORK%\mouse.txt" 2>nul
if errorlevel 2 exit /b 0
if errorlevel 1 exit /b 1
>>"%WORK%\mouse.txt" echo(|| exit /b 1
set "VMD=*vmd"
if exist "%PATCH%VMD.VXD" set "VMD=VMD.VXD"
if /i "%VMD%"=="VMD.VXD" (
    "%SystemRoot%\System32\findstr.exe" /i /l /x /c:"*vmd" /c:"VMD.VXD" "%WORK%\mouse.txt" >nul && goto bind_vmd
)
"%SystemRoot%\System32\findstr.exe" /i /r /x /c:"\*vmouse[ 	]*,[ 	]*msmouse\.vxd" "%WORK%\mouse.txt" >nul || exit /b 0
:bind_vmd
if /i "%VMD%"=="VMD.VXD" if not exist "%SYSTEM%\VMD.VXD" (
    call :deploy VMD.VXD || exit /b 1
)
"%INI%" "%WORK%\SYSTEM.INI" "%WORK%\next.ini" set 386Enh mouse %VMD% || exit /b 1
move /y "%WORK%\next.ini" "%WORK%\SYSTEM.INI" >nul
exit /b %errorlevel%
