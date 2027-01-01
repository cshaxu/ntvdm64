@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "RESTORE="
if "%~1"==":restore" set "RESTORE=1"
if not "%~1"=="" if not defined RESTORE exit /b 64
set "BIN=%~dp0..\..\assets\release"
set "MEDIA="
set /p "MEDIA=Windows installation media folder: "
if not defined MEDIA exit /b 64
set "MEDIA=%MEDIA:"=%"
pushd "%MEDIA%" || exit /b 2
call :main
set "RC=%errorlevel%"
popd
exit /b %RC%

:main
if not exist SETUP.EXE exit /b 2
for /f "delims=" %%F in ('dir /b /al 2^>nul') do exit /b 2
if exist PATCH if not defined RESTORE exit /b 3
set "PROFILE="
if not exist SETUP.INF if exist *.CAB goto cabinets
if exist SYSTEM.SR_ if exist MOUSE.DR_ set "PROFILE=31"
if exist SYSTEM.SRC if exist MOUSE.DRV (
    if defined PROFILE exit /b 2
    for /f "delims=" %%L in ('findstr /i /x /l /c:"[windows.system.386]" /c:"4:WIN386.EXE" SETUP.INF') do (
        if /i "%%L"=="4:WIN386.EXE" (set "PROFILE=30") else set "PROFILE=32"
    )
)
if not defined PROFILE (echo Unsupported Windows source.& exit /b 2)
set "MOUSE=MOUSE.DRV"
set "SYS=SYSTEM.SRC"
if "%PROFILE%"=="31" set "MOUSE=MOUSE.DR_"
if "%PROFILE%"=="31" set "SYS=SYSTEM.SR_"
set "EDIT=SETUP.INF %SYS% %MOUSE%"
set "ADD=INSIGNIA.386 MLTITASK.386"
if defined RESTORE goto undo
for %%F in (%EDIT%) do (
    if not exist %%F exit /b 2
    if exist %%F.BAK exit /b 2
)
for %%F in (%ADD%) do if exist %%F exit /b 2
mkdir PATCH || exit /b 3
call :prepare || goto discard
for %%F in (%EDIT%) do ren %%F %%F.BAK || goto rollback
for %%F in (%EDIT%) do move /y PATCH\%%F %%F >nul || goto rollback
call :receipt >PATCH\UNDO.TXT || goto rollback
exit /b 0

:rollback
for %%F in (%EDIT%) do if exist %%F.BAK move /y %%F.BAK %%F >nul || exit /b 5
:discard
call :clear DISKS ORIGINAL TEMPLATE
exit /b 4

:prepare
for %%F in (%ADD%) do copy /b "%BIN%\addon.drivers\%%F" PATCH\ >nul || exit /b 3
set "DISK=8"
set "FROM=PATCH"
if "%PROFILE%"=="30" set "FROM=.\PATCH"
if "%PROFILE%"=="32" set "DISK=D"
"%BIN%\addon.tools\INI.EXE" SETUP.INF PATCH\DISKS insert-after [disks] "%DISK%=%FROM%,Patch,INSIGNIA.386" || exit /b 4
if "%PROFILE%"=="30" (
    "%BIN%\addon.tools\INI.EXE" PATCH\DISKS PATCH\SETUP.INF insert-after 4:WIN386.EXE %DISK%:INSIGNIA.386 %DISK%:MLTITASK.386 || exit /b 4
) else (
    "%BIN%\addon.tools\INI.EXE" PATCH\DISKS PATCH\SETUP.INF insert-after [windows.system.386] "    %DISK%:INSIGNIA.386" "    %DISK%:MLTITASK.386" || exit /b 4
)
if "%PROFILE%"=="32" (
    copy /b "%BIN%\addon.drivers\MOUSE.DRV" PATCH\ >nul || exit /b 4
    copy /b %SYS% PATCH\ORIGINAL >nul || exit /b 4
) else (
    "%BIN%\addon.tools\SZDD.EXE" "%BIN%\addon.drivers\MOUSE.DRV" PATCH\%MOUSE% || exit /b 4
    "%SystemRoot%\System32\expand.exe" %SYS% PATCH\ORIGINAL >nul || exit /b 4
)
"%BIN%\addon.tools\INI.EXE" PATCH\ORIGINAL PATCH\TEMPLATE insert-after [386Enh] device=INSIGNIA.386 device=MLTITASK.386 || exit /b 4
if "%PROFILE%"=="32" (
    copy /b PATCH\TEMPLATE PATCH\%SYS% >nul || exit /b 4
) else (
    "%BIN%\addon.tools\SZDD.EXE" PATCH\TEMPLATE PATCH\%SYS% || exit /b 4
)
del PATCH\DISKS PATCH\ORIGINAL PATCH\TEMPLATE
exit /b 0

