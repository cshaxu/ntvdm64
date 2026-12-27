@echo off
node "%~dp0..\..\support\output-path.mjs" output "Z:\ntvdm64\private-drives" || exit /b 2
nasm -f bin test\integration\private-drives\nested-map.asm -o Z:\ntvdm64\private-drives\NESTCHK.COM
exit /b %errorlevel%
