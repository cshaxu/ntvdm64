@echo off
setlocal EnableExtensions DisableDelayedExpansion
if /i "%~1"=="--install" goto install_existing
rem Like the other Setup packages, use the media directory directly.
set "PATCH=%~dp0"
for %%I in ("%PATCH%..") do set "MEDIA=%%~fI"
for %%I in ("%MEDIA%") do set "DOSMEDIA=%%~sI"
if not "%DOSMEDIA: =%"=="%DOSMEDIA%" (echo Installation media requires a short path.& exit /b 2)
set "OPTIONS= /IS"
set "PREPARE_ONLY="
:options
if "%~1"=="" goto options_done
if /i "%~1"=="--skip-scandisk" (set "OPTIONS= /IS"& shift& goto options)
if /i "%~1"=="--prepare-only" (set "PREPARE_ONLY=1"& shift& goto options)
echo Unknown Setup option: %1
exit /b 64
:options_done
for %%F in (PIF.EXE INI.EXE HASH.EXE WIN.CMD DRVCFG.CMD FATADD.SYS FATADD.DLL) do if not exist "%PATCH%%%F" (echo Missing setup payload: %%F& exit /b 2)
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
>>"%WORK%\CONFIG.NT" echo device=%DOSMEDIA%\PATCH\FATADD.SYS
>>"%WORK%\CONFIG.NT" echo dosonly
>"%WORK%\AUTOEXEC.NT" echo @echo off
>>"%WORK%\AUTOEXEC.NT" echo SET PATH=%DOSMEDIA%;%%SystemRoot%%\system32
>>"%WORK%\AUTOEXEC.NT" echo SET TEMP=%DOSMEDIA%\PATCH\TEMP
>>"%WORK%\AUTOEXEC.NT" echo SET TMP=%DOSMEDIA%\PATCH\TEMP
"%PATCH%PIF.EXE" create "%WORK%\SETUP.PIF" --title "Windows 95 Setup" --program "%DOSMEDIA%\SETUP.EXE" --directory "%DOSMEDIA%\." --arguments "%OPTIONS%" --config "%PATCH%TEMP\CONFIG.NT" --autoexec "%PATCH%TEMP\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1 || goto cleanup
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do move /y "%WORK%\%%F" "%PATCH%TEMP\%%F" >nul || goto cleanup
set "RESULT=0"
:cleanup
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
if not "%RESULT%"=="0" exit /b %RESULT%
if defined PREPARE_ONLY exit /b 0
set "PATH=%PATCH%;%PATH%"
set "TEMP=%PATCH%TEMP"
set "TMP=%TEMP%"
rem Capture existing logs so a canceled run cannot select an unchanged old install.
set "LETTERS=A B C D E F G H I J K L M N O P Q R S T U V W X Y Z"
for %%D in (%LETTERS%) do call :snapshot %%D || exit /b 3
pushd "%MEDIA%" || exit /b 3
"%RUN16%" --wait "%RUNTIME%FORCEDOS.EXE" "%PATCH%TEMP\SETUP.PIF"
set "RESULT=%errorlevel%"
popd
echo Setup launcher returned %RESULT%. This alone does not establish completed file copying.
rem Original Setup's restart can disconnect the launcher; its code is diagnostic.
set "INSTALLED="
for %%D in (%LETTERS%) do call :candidate %%D || exit /b 3
if not defined INSTALLED (echo No fresh completed installation was identified.& exit /b 3)
set "TARGET=%INSTALLED%"
for %%F in (WININIT.EXE WININIT.INI) do if not exist "%TARGET%\%%F" (echo Incomplete first-stage installation: missing %%F.& exit /b 3)
call :configure_installed "%TARGET%" "%PATCH%." "%PATCH%DRVCFG.CMD" || exit /b 4
for %%F in (FATADD.SYS FATADD.DLL) do copy /b /y "%PATCH%%%F" "%TARGET%\PATCH\%%F" >nul || exit /b 4
echo First-stage files and installed PATCH are ready.
echo Run "%TARGET%\PATCH\WIN.CMD" to continue Windows Setup.
exit /b 0

:volume
set "VOLUME="
if exist "%~1:\" set "VOLUME=%~1:"
exit /b 0

