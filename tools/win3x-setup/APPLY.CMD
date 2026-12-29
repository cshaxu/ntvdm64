@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "RESTORE="
if "%~1"==":restore" set "RESTORE=1"
if not "%~1"=="" if not defined RESTORE exit /b 64
call :main
exit /b %errorlevel%

:main
set "SRC="
set "DST="
set "BIN=%~dp0..\..\assets\release"
set /p "SRC=Windows 3.x source folder: "
set /p "DST=New destination folder: "
if not defined SRC exit /b 64
if not defined DST exit /b 64
for %%I in ("%SRC%") do set "SRC=%%~fI"
for %%I in ("%DST%") do set "DST=%%~fI"
if exist "%DST%" exit /b 2
for %%I in ("%DST%\..") do if not exist "%%~fI\" exit /b 2
for %%I in ("%DST%\..") do if /i "%%~fI"=="%SRC%" exit /b 2
if not exist "%SRC%\SETUP.EXE" exit /b 2
for /f "delims=" %%F in ('dir /b /al "%SRC%" 2^>nul') do exit /b 2
for /f "delims=" %%F in ('dir /b /ad "%SRC%" 2^>nul') do (
    if not defined RESTORE exit /b 2
    if /i not "%%F"=="PATCH" exit /b 2
)
set "PROFILE="
for /f %%H in ('call "%BIN%\HASH.EXE" "%SRC%\SETUP.EXE"') do (
    if /i %%H==fe998ae116b5549c93c6f25cf6be39b62c1f1b5757a35d2860c0170cc9990c45 set "PROFILE=30"
    if /i %%H==dd5a9288a0267d0476da5b7697963708b27611b10134410496025d6e4f1fd7cb set "PROFILE=31"
    if /i %%H==8e3b3fd7436464e9a98e922e2faac1648e46dfaf1cfd079d5693e34e517a3014 set "PROFILE=32"
)
if not defined PROFILE (echo Unsupported Windows source.& exit /b 2)
set "MOUSE=MOUSE.DRV"
set "SYS=SYSTEM.SRC"
if "%PROFILE%"=="31" set "MOUSE=MOUSE.DR_"
if "%PROFILE%"=="31" set "SYS=SYSTEM.SR_"
set "EDIT=SETUP.INF %SYS% %MOUSE%"
set "ADD=INSIGNIA.386 MLTITASK.386"
if defined RESTORE (
    if not exist "%SRC%\PATCH\UNDO.TXT" exit /b 2
    for /f "delims=" %%F in ('dir /b /a "%SRC%\PATCH"') do if /i not "%%F"=="UNDO.TXT" exit /b 2
) else (
    for %%F in (%EDIT%) do if exist "%SRC%\%%F.BAK" exit /b 2
    for %%F in (%ADD%) do if exist "%SRC%\%%F" exit /b 2
)
set "WORK=%DST%.staging"
mkdir "%WORK%" || exit /b 3
pushd "%WORK%" || exit /b 3
call :prepare
set "RC=%errorlevel%"
popd
if "%RC%"=="0" (
    for %%I in ("%DST%") do ren "%WORK%" "%%~nxI" || exit /b 3
    exit /b 0
)
rd /s /q "%WORK%"
exit /b %RC%

:prepare
"%SystemRoot%\System32\xcopy.exe" "%SRC%\*" . /H /Y /Q >nul || exit /b 3
mkdir PATCH || exit /b 3
if defined RESTORE goto undo
for %%F in (%EDIT%) do ren %%F %%F.BAK || exit /b 3
for %%F in (%ADD%) do copy /b "%BIN%\%%F" . >nul || exit /b 3
if "%PROFILE%"=="30" (
    "%BIN%\INI.EXE" SETUP.INF.BAK SETUP.INF insert-after 4:WIN386.EXE 4:INSIGNIA.386 4:MLTITASK.386 || exit /b 4
) else (
    "%BIN%\INI.EXE" SETUP.INF.BAK SETUP.INF insert-after [windows.system.386] "    1:INSIGNIA.386" "    1:MLTITASK.386" || exit /b 4
)
if "%PROFILE%"=="32" (
    copy /b "%BIN%\MOUSE.DRV" . >nul || exit /b 4
    copy /b %SYS%.BAK PATCH\ORIGINAL >nul || exit /b 4
) else (
    "%BIN%\SZDD.EXE" "%BIN%\MOUSE.DRV" %MOUSE% || exit /b 4
    "%SystemRoot%\System32\expand.exe" %SYS%.BAK PATCH\ORIGINAL >nul || exit /b 4
)
"%BIN%\INI.EXE" PATCH\ORIGINAL PATCH\TEMPLATE insert-after [386Enh] device=INSIGNIA.386 device=MLTITASK.386 || exit /b 4
if "%PROFILE%"=="32" (
    copy /b PATCH\TEMPLATE %SYS% >nul || exit /b 4
) else (
    "%BIN%\SZDD.EXE" PATCH\TEMPLATE %SYS% || exit /b 4
)
del PATCH\ORIGINAL PATCH\TEMPLATE
call :receipt
exit /b %errorlevel%

:receipt
for %%F in (%EDIT% %ADD% SETUP.INF.BAK %SYS%.BAK %MOUSE%.BAK) do "%BIN%\HASH.EXE" %%F >>PATCH\UNDO.TXT || exit /b 4
exit /b 0

:undo
call :receipt || exit /b 4
"%SystemRoot%\System32\fc.exe" /b PATCH\UNDO.TXT "%SRC%\PATCH\UNDO.TXT" >nul || (echo Modified backup or driver.& exit /b 4)
for %%F in (%EDIT%) do move /y %%F.BAK %%F >nul || exit /b 4
del %ADD% PATCH\UNDO.TXT
rd PATCH || exit /b 4
exit /b 0
