# S23: CHAIN2 mode2/mode3 generated writes

**Corrected final disposition:** [Complete product reachability review](s23-cvidc-bulk-restoration.md) supersedes the initial bulk-entry retention opinions below. Restored 4 points/16 lines; current 5 points/16 lines. Historical pre-restoration hashes and initial counts below describe that earlier review, not current source. Final delivery remains pending.

## Identity and complete-file scope

Ordered file144: `src/mvdm-host/softpc.new/base/cvidc/sevid018.c`.
XP blob c0769d8c617c8dfc07ad267fcc91242046d2484b, SHA256
870093e49a0bf12cc26b0b21e8bd0d13cd2d084d0685b3968950351592b37f0a.
Current SHA256571665b9963ecccad05efebe5f1d4a03b9c1a0101d27736cb6d0a8ac1f188471.
Both files retain3581physical lines. No#error or#line directives, no omitted
functions/declarations/data. Raw and nonexcluded diff9points/32lines
(16deleted/16added), unchanged. No product or test source edit.

## Individual original-restoration controls

|Point|Original/current line|Diff lines|Original restored|Current control|
|---|---|---|---|---|
|X01862|1172|4|wordmove start=16 live=1; wordmove start=17 live=2|wordmove start=16 live=0; wordmove start=17 live=0|
|X01863|1361|4|word start=16 live=0; word start=17 live=1|word start=16 live=0; word start=17 live=0|
|X01864|1712|4|wordmove start=16 live=1; wordmove start=17 live=2|wordmove start=16 live=0; wordmove start=17 live=0|
|X01865|2300|2|byte16 wrong=8 live=0|byte16 wrong=0 live=0|
|X01866|2308|4|byte16 wrong=0 live=8|byte16 wrong=0 live=0|
|X01867|2325|2|byte16 wrong=8 live=0|byte16 wrong=0 live=0|
|X01868|2659|4|wordmove start=16 live=1; wordmove start=17 live=2|wordmove start=16 live=0; wordmove start=17 live=0|
|X01869|2848|4|word start=16 live=0; word start=17 live=1|word start=16 live=0; word start=17 live=0|
|X01870|3199|4|wordmove start=16 live=1; wordmove start=17 live=2|wordmove start=16 live=0; wordmove start=17 live=0|

Two shift changes preserve the shared-plane CHAIN2 mapping
f(a)=4*(a&~1)+(a&1), supported by original table consumers and prior guest
cross-mode evidence in `docs/etc/evidence/m0-t479-s9-delivery.md` and
`r0502-chain2-byte-address-review.json`. Merely defining a test layout would
not justify retaining them. Seven transfers keep cleanup in the current
crules activation: the original wrapper reenters without ENTER_SECTION,
sets CopyLocalIUH to zero, and loses the parent's saved allocation after
freeing the child. The original outer cleanup then skips its own free.

The checked mode2 pairs are S_2664/S_2665, S_2666/S_2667 and S_2670/S_2671;
mode3 pairs are S_2678/S_2679, S_2682/S_2683, S_2684/S_2685 and S_2688/S_2689.
Original label wrappers remain. Local shift constants and same-activation
gotos avoid a second backing store, saved-state protocol or helper. Each
retention is grounded in wrong output or leaked allocation, not line mapping.

## Evidence reuse, limitations and prior cleanup

Records r0623-r0625-mode2-continuation-review.json and
r0626-r0631-final-sevid018-review.json under
`docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit` supply the individual controls.
Fresh comparison proves their pinned OpenNT original equals XP raw bytes.
Their pre-LF current hash646eeb973481be2ae7a04d344e83ff62a564d870950df1bb36312702ebcabc49
was normalized in that historical review; its final source is byte-identical
to today's source. Proof: `build/t485-s23/p41/sevid018-history-proof.json`.
The historical LF restoration is not counted again.

These are reused controls, not fresh test executions. Allocation instruments
delegate CRT and do not prove concurrent behavior. S_2664 and S_2682 are BYTE
move entries despite their probe's generic wordmove output label. Mode3
address controls use input0 and latches31313131 over16addresses, not all mask
combinations. Exit0 alone is not the failure oracle: leaked block counts are.
P40's unchanged-source CVIDC fixture passed; no acceptance claim is made for
the concurrent new audio package by reusing that result.

## Accounting and disposition

All9 points remain qualified pending owner, not approved retention.
File9points/32lines before and after; delta0/0. No#error/#line changes.
Audit144/429files,1870ordered initialpoints plus5coupled=1875/7321,
5446remaining. Pending492audit+12audio=504; approved0. Delivered remains
P40's140files; local141-144 await batch delivery. Delivered reduction is
1383points/1776lines. P40 census1340files/800byte-identical/
888nonerror-identical/452different,6832points/43938lines. This file changes
none of these totals; the side audio delta is accounted separately.

## Final P41 delivery

The review-time pending-delivery counts above are superseded by the [P41 receipt](s23-p41-result.json). Cached build, dual26 hashes, actual CCPU/SAS regression and Win31 window/fullscreen roundtrip with normal exit passed. Final batch census is6904points/45267lines;145files delivered. This does not approve retention or claim unused bulk routines correct.
