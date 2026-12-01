# S23 P80 suballocator, VCDEX and redirector layout

Ordered files321-330: nine original-layout recoveries and the unchanged VCDEX
loader ABI residual. [Point identities](s23-redirector-layout-points.json);
[VCDEX ABI evidence](s23-vcdex-review.md).

| File | Nonerror before | After | Original exclusions | Checked line mappings |
| --- | --- | --- | --- | --- |
| suballcp.h | 3/3 | 0/0 | 3 | 141 |
| suballoc.c | 1/1 | 0/0 | 1 | 746 |
| vcdex.h | 1/1 | 0/0 | 1 | 57 |
| vrdebug.h | 2/2 | 0/0 | 2 | 484 |
| vrdisp.c | 2/2 | 0/0 | 2 | 137 |
| vrdlc.h | 1/1 | 0/0 | 1 | 1109 |
| vrdlc5c.c | 5/5 | 0/0 | 5 | 2907 |
| vrdlcbuf.c | 7/7 | 0/0 | 7 | 1064 |
| vrdlcdbg.h | 1/1 | 0/0 | 1 | 145 |

Every removed difference was a diagnostic directive following an original
excluded arm. Retained original tokens, complete declarations/macros, allocator
and DLC algorithms remain unchanged. No callback, ABI, memory ownership or
component binding changes. Exclusions are matched to fixed XP original guards;
none is newly invented. Raw byte-sensitive counts are retained in the point
proofs separately: blank padding inside excluded spans can increase raw lines
while eliminating nonexcluded differences. Diagnostic drift is not retention
evidence. All nine files now have no nonerror differences.

Local ten-file batch complete; not delivered. Nonerror reduction23points/23lines;
VCDEX remains1/2 pending. Global1340 files,797 byte-identical,1016 nonerror-
identical,324 different,2891points/40044lines. Pending888. Last delivered320/429;
initial reviewed6186/7321 plus24 local points; after delivery6210/7321,1111remain.
Cumulative delivered5381/7012; including local5404/7035. Full330 is now due.
No original guest source or media changes. Cached build/publication/Full pending.

## Final P80 delivery

Cached build0, dual26 hashes and Full32/32 passed on the final package.
[Receipt](s23-p80-result.json) supersedes local pending-delivery status above.
330/429 delivered; global2891points/40044lines; batch-23points/-23lines.
