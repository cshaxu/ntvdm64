# S23 P78 VDD, VGA, WOW serial and YODA

Local whole-file review; cached build/publication/targeted verification pending.
[Raw objects, hashes, point bodies and mapping proof](s23-host-vdd-vga-wcom-yoda-points.json).

| File | Initial IDs | Nonerror before/after | Exclusions | Original mappings |
| --- | --- | --- | --- | --- |
| nt_vdd.c | X06090-X06099 | 10/10 to0/0 | 10 | 698 |
| nt_vga.c | X06100-X06109 | 10/19 to2/11 | 3 | 1390 |
| nt_wcom.c | X06110-X06119 | 10/10 to0/0 | 10 | 305 |
| nt_yoda.c | X06120 | 1/1 to0/0 | 1 | 28 |

Points/lines use pinned XP bytes and exclude only existing supported error
branch bodies. All selected nonblank/non-line-directive text is unchanged.
No original function/table/declaration was removed. VDD hook installation,
WOW UART operations and the original YODA stub remain original. Mechanical
restoration removes redundant anchors and preserves original physical positions
using blank padding inside already excluded bodies, not new exclusion guards.
Raw counts separately remain20/103 to14/154,10/574 to54/1005,
20/194 to41/286,2/1156 to138/2026 respectively. The raw fragmentation increase
comes from alignment of excluded-body blank padding; no raw difference is
represented as byte equality. All original nonexcluded line mappings match.

## VGA residuals X06105 and X06106

Responsibility: nt_graph.c's256-color sequential-chain4 selection uses
nt_v7vga_hi_graph_std; gfx_updt.c supplies full frames, split and wrap damage.
The original XP function's400-row limit rejects640x480 even though this is a
selected supported mode. The original split caller passes screen_split without
requiring it positive; the painter's do/while requires positive height.
The wrap path at gfx_updt.c2321-2322 can supply x=left_over<<3 and
width=bpl-left_over; left_over32/bpl640 ends at864, beyond a640-wide DIB.

Concrete earlier controls are preserved in
artifacts/mvdm-audit/t483-remaining-reaudit/r1240-r1241-nt-vga-review.json:
the actual original painter fails full-frame invalidation, and removing only
clipping fails edge damage. Those are historical controls, not newly run
acceptance. XP S10 review and actual-painter validation reaffirm the same
unchanged correction. The current test/mvdm-host/video7_packed_painter_test.c
checks640x480, pitched source rows, destination guards, partial rectangles,
source end and invalid geometry; it calls the actual painter, substitutes only
the native invalidation sink. Current-batch rerun is still required.

Minimal choice: keep existing checks plus five clipping lines and the original
copy loop, mutex and dirty publication. No alternate painter/state/helper.
Rejecting all partial rectangles would change valid output. Two necessary
line anchors accompany these source insertions; line mapping alone is not the
reason to retain the insertions. Residual scale5+6=11lines in2points, pending
owner decision. New defects are not asserted from synthetic edge cases alone.

## Local progress

Batch31points/40lines to2points/11lines: reduction29/29. Global1340nonguest,
797byte-identical,1007nonerror-identical,333different;2956points/40161lines.
Cumulative local reduction5339/6918; delivered reduction remains5310/6889.
Delivered313/429; four local complete files (through317),6127/7321 initial
points examined,1194remaining. Pending868,approved retains0. Guest unchanged.
Next DIR file sim32.c. Last Full310,next320. No new runtime acceptance claimed.

## P78 delivery

Cached full build, dual26 publication, Product8, actual CCPU BIOS125/0,
high-linear/callback and actual packed-painter checks passed. NESticle rendered
its actual menu and responded to Escape. [Receipt](s23-p78-result.json).
This supersedes the local pending-verification status above; prior source
review figures remain step-scoped, not extra delivery totals.
Batch-50points/-95lines; global1340/797byte-identical/1007nonerror-identical/
333different,2935points/40095lines.318/429 delivered,6161/7321 examined,
1160remaining; pending881. Cumulative reduction5360/6984. Full310,next320.
