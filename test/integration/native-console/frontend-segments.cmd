@echo off
"%~7"
if errorlevel 1 exit /b 74
"%~1" echo ROOT-SHELL-VISIBLE
if errorlevel 1 exit /b 75
command.com /c echo DOS-BEFORE-GUI
if errorlevel 1 exit /b 76
"%~1" --wait "%~6" --spawn-text "%~1"
if not "%errorlevel%"=="37" exit /b 77
call "%~dp0frontend-gui-boundary.cmd" "%~1" "%~2" "%~4.first"
if not "%errorlevel%"=="37" exit /b 79
"%~1" "%~3" --identity BEFORE --id=%~5
if not errorlevel 37 exit /b 80
if errorlevel 38 exit /b 81
"%~1" --wait "%~2" "%~1" --wait "%~2" "%~1" --wait "%~2" "%~1" "%~3" --identity INNER --id=%~5 > "%~4"
set "GUI_RESULT=%errorlevel%"
type "%~4"
echo GUI-SEGMENT-RETURN-%GUI_RESULT%
if not "%GUI_RESULT%"=="37" exit /b 82
"%~1" "%~3" --identity AFTER --id=%~5
if not "%errorlevel%"=="37" exit /b 85
command.com /c echo DOS-AFTER-GUI
if errorlevel 1 exit /b 86
exit /b 37
