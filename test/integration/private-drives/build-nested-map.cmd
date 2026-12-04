@echo off
nasm -f bin test\integration\private-drives\nested-map.asm -o build\private-drives\NESTCHK.COM
exit /b %errorlevel%
