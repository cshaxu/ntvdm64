@echo off
setlocal
if not exist build\private-drives\setup-addon mkdir build\private-drives\setup-addon
if errorlevel 1 exit /b %errorlevel%
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x86 -host_arch=x64 >nul
if errorlevel 1 exit /b %errorlevel%
cl /nologo /TC /MT /W4 /WX /wd4191 /O2 /LD test\integration\private-drives\fat-addon.c /Fobuild\private-drives\setup-addon\fat-addon.obj /Febuild\private-drives\setup-addon\FATADD.DLL /link /EXPORT:FatInit=_FatInit@0 /EXPORT:FatDispatch=_FatDispatch@0
if errorlevel 1 exit /b %errorlevel%
cl /nologo /TC /MT /W4 /WX /wd4191 /O2 test\integration\private-drives\fat-addon-contract.c /Fobuild\private-drives\setup-addon\fat-addon-contract.obj /Febuild\private-drives\setup-addon\fat-addon-contract.exe
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\fat-addon.asm -o build\private-drives\setup-addon\FATADD.SYS
if errorlevel 1 exit /b %errorlevel%
nasm -f bin test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTIDOS.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DLAUNCH_WINDOWS test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTIWIN.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -I test/observation/ test\integration\private-drives\multivol-win.asm -o build\private-drives\setup-addon\MULTIPM.EXE
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DEXPECT_NO_DRIVER test\integration\private-drives\multivol-dos.asm -o build\private-drives\setup-addon\MULTINOD.COM
if errorlevel 1 exit /b %errorlevel%
nasm -f bin -DENABLE_INT13_ADDON -DVIRTUAL_DOS_BOOT -DVIRTUAL_BOOT_METADATA -DVERIFY_FAT_WRITES -DSETUP_SKIP_SCAN test\integration\private-drives\setup-observer.asm -o build\private-drives\DRVSETUP.COM
exit /b %errorlevel%
