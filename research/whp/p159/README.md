# P150–P159 dual CPU research

Baseline 12031da8d9. This isolated WHP graph retains the P149 low-address
x64 ABI and experimental launcher. The release graph stays on CCPU40.
No NXVM implementation was imported.

## Reproduce

Use the P149 prerequisites and the owned WHP4C4 test directory.

    research\whp\rebuild.cmd configure worker companions probes
    node tools/audit/verify-component-symmetry.mjs
    cd build\p124
    python qualify.py dos dosvga ccpu input corrupt ccpudos ccpuinput
    python bench_dual.py

The measured run reused companion and probe binaries. Configure rebuilt
the graph. The final width fixes were linked incrementally and staged
with the worker step. That step tests the linked SDK object, 34 plane groups,
compiled source list, projected files, binary identity and delay imports.

## Review

1. Dependencies. A compiles separately from SDK headers. F consumes A and
   SoftPC. Projected CPU40 owns a five-callback contract without SDK or F
   includes. Register names and types at the CPU boundary remain x86.
2. Ownership. A owns the partition, VP, emulator, pending events, cancellation
   and deadline timer. F binds the bus, registers, PIC, BOPs, guest calibration,
   A20 and display memory. F still uses SDK register and mapping types.
3. Duplication. Old P124 inc files remain as historical inputs only.
   The active graph skips them. CPU40 supplies nesting and bounded real-mode
   VGA interpretation. Its zero-budget interpreter remains available.
4. Complexity. Keep the guarded protected-mode planar loop limited to 64
   iterations and one page per operand. Fall back to the SDK emulator for
   other memory exits. No separate general instruction decoder.
5. Failure handling. A returns HRESULT, drains the timer before destruction
   and permits cross-thread wake. F treats VP failure as a worker failure.
   No mid-execution engine switch. The test observer records actual exits.
6. Organization. The graph lists five compiled units. The symmetry gate
   checks the two new module names and external ABI bindings.
7. Size. P159 A 130+20, F engine 234+3, internal header 47, state 82,
   clock 75, video 85, startup 9, projected contract 12. Total 697 lines,
   197 over the challenge. P149 counted 647 lines including diagnostics.
   The 33-line test observer is separate. Worker 2187264 to 2179584 bytes.
8. Performance. Five alternating VGA runs per engine including launch in
   dual.tsv. Medians in seconds for WHP / CCPU40 were 1.2815 / 1.1768 at
   P149, 1.3099 / 1.2847 at P157 and 1.4495 / 1.4879 at P159. Both final
   medians increased versus the historical run. No performance parity claim.

## Evidence

P155 failed the first exit marker despite a successful DPMI16 guest.
P156 restored the exit reason without weakening the check. p155.tsv,
p156.tsv and p157-qualification.tsv preserve the trials. qualification.tsv
is the final 7/7 result. Both interactive cases saved whptest with CRLF
and exited EDIT with zero. These results do not qualify the Windows matrix,
VDMBOOT, hosts without WHP or the full product suite.

Tracked B, C1, C2, guest and template changes are zero. Build projections
are separate. The nine-file sample went from 37/-36/+40 to 36/-34/+40.
c_main.c went from 9/-7/+9 to 8/-5/+9 by passing the private interpreter
through the callback. Four ABI files stayed at 10/-17/+21 and the 34
generated VGA files at 125/-91/+125. These are raw hunks, deletions and
insertions, not XP ledger charges.
