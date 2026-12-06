# Ordinary-address resolve: zero-remap fast return

## Scope and invariant

Baseline 7de2fba67. A-01 changes only project-owned B physical_mapping.c. Every initialized mapping record owns a remapped_count equal to the number of nonzero page slots. calloc initializes both to zero. Each validated Set range subtracts the old slot's nonzero contribution and adds the replacement's contribution, writes the slot, then publishes the accumulated count. Repeated settings, partial overlap and ordinary-address restoration preserve the invariant. Count cannot exceed page_count. No new failure, allocation or public ABI is introduced. Existing serialized mutation and owner-lifetime obligations remain; this is not new concurrent Set/resolve support.

resolve still resets the output to NULL and rejects null owner/output. With no remapped pages it returns immediately without checking the address bound or dereferencing a page slot: every possible address has the same negative result. Nonempty mappings keep all bounds/slot logic. Alias translation and one-step precedence are unchanged. The state is a bounded summary of existing slots, maintained only on their existing mutation path, not a second authority or periodic verification pass.

Production: one B file +11/-3 lines. Mirror difference:0 files/points/lines. x86 private mapping record12 to16 bytes, +4B per initialized owner. No allocation-count change, no full-table scan, no per-query cache maintenance. This is an intentional storage/control-cost tradeoff for ordinary query work. Do not call it cost-free or claim all address access is simplified to constant total work.

## Repeated measurement

[Raw data, identities and paired medians](normal-resolve-results.json); [exact benchmark](normal-resolve-benchmark.c.txt). Same MSVC Win32/x86 /MT /O2, no LTO/counters. Five alternating A/B pairs; each executable runs five rounds per scenario,25 samples per variant/scenario. Query cases perform10000000 translate/resolve pairs (20000000 calls); QPC excludes setup, includes loop and volatile sink. Setter cases perform10000 calls alternating remap/restoration, include maintenance work, and exclude query loops. These are local B measurements, not guest/CCPU execution or full repaint.

| Scenario | Baseline median ms | Candidate median ms |
| --- | ---: | ---: |
|Ordinary mapping, no remaps|76.1759|68.8118|
|One remapped page, mixed hit/miss queries|74.1281|68.7515|
|All pages remapped|73.3498|68.9659|
|Remap then restore all ordinary|74.8982|67.3953|
|10000 Set calls,1 page each|0.0474|0.0545|
|10000 Set calls,256 pages each|1.7205|2.4280|

Ordinary-query median reduction is9.67%; restored ordinary10.02%. The hit/mixed cases retain page-slot reads and add a count test; their measured timing reduction cannot be attributed to removing those reads, because none were removed there. Code generation/layout and benchmark effects are not separately attributed. Setter overhead is real: +0.0071ms for10000 single-page calls, +0.7075ms for2560000 maintained slots in the batch. Do not extrapolate these microseconds directly to a guest speedup or sum them with prior owner-lookup gains. Prior valid guest profiles observed Set=0; independent uninstrumented guest A/B remains required for overall performance acceptance.

## Absolute work, complexity and storage

For each ordinary/restored query round: calls stay20000000, owner-pointer reads stay10000000, page-slot reads10000000 to0, page-bound comparisons10000000 to0; new remapped-count reads/tests10000000. Alias scans0 and hot allocations0 in both. In nonempty-remap cases, page-slot reads remain10000000 and the candidate adds10000000 count tests. These are exact source-derived counts for fixed inputs, not hardware instruction counters.

Set over K pages remains O(K). It adds K old-slot reads, K old/new nonzero classifications (two classifications per slot), K subtract/add pairs, and one count read/write per call; existing K slot writes remain. For10000 calls over256 pages:2560000 extra old-slot reads,5120000 nonzero classifications,5120000 count arithmetic operations,10000 final count writes. Compiler optimization may merge or vectorize these source operations; no machine-instruction claim. Per-query time remains O(1), batch O(N); auxiliary space remains O(1), mapping storage O(P) with4 extra bytes. No producer-side sweep or per-pixel validation is introduced.

## Correctness and validation

Both variants pass five runs of the expanded B-only lifecycle contract. A deterministic1000-step model covers partial remap/restore and200 repeated identical Set calls; all64 page results and offsets are checked after every step, followed by full restoration, null output and outside-range queries. Existing allocation/registration failure, retry, owner isolation, alias precedence, one translation, three-owner retirement, Map rollback and Unmap positions also pass. Final verify-thread-start-boundary.ps1 rebuilt actual providers and passed all selected fixtures; build/t491-normal-resolve-integrated/exit.txt is0 and mapping.out includes MAPPING_REMAP_TRANSITIONS. [Cleanup receipt](normal-resolve-cleanup.json) records removal of temporary diagnostic binaries and sources.

The implementation is admitted for its measured local query and computation reduction with disclosed4B storage and Set costs. Product package/Full and independent Win31/Win95 guest timing are cumulative outstanding gates. The earlier candidate package predates this change; no main-tree or O:/WINNT publication is performed.
