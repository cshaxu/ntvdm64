# Scalar access and display application admission

## Inputs and method

Read-only review at28b03e73a; [selected source hashes](scalar-display-review.json). This record resolves what can safely be combined and what still needs a candidate contract. It is not a new runtime benchmark or proof of complete display equivalence. The cumulative Full run uses frozen publication inputs and remains separate.

## A-03: scalar address work

ccpusas4.c:phyR (lines522–587) first applies SasWrapMask, checks physical bounds and classifies the memory type. Dangerous spans recurse bytewise; video dispatches the width-specific callback; inaccessible memory returns its sentinel. The RAM/ROM/default branch reads bytes in descending address order through c_GetPhyAdd. write_word (1211–1223) writes high then low through two separate c_GetPhyAdd calls. c_GetPhyAdd (1316–1334) performs one translate and one resolve, then falls back to Start_of_M_area plus translated address.

Thus an ordinary word read plus word write performs four c_GetPhyAdd calls, four translate calls and four resolve calls: four query pairs, not four individual API calls. A qualifying span candidate could use two query pairs for the read/write combination, leaving byte access order intact. For10000000 such combinations this means40000000→20000000 query pairs, or80000000→40000000 individual mapping calls. The old160.8ms budget multiplies20000000 saved pairs by the historical8.041ns/pair; it is a gross sensitivity calculation, not candidate timing, and must be recalculated after committed mapping changes and extra guards.

The current adaptation alias interfaces accept page-aligned ranges only (page_span), translate exactly once, and remap slots are indexed per4096-byte page. Consequently a same-original-page span has one alias winner and contiguous translated offsets under a stable mapping. This supports a bounded fast-path design; it does not establish safety across mapping mutation, a page boundary, host backing retirement, MMIO or a callback. Retain the current type/bounds/A20 decisions and descending byte accesses; do not replace them with an unchecked native word access or retain a pointer across callbacks. Cross-page spans fall back. No per-byte cache or duplicate mapping authority is needed.

Disposition: conditional mirror candidate, not implemented in the adaptation-first batch. A B-only helper cannot remove the existing four mirror-side calls without changing their callers. Admission requires an exact per-point patch, range/alias/remap/owner/boundary differential tests, actual selected read/write contracts and approval. Do not force a cache into B just to claim zero mirror delta. The candidate remains O(B) byte work and O(1) temporary space, with extra constant guards; no persistent allocation is proposed. Real eligible RMW count and net timing remain unmeasured.

## S-05 / D-02 / A-05: invalidation is more than dimensions

nt_graph.c:1064–1070 counts down mode_change_now, applies choose_display_mode, then clears mode_change_required. Its comment explains why pending remains set during application: mouse flush must not use incomplete mode state. The alternative branch starts debounce and calls DelayMouseEvents. ega_tick_delay has only three textual references (declaration631, reset881, store1111); it is not the active mode_change_now countdown. Removing that dead variable creates mirror differences and is not admitted merely as an adaptation cleanup.

gfx_updt.c:758–770 flag_mode_change_required sets pending, replaces five mark callbacks with simple_update and both scroll callbacks with dummy_scroll: seven callback assignments. reset_paint_routines:786–793 sets pending and replaces calc_update plus both scroll callbacks. Therefore a dimensions-only cache can skip necessary restoration even when the resulting width and height are unchanged. This is a source counterexample to the cache predicate, not a measured user-visible failure.

choose_vga_display_mode:474–587 derives stride from chain4/256-colour/seq-chain4/chained organization, wrapping from screen start/length and chain organization (V7 sequential modes skip that assignment), split state,200-scanline state and mode selection. It then sets plane pointers, update routines, host paint routines and full-refresh state. Plane enablement and character/pixel geometry are additional inputs in these callees. Width/height equality is insufficient. The restoration and refresh effects must be accounted for separately from computing a configuration description.

Disposition: retain C ownership of register interpretation, callback application and debounce. B publication owns capture delivery and dirty wake coalescing; the independently committed9c82862ab addresses that boundary without duplicating VGA state. Do not add generation fields without a reachable reentrant invalidation trace. Current source inspection does not prove such reentry. Do not claim Q removable applications from M observed applications: equality and restoration work have not been measured. Complete descriptor/oracle and actual pending/apply/flush contract coverage remain required before A-05 approval. This is not closure of all S-05 tests.

## Accounting and remaining work

