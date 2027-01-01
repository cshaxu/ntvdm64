@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
set /p "TARGET=Target Windows Setup media copy: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
set "PAYLOAD=%~dp0..\..\assets\release"
for %%I in ("%PAYLOAD%") do set "PAYLOAD=%%~fI"
for %%F in (SETUP.EXE) do if not exist "%TARGET%\%%F" (echo Missing media file: %%F& exit /b 2)
set "PROFILE="
for /f %%H in ('call "%PAYLOAD%\addon.tools\HASH.EXE" "%TARGET%\SETUP.EXE"') do (
    if /i %%H==69624e5ad1ff869b3679716978c7afbd85990b6191d30dd78a07192e0c9096e8 set "PROFILE=95"
    if /i %%H==54b76ab7bb35670d2c73e54c6751294fa60895e18d0e08b6d2874cd80fb4bc06 set "PROFILE=98"
    if /i %%H==1a4a5fa5951fb49d62372ac7d97189eb8c7299df85bd8bcfa7a5848f3b3e1c0d set "PROFILE=ME"
)
if not defined PROFILE (echo Unsupported Windows source.& exit /b 2)
set "FILES=addon.tools\HASH.EXE addon.tools\INI.EXE addon.drivers\INSIGNIA.386 addon.drivers\MLTITASK.386 addon.drivers\W9XLFN.386 addon.drivers\W9XTIMER.386 addon.drivers\W9XTIMER.DLL"
for %%F in (addon.tools\CAB.EXE addon.drivers\MOUSE.DRV %FILES%) do if not exist "%PAYLOAD%\%%F" (echo Missing payload: %%F& exit /b 2)
for %%F in (SETUP.CMD UNAPPLY.CMD) do if not exist "%~dp0%%F" exit /b 2
set "PATCH=%TARGET%\PATCH"
if exist "%PATCH%" (echo Existing PATCH directory requires inspection.& exit /b 3)
rem Stage beside the media CABs. No live file changes until the recovery kit is complete.
set "WORK=%TARGET%\CABWORK-%RANDOM%-%RANDOM%"
set "PATCH=%WORK%\PATCH"
if exist "%WORK%" exit /b 3
call "%~dp0PREPARE-CABS.CMD" "%TARGET%" "%WORK%" "%PAYLOAD%\addon.tools\CAB.EXE" "%PAYLOAD%\addon.drivers\MOUSE.DRV" "%PAYLOAD%\addon.tools\INI.EXE" || goto fail
mkdir "%PATCH%" || goto fail
rem Prefer the native provider whenever the installation media already ships it.
findstr /i /b /r /c:"member	[^	]*	vmd\.vxd	" "%WORK%\scan.tsv" >nul
if errorlevel 2 goto fail
if errorlevel 1 copy /b "%~dp0VMD.VXD" "%PATCH%\VMD.VXD" >nul || goto fail
for %%F in (%FILES%) do copy /b "%PAYLOAD%\%%F" "%PATCH%\%%~nxF" >nul || goto fail
for %%F in (SETUP.CMD UNAPPLY.CMD) do copy /b "%~dp0%%F" "%PATCH%\%%~nxF" >nul || goto fail
>"%PATCH%\CABORIG.TXT" type nul
>"%PATCH%\CABNEW.TXT" type nul
for /d %%G in ("%WORK%\sets\*") do for %%F in ("%%~fG\*.CAB") do call :record "%%~fF" || goto fail
for %%I in ("%PATCH%\CABORIG.TXT") do if %%~zI==0 goto fail
if exist "%TARGET%\PATCH" goto fail
move "%PATCH%" "%TARGET%\PATCH" >nul || goto fail
set "PATCH=%TARGET%\PATCH"
call :clean_work || goto rollback
rem Each rename is local. A stop between them leaves the verified backup
rem and the complete staged CAB, never a partial copy at the original name.
for /f "usebackq tokens=2 delims=|" %%F in ("%PATCH%\CABNEW.TXT") do (
  ren "%TARGET%\%%F" "%%F.BAK" || goto rollback
  move /-y "%PATCH%\%%F" "%TARGET%\%%F" <nul >nul || goto rollback
)
echo Cabinet media prepared. Original cabinets are preserved beside each file as .BAK.
echo Boot your DOS directory with VDMBOOT and run SETUP.EXE /IS in DOS.
echo At the first restart, run PATCH\SETUP.CMD from the host VDMBOOT directory.
exit /b 0
:record
call :hash "%TARGET%\%~nx1" || exit /b 1
set "ORIGINAL=%DIGEST%"
call :hash "%~1" || exit /b 1
if /i "%ORIGINAL%"=="%DIGEST%" exit /b 0
if exist "%TARGET%\%~nx1.BAK" (echo Preserve existing %~nx1.BAK& exit /b 1)
move "%~1" "%PATCH%\%~nx1" >nul || exit /b 1
>>"%PATCH%\CABORIG.TXT" echo %ORIGINAL%^|%~nx1
if errorlevel 1 exit /b 1
>>"%PATCH%\CABNEW.TXT" echo %DIGEST%^|%~nx1
exit /b %errorlevel%
:hash
"%PAYLOAD%\addon.tools\HASH.EXE" "%~1" >"%WORK%\hash.txt" || exit /b 1
set "DIGEST="
set /p "DIGEST="<"%WORK%\hash.txt"
if not defined DIGEST exit /b 1
exit /b 0
:rollback
if not exist "%WORK%" mkdir "%WORK%" || exit /b 4
setlocal EnableDelayedExpansion
>"!WORK!\target.txt" echo(!TARGET!
endlocal
call "%~dp0UNAPPLY.CMD" <"%WORK%\target.txt"
if errorlevel 1 echo Check PATCH and run UNAPPLY again after removing the obstruction.
:fail
if exist "%WORK%" call :clean_work
echo Preparation failed.
exit /b 4
:clean_work
rem Only the fresh scratch directory created for this invocation.
for %%I in ("%WORK%") do if /i not "%%~dpI"=="%TARGET%\" exit /b 1
rmdir /s /q "%WORK%"
if exist "%WORK%" exit /b 1
exit /b 0
