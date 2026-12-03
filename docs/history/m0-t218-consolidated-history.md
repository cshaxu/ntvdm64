# m0-t218 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t218-closure-20260815.md

# M0 T218 Closure — Guest DOS `$Exec` Structural Prerequisites

T218 completed the required source/ABI/failure map before admitting any
execution behavior.  It establishes that `$Exec` remains source-built guest
NTDOS behavior: program classification, COM/MZ loading, MCB allocation,
environment copying, PSP/PDB construction, real-mode register transfer and
guest teardown are not adapter or Bochs implementations.

The map also separates the small host boundaries from their surrounding owner
packages:

- `50:36` is a DEM no-VDD entry notification, not a launcher;
- `50:3C` is DEM PDB/session cleanup, not guest DOS teardown; and
- `54:0B` is a later COMMAND parent-return lifecycle, not a CLI exit-code
  shortcut.

No missing Bochs device, BIOS, PIC, firmware or CPU semantic requirement was
proven.  T219 is admitted as the first-profile guest child-lifecycle package;
it begins with a source-only map of DEM `50:36/3C` and does not implement a
selector or execute a trace.

Evidence: [T218 S1 prerequisite map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/research/t218-s1-guest-dos-exec-prerequisite-map-001.md.txt).

