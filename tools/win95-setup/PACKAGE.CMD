@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Package an explicitly selected, already built addon payload without guest media.
if "%~2"=="" exit /b 64
if not "%~3"=="" exit /b 64
for %%I in ("%~1") do set "OUT=%%~fI"
for %%I in ("%~2") do set "PAYLOAD=%%~fI"
set "FILES=CAB.EXE HASH.EXE MOUSE.DRV PIF.EXE INI.EXE KRNLEXEC.SYS compat95.sys INSIGNIA.386 NTVDM64.386 rmmcmp95.386 ioscmp95.386 pdbcmp95.386 FATADD.SYS FATADD.DLL"
for %%F in (%FILES%) do if not exist "%PAYLOAD%\%%F" (echo Missing built payload: %%F& exit /b 2)
if exist "%OUT%" (echo Package destination must be new.& exit /b 3)
mkdir "%OUT%\assets\release" || exit /b 3
mkdir "%OUT%\tools\win95-setup" || exit /b 3
mkdir "%OUT%\tools\common" || exit /b 3
for %%F in (%FILES%) do call :copy "%PAYLOAD%\%%F" "assets\release\%%F" || exit /b 4
for %%F in (APPLY.CMD UNAPPLY.CMD PREPARE-CABS.CMD SETUP.CMD INSTALL.CMD REMOVE.CMD WIN.CMD PACKAGE.CMD README.md) do call :copy "%~dp0%%F" "tools\win95-setup\%%F" || exit /b 4
call :copy "%~dp0..\common\DRVCFG.CMD" "tools\common\DRVCFG.CMD" || exit /b 4
echo Package prepared in %OUT%. No Windows installation media or NTVDM runtime is included.
exit /b 0
:copy
copy /b "%~1" "%OUT%\%~2" >nul || exit /b 1
fc /b "%~1" "%OUT%\%~2" >nul || exit /b 1
"%PAYLOAD%\HASH.EXE" "%OUT%\%~2" >"%OUT%\hash.tmp" || exit /b 1
set "DIGEST="
set /p "DIGEST="<"%OUT%\hash.tmp"
if not defined DIGEST exit /b 1
>>"%OUT%\SHA256SUMS.TXT" echo %DIGEST%^|%~2
if errorlevel 1 exit /b 1
del /q "%OUT%\hash.tmp"
exit /b %errorlevel%
