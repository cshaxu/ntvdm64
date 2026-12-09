@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "TARGET=%~1"
if not defined TARGET set /p "TARGET=Target prepared Windows 98 media directory: "
if not defined TARGET exit /b 64
if not "%~2"=="" exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
set "PATCH=%TARGET%\PATCH"
for %%F in (HASH.EXE CABORIG.TXT CABNEW.TXT) do if not exist "%PATCH%\%%F" (echo Missing recovery metadata: %%F& exit /b 2)
set "WORK=%PATCH%\RESTORE"
mkdir "%WORK%" 2>nul || exit /b 3
rem Validate every backup and adapted cabinet before restoring the first file.
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABORIG.TXT") do call :verify "%TARGET%\%%I.BAK" "%%H" || goto fail
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABNEW.TXT") do call :verify "%TARGET%\%%I" "%%H" || goto fail
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABORIG.TXT") do (
  copy /b /y "%TARGET%\%%I.BAK" "%TARGET%\%%I" >nul || goto fail
  call :verify "%TARGET%\%%I" "%%H" || goto fail
)
for /f "usebackq tokens=1,2 delims=|" %%H in ("%PATCH%\CABORIG.TXT") do del /q "%TARGET%\%%I.BAK" || goto fail
del /q "%WORK%\hash.txt"
rmdir "%WORK%" || exit /b 5
for %%F in (HASH.EXE CABORIG.TXT CABNEW.TXT PIF.EXE FATADD.SYS FATADD.DLL SETUP.CMD README.md) do if exist "%PATCH%\%%F" del /q "%PATCH%\%%F" || exit /b 5
echo Windows 98 cabinets restored. Unrelated PATCH contents are retained.
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%PATCH%\TEMP\%%F" del /q "%PATCH%\TEMP\%%F" || exit /b 5
if exist "%PATCH%\TEMP\" rmdir "%PATCH%\TEMP" 2>nul
rmdir "%PATCH%" 2>nul
exit /b 0
:verify
"%PATCH%\HASH.EXE" "%~1" >"%WORK%\hash.txt" || exit /b 1
set "DIGEST="
set /p "DIGEST="<"%WORK%\hash.txt"
if /i not "%DIGEST%"=="%~2" (echo File changed or backup invalid: %~1& exit /b 1)
exit /b 0
:fail
echo Restore failed; original backups and recovery metadata are retained.
if exist "%WORK%\hash.txt" del /q "%WORK%\hash.txt"
rmdir "%WORK%" 2>nul
exit /b 4
