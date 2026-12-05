# Combined physical mapping query

## Mechanism and boundary

The existing CCPU bridge performs alias translation then remap resolution synchronously. Both operations use the same thread-local current owner with no callback between them. The B-owned combined entry captures that owner once, retains the original ordered alias search and one-step translation, then applies the same remap resolution. Existing translate/resolve entry points remain available. This does not establish safety for concurrent mapping mutation or extend native pointer lifetime. The caller borrows the result only for its existing synchronous access.

Against registered original blob57aa76d5ef8fcdecee960896caac3cea4420c9c2, the existing DIV-036/097 bridge has one fewer added line: full file +328/-60 to +327/-60; current patch +2/-3, no new semantic mirror point. B changes and test changes are separate. No persistent state, allocations or new layer dependency; query remains O(A), O(1) temporary space.

For N calls, C-to-B calls 2N→N; current-owner calls 2N→N with a nonempty alias list and N→N with no aliases. Alias comparisons and page probes remain unchanged. Existing separate APIs remain; their wrapper overhead is measured below. No claim of 2x guest speedup follows.

## Contracts and local timing

The permanent B fixture uses a separate model for1000 mutations, two owners and131000 boundary queries, including overlapping priorities, remaps, null outputs, alias-only owner and repeated release. Both baseline and candidate have digest b62079b0. Existing lifetime fixture passes allocation/registration failure, cleanup isolation, overlap, owner reuse and1000 remap transitions. Tests assume serialized mutation; they do not prove arbitrary concurrent mutation or full CCPU guest execution.

Five alternating process pairs, five rounds each,10 million queries per round, MSVC x86 /O2 /MT, no diagnostic counters; all samples retained in [results](combined-query-results.json), [benchmark source](combined-query-benchmark.c.txt). Each scenario measures adapter calls, not guest execution.

| Scenario | Baseline median ms (range) | Candidate median ms (range) |
| --- | --- | --- |
| no alias | 76.8115 (70.5230–93.2771) | 58.9121 (55.3694–71.5703) |
| one alias | 123.5548 (111.0137–147.9791) | 83.3144 (75.5853–100.8885) |
| one alias and remap | 122.9767 (112.0202–143.3019) | 81.1222 (75.7663–117.2217) |
| 32 aliases | 309.2396 (277.3799–438.9917) | 264.1878 (247.3641–313.3057) |
| 32 aliases and remap | 441.5462 (348.4233–467.4758) | 383.5225 (263.7889–444.1128) |
| legacy API no alias | 90.3657 (70.5031–164.7752) | 91.4697 (81.2059–96.9204) |

The separate API no-alias case becomes slightly slower in this sample; its cost is not hidden. This is local timing, not cumulative product performance. Full product build and actual guest acceptance must be recorded separately; Win95 adverse cumulative results remain unresolved.

The independent cached product build completed x64 and x86 with exit0. The x86 ntvdm.exe link map resolves mvdm_softpc_physical_mapping_query to softpc-bindings:physical_mapping.obj. Existing CCPU warnings remain in the build log. Documentation governance passed. No post-change guest or Full run is claimed; prior six-repair Full applies to its earlier frozen package only.
