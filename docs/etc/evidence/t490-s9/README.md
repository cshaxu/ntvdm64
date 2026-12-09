# T490 S9 configuration-free FATADD acceptance

## Outcome and ownership

P1 removes FATADD.INI, NTVDM_FAT_CONFIG, Storage/Volumes parsing, boot-state
files and their exclusive lock. Private MBR/VBR writes live in the owning
session; ordinary file writes remain persistent. FATADD enumerates admitted
C..Z fixed/removable drives through four existing worker filesystem functions.
The provider alone resolves mapped and ordinary paths. Enumeration does not
recursively scan every drive; sector access retains the existing lazy refresh.

Run16 --resolve-guest-path reuses the existing B drive configuration and
product-root lookup. It opens only an existing path and returns its local short
path, rejecting unsupported output rather than silently converting it. It does
not start a broker or guest. Setup uses that query for source, target and drive
roots, retaining freshness and unique-target checks. There is no second mapping
table or new persistence mechanism. Four existing WINAPI exports are exposed
with their x86 argument decorations; handle operations retain their native
ownership. No mirrored source or original guest was changed or rebuilt.

## Published inputs and verification

Cached full host build and addon build passed before publication. Package
14ACCF4E-725B-4FE6-A264-7507452C8BB4 was double-published to assets/release and
O:/WINNT/SYSTEM32. All 26 host hashes and both FATADD pairs were rechecked.
The Setup ZIP is also published to O:/WINNT/packages. Its final documentation
corrects the required S9 runtime version; all executable/script members are
byte-identical to those used by installation acceptance. See [receipt](result.json).

Native FATADD contracts, DOS multiple-volume I/O, unavailable and duplicate
driver cases, actual Run16 mapped/unmapped path queries, Setup profile and
fresh-target workflow checks passed. Evidence remains in build/t490-s9 and
the private-drives case paths recorded below and in the receipt.

Full has passing evidence for all 35 distinct gates, aggregated without
repeating successful gates: build/t490-s9/full, full-resume, full-remaining,
and the final FATADD Win95 subcase. The first Win95 gate failed before guest
launch because test-copy relocation omitted PATCH/ROOT.DOS; the launcher then
regenerated its PIF with the old path. test/integration/setup/rebase-guest-paths.cmd now
relocates that existing metadata as well, retaining the exact PIF assertion.

The first FATADD Win95 subcase completed its disk witness but timed out waiting
for exit. The isolated retry passed unchanged disk/lifecycle assertions and
exited with the existing accepted Win95 code 1, not normal code 0. Its captured
shutdown screen was an intermediate frame, not evidence of another hang.
Earlier failed attempts remain in the receipt; their cause is not inferred
solely from a later pass. No product code changed after the accepted build.

## Real installation

Original Chinese upgrade media and a qualifying Win31 copy were used only in
owned isolated drives. The initial stage1 run hit its 30-minute observation
deadline at 98%; it is retained as incomplete evidence. The unchanged retry
used the runner's existing 60-minute option and completed successfully.
Actual COM1/2/4 unavailable dialogs were inspected by owner PID and message,
then their real Ignore buttons were selected. No unconditional key loop was used.

- [Stage1](stage1.json): original FileCopy, Detection and Restart markers passed;
  SETUP.CMD returned 0, target PATCH deployed automatically, 790 Windows files
  retained. [Completion image](stage1.png).
- [Stage2](stage2.json): WININIT INI/BAK identity, COMMCTRL rename, VMM32 combining,
  original DMFirstTimeSetup COMPLETE, actual Explorer and fresh USER handle
  passed. The overwritten startup witness was run through original Start/Run.
  [Desktop image](stage2.png).
- [Ordinary relaunch](relaunch.json): a fresh independent instance automatically
  produced a new USER witness and displayed Explorer. [Desktop image](relaunch.png).

Stage2/relaunch observers were stopped only after acceptance evidence, letting
their runners retain files and clean their own runtimes. This verifies startup,
not BIOS reboot or normal guest shutdown. No source installation was altered.
The three owned runtime stages nE52, n0EB and nF55 were removed by their runners.
Installation-key inputs and intermediate key screenshots are not committed.

## Scope and closure

Mirror delta is 0 points / 0 lines. Existing global mirror statistics therefore
remain unchanged. Unrelated Win31 performance records belong to their other
session and are preserved outside this delivery. S9 closes with its containing
commit and push; T490 remains open and no subsequent S is admitted here.