:snapshot
call :volume %1
if not defined VOLUME exit /b 0
>"%TEMP%\setup-before-%1.txt" echo absent
if exist "%VOLUME%\SETUPLOG.TXT" "%PATCH%HASH.EXE" "%VOLUME%\SETUPLOG.TXT" >"%TEMP%\setup-before-%1.txt" || exit /b 1
exit /b 0

:candidate
call :volume %1
if not defined VOLUME exit /b 0
if not exist "%VOLUME%\SETUPLOG.TXT" exit /b 0
"%PATCH%HASH.EXE" "%VOLUME%\SETUPLOG.TXT" >"%TEMP%\setup-after-%1.txt" || exit /b 1
fc /b "%TEMP%\setup-before-%1.txt" "%TEMP%\setup-after-%1.txt" >nul
if not errorlevel 1 exit /b 0
for %%M in ("FileCopy=Passed" "RootFilesRenamed=OK" "Restart=Passed") do "%SystemRoot%\System32\findstr.exe" /x /c:"%%~M" "%VOLUME%\SETUPLOG.TXT" >nul || exit /b 0
set "SOURCE_MATCH="
for /f "tokens=1,* delims==" %%K in ('call "%SystemRoot%\System32\findstr.exe" /b /c:"FilePath=" "%VOLUME%\SETUPLOG.TXT"') do if /i "%%L"=="%DOSMEDIA%\" set "SOURCE_MATCH=1"
if not defined SOURCE_MATCH exit /b 0
set "FOUND="
for /f "tokens=2 delims==," %%I in ('call "%SystemRoot%\System32\findstr.exe" /b /c:"InstallDir=" "%VOLUME%\SETUPLOG.TXT"') do (
  if defined FOUND (echo Ambiguous installation directory in Setup log.& exit /b 1)
  set "FOUND=%%I"
)
if not defined FOUND exit /b 1
if not "%FOUND:~1,2%"==":\" exit /b 1
if not "%FOUND: =%"=="%FOUND%" exit /b 1
if defined INSTALLED if /i not "%INSTALLED%"=="%FOUND%" (echo Multiple completed installations found.& exit /b 1)
set "INSTALLED=%FOUND%"
exit /b 0

:install_existing
call :configure_installed "%~2" "%~3" "%~4" "%~5"
exit /b %errorlevel%

