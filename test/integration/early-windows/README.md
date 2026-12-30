# Windows 1.01 and 2.03 on NTDOS

L3 owns both the real installation and the installation script contracts.
Each version has independent media, output and cleanup. Extract the original
ZIP, apply the kit, run PATCH\SETUP.CMD, then start the installed
PATCH\WIN.CMD twice. The two choices require fresh normal and DOSONLY
sessions. After SETUP and media removal, the ordinary session uses the
original install and the refusal session takes a private writable copy
from this run. Each WIN.CMD refreshes its own launcher paths. Both
leases drain before cleanup. Script contracts also switch modes in place.
Both scripts accept RUN16 for the isolated observer and use PATH
by default. Keep script failure and user-file preservation cases here.

XPROOF and YPROOF use fixed host images. The DOS stub appends an X or Y
to an initially empty DOS.OK. Require X, XX, then XXY after keyboard,
File/Run and 64-bit launches under DOSONLY. Check for late host receipts
through exit. Normal mode must produce both native proofs and no DOS
bytes. Rebuild only with the explicit maintainer refresh of the two
host PROOF.EXE images. No test-time assembler or linker is needed.

See the [test plan](../../README.md#installed-windows-sources).
