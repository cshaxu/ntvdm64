# S23: CHAIN2 copy writes and batch-call reachability

Ordered file145: `src/mvdm-host/softpc.new/base/cvidc/sevid019.c`.
XP blob3e3a01dda6faba25a7909a476082b40c008db73d has SHA256
0bc4f7ef4ccf5a3d86db8516cef6cd0bace3f24c839e2c0771bcb1af7a26c06d.
Current SHA256c763b216c1caef24611efb43faa133423d47a193bf700a870e99ec0c2c125f6c.
All4591physical lines remain; no#error/#line directives or omitted units.
Raw/nonexcluded diff3points/6lines (3deleted/3added), unchanged.

| Point | Original/current line | Necessary residual |
| --- | --- | --- |
|X01871|1299|S_2696 byte-copy shift2 to3; original restoration writes all16 tested addresses to incorrect shared-plane positions. |
|X01872|1718|S_2699 word-copy base shift1 to2; original restoration fails16/16addresses. |
|X01873|1736|Odd word second-byte stride3 to7; original restoration fails8/16addresses. |

Scalar SAS stores reach these byte/word providers through the registered EGA
handlers. Cross-mode unchained visibility requires the same shared-plane
mapping used by the original scalar consumers. Each correction changes one
constant, with no helper or alternate representation. Historical controls
are r0632-chain2-copy-byte-review.json and r0648-r0650-copy-word-review.json;
the later sevid019-file-review.json records the final three-difference file
and real CCPU SAS fixture acceptance. Fresh identity evidence is
`build/t485-s23/p41/sevid019-history-proof.json`. Controls are reused, not
described as newly run. Current final source matches the historical final
source byte-for-byte; its XP and OpenNT originals are also compared raw.

The final historical counter-review supersedes earlier bulk-call retention
opinions. It restored46old points because CCPU fills/moves use scalar SAS
loops, not the EVID bulk table; those restorations remain intact and are not
counted again. The original bulk VRAM odd-target copy defect (28/56 failures)
therefore remains diagnostic evidence for an unused original entry, not a
passing feature and not a reason to reintroduce bulk-only fixes.

This file exposed the same reachability omission in this batch's earlier
reviews. [The corrective review](s23-cvidc-bulk-restoration.md) withdraws
eight provisional retention opinions in sevid016/017/018 and restores those
original calls. This is a direct dependency recheck, not a new audit order.

All3 scalar residuals remain pending owner, not approved retention. File
delta0/0. Audit145/429files,1873ordered initialpoints plus5coupled=1878/7321,
5443remaining. Pending after eight withdrawals:487audit+12audio=499.
Local batch restoration is8points/32lines; none is counted delivered before
the final build/publication/tests/commit receipt. No original guest change.

## Final P41 delivery

The review-time pending-delivery counts above are superseded by the [P41 receipt](s23-p41-result.json). Cached build, dual26 hashes, actual CCPU/SAS regression and Win31 window/fullscreen roundtrip with normal exit passed. Final batch census is6904points/45267lines;145files delivered. This does not approve retention or claim unused bulk routines correct.