:receipt
for %%F in (%EDIT% PATCH\INSIGNIA.386 PATCH\MLTITASK.386 SETUP.INF.BAK %SYS%.BAK %MOUSE%.BAK) do "%BIN%\addon.tools\HASH.EXE" %%F || exit /b 4
exit /b 0

:undo
if not exist PATCH\UNDO.TXT exit /b 2
for %%F in (%EDIT% CHECK.TXT) do if exist PATCH\%%F exit /b 2
call :receipt >PATCH\CHECK.TXT || goto mismatch
"%SystemRoot%\System32\fc.exe" /b PATCH\UNDO.TXT PATCH\CHECK.TXT >nul || goto mismatch
del PATCH\CHECK.TXT
rem Keep the patched set until every original has its old name back.
for %%F in (%EDIT%) do move /y %%F PATCH\ >nul || goto recover
for %%F in (%EDIT%) do ren %%F.BAK %%F || goto recover
call :clear
exit /b %errorlevel%

:clear
for %%F in (%EDIT% %ADD% UNDO.TXT %*) do if exist PATCH\%%F del /q PATCH\%%F
rd PATCH 2>nul
exit /b 0

:mismatch
del PATCH\CHECK.TXT
echo Modified backup or driver.
exit /b 4

:recover
for %%F in (%EDIT%) do if not exist %%F.BAK ren %%F %%F.BAK || exit /b 5
for %%F in (%EDIT%) do if exist PATCH\%%F move /y PATCH\%%F %%F >nul || exit /b 5
exit /b 4

:cabinets
if exist WINSETUP.BIN if exist WIN95_03.CAB set "PROFILE=95"
if exist W98SETUP.BIN if exist CATALOG4.CAB (
    if defined PROFILE exit /b 2
    set "PROFILE=98"
)
if exist W9XSETUP.BIN if exist BASE2.CAB (
    if defined PROFILE exit /b 2
    set "PROFILE=ME"
)
if exist PRECOPY1.CAB if not defined PROFILE (echo Unsupported Windows cabinet layout.& exit /b 2)
set "TARGET=%CD%"
set "PATCH=%CD%\PATCH"
set "WORK=%PATCH%\WORK"
set "HASH=%BIN%\addon.tools\HASH.EXE"
if defined RESTORE goto cab_restore
mkdir PATCH || exit /b 3
for %%F in (W9XTIMER.386 W9XLFN.386 INSIGNIA.386 MLTITASK.386) do copy /b "%BIN%\addon.drivers\%%F" PATCH\ >nul || goto cab_fail
call :prepare_cabs "%TARGET%" "%WORK%" "%BIN%\addon.tools\CAB.EXE" "%BIN%\addon.drivers\MOUSE.DRV" "%BIN%\addon.tools\INI.EXE" || goto cab_fail
>"%PATCH%\CABORIG.TXT" type nul
>"%PATCH%\CABNEW.TXT" type nul
for /d %%G in ("%WORK%\sets\*") do for %%F in ("%%~fG\*.CAB") do call :record "%%~fF" || goto cab_fail
for %%I in ("%PATCH%\CABORIG.TXT") do if %%~zI==0 goto cab_fail
rd /s /q "%WORK%"
if exist "%WORK%" goto cab_fail
for /f "usebackq tokens=2 delims=|" %%F in ("%PATCH%\CABNEW.TXT") do (
  ren "%%F" "%%F.BAK" || goto cab_rollback
  move /-y "PATCH\%%F" "%%F" <nul >nul || goto cab_rollback
)
exit /b 0

:cab_rollback
call :cab_restore
exit /b 4

:cab_fail
rd /s /q "%PATCH%"
exit /b 4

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
"%BIN%\addon.tools\HASH.EXE" "%~1" >"%WORK%\hash.txt" || exit /b 1
set "DIGEST="
set /p "DIGEST="<"%WORK%\hash.txt"
if not defined DIGEST exit /b 1
exit /b 0

