# S25 BASE command projection review

Review base `28cd6d277`; pinned XP source
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`.
This extends P7/P8's dispatch and capture review to the scalar projection;
it does not count their previously reviewed groups again.

| Production file | Checked contract and conclusion |
| --- | --- |
| common/base_srv/base_command.c | Check excludes output-only task/state; Update copies only inputs appropriate to its entry selector; Get validates a temporary native message before publication. Wire request/generation/observation metadata is autonomous protocol, not a stale XP CSR layout. Keep unchanged. |
| common/base_srv/base_payload.c | Eight pointer/length pairs match XP basemsg.h:222-293. First four lengths are USHORT; environment/desktop/title/reserved lengths are ULONG. Validation precedes reply copying, including all capacities; reply storage is allocated before server consumption. Keep unchanged. |
| common/base_srv/base_startup.c | Nine scalars match XP vdm.c:2040-2053: position, dimensions, character dimensions, fill, flags and show state. Native size is reconstructed; strings and standard handles belong to separate message/attachment fields. Keep unchanged. |
| common/base_srv/base_values.c | Selected values use XP ULONG/USHORT/WORD/BOOLEAN widths. The three-bit standard-stream mask describes attachment presence, not transported native HANDLEs. Narrow values are validated before native assignment. Keep unchanged. |

Native header definitions were checked against raw XP Git object output,
not merely against their current local consumers. These four files implement
the explicit modern standalone transport boundary. Their OpenNt symbol names
are provenance, not evidence of obsolete field semantics.

## Verification

Rebuilt existing x86 broker-original-fixtures using the CMD entry. The existing
original-server-lifecycle-test.exe completed with exit0 and24 PASS groups.
Relevant assertions cover scalar direction, truncated/wrong-generation
envelopes, USHORT overflow, reply capacities before mutation, single-NUL empty
environment, PIF terminators with zero returned length, nine startup scalars,
absent/invalid startup and actual pipe-backed stream delivery/cleanup.
The fixture also exercises original admission, waits, generations, registry
lifetime and nested request bindings. This is an in-process native fixture,
not a new real-RPC or guest startup acceptance claim.

The first supervisor used an incorrect ntvdm output path; no test launched.
After correcting it to worker, the first run lacked required media in its
working directory and stopped at kernel short-path lookup. The successful
retry used build-owned media copied byte-identically from P17's runtime:
MEM.EXE, KRNL386.EXE and WRITE.EXE. No guest executed or changed. Build was not
repeated for these runner corrections. Failed/final logs remain under
build/t485-s25/base-wire-review. The [receipt](base-wire-result.json) pins six
source inputs, verified unchanged across the successful run.

No production, mirror, guest or test-source changes. Product build/publication
remain P17; no repeat Full. One bounded verified group is added, not four
whole-file certification claims:19 delivered repairs,13 unchanged groups,
one open journal boundary. Production input scope remains1873. Seven changed
production files since P13 Full. Mirror delta0points/0lines; global census
1340/799/1067/273 files,2250points/39345lines (32346deleted/6999added).

## Follow-up: process and request ownership

At `405433934`, review extends to compat/base_process.c and base_request.c,
their two headers, srvvdm.c's BaseProcessProvider and the NTSRV service binding.
No source change occurred between the recorded fixture run and this review:
`git diff 28cd6d277 HEAD -- src test tools` is empty. Reuse that run rather
than repeat it. The counts above describe the preceding command projection
checkpoint; the two groups below bring unchanged groups to15.

XP csr/server/process.c:816-861 holds the process-structure lock after a
successful lookup and pairs its reference with CsrUnlockProcess. Current
CsrLockProcessByClientId retains the same lock boundary and pins the local
registry. Registered records are owned by the service, not borrowed from
native CSRSS; removal checks the pins, and another thread cannot remove while
the lookup owns the critical section. A registered process handle is a
same-access duplicate and survives process exit until explicit cleanup.
The corresponding existing fixture checks duplicate/missing/pinned removal,
sequence exhaustion, actual process exit, and removal waiting for unlock.
The root-process/refcount machinery is not an obsolete NT4 implementation to
reimport: it belongs to CSRSS's process/thread database, which this standalone
service does not own. Retain this explicit local owner boundary.

XP published/ntcsrsrv.w:161-162 obtains CSR_SERVER_QUERYCLIENTTHREAD from
TEB.CsrClientThread. Current base_request.c provides the authenticated service
request through thread-local borrowed pointers; bind returns the previous
pointer and the service restores it after synchronous dispatch. Request-message
binding is distinct from request-thread identity; it enables the known
server-local message case, not a forged client PID. Existing tests exercise
thread isolation, nested restoration and explicit unbinding. Whole-process
asynchronous dispatch or arbitrary exceptions are not established by those
tests, and are not new claims of this review.

XP process.c:987-1060 increments the calling request's ImpersonateCount after
successful impersonation and reverts the native token only when the count
reaches zero; reverting zero returns FALSE. The current implementation retains
this ordering and additionally rejects counter overflow. Its provider in
srvvdm.c:4055-4059 exposes the original count field and the registered process
handle. NTSRV authenticates a process, not a native LPC client thread, so the
host operation uses that process token rather than a nonexistent CSRSS thread
handle. This boundary does not reproduce an arbitrary client thread's separate
impersonation token. No such token is accepted from the wire.

The actual fixture at original_server_lifecycle.c:1315-1327 rejects an invalid
record, verifies counts1/2/1/0, observes the real thread token while impersonated,
and confirms ERROR_NO_TOKEN after final revert plus rejection of another revert.
These assertions were included in the successful run already recorded above.
No new test, native impersonation run, product publication or Full is claimed.

Disposition: registry/request-lifetime and counted process-token provider are
two unchanged tested modern-integration groups. Preserve existing algorithms
and ownership; naming-only changes would not advance XP reconciliation.
P8's message-buffer/capture review remains separate and is not recounted.
Totals:19 repairs,15 unchanged groups,one open journal boundary; seven changed
production files since P13 Full. Mirror/guest delta0; broader S25 remains open.
