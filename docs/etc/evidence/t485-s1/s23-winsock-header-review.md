# S23 P86 heap, keyboard table and Winsock header review

Files361-363 continue the fixed DIR order. P85 delivered360 files;
this record adds three local reviews without recounting earlier work.
Fixed XP revision a2f6d7c93aa4f11efc51147566d5961c59a8ef89, raw Git objects.

| File | XP blob | Nonerror before/after | Raw before/after |
| --- | --- | --- | --- |
| wow32/wheap.c | b424e475e059358775b07b0704f31b1bf0127157 | 1/1 to0/0 | 2/5 to1/6 |
| wow32/winsockp.h | 187a7c78f458cfaa69481a523644de69153051e9 | 3/20 unchanged | 3/20 unchanged |
| wow32/wkbtbl.h | c1f0919eca25a4b9acaa92fe689f61ff8e137a85 | 1/1 to0/0 | 2/3 to1/2 |

wheap retains the original DEBUG exclusion and restores its original extent;
32 original nonblank diagnostic mappings match. wkbtbl removes an end-of-file
directive with no following code;17 original mappings match. Both retain all
meaningful source and their one original excluded arm. X06579/X06583 restored
locally. No functional edit or original guest change. Exact before/after hashes
and byte comparisons are in build/t485-s23/p86/*-proof.json.

## Winsock complete-file decisions

The three residuals remain pending, not owner-approved. The original request
record has no task ownership or rundown field. This is separate from the
original socket record, which already has ThreadSerialNumber.

Original wsdata.c::WWS32WSACancelAsyncRequest has a commented-out native call
and unconditionally returns SOCKET_ERROR/WSAEINVAL after validating startup.
Original wsext.c::WWS32TaskCleanup frees task buffers and sockets, but does not
cancel or retire the async host/protocol/service requests. The original
completion converters write through the request's vBuffer16. Thus preserving
those original paths cannot provide working cancellation or prevent delivery
into a retired task. This is concrete original source behavior, not a missing
prototype error caused by the existing adaptation.

| Point | Remaining | Evidence and minimum retained contract |
| --- | --- | --- |
| X06580 | 1/5 | Four flags distinguish retired delivery, already-attempted cancellation, an active provider call, and completion during that call. Without the active/completed distinction a synchronous/reentrant completion frees the context still used after cancellation returns. The started bit prevents repeated cancellation of an unresolved request. Reuse original list and critical section; no second queue or lifetime registry. |
| X06581 | 1/3 | Task serial distinguishes requests owned by different tasks and overlapping16-bit aliases; rundown word carries the four states above. Six async creation sites initialize both. Socket ownership cannot substitute because database requests are not socket records. |
| X06582 | 1/12 | WWS32FindAsyncTaskHandle32 resolves guest alias plus owner to native request; WWS32CancelAsyncRequestsForTask is used by task cleanup and wkman task exit. Directly restoring original cancel would restore unconditional failure. Prototypes preserve native HANDLE and DWORD serial contracts; no duplicated provider algorithm in this header. |

Actual providers are wsdata.c; task consumers are wsext.c and wkman.c. Completion
uses WWS32FindAndRemoveAsyncContext and WWS32DispatchPostMessage. Cancellation
occurs outside the original lock; completion preserves the active context and
suppresses guest delivery for retired records. Failed unresolved cancellation
keeps the provider buffer alive until completion; a sibling task remains live.

test/integration/wow_winsock_rundown_test.c compiles exact production bodies
and header layout through tools/build/fixtures/wow-provider-contracts.cmake.
It checks owner/alias overlap, six provider outcomes, reentrant and delayed
completion, no early/double release, no repeated cancellation, sibling
completion during cancel, and cross-thread lock/exception cleanup. Controlled
provider tests prove these bounded state transitions, not real network service
coverage. This review has not yet run final-batch tests.

No header reduction is justified by merely packing declarations or moving
the same state to another component. Keep these three minimal interfaces in
the pending decision register; line mapping is not their retention reason.

## P86 delivery

Cached full build0, dual26 hashes, eight core checks and Full32/32 passed.
[Receipt](s23-p86-result.json) supersedes local delivery status above.
370/429 delivered; batch -77points/-94lines;42 residual blocks pending.
