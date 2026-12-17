@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
rem Like the other Setup packages, use the media directory directly.
set "PATCH=%~dp0"
for %%I in ("%PATCH%..") do set "MEDIA=%%~fI"
for %%I in ("%MEDIA%") do set "DOSMEDIA=%%~sI"
if not "%DOSMEDIA: =%"=="%DOSMEDIA%" (echo Installation media requires a short path.& exit /b 2)
for %%F in (PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM WIN.CMD DRVCFG.CMD W9XFAT.SYS W9XFAT.DLL) do if not exist "%PATCH%%%F" (echo Missing setup payload: %%F& exit /b 2)
if not exist "%MEDIA%\SETUP.EXE" exit /b 2
for %%F in (w9xcore.sys w9xcore.386 W9XFAT.SYS W9XFAT.DLL w9xlfn.386 W9XLFN.DLL w9xtimer.386 W9XTIMER.DLL) do call :check_image %%F || exit /b 2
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
>>"%WORK%\CONFIG.NT" echo device=%DOSMEDIA%\PATCH\W9XFAT.SYS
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
rem Only retire the launch profile after the installed PATCH is ready.
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%TEMP%\%%F" (
  del /q "%TEMP%\%%F"
  if exist "%TEMP%\%%F" (echo Could not remove "%TEMP%\%%F".& exit /b 4)
)
rmdir "%TEMP%" 2>nul
echo First-stage files and installed PATCH are ready.
echo Run "%TARGET%\PATCH\WIN.CMD" to continue Windows Setup.
exit /b 0

:check_image
set "DIGEST="
for /f "delims=" %%H in ('""%PATCH%HASH.EXE" "%PATCH%%1""') do set "DIGEST=%%H"
if not defined DIGEST exit /b 1
findstr /i /l /x /c:"%1 %DIGEST%" "%PATCH%W9XSET.TXT" >nul
exit /b %errorlevel%

:configure_installed
setlocal EnableExtensions DisableDelayedExpansion
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%I in ("%TARGET%") do set "TARGET=%%~sI"
if not "%TARGET: =%"=="%TARGET%" (echo Windows requires a short root without spaces.& exit /b 5)
set "RELEASE=%PATCH%."
for %%I in ("%RELEASE%") do set "RELEASE=%%~fI"
set "DRVCFG=%PATCH%DRVCFG.CMD"
set "PATCH=%TARGET%\PATCH"
for %%F in ("%TARGET%\WIN.COM" "%TARGET%\COMMAND.COM" "%TARGET%\SYSTEM.INI") do if not exist "%%~F" (echo Missing %%~F.& exit /b 2)
for %%F in (w9xcore.386 w9xlfn.386 W9XLFN.DLL w9xtimer.386 W9XTIMER.DLL w9xcore.sys KRNLEXEC.SYS PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM INSIGNIA.386 MLTITASK.386) do if not exist "%RELEASE%\%%F" (echo Missing released %%F.& exit /b 3)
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
set "FILES=PIF.EXE INI.EXE LOCALE.EXE NLSSET.COM INSIGNIA.386 MLTITASK.386 KRNLEXEC.SYS WIN.CMD DRVCFG.CMD w9xcore.sys w9xcore.386 W9XFAT.SYS W9XFAT.DLL w9xlfn.386 W9XLFN.DLL w9xtimer.386 W9XTIMER.DLL"
set "OLD=SETVER.EXE COMPAT95.SYS RMMCMP95.386 IOSCMP95.386 PDBCMP95.386 FATCMP95.SYS FATCMP95.DLL LFNCMP95.386 LFNCMP95.DLL TMRCMP98.386 TMRCMP98.DLL"
if exist "%RELEASE%\LOGO.SYS" set "FILES=%FILES% LOGO.SYS"
set "NEWVMD="
mkdir "%WORK%\old" || goto fail
for %%F in (%FILES%) do (
  copy /b "%RELEASE%\%%F" "%WORK%\%%F" >nul || goto fail
  fc /b "%RELEASE%\%%F" "%WORK%\%%F" >nul || goto fail
)
>"%WORK%\ROOT.DOS" echo %DOSROOT%
if errorlevel 1 goto fail
set "FILES=%FILES% ROOT.DOS"
for %%F in (%OLD% %FILES%) do if exist "%PATCH%\%%F" call :owned %%F || goto fail
call "%DRVCFG%" "%TARGET%\SYSTEM.INI" "%WORK%\SYSTEM.INI" "%RELEASE%\INI.EXE" install "%DOSROOT%" "on=w9xlfn.386;on=INSIGNIA.386;on=MLTITASK.386;on=w9xcore.386;on=w9xtimer.386" || goto fail
call :prepare_mouse || goto fail
if not exist "%PATCH%\TEMP\" mkdir "%PATCH%\TEMP" || goto fail
rem No launcher can run while PREPARE exists. Leave identical files in place.
for %%F in (%OLD% %FILES%) do if exist "%WORK%\%%F.take" (
  move "%PATCH%\%%F" "%WORK%\old\%%F" >nul || goto rollback
)
for %%F in (%FILES%) do if not exist "%WORK%\%%F.keep" (
  move /-y "%WORK%\%%F" "%PATCH%\%%F" <nul >nul || goto rollback
  if exist "%WORK%\%%F" goto rollback
)
if exist "%WORK%\VMD.VXD" (
  move /-y "%WORK%\VMD.VXD" "%TARGET%\SYSTEM\VMD.VXD" <nul >nul || goto rollback
  if exist "%WORK%\VMD.VXD" goto rollback
  set "NEWVMD=1"
)
move /y "%WORK%\SYSTEM.INI" "%TARGET%\SYSTEM.INI" >nul || goto rollback
call :discard || exit /b 5
echo External adapters prepared: %PATCH%\WIN.CMD
exit /b 0

