# S23 P39: generated VGA read rules

## Identity and scope

Ordered host file139 is `src/mvdm-host/softpc.new/base/cvidc/sevid000.c`.
Pinned XP SP1 object097f86dbefa9850772deb198901e74ec0b26751a,
SHA256 e2d3d1eb1d08a323c131f18fabe5322a35f8a09f6ae3017fc3793a97ec07c18b.
It is byte-identical to the original used by the historical per-point controls;
those controls remain evidence, not newly executed tests. All64 initial points
X01755-X01818 have individual anchors, evidence links and dispositions in
[point review](s23-sevid000-points.json). No omitted function or excluded branch
is introduced. Original guest remains unchanged.

## Complete-file conclusion

The64 differences are local generated-reader corrections, not independent
line-map fragments. Original restoration is ruled out by specific address,
mask, assembly or nested-call failures; absence of callers is not a reason.

| Original lines / units | Responsibility and restoration evidence | Minimal choice |
| --- | --- | --- |
|734-1010, mode0 CHAIN2 byte/word/dword/string | Shared physical planes must preserve A0 and cell spacing across access-mode switches. Original compact addressing loses alternating cells. Single-point734 restoration fails12/16; individual word/string controls are linked per point. | Keep shift3, odd/even1/7 strides and appropriate aligned cell mask. No separate plane store. |
|827,1711, nested word completion | Recursive generated internal-label calls overwrite the saved local activation when a DWORD invokes WORD. Original controls fail; direct goto retains current activation. | Keep two gotos, not a replacement dispatcher. Existing blank lines preserve original line count but do not justify retaining the functional changes. |
|881,894,1412,1799,1812, DWORD assembly | Second WORD must begin two guest bytes later and contribute its high16bits to the local result. Original controls fail even while WORD succeeds. | Retain local address/result assignments. Do not delete following original generated scratch statements. |
|1563-1968, mode1 CHAIN2 | Actual original updater supplies comparison/care fields; x86 low-byte locations and the shared plane geometry are required. Historical controls exercise original updater transitions as well as independent plane expectations. | Keep local field/stride repairs; no shared-layout or producer change. |
|2013,2017,2184,2188,2212,2216, CHAIN4 byte/string | Original upper-byte offsets read0 instead of the0/ff scalar produced by the real updater; original-offset controls fail. | Read existing low byte. |
|2065-2068, CHAIN4 WORD | Low-half offsets alone preserve only the low result byte: original updater supplies a scalar0/ff, not a16bit repeated mask. Fresh512-case control fails320before correction. | Replicate the low byte for each WORD XOR/OR operand. Two expression changes; no new helper, field or state. |

Every individual anchor retains its specific historical evidence link; this
table groups the mechanisms without replacing that per-point register.
No original unit was restored this batch:63 residual hunks remain pending.
X01814 is merged into X01813's adjacent correction, not counted as restored.
No claim is made that every generated VGA algorithm is correct: the separately
recorded unchained mode1 string defect remains outside these changed hunks.

## New regression and correction

Extend the existing production-library CVIDC fixture, not a second harness.
Call the real `ega_read_routines_update`, assert its scalar comparison/care and
bank pointer, then compare WORD against two consecutive actual BYTE reads:
8addresses,2compare,2care,4low-byte patterns and4high-byte patterns=512cases.
The previous fixture asserted a manually supplied16bit field as WORD output;
that did not model the actual CHAIN4 scalar producer. Replace that assertion
with the new real-updater check, preserving its separate CHAIN2 assertion.

Initial fixture attempts crashed because the new updater recalculates banks
from EGA_planes, which the earlier direct-rule fixture had not initialized.
That test initialization is corrected with saved/restored EGA_planes; the
crashes are not product defect evidence. After this correction, the unchanged
product produced320mismatches/512,exit1. Two production operand changes then
produced0/512,exit0,with existing vector/SAS tests still passing.
Logs: build/t485-s23/p39/negative.log and positive.log. Final published-package
checks and actual delivery identities are recorded in the P39 receipt.

## Mirror accounting and architecture

Raw and nonexcluded measurements are identical:64points/132lines to
63points/136lines,delta-1point/+4lines; removed66to68,added66to68.
No#error body or condition changes. No#line is inserted or removed; the two
replacement expressions preserve every original physical line position.
The point reduction is adjacency merging, not an original restoration.
The four-line increase is within owner's permanent small-correction approval.
Shared state and original algorithm/provider ownership stay in C2; no new
header, callback, queue, ABI or cross-component dependency is introduced.

Global non-guest1340files,800byte-identical,888nonerror-identical,
452different,6832points/43938lines; deleted32337,added11601.
This batch changes only points-1,lines+4,deleted+2,added+2.
S23 cumulative reduction1383points/1776lines; ordered139/429files,
1818ordered initial points plus5coupled=1823/7321,remaining5498.
Pending440audit+12audio=452; no new owner-approved retained point.
File audit completion and delivery are distinct; P39 receipt records the
latter. Next mandatory Full checkpoint remains140completed files.
