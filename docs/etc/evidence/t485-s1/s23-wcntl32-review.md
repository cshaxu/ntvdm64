# S23 P84 control converter review

File350 src/mvdm-host/wow32/wcntl32.c, XP object
d7c72bb1b5da147e3704e728acbb64fd9c73c6e5. Current SHA256
1bec32bc9a08f08aa0ed58ead814b91fc694b417e7a065b2aeb28add7d58e2d6.
Before/after33points/75lines,43added/32deleted: unchanged.
Both #error constant checks are already byte-identical XP source, not locally
excluded bodies. No conditional body is removed by this file's adaptation.

## Entire-file dispositions

X06481: two-line include/diagnostic binding for the existing message resource
owner in wmdisp32.c. No new allocation mechanism is introduced.

X06482-X06493 and X06498-X06513: fourteen allocation/release pairs, each
point1added/1deleted. EMGetRect, EMSetRect, EMReplaceSel, EMGetLine,
EMSetTabStops, CBAddString, CBGetLBText, CBGetDropDownControlRect, LBGetText,
LBDir, LBGetSelItems, LBSetTabStops, LBGetItemRect and LBAddString retain their
original malloc16, conversion/copyback and return semantics. The wrapper
records each successfully allocated token in existing dwTmp[1]; release clears
that token before freeing it. Original release occurs only on the normal
reverse-conversion path. A fault after allocation during guest mapping/copy
or native copyback bypasses it. An outer finally must release that allocation
without repeating output writes or guessing from mutable message arguments.
The existing owner does exactly that and does not add a resource map.
Restoring only the frees would leave a live captured token for a second free;
restoring the whole pair would lose exception cleanup. Neither is acceptable.
General interception of malloc16/free16 would wrongly capture allocations
outside these call-owned messages and require ambient state. Moving all these
converters to a shim would merely relocate complexity and original code.

Evidence: wmdisp32.c::wow_message_heap32, wow_message_release32,
wow_message_unwind32, wow_message_free16; and the actual function table in
test/integration/observation/wow_message_construction_fixture.c::heap_transactions.
That existing test covers all14 control families, allocation failure,
normal release, repeated cleanup, pre-call copy fault and copyback fault.
This review inspects its assertions; a new final-package run is still pending.

X06494(+2), X06495(+2), X06496(+7/-4), X06497(+2): WM32CBDir uses original
dwParam to retain acquired resource kind. GetParam16 returns a borrowed
mapping and increments its reference; fallback malloc16 creates ownership.
The original reverse path rechecks the thread compatibility flag and infers
ownership from DeleteParamMap's current result. Once a mapping has already
been released, that function returns FALSE; replaying original reverse cleanup
then falls through to free16 on the borrowed pointer. The admitted exception
cleanup also must not free an unacquired/failed conversion. Clearing captured
dwParam before cleanup distinguishes these cases without changing parameter
mapping algorithms or creating another state machine. Existing reverse-CB
tests prove the paired mapping behavior, but do not by themselves prove every
WM32CBDir execution; the source counterexample above is separately recorded.

All33 blocks remain evidence-backed pending decisions, not owner-approved
retention. No harmless original code omission or independent formatting-only
block was found. Remaining #line directives map original retained code around
necessary inserted statements, never justify those statements themselves.
The original algorithms are not replaced by the ownership wrappers.

## Delivery

This file has no source edits. Its complete review joins the accumulated
walias.h/wcall16.c formatting batch at checkpoint350. Required delivery is
cached full build, dual publication, affected core cases and Full, commit/push.
No new build/test/publication pass is claimed by this review.

## P84 delivery

Cached full build0,dual26 hashes,six core groups and Full32/32 passed.
[Receipt](s23-p84-result.json) supersedes local delivery status above.
350/429 delivered; batch-8points/-7lines;42 residual rows pending.
