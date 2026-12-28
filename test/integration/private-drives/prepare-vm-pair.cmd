@echo off
node "%~dp0..\..\support\output-path.mjs" output "%~f1" "%~f2" || exit /b 2
setlocal
if not exist "%~1\.private-drives-test-owner" exit /b 2
set "MODE=VM"
if "%~3"=="native" set "MODE=VMN"
if "%~6"=="host" set "MODE=%MODE%H"
set "PARENT="
if "%~4"=="exec" set "PARENT=-DPAIR_EXEC_PARENT"
set "DOSMODE="
if "%~5"=="noumb" set "DOSMODE=high"
if "%~5"=="low" set "DOSMODE=low"
if defined DOSMODE (
 findstr /v /i /b /c:"dos=" "%~1\PATCH\CONFIG.NT" >"%~1\PATCH\CONFIG.MAP"
 if errorlevel 1 exit /b 1
 >>"%~1\PATCH\CONFIG.MAP" echo dos=%DOSMODE%
 copy /b /y "%~1\PATCH\CONFIG.MAP" "%~1\PATCH\CONFIG.NT" >nul
 if errorlevel 1 exit /b 1
)
call test\integration\setup\build-dos-identity.cmd "%~2\pair" "%~1"
if errorlevel 1 exit /b 1
nasm -f bin -DPRIVATE_DRIVE_PAIR %PARENT% "-DW31_INSTALL='%~1'" build\.ninja\dos-identity\controller.asm -o "%~2\pair\controller.exe"
if errorlevel 1 exit /b 1
assets\release\PIF.EXE show "%~1\DOSPRMPT.PIF" >"%~2\pair-pif.txt"
if errorlevel 1 exit /b 1
set "FLAGS="
for /f "usebackq tokens=1,2 delims==" %%A in ("%~2\pair-pif.txt") do if "%%A"=="W386.FLAGS" set "FLAGS=%%B"
if not defined FLAGS exit /b 1
set /a "FLAGS=(FLAGS & ~8) | 2" >nul
set "PARENT_FILES="
if defined PARENT set "PARENT_FILES=VMPA.COM VMPB.COM"
node tools\build\stage-dos.mjs "%~1" "%~2\pair" "%MODE%A.COM" "%MODE%B.COM" %PARENT_FILES% || exit /b 1
for %%R in (A B) do (
 if defined PARENT (
  copy /b /y "%~2\pair\%MODE%%%R.COM" "%~2\pair\%%RAPP.COM" >nul
  if errorlevel 1 exit /b 1
  copy /b /y "%~2\pair\%%RAPP.COM" "%~1\%%RAPP.COM" >nul
  if errorlevel 1 exit /b 1
  copy /b /y "%~2\pair\VMP%%R.COM" "%~2\pair\%%R.COM" >nul
 ) else (
  copy /b /y "%~2\pair\%MODE%%%R.COM" "%~2\pair\%%R.COM" >nul
 )
 if errorlevel 1 exit /b 1
 copy /b /y "%~2\pair\%%R.COM" "%~1\%%R.COM" >nul
 if errorlevel 1 exit /b 1
 >"%~1\%%R.BAT" echo @echo off
 >>"%~1\%%R.BAT" echo %%R.COM
 >>"%~1\%%R.BAT" echo if errorlevel 1 goto failed
 >>"%~1\%%R.BAT" echo echo OK^>"%~1\PATCH\%%R.RET"
 >>"%~1\%%R.BAT" echo goto done
 >>"%~1\%%R.BAT" echo :failed
 >>"%~1\%%R.BAT" echo echo BAD^>"%~1\PATCH\%%R.ERR"
 >>"%~1\%%R.BAT" echo :done
 copy /b /y "%~1\%%R.BAT" "%~2\pair\%%R.BAT" >nul
 if errorlevel 1 exit /b 1
 copy /b /y "%~1\DOSPRMPT.PIF" "%~1\ID%%R.PIF" >nul
 if errorlevel 1 exit /b 1
 assets\release\PIF.EXE update "%~1\ID%%R.PIF" --title "Identity %%R" --directory "%~1" --arguments "" --close-on-exit --w386-flags %FLAGS%
 if errorlevel 1 exit /b 1
)
exit /b 0
