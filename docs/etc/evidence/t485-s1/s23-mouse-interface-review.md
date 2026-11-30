# S23 P49 keyboard, lock and mouse interfaces

Ordered files201-210. This record is local source review, not product delivery.
Reference: fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
Exact original blob IDs, before/after hashes and exclusion counts are in
[point identities](s23-mouse-interface-points.json).

| File under softpc.new/base/inc | Before points/lines | After | Delta |
| --- | ---: | ---: | ---: |
| keyba.h | 1/1 | 0/0 | -1/-1 |
| lock.h | 1/1 | 0/0 | -1/-1 |
| mouse.h | 1/1 | 0/0 | -1/-1 |
| mouse_io.h | 10/14 | 2/6 | -8/-8 |
| ppi.h | 1/1 | 0/0 | -1/-1 |
| printer.h | 3/3 | 0/0 | -3/-3 |
| profile.h | 1/1 | 0/0 | -1/-1 |
| quick_ev.h | 3/3 | 0/0 | -3/-3 |
| rs232.h | 25/25 | 0/0 | -25/-25 |
| sas.h | 14/14 | 0/0 | -14/-14 |

Only original layout is restored. Existing proved original conditional bodies
remain #error-excluded, with padding within their existing original extent.
No exclusion is expanded; no new condition is introduced. Outside those bodies,
nine files now match original bytes and physical positions exactly.
All ten files preserve nonblank selected text after numeric #line removal.
Interfaces, constant values, field order, functions and runtime algorithms do
not change. No original unconditional code unit is omitted by this batch.

## Residual X02240 and X02241

mouse_io.h keeps two instance fields and their two existing handle-shaped access
macros: saved_text_address and saved_cursor_kind. Each group occupies one point,
three added lines including its following original diagnostic mapping. Mapping
is not the reason to retain either point; actual background restoration is.

The production consumer is keymouse/mouse_io.c. Its text painter reads the old
cell and saves its drawing-time address; its four painter paths record the
background kind. cursor_undisplay consumes the saved kind, and the text restorer
writes to the saved address. The object is owned by the existing mm_handle
instance. No additional global registry, queue or state machine is introduced.

Responsibility: restore the background actually overwritten by the cursor.
Original limitation: XP software_text_cursor_undisplay computes an address from
the current VID_ADDR and saved position; page switching can change VID_ADDR
between drawing and erasing. Original mode-based dispatch likewise describes
the current display, rather than the kind of saved background after a mode
transition. Current mode and position are not sufficient to reconstruct either
historical fact.

Concrete evidence: build/t485-s23/p49/mouse-proof.cmd runs the existing
verify-mouse-restore-dispatch.cjs fixture against actual production bodies.
Current control exits0, including graphics/page transition and single-consumption
checks. The comparison changes only software_text_cursor_undisplay to its fixed
XP original body; it exits1 at original_mouse_restore_dispatch_test.c:45 because
the original cell is not restored while the other page is protected. Result
logs and generated bodies are under the same owned directory. Video memory,
geometry and graphics restorers are mocked; this is not a fresh integrated
guest result. Existing owner-accepted cursor transition evidence is retained.

Minimality: two independent facts are needed, exact address and painter kind.
The two existing per-instance fields and access macros preserve the original
instance convention. Recomputing either from current state loses the facts;
moving them into an outer shim would duplicate ownership and not simplify it.
Both residual points remain pending owner disposition, not approved retention.

## Counts and validation

Batch local reduction58points/58lines; nine newly nonerror-identical files.
Raw-byte-sensitive census:1340 non-guest files,797 byte-identical,
946 nonerror-identical,394 different,6492points/44859lines.
Progress210/429 files,2295/7321 initial points including five coupled points;
5026 initial points remain. Pending505, approved0. Delivered reduction remains
1745points/2162lines; this local58/58 is not yet delivered. Unchanged source
hashes are compared against P48. Original guest1746 remain unchanged.

No product compilation, publication or runtime acceptance is claimed for P49.
All ten files are complete; cached build/dual publication/Full are now required
at checkpoint210. Next ordered file follows sas.h; next checkpoint is220.

## Final checkpoint

[P49 receipt](s23-p49-result.json) records cached full build0, dual26 verified hashes, source3086/guest1746 identities, UUID-only test derivation, and Full32/32. Earlier local/pending wording is the preserved pre-validation checkpoint. This batch restores58points/58lines, delivered with the receipt commit; cumulative1803points/2220lines. No residual is claimed owner-approved.
