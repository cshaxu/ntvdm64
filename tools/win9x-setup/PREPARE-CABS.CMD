@echo off
setlocal EnableExtensions DisableDelayedExpansion
if "%~5"=="" exit /b 64
if not "%~6"=="" exit /b 64
set "MEDIA=%~f1"
set "WORK=%~f2"
set "CAB=%~f3"
set "HASH=%~dp3HASH.EXE"
set "MOUSE=%~f4"
set "INI=%~f5"
if exist "%WORK%" exit /b 3
mkdir "%WORK%\sets" "%WORK%\payload" "%WORK%\catalogs" || exit /b 3
"%CAB%" scan "%MEDIA%" >"%WORK%\scan.tsv" || exit /b 1
findstr /b /c:"cabinet	" "%WORK%\scan.tsv" >"%WORK%\cabs.tsv" || exit /b 1
findstr /i /c:"	mouse.drv	" "%WORK%\scan.tsv" >"%WORK%\requested.tsv" || exit /b 1
findstr /i /r /c:"	layout[0-9]*\.inf	" "%WORK%\scan.tsv" >"%WORK%\catalogues.tsv" || exit /b 1
for /f "usebackq tokens=2-5 delims=	" %%A in ("%WORK%\cabs.tsv") do call :link "%%A" "%%B" "%%C" "%%D" || exit /b 1
for /f "usebackq tokens=2 delims=	" %%A in ("%WORK%\requested.tsv") do call :payload "%%A" || exit /b 1
for %%F in ("%MOUSE%") do set "NEW_BYTES=%%~zF"
set "MOUSE_CONFIGURED="
set /a SERIAL=0 >nul
if "%PROFILE%"=="95" call :windows95 || exit /b 1
for /f "usebackq tokens=2,3 delims=	" %%A in ("%WORK%\catalogues.tsv") do call :catalogue "%%A" "%%B" || exit /b 1
if not defined MOUSE_CONFIGURED exit /b 1
rem Resolve CAB-level metadata only after all payload and LAYOUT edits.
for /f "usebackq tokens=1-3 delims=	" %%A in ("%WORK%\scan.tsv") do if /i "%%A"=="member" if /i "%%C"=="predrv.inf" call :predrv "%%B" "%%C" || exit /b 1
for /d %%A in ("%WORK%\payload\*") do if not exist "%WORK%\sets\%%~nxA" move "%%~fA" "%WORK%\sets\%%~nxA" >nul || exit /b 1
rem Reject circular or stale dependencies before APPLY changes the media.
if exist "%WORK%\expected.tsv" for /f "usebackq tokens=1,2 delims=	" %%A in ("%WORK%\expected.tsv") do call :verify_crc "%%A" "%%B" || exit /b 1
exit /b 0

:info
set "CAB_ID="
set "CAB_INDEX="
set /a FOUND=0 >nul
for /f "usebackq tokens=2-4 delims=	" %%A in ("%WORK%\cabs.tsv") do if /i "%%A"=="%~1" (
  set "CAB_ID=%%B"
  set "CAB_INDEX=%%C"
  set /a FOUND+=1 >nul
)
if not "%FOUND%"=="1" exit /b 1
exit /b 0

:link
if "%~4"=="" exit /b 0
call :info "%~4" || exit /b 1
set /a EXPECTED=%~3+1 >nul
if not "%CAB_ID%"=="%~2" exit /b 1
if not "%CAB_INDEX%"=="%EXPECTED%" exit /b 1
set /a FOUND=0 >nul
for /f "usebackq tokens=5 delims=	" %%A in ("%WORK%\cabs.tsv") do if /i "%%A"=="%~4" set /a FOUND+=1 >nul
if not "%FOUND%"=="1" exit /b 1
exit /b 0

:head
set "HEAD=%~1"
:parent
set "PREVIOUS="
for /f "usebackq tokens=2,5 delims=	" %%A in ("%WORK%\cabs.tsv") do if /i "%%B"=="%HEAD%" set "PREVIOUS=%%A"
if not defined PREVIOUS exit /b 0
set "HEAD=%PREVIOUS%"
goto parent

:payload
call :head "%~1"
if exist "%WORK%\payload\%HEAD%" exit /b 0
"%CAB%" replace "%MEDIA%\%HEAD%" "%WORK%\payload\%HEAD%" --replace mouse.drv "%MOUSE%"
exit /b %errorlevel%

:open_catalogue
call :head "%~1"
set "CAT_ROOT=%HEAD%"
set "CAT_NAME=%~2"
if not exist "%WORK%\catalogs\%CAT_ROOT%" "%CAB%" extract "%MEDIA%\%CAT_ROOT%" "%WORK%\catalogs\%CAT_ROOT%" || exit /b 1
set "INPUT=%WORK%\catalogs\%CAT_ROOT%\files\%CAT_NAME%"
set "CHANGED="
exit /b 0

