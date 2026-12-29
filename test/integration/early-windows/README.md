# Windows 1.01 and 2.03 on NTDOS

L3 owns both the real installation and the installation script contracts.
Each version has independent media, output and cleanup. Extract the original
ZIP, apply the kit, run PATCH\SETUP.CMD, then start the installed
PATCH\WIN.CMD twice. The two choices require fresh normal and DOSONLY
sessions. Both scripts accept RUN16 for the isolated observer and use PATH
by default. Keep script failure and user-file preservation cases here.

See the [test plan](../../README.md#installed-windows-sources).
