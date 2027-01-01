@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
set "RESULT=1"
for %%I in ("%~dp0..\..\assets\release") do set "RELEASE=%%~fI"
echo Windows 2.03 patch preparation
echo.
set /p "TARGET=Target Windows 2.03 installation-media directory: "
if not defined TARGET (
  echo No directory entered.
  set "RESULT=64"
  goto done
)
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%F in (SETUP.EXE SETUP.INF KERNEL.EXE USER.EXE GDI.EXE MOUSE.DRV) do if not exist "%TARGET%\%%F" (
  echo Missing original media file: %%F
  set "RESULT=2"
  goto done
)
for %%F in (SETUP.CMD WIN.CMD) do if not exist "%~dp0%%F" (
  echo Tool package is incomplete: %%F
  set "RESULT=3"
  goto done
)
set "FILES=addon.tools\PIF.EXE addon.tools\HASH.EXE ..\SETVER.EXE addon.tools\INI.EXE addon.drivers\PEHOOK16.exe"
for %%F in (%FILES% addon.drivers\MOUSE.DRV) do if not exist "%RELEASE%\%%F" (
  echo Missing released add-on: %RELEASE%\%%F
  set "RESULT=3"
  goto done
)
set "PATCH=%TARGET%\PATCH"
if not exist "%PATCH%\" mkdir "%PATCH%" || (
  echo Could not create "%PATCH%".
  set "RESULT=4"
  goto done
)
if exist "%PATCH%\MOUSE.DRV" (
  "%SystemRoot%\System32\fc.exe" /b "%RELEASE%\addon.drivers\MOUSE.DRV" "%PATCH%\MOUSE.DRV" >nul
  if errorlevel 1 (
    echo Refusing to remove an unrecognised PATCH\MOUSE.DRV.
    set "RESULT=5"
    goto done
  )
  echo Remove: MOUSE.DRV =^> %PATCH%
  del /q "%PATCH%\MOUSE.DRV" || (
    echo Could not remove superseded PATCH\MOUSE.DRV.
    set "RESULT=5"
    goto done
  )
)
if exist "%TARGET%\MOUSE.DRV.BAK" (
  "%SystemRoot%\System32\fc.exe" /b "%RELEASE%\addon.drivers\MOUSE.DRV" "%TARGET%\MOUSE.DRV" >nul
  if errorlevel 1 (
    echo Existing MOUSE.DRV.BAK does not match an already-applied replacement.
    set "RESULT=5"
    goto done
  )
) else (
  echo Replace: MOUSE.DRV =^> %TARGET%
  move /y "%TARGET%\MOUSE.DRV" "%TARGET%\MOUSE.DRV.BAK" >nul || (
    echo Could not preserve original MOUSE.DRV as MOUSE.DRV.BAK.
    set "RESULT=5"
    goto done
  )
  copy /y "%RELEASE%\addon.drivers\MOUSE.DRV" "%TARGET%\MOUSE.DRV" >nul || (
    echo Could not install replacement MOUSE.DRV.
    move /y "%TARGET%\MOUSE.DRV.BAK" "%TARGET%\MOUSE.DRV" >nul 2>nul
    set "RESULT=5"
    goto done
  )
)
copy /b /y "%~dp0..\common\ph16hlpr.cmd" "%PATCH%\ph16hlpr.cmd" >nul || (
  set "RESULT=5"
  goto done
)
for %%F in (SETUP.CMD WIN.CMD) do call :announce_profile "%PATCH%\%%F"
for %%F in (SETUP.CMD WIN.CMD) do copy /y "%~dp0%%F" "%PATCH%\%%F" >nul || (
  echo Could not copy %%F.
  set "RESULT=5"
  goto done
)
for %%F in (PIF.EXE HASH.EXE SETVER.EXE INI.EXE pehook16.exe) do call :announce_profile "%PATCH%\%%F"
for %%F in (%FILES%) do copy /y "%RELEASE%\%%F" "%PATCH%\%%~nxF" >nul || (
  echo Could not copy released %%F.
  set "RESULT=5"
  goto done
)
for %%F in (CONFIG.NT AUTOEXEC.NT SETUP.PIF) do if exist "%PATCH%\%%F" (
  echo Remove: %%F =^> %PATCH%
  del /q "%PATCH%\%%F"
)
if exist "%PATCH%\TEMP\" rmdir "%PATCH%\TEMP" 2>nul
set "RESULT=0"

:done
echo.
echo Patch preparation exit code: %RESULT%
pause
exit /b %RESULT%

:announce_profile
if exist "%~1" (
  echo Replace: %~nx1 =^> %PATCH%
) else (
  echo New: %~nx1 =^> %PATCH%
)
exit /b 0
