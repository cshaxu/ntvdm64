@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "RESTORE="
if "%~1"==":restore" set "RESTORE=1"
if not "%~1"=="" if not defined RESTORE exit /b 64
set "BIN=%~dp0..\..\assets\release"
set "MEDIA="
set /p "MEDIA=Windows 3.x installation media folder: "
if not defined MEDIA exit /b 64
pushd "%MEDIA%" || exit /b 2
call :main
set "RC=%errorlevel%"
popd
exit /b %RC%

:main
if not exist SETUP.EXE exit /b 2
for /f "delims=" %%F in ('dir /b /al 2^>nul') do exit /b 2
set "PROFILE="
for /f %%H in ('call "%BIN%\addon.tools\HASH.EXE" "SETUP.EXE"') do (
    if /i %%H==fe998ae116b5549c93c6f25cf6be39b62c1f1b5757a35d2860c0170cc9990c45 set "PROFILE=30"
    if /i %%H==dd5a9288a0267d0476da5b7697963708b27611b10134410496025d6e4f1fd7cb set "PROFILE=31"
    if /i %%H==8e3b3fd7436464e9a98e922e2faac1648e46dfaf1cfd079d5693e34e517a3014 set "PROFILE=32"
)
if not defined PROFILE (echo Unsupported Windows source.& exit /b 2)
set "MOUSE=MOUSE.DRV"
set "SYS=SYSTEM.SRC"
if "%PROFILE%"=="31" set "MOUSE=MOUSE.DR_"
if "%PROFILE%"=="31" set "SYS=SYSTEM.SR_"
set "EDIT=SETUP.INF %SYS% %MOUSE%"
set "ADD=INSIGNIA.386 MLTITASK.386"
if defined RESTORE goto undo
if exist PATCH exit /b 2
for %%F in (%EDIT%) do (
    if not exist %%F exit /b 2
    if exist %%F.BAK exit /b 2
)
for %%F in (%ADD%) do if exist %%F exit /b 2
mkdir PATCH || exit /b 3
call :prepare || goto discard
for %%F in (%EDIT%) do ren %%F %%F.BAK || goto rollback
for %%F in (%EDIT% %ADD%) do move /y PATCH\%%F %%F >nul || goto rollback
call :receipt >PATCH\UNDO.TXT || goto rollback
exit /b 0

:rollback
for %%F in (%ADD%) do if exist %%F del /q %%F
for %%F in (%EDIT%) do if exist %%F.BAK move /y %%F.BAK %%F >nul || exit /b 5
:discard
call :clear ORIGINAL TEMPLATE
exit /b 4

:prepare
for %%F in (%ADD%) do copy /b "%BIN%\addon.drivers\%%F" PATCH\ >nul || exit /b 3
if "%PROFILE%"=="30" (
    "%BIN%\addon.tools\INI.EXE" SETUP.INF PATCH\SETUP.INF insert-after 4:WIN386.EXE 4:INSIGNIA.386 4:MLTITASK.386 || exit /b 4
) else (
    "%BIN%\addon.tools\INI.EXE" SETUP.INF PATCH\SETUP.INF insert-after [windows.system.386] "    1:INSIGNIA.386" "    1:MLTITASK.386" || exit /b 4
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
del PATCH\ORIGINAL PATCH\TEMPLATE
exit /b 0

:receipt
for %%F in (%EDIT% %ADD% SETUP.INF.BAK %SYS%.BAK %MOUSE%.BAK) do "%BIN%\addon.tools\HASH.EXE" %%F || exit /b 4
exit /b 0

:undo
if not exist PATCH\UNDO.TXT exit /b 2
for %%F in (%EDIT% %ADD% CHECK.TXT) do if exist PATCH\%%F exit /b 2
call :receipt >PATCH\CHECK.TXT || goto mismatch
"%SystemRoot%\System32\fc.exe" /b PATCH\UNDO.TXT PATCH\CHECK.TXT >nul || goto mismatch
del PATCH\CHECK.TXT
rem Keep the patched set until every original has its old name back.
for %%F in (%EDIT% %ADD%) do move /y %%F PATCH\ >nul || goto recover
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
for %%F in (%EDIT% %ADD%) do if exist PATCH\%%F move /y PATCH\%%F %%F >nul || exit /b 5
exit /b 4
