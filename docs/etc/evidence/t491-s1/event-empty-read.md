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

## Completed Win31 paired measurements

[Raw paired results and input checks](event-empty-read-win31.json), [runner](event-empty-read-win31-runner.ps1.txt). Five alternating pairs completed, ten of ten passed normal exit0. All216 guest file identities matched; SYSTEM.INI, pif-profile.txt and the authored perf.exe matched after normalizing only the owned installation path. The baseline retains all four committed mapping repairs.

| Endpoint | Baseline median ms [min,max] | Diagnostic median ms [min,max] | Paired direction |
| --- | --- | --- | --- |
| Visible | 137.4190 [127.2313,173.2244] | 128.7541 [121.2458,134.2571] | 4 faster,1 slower |
| Client invalidation complete | 138.8002 [128.7664,174.6181] | 130.1830 [122.6256,135.2296] | 4 faster,1 slower |
| Close | 101.0328 [94.5105,115.8642] | 93.2702 [82.7248,119.0589] | 4 faster,1 slower |

Eight of ten runs coalesced the visible and client-paint markers in one watcher wake. These observations support an improvement direction in this startup-adjacent workload, not a precise rendering-duration claim or a guarantee for Win95. Preparation before P0 is excluded and must not be called startup time. Timer-settled workload control is only prepared, not yet run. No guest absolute event counts were measured by this non-instrumented run; use the separate source/assembly microbenchmark accounting rather than inventing guest counts.

[Prepared production candidate](event-empty-read-production-candidate.patch) and [mirror accounting](event-empty-read-mirror-accounting.json) remain unapplied and unapproved. E1 expands existing c_cpu_take_event point MVDM-HOST-DIV-214: current patch +3/-1, net+2; fixed original-blob comparison +658/-537 to +660/-537. Diagnostic permission is not production permission. Win95 paired collection and remaining event-state admission are still open.

## Completed Win95 paired measurements

[All ten raw runs and summaries](event-empty-read-win95.json), [runner](event-empty-read-win95-runner.ps1.txt). The batch finished exit0 because its policy retains individual runtime failures and continues; this is not ten successful guests. Nine runs passed the existing known-exit1 boundary (not normal exit0). Pair3 baseline produced all five markers but the runtime observer timed out. Both pair3 members are excluded from paired performance summaries; the failed raw sample and successful candidate remain retained. All ten original-installation identity checks passed and all ten duplicated per-run packages were removed.

| Endpoint | Baseline median ms [min,max] | Diagnostic median ms [min,max] | Paired direction |
| --- | --- | --- | --- |
| Visible | 1386.7835 [926.5080,1688.1544] | 1671.2184 [1096.0897,1858.3481] | 2 faster,2 slower |
| Client invalidation complete | 1389.4939 [928.3847,1689.6821] | 1672.9239 [1097.4598,1859.9214] | 2 faster,2 slower |
| Close | 330.7365 [121.6232,539.4209] | 335.2830 [202.8445,421.4092] | 3 faster,1 slower |

Valid pairs1,2,4,5 have visible changes -6.74%,+93.69%,-3.16%,+10.08%; close changes -12.60%,-32.78%,+246.49%,-34.38%. These startup-adjacent results do not establish a consistent Win95 latency benefit. They also do not identify whether scheduling, guest initialization, event timing or another cost causes the variation. Do not dismiss observed slowdowns as proven noise. The source-level empty-atomic reduction remains real, but production admission is not established by it alone. No new production approval is requested here.

Next discriminating check: validate the prepared authored-probe timer wait, then compare after a fixed guest settling interval without changing the operation witness or relaxing exit criteria. Separately continue adaptation-first work; this unapproved mirror candidate is not a dependency of zero-mirror repairs. No new production state, calls, allocations or mirror changes are introduced by this evidence.

## Owner-directed candidate stop point

After f6b0f4d5b the owner directs priority back to remaining adaptation tasks, rather than further batches around this candidate. The already-started baseline Win31 timer-settled pilot passed five markers and normal exit0; its owned duplicated package was removed after terminal verification. No further paired runs were launched. Pilot intervals were visible118.7627ms, client-invalid completion119.8530ms and close109.6781ms; these are one baseline sample, not an A/B benefit. The10-second timer/message-pump probe is retained under build/t491-event-cost/settled-probe for a future explicitly prioritized follow-up. Candidate status: local empty-atomic reduction proven, mixed Win95 operation results, production patch unapplied/unapproved. Revisit only when this candidate is prioritized with a discriminating event-state or stable-workload hypothesis; it does not block zero-mirror work.
