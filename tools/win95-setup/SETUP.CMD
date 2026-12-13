@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
rem Like the other Setup packages, use the media directory directly.
set "PATCH=%~dp0"
for %%I in ("%PATCH%..") do set "MEDIA=%%~fI"
for %%I in ("%MEDIA%") do set "DOSMEDIA=%%~sI"
if not "%DOSMEDIA: =%"=="%DOSMEDIA%" (echo Installation media requires a short path.& exit /b 2)
for %%F in (PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM WIN.CMD DRVCFG.CMD FATCMP95.SYS FATCMP95.DLL) do if not exist "%PATCH%%%F" (echo Missing setup payload: %%F& exit /b 2)
if not exist "%MEDIA%\SETUP.EXE" exit /b 2
set "RUN16="
for /f "delims=" %%I in ('where run16.exe 2^>nul') do if not defined RUN16 set "RUN16=%%I"
if not defined RUN16 (echo run16.exe must be available through PATH.& exit /b 2)
for %%I in ("%RUN16%") do set "RUNTIME=%%~dpI"
if not exist "%RUNTIME%FORCEDOS.EXE" (echo Missing original FORCEDOS.EXE in runtime.& exit /b 2)
if not exist "%PATCH%TEMP\" mkdir "%PATCH%TEMP" || exit /b 3
set "WORK=%PATCH%TEMP\SETUPCFG"
mkdir "%WORK%" 2>nul || (echo Existing setup configuration staging requires inspection.& exit /b 3)
set "RESULT=4"
>"%WORK%\CONFIG.NT" echo dos=high, umb
>>"%WORK%\CONFIG.NT" echo device=%%SystemRoot%%\system32\himem.sys
>>"%WORK%\CONFIG.NT" echo files=128
>>"%WORK%\CONFIG.NT" echo device=%DOSMEDIA%\PATCH\FATCMP95.SYS
>>"%WORK%\CONFIG.NT" echo dosonly
>"%WORK%\AUTOEXEC.NT" echo @echo off
>>"%WORK%\AUTOEXEC.NT" echo SET PATH=%DOSMEDIA%;%%SystemRoot%%\system32
>>"%WORK%\AUTOEXEC.NT" echo SET TEMP=%DOSMEDIA%\PATCH\TEMP
>>"%WORK%\AUTOEXEC.NT" echo SET TMP=%DOSMEDIA%\PATCH\TEMP
"%PATCH%PIF.EXE" create "%WORK%\SETUP.PIF" --title "Windows Setup" --program "%DOSMEDIA%\SETUP.EXE" --directory "%DOSMEDIA%\." --arguments " /IS" --config "%PATCH%TEMP\CONFIG.NT" --autoexec "%PATCH%TEMP\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1 || goto cleanup
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do move /y "%WORK%\%%F" "%PATCH%TEMP\%%F" >nul || goto cleanup
set "RESULT=0"
:cleanup
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
if not "%RESULT%"=="0" exit /b %RESULT%
set "PATH=%PATCH%;%PATH%"
set "TEMP=%PATCH%TEMP"
set "TMP=%TEMP%"
pushd "%MEDIA%" || exit /b 3
"%RUN16%" --wait "%RUNTIME%FORCEDOS.EXE" "%PATCH%TEMP\SETUP.PIF"
set "RESULT=%errorlevel%"
popd
echo Setup launcher returned %RESULT%. This alone does not establish completed file copying.
rem Original Setup's restart can disconnect the launcher; its code is diagnostic.
set "TARGET="
set /p "TARGET=Installed Windows directory on the host: "
if not defined TARGET (echo No installation directory supplied. No PATCH was generated.& exit /b 3)
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%F in (WININIT.EXE WININIT.INI) do if not exist "%TARGET%\%%F" (echo Incomplete first-stage installation: missing %%F.& exit /b 3)
call :configure_installed || exit /b 4
for %%F in (FATCMP95.SYS FATCMP95.DLL) do copy /b /y "%PATCH%%%F" "%TARGET%\PATCH\%%F" >nul || exit /b 4
echo First-stage files and installed PATCH are ready.
echo Run "%TARGET%\PATCH\WIN.CMD" to continue Windows Setup.
exit /b 0

