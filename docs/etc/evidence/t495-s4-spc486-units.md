# T495 S4 SPC486 unit coverage and repairs

## P1: CR0.WP translation lifetime

The same real-CCPU regression failed before the production repair with exit 9
(`Supervisor write translation did not follow MOV CR0.WP`) and passed after it.
It warms a supervisor write translation while WP is clear, sets WP through
the original MOV_CR provider, verifies that writes to the user read-only page
are rejected before and after a read, then clears WP and verifies writes again.
The linked map identifies mov.obj and c_tlb.obj. SPC386 masks out WP and does
not use this additional permission dimension.

The repair calls the existing flush_tlb only when WP changes in SPC486.
It changes one production file, mov.c, by one non-error mirror point and five
added lines, including the conditional and restored original #line 127.
Original guest sources and the guest archive are unchanged.

Cached x64 and x86 SPC486 builds passed. Package
31145A46-A2C3-41DB-9A65-2FDDAD1B85B3 was published to assets/release and
O:/WINNT/SYSTEM32; all 26 installed image hashes and both manifests matched.
Worker input SHA256 is CC96F6756BCC6D85558DFA3E9B8B5BAC98FD4C2A374548AEC78DBEB6A6B12B8C.
All 598 maintained unit executions passed (121.654 seconds wall time;
setup 1.107, aggregate cached build 100.652, aggregate execution 59.715 seconds;
parallel aggregate phases need not sum to wall time). The targeted integration
gates DOS4GW/NESticle and Win95 desktop/audio passed on that same package.
The latter includes windowed DOS/full-screen round trips and uses O:/drivec/WINDOWS.
The complete targeted runner took 339.116 seconds. This was not an unfiltered Full.

The new instruction fixture exercises 15 instruction cases plus reset, CR0,
BIOS C9, accessed descriptors and WP transitions. The existing TLB fixture
also covers WP checks and targeted INVLPG with an unaffected neighbor.
This is an initial coverage batch, not S4 closure.

The current pinned-XP census reports no unresolved exclusion masks. Non-guest
population remains 1418. Before/after P1: byte-identical 886/885;
identical after exclusions 1180/1179; differing 238/239;
non-error points 1763/1764; changed lines 32672/32677.
The before values use the measured current population with only P1's mov.c
change removed; they are not copied from an older technical-status aggregate.
Original guest files remain 1746/1746 identical.

## Follow-up admitted by the owner

Compare existing repairs against the restored SPC486 paths. Verify the XADD
same-register writeback candidate with actual CCPU execution and the NPX
interrupt candidate with the current source body and controlled provider
boundaries. A failure must precede each production fix. Deliver any confirmed
repairs by the targeted five steps, then finish additional SPC486 unit coverage.
Windows 98 Setup remains S5.

## P2: XADD aliases and NPX interrupt dispatch

The real CCPU instruction fixture failed with exit 5 on each of byte, word
and dword XADD with identical source and destination registers. Both operand
values were correctly staged, but destination-then-source writeback restored
the old value. Write the source first and destination last; the same 18-case
fixture then passes. No instruction decoder, arithmetic algorithm or guest
instruction is replaced. Existing distinct-register and memory cases remain.

The fixed-source projector compiles the actual DoNpxException and
TakeNpxExceptionInt bodies in both profiles. Controlled dependency boundaries
observe PIC assertion/acknowledgement, host interception and guest dispatch;
they do not replace the function under test. Both pre-fix executables failed
with exit 1: an acknowledgement of -1 still reached guest dispatch and the
hardware hook was never called. Both post-fix executables pass. IF-clear
pending IRQ and the SPC486 NE=1 numeric-fault route pass before and after.
The negative acknowledgement leaves EXT and saved EIP untouched. Each valid
vector is acknowledged once, offered to the existing host hook once, and
dispatched to guest exactly once only when that hook declines it.

The production fix uses the existing nt_inthk.h ABI, keeps the acknowledgement
signed until its failure is checked, and retains the original pending-FPU and
instruction-pointer semantics. It does not create a new interrupt dispatcher.
The source-body unit boundary is not evidence of actual external hardware;
the final product is separately exercised by the published-package gates.

Non-error XP SP1 mirror changes are:

| File | Before points/lines | After points/lines | Delta |
| --- | --- | --- | --- |
| c_main.c | 47/195 | 53/201 | +6 points / +6 lines |
| zfrsrvd.c | 0/0 | 4/11 | +4 points / +11 lines |

