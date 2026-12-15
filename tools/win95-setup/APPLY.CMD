@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
if not defined TARGET set /p "TARGET=Target Windows Setup media copy: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
set "PAYLOAD=%~dp0..\..\assets\release"
for %%I in ("%PAYLOAD%") do set "PAYLOAD=%%~fI"
for %%F in (SETUP.EXE) do if not exist "%TARGET%\%%F" (echo Missing media file: %%F& exit /b 2)
set "FILES=HASH.EXE PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM KRNLEXEC.SYS w9xcore.sys INSIGNIA.386 MLTITASK.386 w9xcore.386 w9xlfn.386 W9XLFN.DLL w9xtimer.386 W9XTIMER.DLL W9XFAT.SYS W9XFAT.DLL"
for %%F in (winlogo.exe CAB.EXE COMMAND.COM MOUSE.DRV %FILES%) do if not exist "%PAYLOAD%\%%F" (echo Missing payload: %%F& exit /b 2)
for %%F in (SETUP.CMD UNAPPLY.CMD) do if not exist "%~dp0%%F" exit /b 2
for %%F in ("%~dp0WIN.CMD" "%~dp0..\common\DRVCFG.CMD") do if not exist "%%~F" exit /b 2
set "PATCH=%TARGET%\PATCH"
if exist "%PATCH%" (echo Existing PATCH directory requires inspection.& exit /b 3)
rem Stage beside the media CABs. No live file changes until the recovery kit is complete.
set "WORK=%TARGET%\CABWORK-%RANDOM%-%RANDOM%"
set "PATCH=%WORK%\PATCH"
if exist "%WORK%" exit /b 3
call "%~dp0PREPARE-CABS.CMD" "%TARGET%" "%WORK%" "%PAYLOAD%\CAB.EXE" "%PAYLOAD%\MOUSE.DRV" "%PAYLOAD%\INI.EXE" "%PAYLOAD%\COMMAND.COM" "%PAYLOAD%\winlogo.exe" || goto fail
mkdir "%PATCH%" || goto fail
rem Prefer the native provider whenever the installation media already ships it.
findstr /i /b /r /c:"member	[^	]*	vmd\.vxd	" "%WORK%\scan.tsv" >nul
if errorlevel 2 goto fail
if errorlevel 1 copy /b "%~dp0VMD.VXD" "%PATCH%\VMD.VXD" >nul || goto fail
if exist "%WORK%\LOGO.SYS" copy /b "%WORK%\LOGO.SYS" "%PATCH%\LOGO.SYS" >nul || goto fail
for %%F in (%FILES%) do copy /b "%PAYLOAD%\%%F" "%PATCH%\%%F" >nul || goto fail
for %%F in (SETUP.CMD UNAPPLY.CMD) do copy /b "%~dp0%%F" "%PATCH%\%%F" >nul || goto fail
copy /b "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
copy /b "%~dp0..\common\DRVCFG.CMD" "%PATCH%\DRVCFG.CMD" >nul || goto fail
for %%F in (w9xcore.sys w9xcore.386 W9XFAT.SYS W9XFAT.DLL w9xlfn.386 W9XLFN.DLL w9xtimer.386 W9XTIMER.DLL) do call :seal %%F || goto fail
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
echo Run PATCH\SETUP.CMD without a media-path argument; it prepares the installed PATCH after file copying.
exit /b 0
:seal
call :hash "%PATCH%\%1" || exit /b 1
>>"%PATCH%\W9XSET.TXT" echo %1 %DIGEST%
exit /b %errorlevel%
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
"%PAYLOAD%\HASH.EXE" "%~1" >"%WORK%\hash.txt" || exit /b 1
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
