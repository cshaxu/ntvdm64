# S23 P19 allocation and redirector headers

Continue DIR files48-50 after softpc.h. Fixed XP SP1 raw objects remain the
reference; no original guest or implementation algorithm is changed.

| File | XP blob | Before | After |
| --- | --- | --- | --- |
| inc/suballoc.h | 92db161af6d38171e5383df58ac3a8c6b869929a | 2/4 | 2/4 |
| inc/vdmredir.h | 14823521c63ff766087a0cd13c40f77b208ac77a | 4/5 | 1/2 |
| inc/vrnmpipe.h | bc8854ce90b99b91cf48da7dbb5d0b5c5601861a | 1/2 | 1/2 |

## X00335-X00336: host commitment granularity

Original config.c accepts PIFExtendMemSize in KB, with a 1024KB minimum.
Original xms.c subtracts64KB, reserves that size through VdmAllocateVirtualMemory,
and initializes the suballocator over it. nt_mem.c rounds reservation to PAGE_SIZE;
CommitChunk rounds callbacks to COMMIT_GRANULARITY. For example an accepted
1028KB setting leaves964KB, divisible by4096 but not65536: committing its last
64KB chunk would extend60KB beyond that pool. VdmCommitVirtualMemory does not
clip to the suballocator pool; it submits the supplied range to VirtualAlloc.
Thus preserving the modern x86 page-granularity selection is an integration
boundary, not merely a test's preferred callback count or efficiency claim.
This is a source-level range proof, not a claimed new runtime reproduction.

Defining historical i386 globally selects the different XMS/native-pointer and
monitor branches. Replacing the original conditional loses the required error
exclusion; deleting the non-x86 original branch is not authorized by lack of use.
Keep the smallest _M_IX86 selector and its diagnostic mapping. The mapping is
accounted with that necessary selector, not retained solely for line numbers.
Both points remain pending. Existing suballocator lifecycle evidence and actual
XMS/CCPU callbacks are reused; no new allocator or duplicated algorithm.

## X00337-X00340: original lines and SP3 guest interrupt

X00337/X00339/X00340 are redundant #line markers following excluded original
bodies. Preserve every existing error marker, restore the excluded body's line
extent, and retain all other original bytes. Only X00338 remains: NETWORK_LINE3.

[H032](h032.md) records a real async pipe read receiving PONG without its callback,
the same timeout with previous host control, and recovered real read/write
callbacks when paired with original SP3 REDIR.EXE's INT73 registration. Original
SP1 host expects INT72. Current assets/winnt-guest-manifest.json still names the
same original REDIR hash8ecf05026ec3b12b93a0809040e45a43902b16f4a392305be21b2a8417850126.
vrinit.c calls the existing PIC provider with NETWORK_ICA/NETWORK_LINE.
Keep this one-line operand/comment replacement; no guest patch, PIC algorithm,
version branch or new state. This evidence-backed residual remains pending.
Mechanical proof and final measurement: build/t485-s23/p19/vdmredir-proof.json
and census. All12 existing error markers are retained. Nonexcluded line positions
match XP; the network operand is the sole remaining source difference.

## X00341: asynchronous guest-buffer ownership

DOS_ASYNC_NAMED_PIPE_INFO is host-only: vrnmpipe.c allocates sizeof the structure
with LocalAlloc. Its added PrivateAsyncState points to the per-operation owner,
epoch, numeric guest locations and staging buffer. prepare copies write data
before submission; complete commits read payload before error/count, rejecting
stale owner or failed guest destinations; release retires staging and state on
submission failure, completion without ANR, and the original callback/close paths.

Original async ReadFile/WriteFile assumes a stable native guest pointer spanning
asynchronous completion. Current guest-location leases are bounded and cannot
remain live across the host I/O wait. The staging allocation is therefore an
actual lifetime boundary. Original Buffer/ANR/Semaphore and result pointers have
separate meanings; repurposing them would add casts/unions and corrupt those
contracts. A separate global lookup duplicates ownership. One private pointer is
the minimum request attachment, without new queue or parallel completion state.
[Completion evidence](../m0-t430-s4-redirector-copy-completion.md) records actual
production-adapter failure-order tests, and H032 records real guest callbacks.
Keep this field and its associated line mapping pending; no change to guest ABI.

## Checkpoint

Files50/429;341 ordered initial points plus5 directly coupled points =346/7321,
6975 remaining. Pending227audit+12audio=239; approved retention0.
Delivered batch delta-3points/-3lines. Cached build0, dual26 hash checks and final-package Full28/28 passed. Cumulative delivered reduction119points/378lines. S23 remains active. See [P19 receipt](s23-p19-result.json).

## Full input preparation control

The first P19 preparation found that current O:/WINDOWS/SYSTEM.DA0 no longer
matches P12's hash. It stopped before any product gate and cleaned owned q96;
full-attempt1.ps1 and full-attempt1-error.txt preserve this non-product failure.
Use the sealed P16 passing SYSTEM.DAT.CANDIDATE and USER.DAT.CANDIDATE instead.
They already contain the same q96 path; exact SHA256 values are pinned in the
P19 runner and restored-hive-inputs.json. All other installation files come from
the current source, copied and rebased by the existing owned-copy helper. Full's
normal runner then creates its own q95 copy. No user hive is overwritten and
no repair of the current user registry is claimed. No product gate was repeated
by this input-preparation retry.