:cab_restore
for %%F in (CABORIG.TXT CABNEW.TXT) do if not exist "%PATCH%\%%F" (echo Missing recovery metadata: %%F& exit /b 2)
rem Reject empty, malformed or unpaired lists before moving any cabinet.
for %%F in (CABORIG.TXT CABNEW.TXT) do (
  for %%I in ("%PATCH%\%%F") do if %%~zI==0 goto fail
  findstr /i /r /v /x "[0-9a-f][0-9a-f]*|[a-z0-9_.-][a-z0-9_.-]*\.cab" "%PATCH%\%%F" >nul
  if errorlevel 2 goto fail
  if not errorlevel 1 goto fail
)
set /a COUNT=0 >nul
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABORIG.TXT") do call :check "%%I" "%%H" || goto fail
for /f "usebackq tokens=2 delims=|" %%I in ("%PATCH%\CABNEW.TXT") do set /a COUNT-=1 >nul
if not "%COUNT%"=="0" goto fail
rem A single same-volume move restores the original and consumes its backup.
rem Already restored or never reached rows are verified but need no move.
for /f "usebackq tokens=2 delims=|" %%I in ("%PATCH%\CABORIG.TXT") do (
  if exist "%TARGET%\%%I.BAK" move /y "%TARGET%\%%I.BAK" "%TARGET%\%%I" >nul || goto fail
  if exist "%PATCH%\%%I" del /q "%PATCH%\%%I" || goto fail
)
if "%PROFILE%"=="ME" if exist "%PATCH%\VMD.VXD" del /q "%PATCH%\VMD.VXD"
for %%F in (INSIGNIA.386 MLTITASK.386 w9xlfn.386 w9xtimer.386 CABORIG.TXT CABNEW.TXT) do if exist "%PATCH%\%%F" (
  del /q "%PATCH%\%%F"
  if exist "%PATCH%\%%F" exit /b 5
)
echo Windows cabinets restored. Unrelated PATCH contents are retained.
rd "%PATCH%" 2>nul
exit /b 0

:check
set "NEW="
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABNEW.TXT") do if /i "%%I"=="%~1" (
  if defined NEW exit /b 1
  set "NEW=%%H"
)
if not defined NEW exit /b 1
set "OLD=%~2"
if "%OLD:~63,1%"=="" exit /b 1
if "%NEW:~63,1%"=="" exit /b 1
if not "%OLD:~64%%NEW:~64%"=="" exit /b 1
set "FOUND="
for /f "usebackq tokens=2 delims=|" %%I in ("%PATCH%\CABORIG.TXT") do if /i "%%I"=="%~1" (
  if defined FOUND exit /b 1
  set "FOUND=1"
)
set /a COUNT+=1 >nul
if exist "%PATCH%\%~1" call :verify "%PATCH%\%~1" "%NEW%" || exit /b 1
if not exist "%TARGET%\%~1.BAK" goto original
call :verify "%TARGET%\%~1.BAK" "%~2" || exit /b 1
if not exist "%TARGET%\%~1" exit /b 0
call :verify "%TARGET%\%~1" "%NEW%" "%~2"
exit /b %errorlevel%
:original
call :verify "%TARGET%\%~1" "%~2"
exit /b %errorlevel%

:verify
set "DIGEST="
for /f "delims=" %%H in ('""%HASH%" "%~1""') do set "DIGEST=%%H"
if not defined DIGEST exit /b 1
if /i "%DIGEST%"=="%~2" exit /b 0
if /i "%DIGEST%"=="%~3" exit /b 0
echo File changed or backup invalid: %~1
exit /b 1
:fail
echo Restore failed. Keep the remaining backups and recovery metadata for retry.
exit /b 4

:prepare_cabs
setlocal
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
set "ADD="
set "MOUSE_CONFIGURED="
set /a SERIAL=0 >nul
if exist "%MEDIA%\PRECOPY1.CAB" call :setup_files || exit /b 1
for /f "usebackq tokens=2,3 delims=	" %%A in ("%WORK%\catalogues.tsv") do call :catalogue "%%A" "%%B" || exit /b 1
if not defined MOUSE_CONFIGURED exit /b 1
rem Resolve CAB-level metadata only after all payload and LAYOUT edits.
for /f "usebackq tokens=1-3 delims=	" %%A in ("%WORK%\scan.tsv") do if /i "%%A"=="member" if /i "%%C"=="predrv.inf" call :predrv "%%B" "%%C" || exit /b 1
for /d %%A in ("%WORK%\payload\*") do if not exist "%WORK%\sets\%%~nxA" move "%%~fA" "%WORK%\sets\%%~nxA" >nul || exit /b 1
rem Reject circular or stale dependencies before APPLY changes the media.
if exist "%WORK%\expected.tsv" for /f "usebackq tokens=1,2 delims=	" %%A in ("%WORK%\expected.tsv") do call :verify_crc "%%A" "%%B" || exit /b 1
if not defined ADD exit /b 1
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
set "CHAIN=%HEAD%"
set "DELTA=--changed-only"
rem A second pass over the same set needs the entire chain as its input.
for /f "usebackq tokens=2 delims=	" %%F in ("%WORK%\catalogues.tsv") do call :shared_chain "%%F"
"%CAB%" replace "%MEDIA%\%CHAIN%" "%WORK%\payload\%CHAIN%" %DELTA% --replace mouse.drv "%MOUSE%"
exit /b %errorlevel%

:shared_chain
call :head "%~1"
if /i "%HEAD%"=="%CHAIN%" set "DELTA="
exit /b 0

