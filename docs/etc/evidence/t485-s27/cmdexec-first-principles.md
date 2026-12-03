# cmdexec.c: first-principles investigation

The ordered review is at file 7. The initial file had 15 non-excluded points /
65 changed lines. The complete-file candidate has 12 points / 57 lines;
six earlier files remain delivered, while this seventh file awaits completion
of its delivery gates. This record does not assert a runtime pass.

## Original contract and actual boundary

Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
Source/XPSP1/NT/base/mvdm/dos/command/cmdexec.c.

Original cmdExec obtains a command at DS:SI, an environment at ES:0 and
standard handles at SS:BP. It replaces the first CR in at most 124 command
bytes with NUL. cmdExec32 starts cmdCreateProcess on a native thread and
waits in GetNextVDMCommand. That thread converts the strings, creates a
suspended child, then resumes it and waits for its exit. This original
ordering, including its waiting behavior, must be considered before changing
storage lifetime. A native-thread boundary alone does not invalidate a pointer.

The actual CCPU address contract is different from a contiguous native linear
mapping. inc/softpc.h selects Sim32pGetVDMPointer outside MONITOR. In sim32.c
the non-video path reaches c_GetLinAdd; ccpusas4.c translates the starting
linear address with xtrn2phy and returns c_GetPhyAdd of that physical address.
It neither maps an entire logical range contiguously nor creates a lease with
an expiry. The previous expired-mapping rationale is withdrawn.

For example, if logical pages 0x1000 and 0x2000 map to physical pages 0x9000
and 0x3000, a string starting at linear 0x1fff continues at physical 0x3000.
Incrementing its initial physical backing pointer instead reaches 0xa000.
This is a contract counterexample, not a claim that this exact layout was
observed during a product run. Ordinary host string operations and the three
FETCHDWORD handle reads cannot infer the second translation. The permitted
guest paging model, rather than a test asserting that a snapshot exists,
establishes the need to marshal such ranges or provide a genuine contiguous
linear mapping. A whole-memory mapping redesign is not a smaller cmdexec fix.

The existing range provider does account for this distinction:
mvdm_guest_location_acquire_vm -> acquire -> ccpu_guest_memory_acquire ->
mvdm_softpc_guest_memory_read -> page preflight and c_sas_loads. Release with
commit uses the corresponding logical write path. copy_guest_command preserves
the original CR write; copy_standard_handles requests the complete 12 bytes.
This supports range-correct conversion, not every choice in the capture API.

## Product launch semantics

command_process.c constructs compat_command_child_request and invokes the
installed start provider synchronously. worker_lifecycle.c installs
ntvdm_command_start_original from ntvdm-exe/win32/command_process_compat.c.
That provider chooses Run16 arguments using explicit service identity:

- INTERACTIVE passes the captured host COMSPEC as one quoted target.
- EXECUTE passes the original command tail, rather than the constructed
  COMSPEC /c string, to the launcher.
- The ordinary path passes the command itself.

Thus deleting service selection cannot be justified merely by observing that
all branches ultimately create a process. Conversely, the existing service
state is not proof that a copied host Buffer or its current getters are minimal.
The actual producer/consumer contract must justify those separately.

## Return ordering: what has and has not been proved

The current BaseSrvGetNextVDMCommand scans for VDM_TO_TAKE_A_COMMAND before
its no-command wait/return path. INCREMENT_REENTER_COUNT is a separate request;
it does not itself return the next command. Therefore the code is not a simple
join of the particular cmdCreateProcess thread. Proving lifetime requires the
admission rules for other requests, not just finding a Wait call.

The launch provider creates a suspended child and consumes the command and
environment synchronously before returning. Normal child-originated reentry
therefore follows that consumption. This does not by itself establish that an
independent queued request cannot arrive earlier. The original host Buffer,
the global pCommand32/pEnv32 and the capture slot must be assessed against that
same ordering; capture cannot be declared a cure for every reentry case.

## Conclusions that are independent of current test expectations

- X00045/X00053: remove expired-pointer claims from the rationale. Range
  translation and lifetime are separate obligations.
- X00058/X08204: raw starting-address translation does not prove that a
  command/environment range is readable by native string functions. Existing
  marshalling addresses a real CCPU boundary; exact API minimality still needs
  the coupled file decision.
- X00061: the original strict greater-than length check permits a total string
  length of MAX_PATH; strcat then also writes the terminating NUL. The >=
  correction is independently justified by buffer capacity, without a test
  requiring that implementation. Its capture abort remains a separate issue.
- X00056/X00062: explicit service identity has an actual product consumer.
  Do not replace it with command-name or shell-text guessing.
