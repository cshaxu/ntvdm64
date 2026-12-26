# T518 S11 Windows 9x mixed editor experiments

These are targeted observations under build/current/t518s11, separate
from the existing NTDOS tests and from [BIOS checks](t518-s11.md).
Only a private desktop and owned temporary copies of installed disks
were used. The DOS boot pair has SHA256 prefixes 212DCD91 and 1F2FFDE5.
The two 386 drivers are B360FC28 and 05177898. The installed MOUSE.DRV
in each copy matches the release with prefix 372F1E24. No guest system
binary was edited.

The scratch nine.mjs selected the installed guest root COMMAND.COM in two windowed PIF
launches via WIN.INI load and ran the production-input editor controller
via WIN.INI run. The PIF working directory and controller receipts used
the same short path on host O under the allocated slot. The controller
typed the absolute EDIT.EXE A.TXT and EDIT.COM B.TXT commands through
frontend input. Merely creating the two prompt windows or starting the
controller cannot establish a pass.

- nine95a used the S10 reg95 shutdown copy. The welcome dialog obscured
  the native editor. nine95b enabled the existing guest welcome title
  match BBB6D3AD. The Windows 95 desktop showed both editors and the
  native file contained aaaseedA. After request 112 (Ctrl released after
  Save), the second task caption included a suffix after Prompt probe B.
  The original controller called FindWindow with the initial exact
  caption again. See runtime/stall-112.bmp and witness/A.TXT.
- nine95d repeated the Windows 95 case with both HWNDs resolved
  before activation and IsWindow used for exit. The DOS caption became
  Prompt probe B - QBASIC. The keyboard and mouse sequence reached
  the final request 180. Six 78-byte mouse witnesses had maximum absolute
  target errors of 0 horizontally and 3 vertically. A.TXT and B.TXT were
  aaaseedA and bbbseedB. Four frames were captured. Reapplying the
  permanent verifyWindowedText check to runtime/frames.json passed native
  (left 72, top 104, cell width 6). The DOS pair failed the three-cell
  insertion and shifted-seed assertion. The CP437 border appeared as
  repeated DBCS glyphs extending into the first text cell. See
  runtime/dos-before-0.bmp and runtime/dos-after-20.bmp. This observation
  does not isolate which layer selected the display code page.
  Both prompt windows closed, EXITRET.BIN contained FFFF and the guest
  displayed safe power-off (runtime/stall-180.bmp). There was no automatic
  host exit. Keep both the display and exit assertions intact.
- nine98a used DBT46. BOOT.BIN, READY.BIN and 100 frontend key receipts
  were present. runtime/stall-100.bmp shows the Chinese Internet setup
  and modem installation dialogs over the prompts. No complete frame,
  mouse, save or exit verdict is possible. The next fixture needs an
  installed disk with those first-run dialogs completed, or explicit
  handling of the exact known dialogs before driving the editors.

- Windows Me mixed editors remain pending. The DBT47 direct COM test
  did not exercise COMMAND.COM. Its batch test reported Incorrect DOS
  version. The two editor PIFs require working command interpreters.

Stalled probes were externally retired after saving the obstruction,
so their observer status cannot count as a clean exit.