:open_catalogue
call :head "%~1"
set "CAT_ROOT=%HEAD%"
set "CAT_NAME=%~2"
if not exist "%WORK%\catalogs\%CAT_ROOT%" call :extract_catalogues || exit /b 1
set "INPUT=%WORK%\catalogs\%CAT_ROOT%\files\%CAT_NAME%"
set "CHANGED="
exit /b 0

:extract_catalogues
set "NAMES="
findstr /i /r /c:"	layout[0-9]*\.inf	" /c:"	setupc\.inf	" /c:"	predrv\.inf	" "%WORK%\scan.tsv" >"%WORK%\inf.tsv" || exit /b 1
for /f "usebackq tokens=2,3 delims=	" %%A in ("%WORK%\inf.tsv") do call :include_catalogue "%%A" "%%B"
"%CAB%" extract "%MEDIA%\%CAT_ROOT%" "%WORK%\catalogs\%CAT_ROOT%" %NAMES%
exit /b %errorlevel%

:include_catalogue
call :head "%~1"
if /i "%HEAD%"=="%CAT_ROOT%" set "NAMES=%NAMES% %~2"
exit /b 0

:setup_files
set "ADD=W9XTIMER.386 W9XLFN.386 INSIGNIA.386 MLTITASK.386"
set "VMOUSE=*vmd"
findstr /i /b /r /c:"member	[^	]*	vmd\.vxd	" "%WORK%\scan.tsv" >nul
if errorlevel 2 exit /b 1
if errorlevel 1 (
  copy /b "%~dp0VMD.VXD" "%PATCH%\VMD.VXD" >nul || exit /b 1
  set "VMOUSE=VMD.VXD"
  set "ADD=%ADD% VMD.VXD"
)
set "COPY=NewWin.Shared"
if "%PROFILE%"=="ME" set "COPY=NewWin.Shared, NewWin.Mapi, Intro_Files"
call :open_catalogue PRECOPY1.CAB setupc.inf || exit /b 1
rem Only extend the original CopyFiles list when SETUP actually runs these sections.
findstr /i /x /l /c:"CopyFiles = %COPY%" "%INPUT%" >nul || exit /b 1
findstr /i /x /l /c:"UpdateInis = Setup.Init.Inis" "%INPUT%" >nul || exit /b 1
"%INI%" "%INPUT%" "%WORK%\dest.inf" insert-after [DestinationDirs] VDM.Files=11 || exit /b 1
"%INI%" "%WORK%\dest.inf" "%WORK%\copy.inf" set SetupNewWIN CopyFiles "%COPY%, VDM.Files" --codepage 28591 || exit /b 1
"%INI%" "%WORK%\copy.inf" "%WORK%\init.inf" insert-after [Setup.Init.Inis] "system.ini,386Enh,,\"device=W9XTIMER.386\"" "system.ini,386Enh,,\"device=W9XLFN.386\"" "system.ini,386Enh,,\"device=INSIGNIA.386\"" "system.ini,386Enh,,\"device=MLTITASK.386\"" "system.ini,386Enh,,\"mouse=%VMOUSE%\"" || exit /b 1
set "INPUT=%WORK%\init.inf"
if "%PROFILE%"=="95" (
  "%INI%" "%WORK%\init.inf" "%WORK%\boot.inf" insert-after CmdDelete=win "CmdAdd=win.com,/D:F" || exit /b 1
  findstr /v /i /x /l /c:"esdi_506.pdr" "%WORK%\boot.inf" >"%WORK%\setupc.inf" || exit /b 1
  set "INPUT=%WORK%\setupc.inf"
)
>>"%INPUT%" echo(
>>"%INPUT%" echo [VDM.Files]
for %%F in (%ADD%) do >>"%INPUT%" echo %%F
goto rebuild

:source_files
set "ROWS="
for %%F in (%ADD%) do call :source_row "%PATCH%\%%F"
"%INI%" "%INPUT%" "%WORK%\drivers.inf" insert-after [SourceDisksFiles] %ROWS% || exit /b 1
set "INPUT=%WORK%\drivers.inf"
set "CHANGED=1"
exit /b 0

:source_row
set "ROWS=%ROWS% %~nx1=0,PATCH,%~z1"
exit /b 0

:catalogue
call :open_catalogue "%~1" "%~2" || exit /b 1
if defined ADD if /i "%~2"=="layout.inf" call :source_files || exit /b 1
"%INI%" list "%INPUT%" --codepage 28591 >"%WORK%\listing.tsv" || exit /b 1
findstr /i /b /r /c:"[0-9][0-9]*	active	SourceDisksFiles	mouse\.drv	" "%WORK%\listing.tsv" >"%WORK%\mouse.tsv"
if errorlevel 2 exit /b 1
if errorlevel 1 if defined CHANGED goto rebuild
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
"%CAB%" replace "%SOURCE%\%CAT_ROOT%" "%WORK%\result-%SERIAL%" --changed-only %REPLACEMENTS% || exit /b 1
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
