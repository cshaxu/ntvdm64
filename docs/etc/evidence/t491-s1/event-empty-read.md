# Empty-event read candidate: cost and contract evidence

## Candidate and limits

Baseline ae07e7f27. Independent diagnostic candidate changes only the projected c_cpu_take_event: acquire-read the selected mask first, and perform the existing atomic take only on a nonempty observation. The [exact diagnostic diff](event-empty-read-diagnostic.patch) is not a production patch approval. This does not resolve the separately demonstrated quick-mode arming interval. No production source, regular product object, published image or mirror diff was changed.

The empty read may miss a raise occurring after that observation; that later bit remains pending, as a raise after the old atomic take also did. A nonempty observation is not ownership: the retained atomic take decides the winner and preserves unrelated bits. The candidate never clears the entire word or treats the read as successful consumption.

## Reproduction and input identity

[Authored benchmark](event-empty-read-benchmark.c.txt), [compile commands](event-empty-read-build.cmd.txt), [raw samples/contracts/hashes](event-empty-read.json), and [selected generated function](event-empty-read-codegen.asm.txt). MSVC x86 /MT /O2 /W3 /DPROD /volatile:ms, SDK10.0.22621.0 ReadAcquire. This is the selected Windows/MSVC contract, not a claim about portable C volatile or other architectures. The assembly uses a mov/test on the empty branch; the nonempty branch retains the compiler's locked cmpxchg loop for InterlockedAnd. No lock-prefixed instruction executes in the empty branch.

Both variants compile the actual extracted notification functions and existing consumer/producer blocks. Three runs per variant of each of the two fixtures pass: twelve fixture invocations total. Each notification run exercises4096 two-producer rounds and4096 contested-consumer rounds, with exactly one winner, later raise preserved and unrelated bits preserved. HALT/RESET/timer/SAD/INTR/SIGIO and callback reassertion assertions still pass; quick-arm source replay still reproduces the same interval in both variants. These are component contracts, not full CPU/PIC or guest acceptance.

## Paired elapsed time

Five alternating pairs, seven rounds per mode per executable:35 samples per variant/mode. Each sample takes10000000 events. Mode1 also raises before every take; mode2 raises once each1024 iterations. All hit totals are asserted. Loop, sink and producer costs are included identically.

| Workload | Baseline median ms [min,max] | Candidate median ms [min,max] |
| --- | --- | --- |
| All empty | 98.8031 [97.5629,104.7954] | 8.6197 [7.4715,18.0425] |
| All hit, including raise | 201.3757 [198.1822,216.5655] | 201.1872 [197.4988,218.0282] |
| 1 hit per1024, including raise | 99.2257 [97.3811,106.8089] | 9.5337 [8.7220,15.6310] |

Empty/sparse local gains are clear. All-hit differences are within the sample overlap; do not claim a gain there or say the extra read has no cost. Do not apply the local roughly11x empty-loop ratio to whole guest speed, or add it to mapping percentages.

## Absolute work, time and space complexity

For E empty and H hit calls, the old path performs E+H atomic take operations. Candidate performs E+H acquire reads and H atomic takes, subject to concurrent changes after the observation; under contention it can enter the atomic take after a stale nonempty read. The formula is exact for these single-consumer microbenchmarks, not a universal contested CAS retry count.

All-empty10000000calls: atomic takes10000000 to0; acquire reads0 to10000000. All-hit: takes remain10000000, with10000000 added reads;10000000 producer raises unchanged. Sparse: takes10000000 to9766; added reads10000000, with9766 producer raises unchanged. No instrumentation counts these hardware operations: they are source/assembly-derived uncontended work counts. Existing API call counts remain unchanged. Both variants are O(N) for N calls, O(1) temporary space, zero new persistent state/allocations. The microbenchmark does not include multicore cache-line contention or establish a worst-case CAS retry bound.

## Complete translation-unit check

The candidate was also compiled as an independent full c_main translation unit using the actual current worker compile command, with source/object/PDB outputs rerouted to build/t491-event-cost and explicit /volatile:ms. [Receipt](event-empty-read-product-compile.json) verifies original production source, normal c_main.obj and ntvdm.exe hashes unchanged. Compilation passed with original-header/type warnings; no product link or guest acceptance is claimed. This rules out a fixture-only missing declaration but does not satisfy full implementation admission.

## Quick-event escape boundary

Current c_main QUICK_EVENT_TICK is called at DO_INST before decoding. If cpu_heartbeat starts at N>0, and no callback/producer rewrites it during those ticks, its Nth decrement dispatches and clears quick_mode. If N=0 it does neither. qevnt.c ResetCpuQevCount and dispatch_q_event explicitly set zero when their queue is empty. Therefore a nonzero countdown is not a universal guard and cannot be assumed for every instruction stream. Later producer notifications and other instruction paths can still clear quick_mode. This is a conditional instruction-count argument, not measured guest milliseconds or proof of infinite delay. Actual overwrite frequency and pending-to-consumption time remain unmeasured.

## Next implementation gate and cleanup

This candidate has measured local benefit and passing component contracts. Next: link only the diagnostic object into an independent package, exercise actual guest and relevant CPU event gates, quantify whole-operation effects, then prepare exact production mirror point/line accounting for approval. No approval request is implied by these files, and no diagnostic permission is promoted to production permission. S-04 ownership/delay obligations remain open alongside A-04; do not hide their cost in this microbenchmark.

Temporary benchmark executables/objects/assembly can be removed after the retained source, generated-code excerpt and receipts are checked. Keep only the bounded diagnostic translation unit/object and build inputs needed for the next independent link; remove them after acceptance or rejection. No O:/WINNT or main-tree build/publication was touched. Heartbeat H1-H4 remains rejected.

## Independent package follow-up

The [package receipt](event-empty-read-package.json) supersedes the earlier compile-only boundary: the diagnostic c_main object has now been archived with the unchanged current CPU objects and linked into an independent NTVDM. All194 frozen object/library/resource inputs remained unchanged across linking; the normal VdmTib nonoverlap gate passed. Both comparison packages use identity EBC85095-0C8B-409E-BCF5-BF7979E2BB64: twelve host images match byte-for-byte, only NTVDM differs. Baseline is the current package with the four committed mapping repairs, not the earlier pre-mapping mechanism baseline.

One candidate Win31 enhanced-mode operation pilot passed Program Manager/mode readiness, five Notepad operation markers and normal exit0. It is a smoke test, excluded from formal paired timing. Five alternating pairs are being collected with the same existing operation witness; repeated acceptance and Win95 remain pending. Customer-facing boundaries remain client invalidation completion, not final host/nonclient presentation. Production source and normal release outputs remain unchanged. The independent archive/object/package are retained only for this active comparison, with duplicated per-run packages removed after terminal results.