:owned
if exist "%PATCH%\%1\" exit /b 1
if exist "%WORK%\%1" (
  fc /b "%WORK%\%1" "%PATCH%\%1" >nul && (type nul >"%WORK%\%1.keep" & exit /b 0)
)
rem Only a known previous release can be replaced or retired.
"%RELEASE%\HASH.EXE" "%PATCH%\%1" >"%WORK%\hash.txt" || exit /b 1
set "DIGEST="
set /p "DIGEST="<"%WORK%\hash.txt"
if not defined DIGEST exit /b 1
findstr /i /x /l /c:"rem previous %1 %DIGEST%" "%~f0" >nul || (echo Unrecognized PATCH file: %1& exit /b 1)
type nul >"%WORK%\%1.take"
exit /b %errorlevel%

:rollback
if defined NEWVMD move "%TARGET%\SYSTEM\VMD.VXD" "%WORK%\VMD.VXD" >nul || exit /b 5
for %%F in (%FILES%) do if not exist "%WORK%\%%F" (
  move "%PATCH%\%%F" "%WORK%\%%F" >nul || exit /b 5
)
for %%F in (%OLD% %FILES%) do if exist "%WORK%\old\%%F" (
  if exist "%PATCH%\%%F" exit /b 5
  move "%WORK%\old\%%F" "%PATCH%\%%F" >nul || exit /b 5
)
:fail
call :discard
exit /b 5

:discard
for %%F in (%FILES% VMD.VXD SYSTEM.INI mouse.ini mouse.txt hash.txt) do if exist "%WORK%\%%F" del /q "%WORK%\%%F"
for %%F in (%FILES% %OLD%) do (
  if exist "%WORK%\old\%%F" del /q "%WORK%\old\%%F"
  if exist "%WORK%\%%F.take" del /q "%WORK%\%%F.take"
  if exist "%WORK%\%%F.keep" del /q "%WORK%\%%F.keep"
)
rmdir "%WORK%\old" || exit /b 1
rmdir "%WORK%" || exit /b 1
exit /b 0