The six XADD points are the insertion/deletion pairs for three reordered
writebacks; no total-source-line growth is claimed. Original c_main logical
lines are unchanged. zfrsrvd restores original lines 28, 4866 and 4868.
All changed residual points remain in both live mirror registers.
The full population has 1418 non-guest files before/after: byte-identical
885/885, identical after exclusions 1179/1178, differing 239/240,
points 1764/1774 and lines 32677/32694. No unresolved exclusion masks remain.
Only two production files change in P2; the cumulative count since S3 Full is
three, including P1 mov.c.

P2 cached x64 and x86 SPC486 builds passed. Package
D9C69C54-7F7D-47AA-A2C9-C25812E0435A was published to both destinations;
all 26 image hashes matched. Worker input SHA256 is
124008EB8C9921FE8BEB4B0FB0890C522ADD69173F4DAB8B1B564D0748291ED7.
All 600 maintained unit executions passed in 117.998 seconds. The same
published package passed DOS4GW/NESticle, WOW SOL Options, Win3.1 desktop/audio
and Win95 desktop/audio. The targeted runner completed in 419.900 seconds.
This is the requested small five-step verification, not unfiltered Full.
P3 below completes the remaining restored-branch unit coverage.

## P3: restored-branch unit coverage

The existing CALLF/RETF/IRET fixture is now owned by the CCPU unit directory
and registered in the default unit runner. Its 48 cases cover operand width,
stack width, TSS width, successful transitions and rejected transitions before
state commit. New assertions distinguish the restored 486 stack-space error
code (stack selector) from the 386 result (zero). Both profiles passed.
This reuses the original providers and existing fixture, not a second CPU.

The complete instruction fixture has 18 scenarios, including all three XADD
aliases. Additional checks exercise seven register accessor pairs/constraints,
CR3 reserved-bit masking, AC clearing/setting through actual POPFD/PUSHFD,
and three ring-3 privileged-instruction rejections at the original exception
boundary. An expected fault resumes at the fixture stop instruction; it does
not emulate the tested instruction. Unexpected faults fail the process.

Coverage of the fifteen restored source files is mapped below. This is
behavioral coverage of restored branches, not a claim of complete x86
instruction-set or hardware conformance.

| Restored file | Maintained unit witness |
| --- | --- |
| bios/tape_io.c | BIOS C9 CPU identity, return flags |
| ccpu386/bswap.c | 32-bit byte swap and retained 16-bit behavior |
| ccpu386/c_bsic.c | AC set/clear and POPFD/PUSHFD round trip |
| ccpu386/c_main.c | Actual instruction decoding, widths, aliases, reset identity and privileged rejections |
| ccpu386/c_reg.c | AC/ET/NE/WP/AM/NW/CD accessors, ET immutability |
| ccpu386/c_seg.c | CS/SS/DS accessed-bit setting and reload with the GDT page read-only |
| ccpu386/c_stack.c | Stack-space fault error code under both profiles; unchanged state on rejection |
| ccpu386/c_tlb.c | WP permission transitions, read/write ordering and targeted invalidation |
| ccpu386/cmpxchg.c | Equal/unequal byte, word and dword results, memory and arithmetic flags |
| ccpu386/invd.c | Successful privileged execution and rejected ring-3 execution |
| ccpu386/invlpg.c | Selected-page invalidation, neighboring cached page preserved, ring-3 rejection |
| ccpu386/mov.c | CR0.WP transition regression and CR3 mask |
| ccpu386/wbinvd.c | Successful privileged execution and rejected ring-3 execution |
| ccpu386/xadd.c | Byte/word/dword results and flags, distinct and identical registers |
| ccpu386/zfrsrvd.c | IF-clear pending IRQ, unavailable vector, host/guest dispatch, NE=1 numeric-fault selection |

INVD/WBINVD remain original no-ops for this emulator's unimplemented hardware
cache. Their tests do not claim physical cache effects. The 16-bit BSWAP case
preserves the selected original behavior; it is not a portability promise for
undefined hardware behavior. NPX's source-body test proves dispatch selection,
not every floating-point instruction. No new production code or mirror diff
is introduced by P3.

Final complete-unit verification passed 601/601 executions in 155.104 seconds
(preparation 1.276, aggregate cached build 138.439, aggregate execution 60.877
seconds; parallel aggregates do not sum to wall time). All component and addon
coverage checks passed. Default SPC386 stack, NPX and TLB controls also passed.
The [machine-readable receipt](t495-s4-verification.json) preserves before-fix
diagnostics, the published-package targeted gates and final unit measurements.
The owner explicitly directed small-five delivery for the production fixes,
followed by complete units for additional test-only changes; no new Full
integration run is claimed. S4 is closed; S5 Windows 98 Setup is not admitted.
