# M0 T487 closure

T487 S1 completes the owner-admitted takeover, review and acceptance of A15.
Product commit **002a5aec2e8f138a64e73cbe5faac0bef739ee6b** is pushed to
origin/main. All five commits and 19 paths in112586ecc..3fac4df1c are accounted
for in the [integration review](../etc/evidence/t487-s1/integration.md).
A01–A14 were not replayed; stronger main fixture checks were preserved.

## Acceptance

- Cached full compilation and dual-location publication passed:13 host images,
  26 matching hashes at assets/release and O:/WINNT/SYSTEM32.
- Final package BAB976BD-60C6-4DEA-B309-CCA6B2F07700 passed Full33/33.
- Six build-dependency stages passed, including same-invocation changed input
  and missing output recovery, and unchanged-output stability. Temporary
  fixture source changes were byte-restored and never executed.
- Nine lifecycle cases, two retained dialog fixtures, BOOLEAN entry semantics,
  eight real loader attach/unload rounds and eight compiler-boundary graphs passed.
- SOL Options and Custom passed three painting rounds each. Best Scores had
  an initial screen-saver-affected capture, retained as incomplete evidence.
  After the owner restored the desktop, three actual visible-screen rounds
  passed with complete identical final images. No product change or Full
  restart was made for this environmental interference.
- [Final receipt](../etc/evidence/t487-s1/p1-result.json) and
  [painting review](../etc/evidence/t487-s1/painting-review.md) retain the actual
  inputs, per-gate results, frames and failed/intermediate attempts.

## Scope and preservation

No mirror or original guest source/media changes; mirror delta0 files/0 points/
0 lines. Non-guest totals remain1417 files,879 byte-identical,1187 identical
following evidenced #error exclusions,230 different,1722 points/32593 lines
(26368 removed/6225 added). No fresh guest-wide audit is claimed by a zero-change
check. Existing guest archive and addon identities remain unchanged.

The main build/t487/source-evidence directory preserves1523 files/80122867 bytes
with matching source/destination hashes. The fixed source Git range is bundled
at build/t487/admission/a15-source.bundle. The original worktree, branch and
unrelated symbol research are preserved; no deletion was requested or performed.

S1 and T487 are closed. Broader performance research remains in the queue;
this acceptance does not claim a whole-application speedup. Known Win95 exit1
and unsupported journal recording/playback boundaries remain unchanged.
This documentation-only closure does not rerun the verified product tests.
