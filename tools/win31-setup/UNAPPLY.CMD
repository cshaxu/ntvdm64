@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (echo This script does not accept arguments.& exit /b 64)
set "TARGET="
set /p "TARGET=Target prepared Windows 3.1 installation-media copy: "
if not defined TARGET exit /b 64
for %%I in ("%TARGET%") do set "TARGET=%%~fI"
for %%F in (MOUSE.DR_) do if not exist "%TARGET%\%%F.BAK" (echo Missing backup: %%F.BAK& exit /b 2)
for %%F in (MOUSE.DR_) do copy /y "%TARGET%\%%F.BAK" "%TARGET%\%%F" >nul || exit /b 5
for %%F in (MOUSE.DR_) do del /q "%TARGET%\%%F.BAK" || exit /b 5
for %%F in (SETUP.CMD WIN.CMD DRVCFG.CMD PIF.EXE INI.EXE INSIGNIA.386 MLTITASK.386 NTVDM64.386 MULTITSK.386 KRNLEXEC.SYS SFTCON.SYS) do if exist "%TARGET%\PATCH\%%F" del /q "%TARGET%\PATCH\%%F" || exit /b 5
rem Older packages staged HASH.EXE. Only remove a verified release copy.
if exist "%TARGET%\PATCH\HASH.EXE" (
  fc /b "%TARGET%\PATCH\HASH.EXE" "%~dp0..\..\assets\release\HASH.EXE" >nul 2>nul
  if not errorlevel 1 del /q "%TARGET%\PATCH\HASH.EXE"
)
if exist "%TARGET%\PATCH\TEMP\" rmdir "%TARGET%\PATCH\TEMP" 2>nul
if exist "%TARGET%\PATCH\" rmdir "%TARGET%\PATCH" 2>nul
echo Windows 3.1 media restored.
exit /b 0