:configure_installed
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%I in ("%TARGET%") do set "TARGET=%%~sI"
if not "%TARGET: =%"=="%TARGET%" (echo Windows requires a short root without spaces.& exit /b 5)
set "RELEASE=%PATCH%."
for %%I in ("%RELEASE%") do set "RELEASE=%%~fI"
set "DRVCFG=%PATCH%DRVCFG.CMD"
set "PATCH=%TARGET%\PATCH"
for %%F in ("%TARGET%\WIN.COM" "%TARGET%\SYSTEM.INI") do if not exist "%%~F" (echo Missing %%~F.& exit /b 2)
for %%F in (rmmcmp95.386 ioscmp95.386 pdbcmp95.386 lfncmp95.386 LFNCMP95.DLL tmrcmp98.386 TMRCMP98.DLL compat95.sys KRNLEXEC.SYS PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM INSIGNIA.386 MLTITASK.386) do if not exist "%RELEASE%\%%F" (echo Missing released %%F.& exit /b 3)
if not exist "%~dp0WIN.CMD" exit /b 3
if not exist "%DRVCFG%" exit /b 3
rem Host file operations and guest launch paths have separate explicit inputs.
set "DOSROOT="
set /p "DOSROOT=Windows installation directory as seen by guest DOS: "
if not defined DOSROOT (echo No guest Windows directory supplied. No PATCH was generated.& exit /b 5)
if not "%DOSROOT:~1,2%"==":\" (echo Invalid guest Windows path.& exit /b 5)
if not "%DOSROOT: =%"=="%DOSROOT%" (echo Guest Windows path requires a short name.& exit /b 5)
if not exist "%PATCH%\" mkdir "%PATCH%" || exit /b 5
set "WORK=%PATCH%\PREPARE"
mkdir "%WORK%" 2>nul || (echo Existing preparation directory requires inspection.& exit /b 5)
rem Keep the CAB-installed mouse binary and boot binding.
for %%F in (PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM INSIGNIA.386 MLTITASK.386 rmmcmp95.386 ioscmp95.386 pdbcmp95.386 lfncmp95.386 LFNCMP95.DLL tmrcmp98.386 TMRCMP98.DLL KRNLEXEC.SYS compat95.sys) do copy /b /y "%RELEASE%\%%F" "%PATCH%\%%F" >nul || goto fail
if exist "%RELEASE%\LOGO.SYS" copy /b /y "%RELEASE%\LOGO.SYS" "%PATCH%\LOGO.SYS" >nul || goto fail
copy /b /y "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
copy /b /y "%DRVCFG%" "%PATCH%\DRVCFG.CMD" >nul || goto fail
>"%PATCH%\ROOT.DOS" echo %DOSROOT%
if errorlevel 1 goto fail
call "%DRVCFG%" "%TARGET%\SYSTEM.INI" "%WORK%\SYSTEM.INI" "%PATCH%\INI.EXE" install "%DOSROOT%" "on=lfncmp95.386;on=INSIGNIA.386;on=MLTITASK.386;on=rmmcmp95.386;on=ioscmp95.386;on=pdbcmp95.386;on=tmrcmp98.386" || goto fail
call :prepare_mouse || goto fail
call :prepare_display || goto fail
move /y "%WORK%\SYSTEM.INI" "%TARGET%\SYSTEM.INI" >nul || goto fail
rem Retire only the former patch-owned version-table provider.
if exist "%PATCH%\SETVER.EXE" del /q "%PATCH%\SETVER.EXE" || goto fail
if not exist "%PATCH%\TEMP\" mkdir "%PATCH%\TEMP" || goto fail
rmdir "%WORK%" || goto fail
echo External adapters prepared: %PATCH%\WIN.CMD
endlocal
exit /b 0

