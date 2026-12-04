# T486 A01–A06 fixed-object admission review

## Scope and evidence identity

Read-only review of `b0e437121..112586ecc256540ba2f0b6e360b24345661c3023` (21 commits). Main `fcdc9a09e` is preserved. Source, build selection and tests were read with `git show`/`git grep` against the fixed endpoint, not the changing A15 worktree. No build, runtime, publication or source modification was performed by this review. Historical measurements below are the side branch receipt, not merged-main acceptance.

Primary receipt: fixed endpoint `docs/etc/evidence/wow32-architecture-remediation.json`, work A01–A06. Relevant commits are the first six of the 21:

| Item | Commit | Change and conclusion |
|---|---|---|
| A01 | 0e65f1662 | Original/generated include roots restricted by actual source owner. Appropriate compilation boundary repair; no runtime ABI change. |
| A02 | 83def8c9f | Three registration diagnostic bodies preserve caller LastError on every exit. Appropriate correctness repair. |
| A03 | 5f1a6b30c | Call-local sorted row-pointer lookup and existing-pair bitset. Original attachment policy and commit ordering retained. Appropriate indexed view, with explicit space tradeoff. |
| A04 | 6e7d28d81 | GDI live-slot index and lowest-free hint retain native[] slot authority. Stable guest identities and deletion ownership preserved. |
| A05 | 39505f3a0 | Immutable native procedure entry pages with sorted indexes. Existing callback lifetime retained; publication follows successful page finalization. |
| A06 | 7aa24ae77 | Registry token leases separate from provider serialization. Correct ownership placement and exception-safe release; lifecycle boundaries below must not be overstated. |

## A01 — source-owned compilation

`tools/build/wow32/CMakeLists.txt` removes directory-wide original include roots. `wow_unit` supplies them only when actual source is outside compat/lib; generated-table prerequisites are likewise selected by actual SOURCES rather than legacy target names. `genwowit` has explicit roots. This removes accidental B-layer compiler search access without copying headers or changing code providers. Recorded result: 234 inherited roots removed from 78 B units, eight boundary graphs/331 objects passed.

Merged-main risk is build-file conflict resolution: retain main's later source projections and /FI bindings rather than replace its CMake file wholesale. Validate all selected B/C objects and generated-table build ordering with the merged cached build and existing architecture boundary checks.

## A02 — diagnostic LastError

`wow_user_registration_state.c` saves LastError before environment/path/file operations and restores it for disabled, oversized, open-failure and successful writes in all three functions. Environment selection is still evaluated at each invocation, not cached. No ownership or public signature changed.

Existing `wow-registration-trace` projects the actual three production bodies through the existing SourceProjection helper. Fixture checks three functions × disabled/invalid/oversized/enabled paths, sentinel 0x12345678. Historical twelve assertions passed. Run the target on the merged tree with an owned writable output path; verify output also exists for the enabled case. Standalone linking of the entire registration object is not a required substitute.

## A03 — input plan ownership and rollback

`wow_input_group_lifetime.c` adds an index in the existing per-call plan allocation. Original row order remains the commit order; only pointer lookup is sorted. Pair bitmap uses normalized row offsets and checked ULONGLONG sizing. Storage bounds are checked before allocation. Existing/native endpoint validity is still checked. Fallible reservation precedes membership/native commit; failure frees the existing plan and reserved links.

This does not replace original Recalc2 fixed-point semantics, reduce the native all-pairs reference graph, or remove every quadratic loop. Each missing native link is still reserved separately, and duplicate native-TID checking remains quadratic. The receipt's small complete-graph two-allocation measurement must not be generalized to every link topology. New lookup memory is O(T²) bits plus pointer index; it is not a second persistent task authority.

Merged tests: existing `native-input-contracts` and `wow-input-plan-scale`, real `wow_input_lifetime_fixture.c` allocation/native failure and detach/teardown contracts. Preserve real desktop/native thread tests; compute-only scale is supplementary. Receipt reports native lifetime pass, three allocation failure points and expected native-failure exit91.

## A04 — GDI identity and retirement

`wow_gdi_alias.c` retains native[] as slot storage. ordered[] only stores live slot numbers; all changes use the existing SRW lock. Native lookup is binary; guest lookup remains direct. Lowest-free hint preserves guest slot reuse, including sparse removals. Remove acts only on an occupied slot; native deletion retains aliases on failure and preserves the existing error result. Index insertion/removal is O(L), not constant time. Fixed storage increases by 32776 bytes.