:windows95
rem The directory disk has no IDE controller. Keep the original PDR in its CAB.
call :open_catalogue PRECOPY1.CAB setupc.inf || exit /b 1
"%INI%" "%INPUT%" "%WORK%\boot.inf" insert-after CmdDelete=win "CmdAdd=win.com,/D:F" || exit /b 1
set "INPUT=%WORK%\setupc.inf"
findstr /v /i /x /l /c:"esdi_506.pdr" "%WORK%\boot.inf" >"%INPUT%" || exit /b 1
goto rebuild

:catalogue
call :open_catalogue "%~1" "%~2" || exit /b 1
"%INI%" list "%INPUT%" --codepage 28591 >"%WORK%\listing.tsv" || exit /b 1
findstr /i /b /r /c:"[0-9][0-9]*	active	SourceDisksFiles	mouse\.drv	" "%WORK%\listing.tsv" >"%WORK%\mouse.tsv"
if errorlevel 2 exit /b 1
if errorlevel 1 exit /b 0
for /f "usebackq tokens=1,5 delims=	" %%A in ("%WORK%\mouse.tsv") do (
  set "OCCURRENCE=%%A"
  set "VALUE=%%B"
  call :catalogue_row || exit /b 1
)

:rebuild
set "SOURCE=%MEDIA%"
if exist "%WORK%\payload\%CAT_ROOT%" set "SOURCE=%WORK%\payload\%CAT_ROOT%"
rem Include every previously edited catalog when rebuilding this cabinet set.
if not exist "%WORK%\catalogs\%CAT_ROOT%\changed.txt" >"%WORK%\catalogs\%CAT_ROOT%\changed.txt" type nul
>>"%WORK%\catalogs\%CAT_ROOT%\changed.txt" echo %CAT_NAME%	%INPUT%
set "REPLACEMENTS="
for /f "usebackq tokens=1,* delims=	" %%A in ("%WORK%\catalogs\%CAT_ROOT%\changed.txt") do call :catalog_arg "%%A" "%%B"
rem CAB.EXE owns output sets. Each intermediate result uses a fresh directory.
set /a SERIAL+=1 >nul
"%CAB%" replace "%SOURCE%\%CAT_ROOT%" "%WORK%\result-%SERIAL%" %REPLACEMENTS% || exit /b 1
if exist "%WORK%\sets\%CAT_ROOT%" (
  rem Move aside only the prior result created by this invocation.
  move "%WORK%\sets\%CAT_ROOT%" "%WORK%\previous-%SERIAL%" >nul || exit /b 1
)
move "%WORK%\result-%SERIAL%" "%WORK%\sets\%CAT_ROOT%" >nul || exit /b 1
exit /b 0

:catalog_arg
set REPLACEMENTS=%REPLACEMENTS% --replace "%~1" "%~2"
exit /b 0

:catalogue_row
setlocal EnableDelayedExpansion
set /a FIELD=0 >nul
set "DISK="
set "BYTES="
for %%V in ("!VALUE:,=" "!") do (
  set /a FIELD+=1 >nul
  if !FIELD!==1 set "DISK=%%~V"
  if !FIELD!==3 set "BYTES=%%~V"
)
endlocal & set "DISK=%DISK%" & set "BYTES=%BYTES%"
set /a MATCHES=0 >nul
for /f "usebackq tokens=2,4 delims=	" %%A in ("%WORK%\requested.tsv") do call :match "%%A" "%%B" || exit /b 1
if not "%MATCHES%"=="1" (echo Unresolved catalog member: %CAT_NAME%/mouse.drv& exit /b 1)
call :info "%MATCH_CAB%" || exit /b 1
set "ORIGINAL_INDEX=%CAB_INDEX%"
call :head "%MATCH_CAB%"
set "NEW_INDEX="
for /f "usebackq tokens=2,5,6 delims=	" %%A in ("%WORK%\payload\%HEAD%\members.tsv") do if /i "%%A"=="mouse.drv" if "%%C"=="%ORIGINAL_INDEX%" set "NEW_INDEX=%%B"
if not defined NEW_INDEX exit /b 1
set /a NEW_DISK=NEW_INDEX+1 >nul
set "MOUSE_CONFIGURED=1"
set /a SERIAL+=1 >nul
setlocal EnableDelayedExpansion
set "NEW_VALUE="
set /a FIELD=0 >nul
for %%V in ("!VALUE:,=" "!") do (
  set "PART=%%~V"
  set /a FIELD+=1 >nul
  if !FIELD!==1 set "PART=!NEW_DISK!"
  if !FIELD!==3 set "PART=!NEW_BYTES!"
  if !FIELD!==4 (
    set "CHECKSUM=!PART!"
    set "NONHEX="
    for /f "delims=0123456789abcdefABCDEF" %%H in ("!CHECKSUM!") do set "NONHEX=1"
    if not defined NONHEX if not "!CHECKSUM:~3,1!"=="" if "!CHECKSUM:~4!"=="" set "PART="
  )
  if !FIELD!==1 (set "NEW_VALUE=!PART!") else set "NEW_VALUE=!NEW_VALUE!,!PART!"
)
"!INI!" "!INPUT!" "!WORK!\layout-!SERIAL!.inf" set "SourceDisksFiles" "mouse.drv" "!NEW_VALUE!" --occurrence "!OCCURRENCE!" --codepage 28591
if errorlevel 1 (endlocal & exit /b 1)
endlocal
set "INPUT=%WORK%\layout-%SERIAL%.inf"
exit /b 0