This review changes no production code, allocations, query counts, complexity, storage or mirror points. New measured performance benefit0; no timing sample was taken. Seven invalidation callback assignments and four mapping query pairs are source-derived counts, not dynamic telemetry. Existing publisher measurements and mapping measurements remain their own evidence and must not be added to a hypothetical scalar/display gain. Next independent work is completion of the cumulative Full receipt and actual display contract coverage; unapproved scalar/event mirror candidates do not block those steps.

## Executed display dependency contract

Follow-up after26dbe13a5: [permanent standalone fixture](../../../../test/observation/vga-mode/contract.c), [CMD reproduction](../../../../test/observation/vga-mode/run.cmd), [results and hashes](display-application-contract.json). The repository projection helper selects the current flag_mode_change_required, reset_paint_routines and choose_vga_display_mode bodies. A first configure failed on an ambiguous comment delimiter; the unique surrounding conditional fixes projection selection. Production source remains untouched.

The x86 /MT /O2 fixture passed38 checks across two invalidation entries and eight applications, all with height400. Cases distinguish ordinary stride80, chained160, chain4/256-sequential320, preserved wrap under V7 sequential addressing, wrapping by start address, split/pixel-height/mode selection and the CGA oversized-length fallback. Each application calls plane-pointer setup, update selection, host paint selection and refresh in order. Invalidation changes seven callback identities, while reset changes three. This provides executable counterexamples to geometry-only equality; it is not a proof of the full VGA decoder or exact downstream callbacks, which are recording stubs. Callback placeholders are not invoked and do not assert ABI equivalence. Reentrant invalidation, actual debounce and full painting remain outside this fixture.

Process wall time240.2329ms including startup, one deterministic run. No timing A/B or guest speedup is claimed. Eight calls produce32 recorded downstream calls, plus two invalidation entries; the five original mark assignments and two original scroll assignments remain unchanged. Test work/space is bounded O(1). Production time/space, allocation count, mirror points and lines remain unchanged. The evidence supports keeping a full-state admission boundary; it does not justify adding a second state authority or waiting for speculative frame deduplication before retaining the existing publisher repair.

## Actual pending/debounce/apply/flush contract

The same standalone test entry now also projects the complete current nt_graphics_tick function. Cadence constants are extracted from current nt_graph.c and nt_ega.h at configure time. Nine checks pass: blocked tick does no routing; pending enters the two-tick debounce with one mouse delay; application sees pending still set; completion clears it; two subsequent ticks produce one calculate/publication; stream mode routes to its text update/configuration; non-EGA mode flushes; palette/cursor work is retained; ConsoleNoUpdates suppresses calculate while preserving publication. The ordinary pending-to-apply-to-first-flush case uses four ticks, one mode apply, one mouse delay, one calculate and one publication. These are controlled call counts, not measured real display latency.

A controlled apply callback sets pending again. The exact original completion then clears it. This executes a counterexample to preserving arbitrary callback invalidation, but does not establish that an actual producer can reenter this production call chain. No generation state is added; production fix admission still requires actual producer/stack evidence. The test does not execute the downstream renderer or prove final host paint. Contract process time43.7949ms, including startup and concurrent Full activity; no guest performance inference. Both tests pass through the permanent CMD entry. Production runtime work, allocations, state and mirror delta remain0 for this contract change.


## Current admission correction under the no-new-state constraint

The earlier requirement for a complete descriptor/oracle before A-05 describes the superseded cache proposal, not remaining implementation work. The owner prohibits additional generation/recovery state; D-02/A-05 now explicitly reject a second mode descriptor/cache and geometry-only application skipping, as recorded in [the actual call-chain audit](state-minimality-audit.md). Do not build that mechanism merely to complete the older gate. Existing source-projected contracts and real downstream ownership remain evidence; unknown real reentry is still unknown and cannot justify a new state machine. Further work concerns actual duplicate operations and reachable correctness defects under existing ownership. Production change, runtime cost and additional storage remain0.


## Scalar preparation rebased after combined-query repair

The retained diagnostic-only [two-site patch](scalar-span-diagnostic.patch) is regenerated against the current c_GetPhyAdd implementation; [source identities and explicit costs](scalar-span-preparation.json). The former translate/resolve-pair accounting is historical. For one eligible word read plus write, the now-committed combined query is called4 times; this diagnostic would call it2 times. It must not claim an additional8-to4 interface reduction after the combined-query repair already removed those split calls. Cross-page accesses retain their existing mapping/access sequence; byte reads acquire an additional width test without saved queries. Persistent state/allocations remain0 and source remains O(B) byte work with O(1) temporary space.

