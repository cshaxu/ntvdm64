# Repository cleanup

Owner requested removal of obsolete repository entrypoints, dead tests, stale
proposals, duplicate historical material and abandoned build copies on 2026-12-01.
This is housekeeping; it does not change product or original guest behavior.

## Completed source-tree cleanup

- Removed root QUEUE.md, TODO.md, ROADMAP.md and RESEARCH-PROJECT.md. They describe
  superseded pre-governance/Bochs research and included broken authority pointers.
  Current authorities remain docs/states and docs/design; Git retains the old text.
- Removed four integration fixtures for retired T95/T194 tools. Each fixture
  reads an absent script; none has a current build/test caller. These are not
  failing product regressions and were not part of Full.
- Moved eight closed/superseded proposals from proposals to task-prefixed historical records, retaining
  their requirements and historical results. Updated relative links, including
  outgoing links in moved documents. Queue order and active task are unchanged.
- Consolidated 250 byte-identical historical data/log copies (1,151,983 bytes).
  [Alias map](repository-cleanup-aliases.json) preserves each removed path,
  SHA256, size and surviving canonical file. Historical JSON receipts are not
  rewritten; their retired paths resolve through this map. Original sources,
  media, binaries, archives and narrative evidence were excluded.
- Earlier tools cleanup removed 76 obsolete scripts (370,505 bytes), retaining
  current build/publication, Full, architecture checks and Windows patch tools.

## Evidence boundaries

File age or lack of a literal name reference is not sufficient for deletion.
Runtime tests, current source audits, current packet evidence, original mirrors,
released assets, winnt.zip and user installations are unchanged by this cleanup.
Different report content is retained even when filenames and sizes look similar.
The 392 historical closure files are not classified as garbage: closure facts
remain history, while the active packet and queue retain their own single owners.

Local build cleanup and final structural verification are recorded below. build/.ninja and build/.ccache are persistent and are not deletion targets.

## Archived proposal index

- [proposal-bop-internal-dependency-closure-001](../../history/m0-td-retired-proposal-bop-internal-dependency-closure-001.md)
- [proposal-cross-process-broker-closure-001](../../history/m0-td-retired-proposal-cross-process-broker-closure-001.md)
- [proposal-mvdm-host-support-reintegration-001](../../history/m0-td-retired-proposal-mvdm-host-support-reintegration-001.md)
- [proposal-rebootstrap-historical-interface-adapter-recovery-001](../../history/m0-td-retired-proposal-rebootstrap-historical-interface-adapter-recovery-001.md)
- [proposal-softpc-pre-bop-startup-continuity-001](../../history/m0-td-retired-proposal-softpc-pre-bop-startup-continuity-001.md)
- [proposal-unconnected-mirror-diff-cleanup-001](../../history/m0-td-retired-proposal-unconnected-mirror-diff-cleanup-001.md)
- [proposal-win31-window-appearance-001](../../history/m0-td-retired-proposal-win31-window-appearance-001.md)
- [proposal-cpu40-package-stage-observation-001](../../history/m0-td-retired-proposal-cpu40-package-stage-observation-001.md)

## Closed T484 repository copy

build/c6 was removed through Clear-BuildOutput.ps1 after its exact inventory
and process checks: 33,362 files, 1,006,118,565 bytes. Of 27,542 non-build
files, 4,143 differed from Git objects only by CRLF/LF. The only 11 unmatched
files were obsolete generated addon EXEs and their receipt; no unique source
remained. No Git metadata or links were found. Inventory identity:
4733CEE93641EC1ADE4C95FA8F66C5ABA49F489CC9EA239659EEC0EF14139BDC.

The consolidated evidence aliases were rehashed after deletion: all 250 old
paths resolve to canonical files with their recorded SHA256. git diff --check
passed. Product build/runtime gates were not rerun for this housekeeping change.

## Closed-task output cleanup and final verification

Removed all 1,216 reviewed T480-T484 directories through the existing cleanup
owner: 329,340 files, 30,478,915,382 bytes. Combined with c6, this removes
362,702 local files and 31,485,033,947 bytes (29.32 GiB).
[Aggregate receipt](repository-cleanup-build.json) retains per-task totals and
the detailed cleanup receipt identity. All reviewed target paths are absent.

Persistent caches, current T485, user installations and separately owned or
unclassified build roots remain. This is not a claim that all build residue
is disposable or that every historical document should be removed.
Documentation governance, alias hashes and git diff --check passed. No product
rebuild/release was needed. Owner subsequently authorized unified audit and submission with S24; the containing integration commit records this cleanup.