:prepare_display
rem Legacy detection requests MSDISP.INF even when only MILLDISP.INF is installed.
set "INF=%TARGET%\INF"
if exist "%INF%\MSDISP.INF" exit /b 0
if not exist "%INF%\MILLDISP.INF" exit /b 0
set "LIST=%WORK%\display.tsv"
"%PATCH%\INI.EXE" list "%INF%\MILLDISP.INF" >"%WORK%\display.lst" || exit /b 1
rem INI emits LF. FINDSTR end matching requires CRLF.
findstr /l /c:"	active	" "%WORK%\display.lst" | find /v "" >"%LIST%" || exit /b 1
del /q "%WORK%\display.lst"
rem Never replace an existing device model or assume an unrelated display layout.
findstr /i /l /c:"*PNP0901" "%LIST%" >nul && goto display_done
if not exist "%TARGET%\SYSTEM\VGA.DRV" goto display_done
findstr /i /l /e /c:"	active	Version	Class	Display" "%LIST%" >nul || goto display_done
findstr /i /l /e /c:"	active	Mfg.Std	%%*PNP0900.DeviceDesc%%	VGA,*PNP0900" "%LIST%" >nul || goto display_done
findstr /i /l /e /c:"	active	VGA	AddReg	VGA.AddReg" "%LIST%" >nul || goto display_done
findstr /i /l /b /c:"[VGA.AddReg]" "%INF%\MILLDISP.INF" >nul || goto display_done
rem Use the installed VGA section. A distinct model key keeps the original VGA model intact.
"%PATCH%\INI.EXE" "%INF%\MILLDISP.INF" "%WORK%\display.inf" append Strings "*PNP0901.DeviceDesc" "Video Seven (VGA)" || exit /b 1
"%PATCH%\INI.EXE" "%WORK%\display.inf" "%INF%\MSDISP.INF" append Mfg.Std "%%*PNP0901.DeviceDesc%%" "VGA,*PNP0901" || exit /b 1
del /q "%WORK%\display.inf"
:display_done
del /q "%LIST%"
exit /b 0

:prepare_mouse
rem Only the standard boot driver and this exact virtual mouse pair need VMD.
rem Missing or ambiguous bindings are not ours to replace.
"%PATCH%\INI.EXE" get "%WORK%\SYSTEM.INI" boot mouse.drv >"%WORK%\mouse.txt" 2>nul
if errorlevel 2 goto mouse_done
if errorlevel 1 exit /b 1
>>"%WORK%\mouse.txt" echo(|| exit /b 1
findstr /i /l /x /c:"mouse.drv" "%WORK%\mouse.txt" >nul || goto mouse_done
"%PATCH%\INI.EXE" get "%WORK%\SYSTEM.INI" 386Enh mouse >"%WORK%\mouse.txt" 2>nul
if errorlevel 2 goto mouse_done
if errorlevel 1 exit /b 1
>>"%WORK%\mouse.txt" echo(|| exit /b 1
findstr /i /r /x /c:"\*vmouse[ 	]*,[ 	]*msmouse\.vxd" "%WORK%\mouse.txt" >nul || goto mouse_done
"%PATCH%\INI.EXE" "%WORK%\SYSTEM.INI" "%WORK%\mouse.ini" set 386Enh mouse *vmd || exit /b 1
move /y "%WORK%\mouse.ini" "%WORK%\SYSTEM.INI" >nul || exit /b 1
:mouse_done
del /q "%WORK%\mouse.txt"
exit /b 0

:fail
for %%F in (SYSTEM.INI mouse.ini mouse.txt display.inf display.tsv display.lst) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
echo Preparation failed. No backups were created; completed changes are retained for inspection.
rmdir "%WORK%" 2>nul
exit /b 5