:configure_installed
setlocal EnableExtensions DisableDelayedExpansion
set "TARGET=%~1"
if not defined TARGET set /p "TARGET=Target installed Windows 95 directory: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%I in ("%TARGET%") do set "TARGET=%%~sI"
if not "%TARGET: =%"=="%TARGET%" (echo Win95 requires a short root without spaces.& exit /b 5)
set "RELEASE=%~2"
if not defined RELEASE set "RELEASE=%~dp0..\..\assets\release"
for %%I in ("%RELEASE%") do set "RELEASE=%%~fI"
set "DOSROOT=%TARGET%"
set "DRVCFG=%~3"
if not defined DRVCFG set "DRVCFG=%~dp0..\common\drvcfg.cmd"
if not "%~4"=="" exit /b 64
set "SYSTEM=%TARGET%\SYSTEM"
set "PATCH=%TARGET%\PATCH"
for %%F in ("%TARGET%\WIN.COM" "%TARGET%\SYSTEM.INI") do if not exist "%%~F" (echo Missing %%~F.& exit /b 2)
for %%F in (rmmcmp95.386 ioscmp95.386 pdbcmp95.386 compat95.sys KRNLEXEC.SYS PIF.EXE INI.EXE MOUSE.DRV INSIGNIA.386 NTVDM64.386) do if not exist "%RELEASE%\%%F" (echo Missing released %%F.& exit /b 3)
if not exist "%~dp0WIN.CMD" exit /b 3
if not exist "%DRVCFG%" exit /b 3
call :find_active_mouse || exit /b 5
if not exist "%MOUSE_PATH%" (echo Active mouse driver is missing.& exit /b 5)
if not exist "%PATCH%\" mkdir "%PATCH%" || exit /b 5
set "WORK=%PATCH%\PREPARE"
mkdir "%WORK%" 2>nul || (echo Existing preparation directory requires inspection.& exit /b 5)
rem Candidate files are new outputs, never backup copies of the installation.
"%RELEASE%\INI.EXE" "%TARGET%\SYSTEM.INI" "%WORK%\SYSTEM.INI" set boot mouse.drv "%DOSROOT%\PATCH\MOUSE.DRV" --occurrence %MOUSE_OCCURRENCE% || goto fail
rem Store only the original INI value, not a backup of any file.
if not exist "%PATCH%\MOUSE.REF" (
  if /i "%MOUSE_PATH%"=="%PATCH%\MOUSE.DRV" (echo Missing mouse reference metadata.& goto fail)
  >"%PATCH%\MOUSE.REF" echo %MOUSE_REF%
  if errorlevel 1 goto fail
)
for %%F in (PIF.EXE INI.EXE INSIGNIA.386 NTVDM64.386 rmmcmp95.386 ioscmp95.386 pdbcmp95.386 KRNLEXEC.SYS compat95.sys MOUSE.DRV) do copy /b /y "%RELEASE%\%%F" "%PATCH%\%%F" >nul || goto fail
copy /b /y "%~dp0WIN.CMD" "%PATCH%\WIN.CMD" >nul || goto fail
copy /b /y "%DRVCFG%" "%PATCH%\DRVCFG.CMD" >nul || goto fail
move /y "%WORK%\SYSTEM.INI" "%TARGET%\SYSTEM.INI" >nul || goto fail
>"%PATCH%\ROOT.DOS" echo %DOSROOT%
if errorlevel 1 goto fail
call "%PATCH%\WIN.CMD" --install || goto fail
rem Retire only the former patch-owned version-table provider.
if exist "%PATCH%\SETVER.EXE" del /q "%PATCH%\SETVER.EXE" || goto fail
if not exist "%PATCH%\TEMP\" mkdir "%PATCH%\TEMP" || goto fail
rmdir "%WORK%" || goto fail
echo External adapters prepared: %PATCH%\WIN.CMD
endlocal
exit /b 0

:find_active_mouse
set "MOUSE_REF="
set "MOUSE_OCCURRENCE="
set "MOUSE_COUNT=0"
set "MOUSE_LIST_OK="
rem Generic INI occurrences include commented entries; policy selects one active row.
for /f "tokens=1,2,3,4 delims=	" %%A in ('call "%RELEASE%\INI.EXE" list "%TARGET%\SYSTEM.INI" 2^>nul ^&^& echo INI_LIST_OK') do (
  if "%%A"=="INI_LIST_OK" set "MOUSE_LIST_OK=1"
  if /i "%%B"=="active" if /i "%%C"=="boot" if /i "%%D"=="mouse.drv" (
    set "MOUSE_OCCURRENCE=%%A"
    set /a MOUSE_COUNT+=1 >nul
  )
)
if not defined MOUSE_LIST_OK exit /b 1
if not "%MOUSE_COUNT%"=="1" (
  echo SYSTEM.INI has no unique active [boot] mouse.drv setting; refusing to select a driver.
  exit /b 1
)
for /f "delims=" %%L in ('call "%RELEASE%\INI.EXE" get "%TARGET%\SYSTEM.INI" boot mouse.drv --occurrence %MOUSE_OCCURRENCE% 2^>nul') do set "MOUSE_REF=%%L"
if not defined MOUSE_REF exit /b 1
if /i "%MOUSE_REF:~0,7%"=="SYSTEM\" (
  set "MOUSE_PATH=%TARGET%\%MOUSE_REF%"
) else if "%MOUSE_REF:\=%"=="%MOUSE_REF%" (
  set "MOUSE_PATH=%SYSTEM%\%MOUSE_REF%"
) else (
  for %%I in ("%MOUSE_REF%") do set "MOUSE_PATH=%%~fI"
)
if /i "%MOUSE_REF%"=="%DOSROOT%\PATCH\MOUSE.DRV" set "MOUSE_PATH=%PATCH%\MOUSE.DRV"
exit /b 0

:fail
echo Preparation failed. No backups were created; completed changes are retained for inspection.
for %%F in (SYSTEM.INI) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
exit /b 5
