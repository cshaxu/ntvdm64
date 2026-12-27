@echo off
"%~1" "%~3" --identity BEFORE --id=%~5
if not errorlevel 37 exit /b 80
if errorlevel 38 exit /b 81
"%~1" --wait "%~2" "%~1" --wait "%~2" "%~1" --wait "%~2" "%~1" "%~3" --identity INNER --id=%~5 > "%~4"
set "GUI_RESULT=%errorlevel%"
type "%~4"
echo GUI-SEGMENT-RETURN-%GUI_RESULT%
if not "%GUI_RESULT%"=="37" exit /b 82
"%~1" "%~3" --identity AFTER --id=%~5
exit /b %errorlevel%
