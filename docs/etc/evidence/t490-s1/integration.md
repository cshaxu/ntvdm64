# T490 S1 — directory-backed drive integration

Owner requests the reviewed mapping feature and its unit/integration tests in
main as S1. Parent main is 98918d263; feature is a4d536fe2; common base is
c5969a1c2. Preserve both histories with a merge. Uncommitted independent Setup,
Cabinet and INIT95 work is not imported. No original guest or archive changes.

## Scope and ownership

The imported commit contains 207 paths, including 49 non-Markdown src paths
and 13 mirrored C files. B owns mapping configuration, path resolution,
cwd/SUBST state and filesystem operations. F composes existing NIDDB instance
selection, CPU-thread checks and lifecycle. Its synchronous borrowed-context
callback is permitted by the explicit T483 S14 composition rule; it remains
a documented runtime provider, not an assertion of no runtime relationship.
No queue or second VM scheduler is introduced.

Configured drives replace the guest view and never fall back after target or
selection failure. Unconfigured drives retain their existing semantics. Raw
sectors are not directory files; mapped raw-volume access is rejected. Host
programs retain their native namespace and argument-tail semantics. Original
NIDDB mechanisms own VM selection; B maps share immutable roots and clone
cwd/SUBST. Producers retire before contexts are released.

The two textual conflicts are CURRENT and the supporting evidence index.
Keep main's active T490 packet, both evidence indexes, and independent task
numbers as historical records. The independent mapping proposal is archived
as ../../../history/m0-t486-private-drive-scope.md, not added as a parallel active task.
FAT/Setup probes remain research fixtures, not shipped filesystem drivers.

Owner also approves the three completed proposal wording edits in this commit:
hardware-virtualized CPU and Win31 performance defer ordering to QUEUE; Win31
bidirectional routing states that the prior bridge task is closed. They do not
admit new work or change the queue order or product code.

## Verification and delivery

The merged product completed the cached x64/x86 build and was published to
assets/release and O:/WINNT/SYSTEM32. The package is
3B670739-DC57-4011-B061-615EE65517EF; all 26 published component hashes match.
No original guest source/binary or assets/winnt.zip changed.

Eleven native cases pass their contracts: resolver; two-context concurrency
(256 pairs each); intentional concurrency mismatch; NIDDB selection, clone
failure, registration failure, shutdown and retired-instance rejection; OEM
boundary; raw-volume boundary; and COMMAND service routes. The retired-instance
negative expects 0xC0000420 and no return to host lookup. An initial local wrapper
incorrectly expected zero; its receipt was corrected against the retained test
contract and actual log, without relabeling the negative as a normal exit.

Seven real DOS mapping cases passed: mapped, no map, invalid target, LFN,
SUBST, native launch and normal boot-file cleanup. Win31 mapped Win16 access,
two live VMs with A-first and B-first EXEC-parent returns, and Win95 mapped
Win16 access also passed. Win31 exits normally; Win95 retains the admitted
exit-1 boundary, not a claim of normal exit zero.

Two integration harness corrections were needed:

- The existing original COMMAND dispatch object calls setCF for unimplemented
  XP slots 17 through 30. Its fixture lacked that provider. Supply the fixture
  flag recorder and assert the original carry behavior, retaining slots 0–16.
  This changes no production function.
- Win31 pair setup previously appended INSIGNIA onto the user's last selected
  profile, potentially duplicating it and retaining NTVDM64. Use the existing
  DRVCFG tool to select one INSIGNIA and disable NTVDM64 for the VM-only case.
  NativePair still explicitly installs both through its existing path.
  Full and Win31/Win95 runners now declare PowerShell 7, which their process APIs need.
  Initial Windows PowerShell 5 failures remain evidence; the corrected runner
  passes without changing the published product. Test-owned old copies were
  cleaned using their identities and owner markers.

Full completed 33/33 on the published component bytes: the five initial passing
gates plus the 28 failed/unexecuted gates continued under PowerShell 7. No passed
gate was rerun and no production source changed between those runs. The final
[receipt](result.json) includes package hashes, per-gate outcomes and evidence
identities. Documentation governance also passed. The containing merge commit
records this delivery; the independent feature branch and worktree remain preserved.

Evidence root: build/t490-s1; publication.json, native-results.json,
dos-results.json, windows-retry-results.json, full/ and full-resume/.

## Mirror accounting

[Per-file delta and necessity](mirror-delta.json) uses fixed XP raw bytes,
including newline/EOF/#line, excluding only proven original error branches.

| Metric | Before | After | Delta |
| --- | ---: | ---: | ---: |
| Non-guest mirror files | 1417 | 1417 | 0 |
| Byte-identical | 879 | 878 | -1 |
| Identical after error exclusion | 1187 | 1183 | -4 |
| Different after error exclusion | 230 | 234 | +4 |
| Non-error points | 1722 | 1747 | +25 |
| Removed original lines | 26368 | 26376 | +8 |
| Added local lines | 6225 | 6278 | +53 |
| Total non-error differing lines | 32593 | 32654 | +61 |

Thirteen mirror files change. Original algorithms remain; the added boundaries
route guest names to the shared mapped filesystem, retain native launch inputs,
and reject mapped raw-volume operations. Main points and the remaining-diff
register are synchronized; new IDs are X08338–X08362. The remaining-diff register
continues to contain all 1747 current points, including approved adaptations.

The imported historical +32/+95 census was stale. Current recomputation rejected
six reference files whose hashes did not match the cited commit; those files
use ordinary original-branch discovery. ntstubs.c is unchanged: the same-byte
P26 record has the valid immutable 05c66632c witness for its final DBG shell;
that proof was revalidated instead of accepting a repeated-guard ordinal match.
No production edit, invented exclusion, or unexplained numerical adjustment was
used. Final census has zero unresolved entries. Historical receipts retain
historical values rather than being overwritten as current verification.
