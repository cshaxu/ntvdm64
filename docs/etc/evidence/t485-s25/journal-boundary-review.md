# S25 journal input boundary investigation

Reviewed from `4ab7206d8`, pinned XP object
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`. No production changes.

## Confirmed original and current chain

XP kernel/userk.h:4238-4239 reads the current desktop's journal hook lists,
not this process's registrations. kernel/queue.c's InitTask skips input
reattachment while either journal hook exists. kernel/input.c:6993-7005
explains why: journaling's all-thread attachment is outside the ordinary
ATTACHINFO graph, and recomputing that graph would break journaling.

Current wow_user_task_lifecycle.c::journal_hooked always returns FALSE.
Its reattach provider commits the prepared input-group plan; the latter calls
real AttachThreadInput and terminates on a failed native attachment. Therefore
this is not merely unused metadata. Original WOW wuhook.c:475 and606 still
submit hook registration to native USER; failure clears HkData.InUse and
returns failure. No successful hook is manufactured. However, this process's
hook table alone could not replace XP's desktop-wide query: external hooks
and native cancellation would be missing. Do not add such a shadow table.

## Native experiment and documented boundary

Build-owned source `build/t485-s25/journal-review/probe.c` creates one unique
nonactive private desktop and one GUI thread, attempts each original journal
hook separately and immediately removes any successful hook. It never sends
input, activates the desktop or installs a hook on the user's desktop. Thread
join has a ten-second deadline. The x86 /W4 /WX build and execution returned0;
actual output was:

```text
JOURNAL type=0 installed=0 error=5
JOURNAL type=1 installed=0 error=5
```

Host `ver` reports10.0.26300.10075. Source SHA256:
`7241014e03391f6fea8ff26810b3dd458d7e5b12aa3e143c4af08067b437b513`;
probe SHA256:
`ddfec53d2718c4e0cd38e0a8ee38c2577697a393574de464f3f9e84dcd0a7aaf`.
Logs and build command remain beside the source. Error5 alone does not prove
the reason for rejection; permissions could also reject journal registration.

Microsoft's [SetWindowsHookExW contract](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowshookexw)
states journaling hooks are unsupported starting with Windows11. This supplies
the platform boundary independently of the probe's error code. The old comment
about absence of a public query is insufficient evidence by itself.

## Owner-approved disposition

No new journaling implementation, emulated global input queue, private kernel
layout access or SendInput replacement is justified by this investigation.
Current native registration rejection is preserved. On this Windows11 host,
the test cannot exercise an installed journal hook or prove journal-aware
reattachment. Existing P13 input tests also do not cover that condition.

Owner decision2026-12-02: journal hook recording and playback are unsupported
product capabilities on the modern Windows target. Keep journal_hooked()
returning FALSE. Do not add desktop-wide state tracking, input-queue adaptation
or a replacement macro system. This is an explicit scope boundary, not a claim
that the native error5 probe proves equivalence across host versions. It
supersedes the earlier cross-version investigation request and is neither a
pending repair nor an S25 closure blocker.

Production/mirror/guest delta0; no new build/publication/Full of the product.
The isolated probe is diagnostic evidence, not an integration acceptance gate.
Current register totals:19 delivered repair groups,15 unchanged verified groups
and one owner-approved unsupported boundary. This disposition changes no
production code and does not invalidate passing runtime evidence.
