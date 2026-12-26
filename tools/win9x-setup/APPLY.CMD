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
set /p "SRC=Windows 9x source folder: "
set /p "DST=New destination folder: "
if not defined SRC exit /b 64
if not defined DST exit /b 64
for %%I in ("%SRC%") do set "SRC=%%~fI"
for %%I in ("%DST%") do set "DST=%%~fI"
if exist "%DST%" exit /b 2
for %%I in ("%DST%\..") do if not exist "%%~fI\" exit /b 2
for %%I in ("%DST%\..") do set "CHECK=%%~fI"
:parent
if /i "%CHECK%"=="%SRC%" exit /b 2
for %%I in ("%CHECK%\..") do if /i not "%%~fI"=="%CHECK%" (
    set "CHECK=%%~fI"
    goto parent
)
if not exist "%SRC%\SETUP.EXE" exit /b 2
for /f "delims=" %%F in ('dir /s /b /al "%SRC%" 2^>nul') do exit /b 2
if not defined RESTORE if exist "%SRC%\PATCH" exit /b 2
set "PROFILE="
for /f %%H in ('call "%BIN%\HASH.EXE" "%SRC%\SETUP.EXE"') do (
    if /i %%H==69624e5ad1ff869b3679716978c7afbd85990b6191d30dd78a07192e0c9096e8 set "PROFILE=95"
    if /i %%H==54b76ab7bb35670d2c73e54c6751294fa60895e18d0e08b6d2874cd80fb4bc06 set "PROFILE=98"
    if /i %%H==1a4a5fa5951fb49d62372ac7d97189eb8c7299df85bd8bcfa7a5848f3b3e1c0d set "PROFILE=ME"
)
if not defined PROFILE (echo Unsupported Windows source.& exit /b 2)
set "COPY=NewWin.Shared"
set "LAYOUT=layout2.inf"
if "%PROFILE%"=="95" (
    set "LAYOUT=layout.inf"
    set "DISK=10"
    set "FIRST=WIN95_03.CAB"
    set "LAST=WIN95_10.CAB"
    set "INF=PRECOPY2.CAB"
)
if "%PROFILE%"=="98" (
    set "DISK=6"
    set "FIRST=BASE5.CAB"
    set "LAST=BASE6.CAB"
    set "INF=PRECOPY3.CAB"
)
if "%PROFILE%"=="ME" (
    set "COPY=NewWin.Shared, NewWin.Mapi, Intro_Files"
    set "DISK=2"
    set "FIRST=BASE2.CAB"
    set "LAST=BASE2.CAB"
    set "INF=PRECOPY1.CAB"
)
set "EDIT=MINI1.CAB %INF% %LAST%"
set "ADD=INSIGNIA.386 MLTITASK.386 W9XLFN.386"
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
"%SystemRoot%\System32\xcopy.exe" "%SRC%\*" . /E /H /Y /Q >nul || exit /b 3
if defined RESTORE (
    del PATCH\UNDO.TXT || exit /b 3
    goto undo
)
mkdir PATCH || exit /b 3
for %%F in (%ADD%) do copy /b "%BIN%\%%F" . >nul || exit /b 4
set "CAB=%BIN%\CAB.EXE"
set "INI=%BIN%\INI.EXE"
set "FILES=PATCH\orig\files"
"%CAB%" extract PRECOPY1.CAB PATCH\orig >nul || exit /b 4
"%INI%" %FILES%\setupc.inf PATCH\a insert-after [DestinationDirs] VDMBoot.Files=11 || exit /b 4
"%INI%" PATCH\a PATCH\b set SetupNewWIN CopyFiles "%COPY%, VDMBoot.Files" || exit /b 4
"%INI%" PATCH\b PATCH\setup.inf insert-after [Setup.Init.Inis] "system.ini,386Enh,,\"device=INSIGNIA.386\"" "system.ini,386Enh,,\"device=MLTITASK.386\"" "system.ini,386Enh,,\"device=W9XLFN.386\"" || exit /b 4
if "%PROFILE%"=="95" (
    "%INI%" PATCH\setup.inf PATCH\boot.inf insert-after CmdDelete=win "CmdAdd=win.com,/D:F" || exit /b 4
    rem The directory disk has no IDE controller. Keep the original PDR in its CAB.
    "%SystemRoot%\System32\findstr.exe" /v /i /x /l /c:"esdi_506.pdr" PATCH\boot.inf >PATCH\setup.inf || exit /b 4
)
>>PATCH\setup.inf echo(
>>PATCH\setup.inf echo [VDMBoot.Files]
for %%F in (%ADD%) do >>PATCH\setup.inf echo %%F
for %%A in (INSIGNIA.386) do for %%B in (MLTITASK.386) do for %%C in (W9XLFN.386) do "%INI%" %FILES%\layout.inf PATCH\layout.inf insert-after [SourceDisksFiles] INSIGNIA.386=0,,%%~zA MLTITASK.386=0,,%%~zB W9XLFN.386=0,,%%~zC || exit /b 4
if "%PROFILE%"=="95" move /y PATCH\layout.inf %FILES%\layout.inf >nul || exit /b 4
for %%F in ("%BIN%\MOUSE.DRV") do "%INI%" %FILES%\%LAYOUT% PATCH\%LAYOUT% set SourceDisksFiles mouse.drv %DISK%,,%%~zF || exit /b 4
set "EXTRA="
if not "%PROFILE%"=="95" set "EXTRA=--replace layout2.inf PATCH\layout2.inf"
"%CAB%" replace PRECOPY1.CAB PATCH\pre --replace setupc.inf PATCH\setup.inf --replace layout.inf PATCH\layout.inf %EXTRA% >nul || exit /b 4
"%CAB%" replace MINI.CAB PATCH\mini --replace mouse.drv "%BIN%\MOUSE.DRV" >nul || exit /b 4
"%CAB%" replace %FIRST% PATCH\sys --replace mouse.drv "%BIN%\MOUSE.DRV" >nul || exit /b 4
for %%F in (%EDIT%) do ren %%F %%F.BAK || exit /b 4
for %%F in (mini\MINI1.CAB pre\%INF% sys\%LAST%) do move "PATCH\%%F" . >nul || exit /b 4
rd /s /q PATCH
mkdir PATCH || exit /b 4
call :receipt
exit /b %errorlevel%

:receipt
for %%F in (%EDIT% %ADD%) do "%BIN%\HASH.EXE" %%F >>PATCH\UNDO.TXT || exit /b 4
for %%F in (%EDIT%) do "%BIN%\HASH.EXE" %%F.BAK >>PATCH\UNDO.TXT || exit /b 4
exit /b 0

:undo
call :receipt || exit /b 4
"%SystemRoot%\System32\fc.exe" /b PATCH\UNDO.TXT "%SRC%\PATCH\UNDO.TXT" >nul || (echo Modified backup or driver.& exit /b 4)
for %%F in (%EDIT%) do move /y %%F.BAK %%F >nul || exit /b 4
del %ADD% PATCH\UNDO.TXT
rd PATCH || exit /b 4
exit /b 0
