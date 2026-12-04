@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Installed in the source PATCH. FATADD.INI describes the existing guest volumes.
set "PATCH=%~dp0"
for %%I in ("%PATCH%..") do set "MEDIA=%%~fI"
set "GUEST=%~1"
if not defined GUEST set /p "GUEST=Installation-media directory as seen by DOS: "
if not defined GUEST exit /b 64
if not "%GUEST:~1,2%"==":\" exit /b 2
if not "%GUEST: =%"=="%GUEST%" (echo Guest media requires a short path.& exit /b 2)
set "DOSMEDIA=%GUEST%"
if "%DOSMEDIA:~-1%"=="\" set "DOSMEDIA=%DOSMEDIA:~0,-1%"
set "OPTIONS="
if not "%~2"=="" (
  if /i not "%~2"=="--skip-scandisk" exit /b 64
  set "OPTIONS= /IS"
)
if not "%~3"=="" if /i not "%~3"=="--prepare-only" exit /b 64
if not "%~4"=="" exit /b 64
for %%F in (PIF.EXE INI.EXE HASH.EXE INSTALL.CMD WIN.CMD DRVCFG.CMD FATADD.SYS FATADD.DLL FATADD.INI) do if not exist "%PATCH%%%F" (echo Missing setup payload: %%F& exit /b 2)
if not exist "%MEDIA%\SETUP.EXE" exit /b 2
set "VOLUME="
for /f "delims=" %%V in ('call "%PATCH%INI.EXE" get "%PATCH%FATADD.INI" Volumes "%GUEST:~0,1%" 2^>nul') do set "VOLUME=%%V"
if not defined VOLUME (echo Source drive is not configured in FATADD.INI.& exit /b 2)
for %%I in ("%VOLUME%\%GUEST:~3%\.") do if /i not "%%~fI"=="%MEDIA%" (echo Guest source path does not identify this media directory.& exit /b 2)
set "RUN16="
for /f "delims=" %%I in ('where run16.exe 2^>nul') do if not defined RUN16 set "RUN16=%%I"
if not defined RUN16 (echo run16.exe must be available through PATH.& exit /b 2)
for %%I in ("%RUN16%") do set "RUNTIME=%%~dpI"
if not exist "%RUNTIME%FORCEDOS.EXE" (echo Missing original FORCEDOS.EXE in runtime.& exit /b 2)
set "WORK=%PATCH%SETUPCFG"
mkdir "%WORK%" 2>nul || (echo Existing setup configuration staging requires inspection.& exit /b 3)
set "RESULT=4"
>"%WORK%\CONFIG.NT" echo dos=high, umb
>>"%WORK%\CONFIG.NT" echo device=%%SystemRoot%%\system32\himem.sys
>>"%WORK%\CONFIG.NT" echo files=128
>>"%WORK%\CONFIG.NT" echo device=%DOSMEDIA%\PATCH\FATADD.SYS
>>"%WORK%\CONFIG.NT" echo dosonly
>"%WORK%\AUTOEXEC.NT" echo @echo off
>>"%WORK%\AUTOEXEC.NT" echo SET PATH=%GUEST%;%%SystemRoot%%\system32
>>"%WORK%\AUTOEXEC.NT" echo SET TEMP=%DOSMEDIA%\PATCH\TEMP
>>"%WORK%\AUTOEXEC.NT" echo SET TMP=%DOSMEDIA%\PATCH\TEMP
"%PATCH%PIF.EXE" create "%WORK%\SETUP.PIF" --title "Windows 95 Setup" --program "%DOSMEDIA%\SETUP.EXE" --directory "%DOSMEDIA%\." --arguments "%OPTIONS%" --config "%PATCH%CONFIG.NT" --autoexec "%PATCH%AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1 || goto cleanup
if not exist "%PATCH%TEMP\" mkdir "%PATCH%TEMP" || goto cleanup
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do move /y "%WORK%\%%F" "%PATCH%%%F" >nul || goto cleanup
set "RESULT=0"
:cleanup
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
rmdir "%WORK%" 2>nul
if not "%RESULT%"=="0" exit /b %RESULT%
if /i "%~3"=="--prepare-only" exit /b 0
set "NTVDM_FAT_CONFIG=%PATCH%FATADD.INI"
set "PATH=%PATCH%;%PATH%"
set "TEMP=%PATCH%TEMP"
set "TMP=%TEMP%"
rem Capture existing logs so a canceled run cannot select an unchanged old install.
set "LETTERS=A B C D E F G H I J K L M N O P Q R S T U V W X Y Z"
for %%D in (%LETTERS%) do call :snapshot %%D || exit /b 3
pushd "%MEDIA%" || exit /b 3
"%RUN16%" --wait "%RUNTIME%FORCEDOS.EXE" "%PATCH%SETUP.PIF"
set "RESULT=%errorlevel%"
popd
echo Setup launcher returned %RESULT%. This alone does not establish completed file copying.
rem Original Setup's restart can disconnect the launcher; its code is diagnostic.
set "INSTALLED="
for %%D in (%LETTERS%) do call :candidate %%D || exit /b 3
if not defined INSTALLED (echo No fresh completed installation was identified.& exit /b 3)
set "GUEST=%INSTALLED%"
call :volume %GUEST:~0,1%
if not defined VOLUME (echo Installed drive is not configured in FATADD.INI.& exit /b 3)
for %%I in ("%VOLUME%\%GUEST:~3%") do set "TARGET=%%~fI"
for %%F in (WININIT.EXE WININIT.INI) do if not exist "%TARGET%\%%F" (echo Incomplete first-stage installation: missing %%F.& exit /b 3)
call "%PATCH%INSTALL.CMD" "%TARGET%" "%PATCH%." "%GUEST%" "%PATCH%DRVCFG.CMD" || exit /b 4
for %%F in (FATADD.SYS FATADD.DLL FATADD.INI) do copy /b /y "%PATCH%%%F" "%TARGET%\PATCH\%%F" >nul || exit /b 4
echo First-stage files and installed PATCH are ready.
echo Run "%TARGET%\PATCH\WIN.CMD" to continue Windows Setup.
exit /b 0

:volume
set "VOLUME="
for /f "delims=" %%V in ('call "%PATCH%INI.EXE" get "%PATCH%FATADD.INI" Volumes "%~1" 2^>nul') do set "VOLUME=%%V"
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
