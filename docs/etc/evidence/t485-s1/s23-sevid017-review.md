# S23: CHAIN2 word and mode1/mode2 generated writes

**Corrected final disposition:** [Complete product reachability review](s23-cvidc-bulk-restoration.md) supersedes the initial bulk-entry retention opinions below. Restored 3 points/12 lines; current 8 points/24 lines. Historical pre-restoration hashes and initial counts below describe that earlier review, not current source. Final delivery remains pending.

## Complete-file identity

Ordered file143: `src/mvdm-host/softpc.new/base/cvidc/sevid017.c`.
XP blob091fa34917635d1765ece15cd6e123d6fb8f9c6e, original SHA256
c03486571fa8f0954a4a63a22563faebc5732ce5f6bd9133ef6829916ded5a58.
Current SHA2565fa7906476b06095f1ee44d02f4f2825758384b72968216041b7dcdd2d55c5c1.
Both retain3361physical lines, no#error or#line directives. Raw and nonexcluded
diff11points/36lines (18deleted/18added), unchanged. No omitted source units.

## Individual controls

|Point|Original/current line|Diff lines|Single original restoration result|
|---|---|---|---|
|X01851|883|4|Odd word write: current live allocations0; original single restoration live1. Broad vector fixture original-restored variant raises c0000005; corrupted slot/flag fields not used as subcase evidence.|
|X01852|1234|4|Two direct word moves: current live0,0; single original restoration live1,2. Both processes return0; this demonstrates allocation loss, not observed output corruption.|
|X01853|1809|2|8 odd addresses wrong;0 outstanding allocations.|
|X01854|1817|4|0 wrong addresses;8 outstanding allocations after8 odd and8 even writes.|
|X01855|1834|2|8 even addresses wrong;0 outstanding allocations.|
|X01856|2168|4|wordmove start=16 live=1; wordmove start=17 live=2|
|X01857|2357|4|word start=16 live=0; word start=17 live=1|
|X01858|2708|4|wordmove start=16 live=1; wordmove start=17 live=2|
|X01859|3311|2|byte16 wrong=8 live=0|
|X01860|3319|4|byte16 wrong=0 live=8|
|X01861|3336|2|byte16 wrong=8 live=0|

Four one-line shift corrections preserve the shared-plane CHAIN2 address
f(a)=4*(a&~1)+(a&1) across unchained access. Seven goto corrections retain
the current crules activation when transferring to its cleanup labels.
The original label wrapper calls crules again without ENTER_SECTION, so
CopyLocalIUH is zero; freeing the child then loses the saved parent block.
Original function wrappers and the allocator remain, without a new state
mechanism. These are pixel-address, allocation and continuation requirements;
diagnostic line numbering supplies no retention rationale.

The actual pairs include S_2630/S_2631, S_2634/S_2635, S_2642/S_2643,
S_2646/S_2647, S_2648/S_2649, S_2652/S_2653 and S_2660/S_2661.
Original evidfunc table selection and post-call local accesses were checked
against the current source. Cross-mode backing evidence is retained in
`docs/etc/evidence/m0-t479-s9-delivery.md` and the original
`r0502-chain2-byte-address-review.json`, not inferred only from test memory.
Changing representation or introducing saved-state helpers would expand the
adaptation; the local constants/gotos remain the smallest established fixes.

## Identity, limitations and validation

The historical records are r0612-r0613-word-continuation-review.json,
r0614-r0616-mode1-byte-review.json and r0617-r0622-final-sevid017-review.json
under `docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit`.
Their current SHA256178f69b9545bb9ec60797342de49c80fac263b7841a73592be3729d3b8335ce2
from commit9ee8efcf765c1529039fa325c04ef33ab8e666a4 differs only by CRLF/LF.
Fresh comparison also proves the OpenNT original at the controls' fixed
revision is byte-identical to pinned XP. Proof:
`build/t485-s23/p41/sevid017-history-proof.json`.

Historical restoration controls are not newly executed tests. Allocator
instrumentation delegates real CRT calls; it does not prove concurrency.
The first broad exception control's corrupted slot/flag values are not used.
The S_2646 probe printed wordmove but invokes BYTE move; its actual entry,
not its label, determines coverage. Early mode2 controls omitted original
lookup initialization and are invalid; only corrected final controls support
retention. Correct output with leaked allocations is not labeled pixel failure.
P40's unchanged-source real-provider fixture passed; no new product test
or new audio-package acceptance is claimed here.

## Accounting

All11 points remain qualified pending owner, not approved. File delta0points/
0lines; no#error/#line changes. Audit143/429files,1861ordered initialpoints
plus5coupled=1866/7321,5455remaining. Pending483audit+12audio=495; approved0.
P40 remains the delivered140file checkpoint; three local reviews await the
next batch. Delivered reduction remains1383points/1776lines. P40 census:
1340files/800byte-identical/888nonerror-identical/452different,
6832points/43938lines. This review has no global delta; concurrent audio
changes require their own source/package accounting.

## Final P41 delivery

The review-time pending-delivery counts above are superseded by the [P41 receipt](s23-p41-result.json). Cached build, dual26 hashes, actual CCPU/SAS regression and Win31 window/fullscreen roundtrip with normal exit passed. Final batch census is6904points/45267lines;145files delivered. This does not approve retention or claim unused bulk routines correct.