:prepare_mouse
rem Only the standard boot driver and this exact virtual mouse pair need VMD.
rem Missing or ambiguous bindings are not ours to replace.
"%RELEASE%\INI.EXE" get "%WORK%\SYSTEM.INI" boot mouse.drv >"%WORK%\mouse.txt" 2>nul
if errorlevel 2 goto mouse_done
if errorlevel 1 exit /b 1
>>"%WORK%\mouse.txt" echo(|| exit /b 1
findstr /i /l /x /c:"mouse.drv" "%WORK%\mouse.txt" >nul || goto mouse_done
"%RELEASE%\INI.EXE" get "%WORK%\SYSTEM.INI" 386Enh mouse >"%WORK%\mouse.txt" 2>nul
if errorlevel 2 goto mouse_done
if errorlevel 1 exit /b 1
>>"%WORK%\mouse.txt" echo(|| exit /b 1
set "VMD=*vmd"
if exist "%RELEASE%\VMD.VXD" set "VMD=VMD.VXD"
if /i "%VMD%"=="VMD.VXD" findstr /i /l /x /c:"*vmd" /c:"VMD.VXD" "%WORK%\mouse.txt" >nul && goto bind_vmd
findstr /i /r /x /c:"\*vmouse[ 	]*,[ 	]*msmouse\.vxd" "%WORK%\mouse.txt" >nul || goto mouse_done
:bind_vmd
if /i "%VMD%"=="VMD.VXD" if not exist "%TARGET%\SYSTEM\VMD.VXD" copy /b "%RELEASE%\VMD.VXD" "%WORK%\VMD.VXD" >nul || exit /b 1
"%RELEASE%\INI.EXE" "%WORK%\SYSTEM.INI" "%WORK%\mouse.ini" set 386Enh mouse %VMD% || exit /b 1
move /y "%WORK%\mouse.ini" "%WORK%\SYSTEM.INI" >nul || exit /b 1
:mouse_done
del /q "%WORK%\mouse.txt"
exit /b 0

rem previous COMPAT95.SYS 25FC74898172385AA63D0A04463A4F9356711401BE083A65033F1FF96CC9562D
rem previous COMPAT95.SYS 7A6A68626B51B718381C6442C00AAFF1C8EFACA57EE529FE7B26C697B5104DF9
rem previous FATCMP95.DLL 9FCC5E66DD91D7852F920F288EFC23A2E788F3084E08307FBF3FB76FC1F7180D
rem previous FATCMP95.DLL D8AD8DC17400D0FA0D8F2F3FD0F69C966A152DCB970ABE3143094CBCB76821C7
rem previous FATCMP95.SYS F944960D5B2CA60D7AAECA6FB68636E58513C8AD244C0B8932BF92B86AAC829B
rem previous IOSCMP95.386 F68907351CDB2B04D300AB62ADDCDF7553AFC8B4D185D819C11E65E54B78B1A4
rem previous LFNCMP95.386 CA6A9213F0FA85AC3D65EBBB67C857D420971EFDDF1B2613B4E8CE813AD18D81
rem previous LFNCMP95.386 F3357D4A8BE8354CBD4DBDA3D323301C77530397E3639ECA778C5BFE46607023
rem previous LFNCMP95.DLL 7B58D88313D011DD67B4234387227F6F6376030CDD73C191B80E23E27308535D
rem previous LFNCMP95.DLL B0800EFFCFCCFC600104164F688F47DED2201216F6D11AB96B67D251F489DB29
rem previous PDBCMP95.386 ED3D29EC6D67418C2997183D7ECC1CC289B2179001ACDBAE6ECC4A95494A0489
rem previous RMMCMP95.386 A13A74A1BF0E57CFAA496368EED6C06FE7AC6CD946079BDFC721C9C6A79A7F2C
rem previous RMMCMP95.386 CCC8D6F93FF6E4A29938567C800D328CDDE8097F5E1A3E99C44A2D4352D17663
rem previous TMRCMP98.386 5A8C5C26552CDFB3B083835B004A54A8DE1E2D823344520B23AFDC5221A30CFE
rem previous TMRCMP98.DLL F8422E4F2530C96EB8810A94C93CAF72AA6A9424D61005CE9A327038DC634A93
rem previous WIN.CMD 4430C2E9C478EB7608218B7F14DB57537E1B76822B22343DF9668F124B11978B
rem previous WIN.CMD E40EC0A65DB1AAB71B03241551873C81F5AE29F657381E0E407AE878CA48A4AF
rem previous DRVCFG.CMD 72986A1330C6C2B0C88CB9915F536C7FCA9A6FF745A5FA756C9521E2B922E087
rem previous DRVCFG.CMD 55D55248EAD9B717A4CF93F6B340458EDCB7E5FF9FB39D1F7175B198C7419843
rem previous SETVER.EXE 3F31A33A1D3C77906E6FC509D7A1152F122892C02BBF060E541F34DD85258EAB
rem previous w9xcore.sys 807C0EB2171CEECBB67F3B25A4153D494F6FB63852AADFD8CD211713B9191E46
rem previous w9xcore.386 31020C77B353BA7660453FCE4896E3162D5965F07EAF842631E11BD9489DD955
rem previous WIN.CMD E8A3B8B85A75969756969D0BA0895187B0809EF6CED6B40F9FA9CD747462CE4F
