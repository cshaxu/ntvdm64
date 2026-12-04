# Single-pass owner alias retirement

## Scope and mechanism

Baseline 1407b9b39. The project-owned B provider physical_mapping.c::release_owner walked every alias and then remove_alias restarted from the global head for every matching owner. With retained peer records preceding each removed record, those repeated searches make release quadratic. Single-owner head removal was already linear; an empty list already constant. This is redundant computation, not evidence of a production correctness failure.

The candidate retains the pointer to the incoming link. Removing a matching node updates that link; retaining a peer advances to its next link. Thus each original node is inspected once, surviving order and owner identity are unchanged, and no freed node is read again. Alias priority, Map/Unmap, normal address resolution, registration and public ABI remain unchanged. No index, epoch, queue, lock or derived state is added. Concurrent mutation support is not introduced; existing lifetime/serialization obligations remain.

Production delta: one B file +9/-5 lines. Mirror delta: 0 files, 0 points, 0 lines. No protected source changes. Additional persistent storage and allocation count: 0. Auxiliary space remains O(1); total alias storage remains O(A). Worst-case owner release changes O(A²) to O(A). Existing remove_alias remains for other callers; their duplicate-search opportunities are not claimed fixed by this commit.

## Repeated measurements

[Raw samples, identities and counts](alias-release-results.json); [benchmark source](alias-release-benchmark.c.txt). Five alternating A/B pairs, each process five rounds per size: 25 observations per variant/size. Same MSVC x86 /MT /O2, no LTO/counters; QPC surrounds only release. Setup uses the public APIs outside the timed interval; correctness checks verify released-owner misses, peer translations, repeated release and final cleanup. Allocation/free cost is included in release. These are synthetic alias workloads, not Win3.1/Win95 end-to-end measurements.

| Total aliases (two equal interleaved owners) | Baseline median ms | Candidate median ms |
| --- | ---: | ---: |
|0|0.0001|0.0001|
|2|0.0001|0.0001|
|128|0.0081|0.0020|
|1024|0.3575|0.0135|
|4096|8.9287|0.0541|

Small-case times are near timer resolution; no speedup is claimed there. Prior actual guest profiles observed no aliases, so this change contributes no established speedup to those profiles. Its measured benefit is removal of redundant teardown searches when multiple owners have aliases; it adds four source lines and no maintenance or persistent-space cost.

## Absolute work and correctness

For n aliases per owner in the fixed interleaved arrangement, both versions perform 2n owner comparisons and n frees. The old helper additionally performs n(n+3)/2 target-pointer comparisons and n(n+1)/2 next-link advances. The new path performs zero helper searches. At n=2048, 4096 owner comparisons remain, 2100224 target comparisons and 2098176 repeated next-link advances disappear; 2048 frees remain. Counts are derived from the exact source and deterministic input, not CPU instruction or hardware counter measurements. Loop-null checks are excluded from that comparison count.

Original allocation-failure, registration-failure, retry, overlap priority, one-step translation, owner isolation, repeated release and reuse contracts passed five times per variant. The expanded permanent fixture adds three owners and 48 interleaved aliases: remove middle-owner nodes, then head-owner nodes, then the remaining list; verify all retained translations after each step and exactly zero live allocations afterward. Expanded baseline and candidate each passed five times. These are B-only contracts and do not execute the guest CPU.

After applying this exact candidate, verify-thread-start-boundary.ps1 rebuilt actual providers and passed all selected thread/mapping fixtures; build/t491-alias-release-integrated/exit.txt is 0 and mapping.out includes the new three-owner marker. Product package and guest/Full acceptance remain separate cumulative gates; the earlier independent package predates this change. No shared publication or O:/WINNT access is authorized or performed here.
