# S26 file84: kernel/exitwin.c

P38 source review complete; batch documentation delivery pending.
Raw XP source read from pinned a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/windows/core/ntuser/kernel/exitwin.c.
The production file is unchanged:5 non-error points/546 lines ->5/546.
No reduction claimed. This is a source/ownership decision, not automatic owner
approval of residuals. Existing globals, OPTIONMASK and PRERELEASE declarations
remain even without production callers. Do not remove unused original units.

## Whole omitted units

| Original function/range | Specific unavailable ownership and restoration consequence |
| --- | --- |
| PrepareForLogoff:33-70 | Reads kernel THREADINFO.pEThread and PROCESSINFO.pW32Job restrictions; compares the real Winlogon process and writes per-user keyboard preferences. Modern user-mode thread bindings are not ETHREAD/job/Winlogon objects. Restoring requires that kernel service ownership, not merely a declaration. |
| NotifyLogon:73-124 | Posts to kernel PWND gspwndLogonNotify through _PostMessage after window-station LUID checks. Native public HWND is not a PWND; the host Winlogon notification target/state is not owned by this worker. No equivalent implementation is duplicated in compat. |
| InitiateShutdown:126-330 | Consumes PETHREAD/PEPROCESS, private PROCESSINFO windowstation access masks, shutdown privilege and system-wide end-session/Winlogon state; locks the real window station. A local worker context cannot legitimately supply these kernel objects or perform that global arbitration. |
| EndShutdown:332-429 | Mutates windowstation shutdown flags, walks native desktop heaps, empties the session clipboard/atom table and unloads session fonts before notifying Winlogon. These resources are owned by modern Windows, not projected WOW object storage. |
| xxxClientShutdown2:437-521 | Uses kernel RevalidateHwnd/ThreadLockAlways/ThreadUnlock and xxxSendMessage, with global shutdown notifier identity and DestroyWindowsTimers. Retaining it requires kernel window references and the original lock-release callout contract; replacing with public HWND sends is a new implementation, not harmless original restoration. |
| xxxClientShutdown:530-561 | Builds/frees a kernel BWL window list rooted in original THREADINFO desktop and calls xxxClientShutdown2. The host observation tree is not a pinned kernel list. Its child-call ownership boundary therefore remains unresolved by simple header restoration. |

These are unconditional omissions, not newly excluded branches. The original
LATER condition and its existing #error arm remain; its mere presence is not
used to hide the six omitted bodies. Raw/masked differences remain separately
registered. No new exclusion condition, replacement function or shim is added.

## Retained original registration and five point dispositions

X07944 replaces precomp with the typed task-order boundary. The live process
list, WOW callback and retained event belong to the existing lifecycle domain,
not a private kernel PROCESSINFO/KEVENT. X07945-X07947 span the six omissions
above and five local bindings: process/domain access, zero-initialized heap
allocation and event reference. Treat them as aligned pieces of whole units,
not independent algorithms. X07948 supplies the explicit caller process;
restoring the original argument list would lose that association or require an
ambient process selector. The caller already passes &owner->process while
holding the existing USER runtime domain lock.

The original allocation, failure free, callback storage and list insertion order
remain. wow_task_reference_event duplicates with identical access, queries the
actual object type and EVENT_ALL_ACCESS, and closes the duplicate on rejection.
Original ObReferenceObjectByHandle returns a kernel event object, which cannot
be used as a user-mode wait handle. HeapAlloc zeroing and HeapFree provide the
original selected storage lifetime without importing kernel pool allocation.
No new lifecycle authority or queue is required.

## Evidence and scope

The actual product-profile current source compiles0. An unchanged full original
with the existing complete client-layout include fails. A second comparison adds
the original userk declarations and original pointer spellings after the layout
header's scoped aliases: it reaches the function bodies, but still rejects the
kernel thread field and shutdown/Winlogon globals. Those compile failures are
supporting evidence; the unit-by-unit kernel resource ownership above is the
reason for omission, not the mere absence of a precomp include or caller.
Build-owned comparison sources/logs are build/t485-s26/p38/original-view and
original-kernel-types; no candidate is a production input. All74 retained
matching nonblank original lines have correct diagnostic mapping. Original
registration has existing task-order tests for invalid/limited/wrong-type handles,
unchanged failure list state, multiple process insertion and retained-event
lifetime after closing the caller handle. The tested product is unchanged from
P37; no product build/publication or Full rerun is implied by this review.

Documentation delivered with [P38 receipt](p38-result.json); original source
unchanged. P38 does not add runtime coverage of the omitted kernel shutdown.
