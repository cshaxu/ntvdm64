# T490 S3 version service and launcher review

Status: S3 P1 verification complete; delivered by the containing commit.
S2 is independently delivered in c12c0d98e. The neighboring input identities
are recorded in [neighbor-inputs.json](neighbor-inputs.json).

## Original contract and selected import

Original guest SETVER device.asm documents DOSDATA:005D as the version-table
pointer. Original DOS msproc.asm selects a table entry during EXEC and assigns
PDB_Version; getset.asm $Get_Version reads that PSP field for AH30. In contrast,
msdisp.asm scct_5 returns the fixed native version for AX3306. These original
guest sources are read-only evidence; none are modified or rebuilt.

The neighboring COMPAT95 init/startup change registers WIN.COM, VMM32.VXD and
WININIT.EXE as 7.0 through the existing table, and handles AX3306 consistently
with the process's AH30 selection. Registration rejects an existing table
before committing vectors. The review must establish register/FLAGS behavior
and rejection without partial installation; source inspection alone is not
runtime acceptance.

Only the version-service and optional FATADD launcher changes are selected.
The neighboring DOSROOT, Setup/CAB integration and Setup launch modes are not
imported. The released original SETVER and winnt.zip remain unchanged. Only
the obsolete Win95 PATCH copy and CONFIG dependency are retired.
This is a bounded version-query service, not a claim of complete DOS7 API
support or Setup completion. Win95's existing natural-exit-code1 boundary
remains accepted explicitly; desktop success is not reported as exit0.

## Targeted evidence

- build/t490-s3/profile1: PIF generation refused the excessive test path;
  the new assertions were not reached. This is not a version-service failure.
- build/t490-s3/profile2: passed the four launch configurations, repeated
  selection, missing FATADD DLL/INI rejection, child environment and exit-code
  preservation, original file preservation, and uninstall. run16 is a shim;
  this test does not prove real DOS loading.
- run-dos-version.ps1 uses original DOS EXEC to run identical authored query
  bytes under selected and unselected names. The first attempt launched the
  VXD-named probe through host classification and did not execute it; its
  missing witness is retained. The explicit DOS EXEC parent removes that
  unrelated host-extension boundary from the version-table contract test.
- The authored probe records AH30 and AX3306 registers/FLAGS and COMPAT95
  presence in a mapped directory. Native, installed and existing-table cases
  are compared. In versions3 the imported handler returned FLAGS 0x7003,
  versus native 0x7203, even for CONTROL.COM. It forwarded live interrupt
  handler FLAGS (IF cleared on INT entry) to the native handler, then copied
  that result to the caller frame. The correction forwards the original
  caller frame FLAGS to the native AX3306 handler; it does not force IF on.
  versions4 passed all12 cases with driver SHA256
  2925CC0789E495B2BA62B6047E368D5502856A9BB69249948DA36F9EFCDA5048.
  All selected names report7.0; CONTROL retains native values, including
  AX3306's original registers/FLAGS. Loading original SETVER first rejects
  COMPAT95 installation and retains native queries in all four names.
  This is candidate evidence, not yet final published-package acceptance.

Cached full build passed and package7F1E1F63-06B8-47E6-8D48-4183CB4C9917
was published to both established locations, with32 file hashes verified.
The first Full passed guest-media and all four desktop gates (Win3.0 enhanced,
Win3.1 standard/enhanced, Win95), then stopped before running the new version
probe because its input check used `path` for the older COMPAT95 manifest's
`name` entries. The gate now resolves those names relative to the source
directory, as the existing publication checker does. The same product package
continues with only the failed and unexecuted30 gates; the five passes remain
valid. This test correction does not require a new product build/publication.

The real APPLY/UNAPPLY four-profile test passed, including removal of an
existing patch-owned SETVER copy and preservation of original Windows files.
The separate repeated-install test initially rejected pre-existing .BAK files
copied from the source installation before executing APPLY. It now records
their hashes and requires that every step preserve the exact set and contents,
while still rejecting newly created backups. No existing backup is deleted
to satisfy the test. Its fresh retry is recorded separately.
No mirror change or original guest change is part of this batch.

## Final delivery

Full35/35 passed: five retained initial passes plus30 final-package gates.
The repeated installation test passed all four steps and preserved both
existing backup files. Addon publication validates11 drivers and8 utilities,
including rejection/recovery paths. The [receipt](result.json) records the
32 publication hashes,13 matching source identities and all gate results.
The original failure and the wrapper retry preparation failures remain in
build/t490-s3; neither is counted as product acceptance. No new mirror
difference, original guest rebuild or guest archive modification occurred.