:match
rem LAYOUT describes the installed system. Me has an identical size and disk number in MINI.
call :head "%~1" || exit /b 1
if /i "%HEAD%"=="MINI.CAB" exit /b 0
if not "%~2"=="%BYTES%" exit /b 0
call :info "%~1" || exit /b 1
set /a NUMBER=CAB_INDEX+1 >nul
if not "%NUMBER%"=="%DISK%" exit /b 0
set /a MATCHES+=1 >nul
set "MATCH_CAB=%~1"
exit /b 0

:predrv
call :open_catalogue "%~1" "%~2" || exit /b 1
set "CRC_SECTION=Setup.CABS.CRC"
"%INI%" list "%INPUT%" --comma-section "%CRC_SECTION%" --codepage 28591 >"%WORK%\crc.tsv" || exit /b 1
rem Pass only validated cabinet leaf names and decimal values to CALL.
findstr /i /c:"	active	" "%WORK%\crc.tsv" >"%WORK%\active.tsv"
if errorlevel 2 exit /b 1
if errorlevel 1 exit /b 0
rem INI emits LF. FINDSTR /X expects CRLF, so check the alphabet and prefix
rem separately. The numeric field must then equal the exact source digest.
findstr /i /r "[^a-z0-9_.	-]" "%WORK%\active.tsv" >nul
if errorlevel 2 exit /b 1
if not errorlevel 1 exit /b 1
findstr /i /v /r /b "[0-9][0-9]*	active	Setup\.CABS\.CRC	[a-z0-9_.-][a-z0-9_.-]*\.cab	[0-9][0-9]*" "%WORK%\active.tsv" >nul
if errorlevel 2 exit /b 1
if not errorlevel 1 (echo Invalid cabinet checksum entry.& exit /b 1)
for /f "usebackq tokens=4,5 delims=	" %%A in ("%WORK%\active.tsv") do call :crc_row "%%A" "%%B" || exit /b 1
if not defined CHANGED exit /b 0
goto rebuild

:crc_row
call :info "%~1" || exit /b 1
call :crc "%MEDIA%\%~1" || exit /b 1
if not "%CRC%"=="%~2" (echo Source checksum mismatch: %~1& exit /b 1)
call :head "%~1"
set "FINAL=%WORK%\sets\%HEAD%\%~1"
if not exist "%FINAL%" set "FINAL=%WORK%\payload\%HEAD%\%~1"
if exist "%FINAL%" call :crc "%FINAL%" || exit /b 1
>>"%WORK%\expected.tsv" echo %~1	%CRC%
if errorlevel 1 exit /b 1
if "%CRC%"=="%~2" exit /b 0
set /a SERIAL+=1 >nul
"%INI%" "%INPUT%" "%WORK%\crc-%SERIAL%.inf" set "%CRC_SECTION%" "%~1" "%CRC%" --comma-section "%CRC_SECTION%" --codepage 28591 || exit /b 1
set "INPUT=%WORK%\crc-%SERIAL%.inf"
set "CHANGED=1"
exit /b 0

:verify_crc
call :head "%~1"
if not exist "%WORK%\sets\%HEAD%\%~1" exit /b 0
call :crc "%WORK%\sets\%HEAD%\%~1" || exit /b 1
if not "%CRC%"=="%~2" (echo Cabinet changed after checksum calculation: %~1& exit /b 1)
exit /b 0

:crc
"%HASH%" --crc32 "%~1" >"%WORK%\crc.txt" || exit /b 1
set /p "CRC="<"%WORK%\crc.txt" || exit /b 1
set /a "CRC=0x%CRC:~-4%" >nul
exit /b %errorlevel%
