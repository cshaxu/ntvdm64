# Alias maintenance: reuse search results

## Baseline and decision

Baseline 54565df9d. B-only physical_mapping.c; no public ABI, mirror, index, lock, queue, allocation policy or persistent-state change. Remove the helper's second list search by accepting the already-known incoming link. All callers establish a nonnull target: owner cleanup tests the link, Unmap finds a matching record, and failed Map registration owns the just-published head. One unlink/free implementation now serves all three paths.

Map combines duplicate-range detection with remembering whether the owner already has an alias. Only if no matching range exists does it read the initialized-mapping pointer to finish the cleanup-registration decision. Failed registration still rolls back the newly published record; existing records and priority remain unchanged. The existing synchronous register function does not invoke callbacks or mutate aliases. This does not introduce concurrent mutation support.

This is a maintenance simplification and measured insertion/deletion improvement, **not a uniformly faster Map implementation**. Repeated existing-range updates have modest measured regressions in some small scenarios, disclosed below. The accepted tradeoff is removal of a duplicate traversal and shared unlink logic without persistent storage, while preserving semantics. Prior guest measurements had zero Map/Unmap calls, so no end-to-end speed gain or loss is established for those profiles. No minimum improvement percentage is used to admit the simplification.

## Repeated A/B and cost

[Exact results and identities](alias-maintenance-results.json), [insertion/deletion benchmark](alias-maintenance-benchmark.c.txt), [update benchmark](alias-maintenance-update.c.txt). MSVC x86 /MT /O2, five alternating pairs, five QPC measurements per scenario per process, 25 samples per variant/scenario. Setup and verification are outside QPC; allocator work remains included. These are synthetic B contracts, not CCPU/guest execution. Small single-unmap measurements hit timer resolution.

| Scenario | Alias records | Baseline median ms | Candidate median ms |
| --- | ---: | ---: | ---: |
|10000 new-owner Map/head-Unmap pairs|1|1.0403|0.9131|
|same|64|2.7297|1.8637|
|same|512|21.9625|11.4026|
|Unmap all, oldest first|1|0.0001|0.0001|
|same|64|0.0117|0.0089|
|same|512|0.6254|0.3588|
|10000 existing-oldest-range updates|1|0.0940|0.1043|
|same|64|1.1821|1.3439|
|same|512|10.5657|10.5379|

The update64 paired changes were -1.18%, +8.89%, +15.76%, -11.59%, +20.04%; update1 was slower in four of five pairs. Do not describe these regressions as proven noise. At512 updates, paired changes ranged -0.81% to+0.75%. A first candidate read mapping state before even determining an existing-range hit; final source moves this cold decision after the scan. Both rounds are retained, final acceptance uses only the final identities/results. Filename-triggered elevation/redirect failures produced null samples and are excluded, not counted as successful runs; using a byte-identical ordinary benchmark name required no elevated guest process.

## Absolute operations and complexity

Counts below are source-derived for the fixed benchmark, not hardware counters. For10000 new-owner pairs against N peer aliases, Map owner-record comparisons fall 20000N to10000N. At N512 this is10240000 to5120000. The10000 Unmaps find their new head in both versions;10000 redundant helper target comparisons disappear. Allocations/frees remain10000 each; cleanup-registration calls remain10000 (deduplicated by the same existing registry). No new persistent bytes or maintenance bookkeeping exist.

For oldest-first deletion of N records, the search still visits N(N+1)/2 records. The baseline helper repeats N(N+1)/2 target comparisons and N(N-1)/2 next traversals; the candidate removes that second walk. At512 this eliminates131328 target comparisons and130816 repeated next traversals;512 frees remain. Per Map/Unmap worst-case time stays O(A), not O(1); this bulk oldest-first workload stays O(A²). Owner release retains the preceding commit's O(A). Auxiliary space remains O(1), alias storage O(A).

Existing-range updates still scan the same records and allocate nothing. The merged scan additionally remembers same-owner nonmatching records in a local boolean; updates with earlier same-owner entries incur those local assignments. This is a real computation tradeoff, not an eliminated query. Its measured cost is explicitly included above. No claim of eliminating all alias scanning or of improved guest instruction throughput.

## Contracts and integration

Final baseline and candidate each pass five repetitions of allocation/registration failure, retry, overlapping-range update priority, one translation, owner isolation, repeated release and reuse. New permanent tests cover failed registration with a nonempty peer list, middle/tail/head Unmap, unchanged peer mappings, absent/invalid Unmap status, and zero allocations remaining. The expanded three-owner release regression also passes after consolidating unlink logic.

Final verify-thread-start-boundary.ps1 rebuilt actual providers and passed all selected fixtures: build/t491-alias-maintenance-final/exit.txt is0; mapping.out includes MAPPING_MAINTENANCE. [Cleanup receipt](alias-maintenance-cleanup.json) records removed temporary binaries and sources. Production change is one B file +13/-22 lines, net -9; no new persistent storage or mirror point. Full/package/guest acceptance remains a cumulative gate. The existing independent runtime package predates these maintenance changes. No main-tree or O:/WINNT publication occurred.
