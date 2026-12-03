# Owner-directed publication-directory retirement

## Request and scope

On 2026-12-03 the owner requested complete removal of the old root directory,
integration of independent reports into appropriate books chapters, and two
new tail-of-queue candidates for the preserved guest I/O patch and five defects.
This documentation/tool-input relocation does not change the active product
packet, guest bytes, host implementation or published runtime package.

## Method and result

The [retained-record index](historical-audits/README.md) describes selection and
the complete per-file migration manifest. The move used a private Git index;
the shared staging area was not used. Seven selected test inputs were relocated; six are byte-identical and one
changes only its relative include path. The existing EDIT test consumer also
rebases its include. Historical record bytes and hashes are retained without
rewriting old measurements. Git attributes preserve frozen evidence and selected
test bytes at their new paths; obsolete old-root attribute rules were removed.
Current consumer paths and document links were
updated. Unreferenced generated output was retired to existing Git history.

## Verification

[Machine-readable receipt](artifacts-retirement.json) records the results.
The retired root is absent. Of 18,859 original tracked files, 9,084 were
relocated and 9,775 retired (595.18 MiB of old output). 9,077 retained files are
byte-identical; six report/live-document integrations and one relative include
rebasing account for the remaining seven. Seven selected test inputs now live
under test. All 8,174 checked live documentation/book links resolved at the
identity sweep; final documentation gates also pass.

The two new queued candidates remain last in their requested order; the
five original bug statements transferred intact from TODO. The source snapshot
and per-file original hashes remain in the migration manifest.

Both `tools/build-fixtures.cmd x86 wow-edit-contracts` and
`tools/build-fixtures.cmd x86 guest-api` build successfully. The first build
caught a missing transitive EDIT header; moving that original header and
rebasing both includes fixed the relocation error. All 16 tabstop combinations
pass. No original guest, runtime package or host source was modified here.

## Retained wordbreak test boundary

The six old wordbreak cases yield two passes and four failures. Compiling the
pre-move source and header from the recorded Git snapshot and linking the same
current production object reproduces every output and exit code exactly.
The old fixture expects ordinal 535, while the current XP `wowusr.h` defines
`FUN_WOWWORDBREAKPROC` as 537; its guest-procedure marker cases also enter a
different route than the old assumptions. This proves relocation equivalence,
not correctness or successful migration of the historical test contract to XP.
The failing expectations were not changed to force a pass. Separate test
contract reconciliation is recorded in TODO; no product bug is inferred from
this fixture alone.

Documentation governance, its self-test, relative-link verification and diff
whitespace checks pass. The work used a private move index and did not stage or
commit other sessions' changes. Frozen evidence retains historical paths as
observations, not live dependencies. No new archive backup was created.
