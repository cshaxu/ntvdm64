# T485 S22 current mirror census review

Question: which differences actually remain against the fixed XP SP1 tree,
and which original conditional bodies can legitimately be excluded?

Input HEAD is d6b847247f0aa733c7a25bf8b1ede29f44d96fd0. Original Git objects
come from a2f6d7c93aa4f11efc51147566d5961c59a8ef89 in the local XP repository.
Read raw blobs, not checkout-normalized content. The current source scan is
read-only and has not restored or approved any remaining functional difference.

## Verified identities

The scan covers3088 tracked paths:1340 non-guest originals,1746 guest originals,
and two project-owned README divergence registers. The READMEs are metadata,
not original mirror files. All1746 guest files are byte-identical to pinned XP.
Non-guest byte-identical count is801. Original blob mappings resolve within
the fixed tree; no migration-source baseline mismatch was found.

Of1340 non-guest current hashes,1339 match the old census. The sole stale row
is softpc.new/host/src/nt_event.c. Delivered S16 P10 commit0423d6372 restores
ExitVDM before Console cancellation. Its current SHA256 is
20a7cc40807da0157d84717ac35be572ed0b5fe719e04d9f2f668e769e0dfdb8.
S16 closure already accounts for the extra point and unchanged line count;
the per-file CSV still carries the pre-P10 hash and112 rather than113 points.
This is register drift, not a new source change in S22.
The CSV row has now been reconciled to the delivered hash and113 points.

## Exclusion proof

The first conservative pass retains unmatched errors in the diff. Conditional
ancestry/arm identity and exact original logical-line anchors are then checked.
Recognized CPU profile guard aliases serve only to locate the original branch;
the changed guard itself remains counted. Original diagnostic errors are
original source, not a license to mask arbitrary surrounding code. Replacement
branch-body whitespace is excluded with that body; diagnostic line directives
remain measured. No blanket newline normalization hides byte differences.

Two old file-specific masks are not valid conditional exclusions:

- softpc.new/host/src/sim32.c: original275-313 is unconditional emulator
  memory-change notification. The local CCPU guard does not make that original
  omission an original excluded branch.
- softpc.new/obj.vdm/ntvdm.c: original243-249 initializes TEB VDM version state
  unconditionally. The local MONITOR guard is an adaptation, not original
  conditional-body evidence.

Both remain fully counted and enter S23's ordered semantic review. This does
not yet decide whether the code can be restored on the modern host. No runtime
claim follows from a lexical mask or a missing compile consumer.

## Progress and delivery boundary

Discovery and refined pairing outputs live under build/t485-s22. Their logs,
PID identities and script hashes are retained. A final register must resolve
the remaining mask cases, explain any old/new metric differences, preserve
per-file point order and synchronize pending decisions. Preliminary totals
must not be presented as final nonerror counts. S22 remains open; no mirror
source edits, new functional approvals or reduction claims have been made.

## Final census

The final scan has no unresolved source or exclusion mapping. Reuse
tools/audit/inventory-host-mirror-diffs.py; its CLI accepts a fresh build-owned
output directory. It replaces the obsolete host-C/H-only historical scanner,
not the build or publication chain. Full raw-byte and projected nonerror
measurements remain separate. The scanner does not infer compile reachability
or approve retained differences.

[Summary and metric reconciliation](s22-census.json),
[ordered files](s22-files.csv), [ordered points](s22-points.csv),
[exclusion proof](s22-exclusions.json),
[new guards that do not exclude originals](s22-nonexclusions.json),
[metadata identities](s22-metadata.json),
[new pending decisions](s22-pending-decisions.csv).

| Scope | Files | Byte-identical | Nonerror-identical | Nonerror points | Nonerror lines |
| --- | ---: | ---: | ---: | ---: | ---: |
| mvdm-host |1073|644|644|7321|12742|
| non-mvdm |267|157|168|881|32922|
| Non-guest total |1340|801|812|8202|45664|
| mvdm-guest |1746|1746|1746|0|0|

Non-guest differing files remain528. Compared with the prior summary,
remeasurement changes points by+10 and lines by-10 across20 file metric rows.
No source changed: this delta is measurement correction, not restoration or
new adaptation. Complete per-file before/after values are in the summary.
The method retains logical-line directives and raw newline/EOF differences;
only proved replacement branch bodies are projected out. Exact logical anchors
resolve shifted repeated condition occurrences, including queue.c's original
DBG arm at1304 rather than an earlier same-spelling arm. Unconditional source
omissions remain counted. Excluded-body blank lines are excluded consistently.

All8202 new points are unreviewed semantically. The new decision backlog is
empty: old approvals remain historical evidence but do not certify minimum
implementation in this audit. Only evidence-backed residuals can enter it.
S23 begins with dbgdll/dbgdll.c,3points/6lines; then follows the recorded order.