- X00050/X00055/X00060: cleanup is a consequence of retaining capture, not
  independent evidence that capture or all its surrounding changes are needed.

Before completing this file, decide the host Buffer lifetime and whether the
standard-handle transfer and capture API can be reduced as one coherent change.
Do not add these open questions to the pending-decision backlog as established
necessary residuals, and do not count this investigation as delivered recovery.

## Implemented reduction, not yet delivered

The handle transfer can be reduced. The provider now returns a const borrowed
pointer to the already captured three handles. cmdExec32 passes that pointer
through the original thread parameter; cmdCreateProcess uses the original
parameter reads. Its redundant local array and memcpy are removed. The reads
precede finish on the same thread; thread-creation failure invokes abort without
starting a consumer. This removes X00045, X00046 and X00054, and reduces X00053
to the one accessor substitution. It does not pass a raw guest-memory pointer.
The getter, its single binding signature and the existing test are updated
together; no second storage owner or adapter has been added.

Measured raw-byte XP comparison, with no excluded branches in cmdexec.c:
15 points / 65 lines -> 12 points / 57 lines, delta -3 / -8. Removing the
superseded #line directives restores the surrounding original line progression.
The current cached whole-product build is in progress; no publication, test
pass or delivery is claimed. Source and API changes remain local candidates.

The admission investigation also found the concrete earlier-return path:
base_service.c allows existing DOS-worker reuse once its original GetNext wait
is pending. srvvdm.c's VDM_BUSY path queues a record and wakes that worker
when nReEntrancy is nonzero. cmdCreateProcess increments that count before
converting or consuming its inputs. Thus the wait is not an unconditional
join protecting the caller's stack Buffer. This is source evidence of an
allowed ordering, not a reproduced race. Keep owned host command storage
while preserving the original suspended-child sequence; a stack-only restore
would need an additional synchronization mechanism, not just reverting one call.

## Complete-file residual disposition

The remaining points are retained in this candidate for the following concrete
boundaries. Existing owner approval is historical, not the reasoning itself.
Line directives accompany necessary source differences; line numbers are not
an independent functional requirement supporting retention.

| Point | Remaining reason / minimization |
| --- | --- |
| X00043 | Original void cdecl thread entry differs from Win32's DWORD WINAPI entry. Existing typed thread bridge binds the host context used by providers and performs thread cleanup. Reuse that bridge; no new wrapper. Process binding routes the child through the actual modern launcher and explicit child streams. |
| X00050 | Once range-correct owned inputs are required, release after synchronous CreateProcess consumption, before child resume. Earlier release would erase input; waiting until child exit would prevent legitimate nested launches. |
| X00053 | One accessor substitutes captured contiguous host handles for a single-address guest translation. Original thread parameter and consumer are restored. |
| X00055 | Failed thread creation has no consumer to finish the captured request; abort at the original rollback path. |
| X00056 | COMSPEC service must marshal guest environment/handles and preserve INTERACTIVE identity for the actual launcher. Its host string remains owned across the non-join wait described above. |
| X00057 | Pass that owned command; restoring caller-stack storage would require an extra ordering guarantee not provided by GetNextVDMCommand. |
| X00058 | Marshal the command/environment/handles using logical guest access, including original CR writeback, rather than a starting physical pointer. |
| X00059 | Invalid memory and malformed CR termination are distinct failures at that boundary. Report the actual failure instead of unconditionally BAD_FORMAT. |
| X08204 | Select the contiguous command/environment prepared above for the unchanged conversion code. |
| X00060 | Invalid COMSPEC exits before a consumer exists; release at that exit. |
| X00061 | Reject the exact MAX_PATH character count because NUL needs one additional byte; release the unconsumed request. |
| X00062 | Preserve EXECUTE identity and original tail for Run16 while keeping the constructed host command alive across the non-join wait. |

The capture getter now borrows existing storage; it does not introduce another
copy or lifetime owner. The existing capture test checks source-memory changes
cannot alter the captured handle values and that abort invalidates lookup.
An unrelated stale launch-fixture link was exposed: its current production
launch object calls nthook_abort_child. The fixture now uses the existing
source-projection facility for that exact production function, preserving real
rollback behavior rather than adding an always-successful test stub.

## Delivery update

P4 cached build0, dual26, capture169 and launch74 assertions passed. The actual
published-package COMMAND/native EDIT/CMD/DOS return passed. Earlier pending
statements above describe investigation stages, superseded by this delivery.
No guest change, no Full rerun. See [receipt](p4-result.json) for identities and
failed attempts. File7/237 completed; cumulative reduction3points/8lines.
