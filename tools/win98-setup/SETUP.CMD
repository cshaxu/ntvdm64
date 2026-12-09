@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "OPTIONS= /IS"
set "PREPARE_ONLY="
:options
if "%~1"=="" goto options_done
if /i "%~1"=="--prepare-only" (set "PREPARE_ONLY=1"& shift /1& goto options)
if /i "%~1"=="--skip-crosslink-check" (set "OPTIONS= /IS /IQ"& shift /1& goto options)
echo Unknown Setup option: %1
exit /b 64
:options_done
set "PATCH=%~dp0"
for %%I in ("%PATCH%..") do set "MEDIA=%%~fI"
for %%I in ("%MEDIA%") do set "DOSMEDIA=%%~sI"
if not "%DOSMEDIA: =%"=="%DOSMEDIA%" (echo Setup requires a short media path.& exit /b 2)
set "RUN16="
for /f "delims=" %%I in ('where run16.exe 2^>nul') do if not defined RUN16 set "RUN16=%%I"
if not defined RUN16 (echo run16.exe must be available through PATH.& exit /b 2)
for %%I in ("%RUN16%") do set "RUNTIME=%%~dpI"
if not exist "%RUNTIME%FORCEDOS.EXE" (echo Missing original FORCEDOS.EXE in runtime.& exit /b 2)
if not exist "%RUNTIME%ntvdm.exe" (
  echo Missing NTVDM worker: "%RUNTIME%ntvdm.exe"
  echo Check the runtime installation and Windows Security protection history.
  exit /b 2
)
set "WORK=%PATCH%TEMP"
if not exist "%WORK%\" mkdir "%WORK%" || exit /b 3
>"%WORK%\CONFIG.NT" echo dos=high, umb
>>"%WORK%\CONFIG.NT" echo device=%%SystemRoot%%\system32\himem.sys
>>"%WORK%\CONFIG.NT" echo files=128
>>"%WORK%\CONFIG.NT" echo device=%DOSMEDIA%\PATCH\FATADD.SYS
>>"%WORK%\CONFIG.NT" echo dosonly
>"%WORK%\AUTOEXEC.NT" echo @echo off
>>"%WORK%\AUTOEXEC.NT" echo SET PATH=%DOSMEDIA%;%%SystemRoot%%\system32
>>"%WORK%\AUTOEXEC.NT" echo SET TEMP=%DOSMEDIA%\PATCH\TEMP
>>"%WORK%\AUTOEXEC.NT" echo SET TMP=%DOSMEDIA%\PATCH\TEMP
"%PATCH%PIF.EXE" create "%WORK%\SETUP.PIF" --title "Windows 98 Setup" --program "%DOSMEDIA%\SETUP.EXE" --directory "%DOSMEDIA%\." --arguments "%OPTIONS%" --config "%WORK%\CONFIG.NT" --autoexec "%WORK%\AUTOEXEC.NT" --close-on-exit --w386-max-xms 65535 --w386-flags 0x1003 --nt31-flags 1 || exit /b 4
if defined PREPARE_ONLY exit /b 0
set "PATH=%PATCH%;%PATH%"
set "TEMP=%WORK%"
set "TMP=%TEMP%"
echo Select C:\WINDOWS. If Setup lists SUBST and JOIN, press Esc to continue.
pushd "%MEDIA%" || exit /b 3
"%RUN16%" --wait "%RUNTIME%FORCEDOS.EXE" "%WORK%\SETUP.PIF"
set "RESULT=%errorlevel%"
popd
exit /b %RESULT%
