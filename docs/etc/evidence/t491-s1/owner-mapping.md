# Owner mapping direct ownership: implementation and measured cost

## Question and baseline

Does removing the per-access global owner-record search reduce work without changing mapping, alias or cleanup semantics? Baseline161b7e9c7. Only two project-owned B files change: compat/include/host_context.h and compat/physical_mapping.c. Mirror delta0 files/0 points/0 lines. The rejected heartbeat patch remains unapplied.

## Implementation and lifecycle

The composing host_context now owns a nullable opaque physical_mapping_record pointer. Initialization prepares its record/pages and registers cleanup before publishing that pointer. Cleanup clears it before freeing pages/record. Explicit release, registered cleanup, alias-only instances and owner reuse retain their contracts. No mapping pointer is exposed or retained by an asynchronous caller. Existing caller obligation to keep the bound owner alive remains; this does not claim to fix concurrent disposal or heartbeat retirement. The former code already relied on that obligation while dereferencing owner/list records.

Removed global mapping-record list, owner/next fields in each record, list search/removal, and an empty setter if/else. Alias list, first-match/one-step translation, page slots, allocation count and public ABI remain unchanged. No new lock, queue, generation or validation is added to the access path. Alias ownership is still checked in its existing list; do not claim all mapping complexity is eliminated.

Production diff:+15/-42 lines across2 files, net-27. New host_context pointer4B on x86; initialized record20→12B; removed global head4B. Net declared storage change is +4B per owner without initialized mapping, -4B per initialized owner, and -4B global. Heap allocator rounding and process working-set savings are not measured. Page/alias storage unchanged.

## Method and measurements

Frozen baseline and candidate compiled separately, same MSVC Win32/x86 /MT /O2 flags, no LTO or diagnostic counters. [Exact benchmark source](owner-mapping-benchmark.c.txt), [all samples and binary identities](owner-mapping-results.json), [per-pair medians](owner-mapping-pairs.json). Five A/B pairs with alternating execution order; each process measures5 rounds of10000000 translate+resolve pairs at R=1 and R=16. QPC brackets the batch only; process startup is excluded. Volatile sink and loop are included. Each variant/scenario has25 samples, with rounds within one process not independent experiments. R=16 is a synthetic scaling test, not the actual one-session product profile.

| Owners | Baseline median(range) ms | Candidate median(range) ms | Median change |
| --- | --- | --- | --- |
|1|81.1565(71.9059–94.8972)|77.0877(65.6732–95.3693)|-5.01%|
|16|230.3653(193.2096–276.0466)|78.0245(66.2950–91.2575)|-66.13%|

Single-owner paired median changes are-2.98%,-3.35%,-8.51%,-2.44%,-9.10%; all five favor the candidate, but ranges overlap. This is a local query improvement, not a measured guest launch or end-to-end speedup. Do not extrapolate the R=16 result to current Win31/Win95.

## Absolute work, complexity and tradeoffs

For each10000000-pair round, public API calls stay20000000. The benchmark binds the oldest of R inserted records: baseline owner-node comparisons are10000000×R; candidate0, replaced by10000000 direct owner-pointer reads. These exact counts follow the fixed source/input loop, not an instrumented runtime counter. Page-slot lookups remain10000000, alias scans0 in both, allocations during the measured batch0. Owner selection O(R)→O(1); translation/slot algorithms unchanged. The already-existing global-empty-alias quick path remains intact.

Set/initialize no longer search all mapping records. Releasing the mapping record is O(1) rather than searching/scanning R records; alias cleanup retains its existing cost. Control-path elapsed time has not yet been benchmarked; do not claim a measured teardown speedup. No added maintenance operation is required to keep a derived index fresh: the pointer is the resource's ownership reference, written once on publication and cleared on release.

## Verification, isolation and remaining gates

Old/new lifecycle and allocation-failure contracts passed5 times each. Expanded [multi-owner isolation results](owner-mapping-isolation.json) passed5 times each: source remap isolation, alias owner isolation, release first owner while second remains valid, unbound resolution and zero live blocks. The expanded contract was added to test/compat/physical_mapping_lifetime_test.c.

After applying the exact tested patch to this independent tree, verify-thread-start-boundary.ps1 rebuilt actual providers/session/header consumers and passed all selected thread/mapping fixtures; receipt build/t491-owner-mapping-integrated/exit.txt is0. No real guest, Full or full-product ABI rebuild is claimed yet. host_context is project-private; all consumers still require rebuilding before any package is accepted. Full checkpoint production-file count2. S-02 concurrency investigation remains open; this patch neither establishes new cross-thread mutation support nor authorizes unsafe owner retirement.

Automatic review initially rejected a combined script that wrote production before isolated proof. The safer isolated-only experiment completed first; a new explicitly scoped review then approved applying these two non-mirror files under the user's T491 implementation authorization. No bypass or heartbeat application occurred.

## Disposition

Retain as a local cost/ownership simplification, subject to remaining full-product and independent guest acceptance. Continue S contracts and subsequent algorithm work separately. No overall T491 completion or minimum-percent threshold is asserted.

Diagnostic cleanup:28 files/641211bytes removed, [receipt](owner-mapping-cleanup.json). Baseline is recoverable from161b7e9c7; benchmark source and raw samples are retained. Normal independent fixture cache remains for subsequent verification.
