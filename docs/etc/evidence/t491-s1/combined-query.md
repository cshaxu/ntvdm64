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

## Complexity audit follow-up

The private translation helper previously repeated output initialization/null checks already performed by its public caller. It now requires a nonnull, identity-initialized output; both callers explicitly satisfy this: the public API validates and initializes, and the combined query supplies its initialized local. Public null-output behavior and the no-alias no-owner-lookup path remain unchanged. Source shrinks4 lines, no mirror delta or additional state. For N legacy translation calls entering the helper, redundant identity stores N→0 and helper output-null conditions2N→0 at source level; optimizer inlining may already remove them, so machine instruction or elapsed-time savings are not claimed. Combined queries retain one local identity initialization. Time remains O(A), temporary/persistent space unchanged.

Formal x86 fixture build succeeds. Query model131000 comparisons and1000 mutations retain digest b62079b0; allocation failure, alias overlap, owner reuse, repeat release and remap transition tests pass. Measured process times473.176ms and396.5806ms include launch and are execution receipts, not paired performance results. No new full-product/guest acceptance is claimed for this follow-up.

Whole-task production audit against fd2a5fb84 before this follow-up found6 changed files,+85/-83 lines, no new error-recovery state machine. New remapped_count is a derived nonzero-slot count maintained solely by VdmSetPhysRecStructs after zero initialization; its existing+4B storage and setter cost remain disclosed in normal-resolve. Owner mapping replaces global list ownership rather than adding a recovery protocol. Publication reuses existing pending state; thread entry removes duplicate checks. Rejected heartbeat and investigated spool/COM/redirector candidates are not production changes.

The private-helper follow-up now also passes the complete independent x64/x86 product build: exit0,82381.6845ms, [identity-bound receipt](simplify-product-build.json). The build includes relinking ntvdm.exe and the VdmTib ownership check. This is build duration, not runtime benefit; no post-follow-up guest/Full acceptance is claimed.

## Latest isolated package acceptance attempt

Latest production query/helper repairs are staged at two independent locations with package identity167A318B-AE77-4533-91DC-7172DC98613A;26 image hashes match their manifests and each other. The first new Full is terminal exit1:12 gates pass and win95-midi times out;22 later gates did not run. [Gate/publication/native-control receipt](query-full-first-attempt.json), [compact raw failure evidence](query-full-first-attempt.zip). Earlier six-repair Full remains its own version's acceptance, not this package's.

The failed MIDI observer reports HRESULT0x80070490 and no tones. Runtime observation reaches its150000ms deadline without desktop/mode completion; no retained MCI operation file exists. The sampled CPU EIP maps to translate_for_owner's entry, but one hot-path sample does not prove deadlock or a mapping regression. A subsequent independent native MIDI control passes both tones in the current host environment. That neither erases the failed run nor proves its cause. Only the failed Win95 MIDI gate is being repeated with a fresh owned guest and the same package; do not claim Full pass or start performance guests concurrently. No production changes or new runtime performance benefit in this receipt.

Follow-up: the owner reports a recent session disconnection, consistent with the audio endpoint error; exact interruption timestamps are not established. After reconnection the independent native control and targeted Win95 MIDI guest repeat both pass. [Targeted receipt and remaining gate list](query-midi-targeted.json), [raw evidence](query-midi-targeted.zip). The guest completes8 MCI operations across2 reopen rounds and renders both expected tones, retaining the established known-exit1 boundary. Recorded open durations166/110ms and play2307/2692ms are functional guest receipts, not repair A/B performance. The original failed Full remains unchanged. A new explicitly filtered invocation executes the22 not-yet-run gates from the same frozen package; results across invocations must not be called one uninterrupted35/35 run. No production patch or recovery state was added in response to the interruption.

Latest acceptance completion: the22-gate continuation exited0 with every requested gate passing. [Coverage and hashes](query-full-completion.json), [raw continuation log and gate records](query-full-remaining.zip). The12 first-pass gates, targeted MIDI pass and22 continuation gates cover35 distinct required gates without duplicate-counting;26 images remain unchanged across both publications. This is explicitly multi-invocation functional coverage, not one uninterrupted Full pass. The newer mapping package still needs cumulative runtime performance evidence; the prepared six-repair observer-control A/B addresses the earlier measurement discrepancy rather than accepting this newer package.

The permanent ccpu-event-consumers target also rebuilt and passed through the normal worker Ninja target after Full terminated, including QUICK_ESCAPE counts1/7 and1000 zero-counter ticks. No production build or test is intentionally run concurrently with the forthcoming guest performance samples.