Merged tests: existing alias fixture and `wow-gdi-alias-scale` from fixtures/wow-boundaries.cmake. Retain full-table exhaustion, non-slot native ordering, lowest-free reuse, selected-object/native-delete failure, native handle reuse, DC/metafile retirement and repeated retirement assertions. Receipt reports 224 native objects and full-table/sparse coverage; it does not establish arbitrary concurrent application behavior by itself.

## A05 — procedure entry ABI and lifetime

`wow_window_procedure_entry.c` prebuilds fixed 16-byte x86 entry slots in a writable page, seals the complete page RX, flushes instruction cache, then publishes indexes. Every slot refers to a stable descriptor; descriptor procedure/callback is initialized before its entry is individually published. Descriptors and pages never move or reclaim during process life, preserving the existing stable WNDPROC contract. Lookup is rechecked under exclusive lock, and failed allocation/protection/flush unwinds unpublished resources. Reverse lookup admits exact published entry starts only, not interior or unused slots.

The stub remains the existing x86 five-argument adapter and stdcall cleanup contract. This is not a portable x64 code emitter and should not be represented as one. First-use memory grows while many-entry code pages shrink; no whole-application speedup is established.

Merged tests: `wow-window-entry-scale`, its initial and page-growth failure injection modes, eight concurrent creators, exact dedup/reverse mapping, call/LastError, RX page properties, interior and unused-slot rejection; plus existing real native window lifecycle tests. Fixture includes 1024 entries and page-boundary failure coverage. Product DLL link and actual WOW window callback exercise remain necessary after merge.

## A06 — token leases and provider synchronization

`wow_registry_binding.c` uses sorted non-reused token identities. A call acquires a parent lease while holding the token lock, then releases that lock before provider access; __finally releases the lease on success or exception. Close first unpublishes the token, waits admitted users to drain, then closes the provider outside the token lock. Token publication failure closes the acquired provider handle. Predefined-root numeric space is excluded from token issuance.

`mvdm_shadow_registry.c` moves data synchronization into a recursive provider critical section, wrapping all eighteen public entry points with exception-safe release and preserving LastError around locking. Native clients and predefined roots now share the same protection. Recursive entry is needed by composite provider operations. It does not call guest callbacks while holding this lock. Token lock is not held while provider runs, avoiding the former unnecessary coupling.

Explicit limits:

- Fake-provider A-blocked/B-progress proves token locking is not serializing unrelated provider calls. The real shadow provider still serializes its data operations globally; do not claim concurrent real-provider reads.
- `wow_registry_binding_shutdown` drains the detached token set, but does not prohibit a concurrent new publication into a fresh set. Fixed endpoint src contains its declaration/definition but no production caller. Thus this review does not assert production teardown registration or concurrent shutdown-versus-new-open quiescence. The present tested contract assumes the owner has stopped new admissions. This is a scope/lifecycle condition, not a newly demonstrated runtime defect.
- Same-thread closure of its own outstanding lease would block; actual synchronous shadow provider does not reenter guest/token-close callbacks. Preserve this provider boundary rather than claim callback-safe arbitrary reentrancy.

Merged tests: `wow-registry-lease`, existing shutdown fixture, real `wow-registry-provider`, registry overlay and embedding cases. Keep admitted-call drain, stale-token rejection, exception-release, exhaustion and failed-publication cleanup. The real provider test mixes native/WOW readers and a writer and verifies progress after an injected exception. The 100ms fake-provider progress expectation can be scheduler-sensitive: diagnose timeout/input state, do not weaken semantic assertions silently.

## A15 independence and merged acceptance

All six source changes, test sources and build entries above are present in the fixed committed endpoint. No A15 named path or worktree reference was found in their source/build selection. Their reviewed implementation does not require uncommitted A15. Later A07–A14 changes in the same endpoint must still be retained and audited by their assigned owners; this report is not an approval of those unrelated changes.

Admission conclusion: these six changes are coherent for integration, with no definite new ABI/ownership defect established in this read-only review. Their historical test receipts are useful evidence, not a merged-package pass. Required follow-through is the merged cached build, source-owner boundary checks, the targeted tests listed above, double publication, and requested Full on the same merged package. Preserve any already valid results only when source/input/package identities match. Record failures accurately and do not attribute a preparation/environment timeout to a production API return.