The patch adds16 lines in two semantic regions and removes0, so it is neither a mirror reduction nor production-approved. Preparation is not validation: actual-body differential tests with real backing, alias/remap/A20/type-boundary coverage, generated code and mixed-width costs are still required before an approval recommendation. No diagnostic compile or benchmark runs concurrently with the active guest timing series. This records a concrete candidate and its costs, not a claimed implemented optimization.


## Diagnostic scalar body differential contract

The prepared candidate now passes a bounded x86 /O2 /MT differential fixture using actual projected readSelfMod, c_GetPhyAdd, phyR and write_word bodies plus the current physical_mapping/host_context implementation and real allocated backing. [Three runs, source/binary identities and limitations](scalar-span-contract.json), [reproducible fixture, projections, build command and raw logs](scalar-span-contract.zip). Coverage comprises2040 reads and68 writes,16233 assertions: widths1/2/4; same-page/cross-page; A20 on/off; RAM/ROM/video/inaccessible/mixed-page reads; overlapping aliases, single translation, remap/unmap and ordinary restoration. The initial compile failed because the fixture omitted IBOOL; the corrected fixture compiles, with unused diagnostic-name warnings, and all runs pass.

For this coverage mixture, queries originating inside the tested bodies decrease2284→2044,240 fewer (10.51%). Setup and verification queries are excluded. This is an exact test-work count, not a guest workload prediction. Read results, recorded video callback requests and written bytes agree; video is a controlled provider, write caller classification is not executed, and actual byte-access ordering is supported by the source rather than hardware tracing. No concurrent mapping mutation or owner change is injected inside the synchronous access. Time remains O(B), persistent storage0 and branch-local pointer storage O(1); exact optimized stack use is not yet measured.

No production change or mirror approval follows from this test. Full candidate translation-unit integration, emitted-code inspection and byte/word/cross-page timing remain required before recommending the16-line/two-site patch. The three recorded process durations include startup and are fixture execution receipts, not measured optimization speedup.


## Corrected full-TU compilation and local cost check

The latest [diagnostic patch](scalar-span-diagnostic.patch) supersedes its earlier IU8-pointer draft without changing the two-site/+16-line count. The actual base_def.h macro maps byte to IU8; phyR's original local byte consequently hides the typedef, which the first miniature fixture had missed. Full-TU compilation caught this. The candidate now spells the branch-local pointer unsigned char, and the differential fixture includes that real macro;2040 reads/68 writes still pass. Both complete baseline and candidate TUs compile with the extracted production command and isolated object/PDB/assembly paths. Production source, normal ccpusas4.obj and NTVDM hashes remain unchanged. [Identities, counts, code generation and timings](scalar-span-cost.json), [raw logs, exact commands, fixture and assembly excerpts](scalar-span-cost.zip).

Five alternating pairs,10000000 operations per row per run, ordinary RAM and current mapping provider:

| Workload | Baseline median ms | Candidate median ms | Faster pairs | Mapping query count before→after |
| --- | --- | --- | --- | --- |
| Byte read | 120.0944 | 116.7065 | 5/5 | 10000000→10000000 |
| Same-page word read | 223.2548 | 132.2110 | 5/5 | 20000000→10000000 |
| Cross-page word read | 215.5801 | 202.6394 | 4/5 | 20000000→20000000 |
| 75% byte /25% word read | 126.9716 | 115.1083 | 4/5 | 12500000→10000000 |
| Same-page word write | 184.8051 | 93.5985 | 5/5 | 20000000→10000000 |
| Cross-page word write | 213.5767 | 153.9144 | 5/5 | 20000000→20000000 |

All paired checksums agree. Counts are source-derived for these uncontended workloads, not dynamically instrumented guest counts. Byte/cross-page paths have no query saving and retain additional guard work; their observed improvements cannot be attributed to query elimination. Compiler inlining/code layout and host variation remain possible contributors. The production-command TU itself has altered inlining: candidate phyR includes an out-of-line c_GetPhyAdd call as well as its loop's inlined query. Therefore the projected-body microbenchmark is not a whole-TU runtime or guest performance result.

Asymptotic work remains O(B), with O(1) temporary space and no new persistent state/allocation. Exact object code-section bytes increase9172→9280 (+108), total object40116→40258 (+142). Source guards and code-size growth are costs even though these local timings favor the candidate. Current LF-normalized whole-file Git comparison against original blob57aa76d5 gives+321/-54,29 mechanical hunks; candidate+337/-54,31 hunks. This Git segmentation differs from the earlier combined-query accounting; do not reinterpret that as a source change or raw full-population census. The invariant current patch delta is two new semantic regions, each+8/-0, requiring approval. No product link, guest acceptance or production approval is claimed.
