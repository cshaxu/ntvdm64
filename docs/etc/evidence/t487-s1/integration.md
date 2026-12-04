# T487 S1 — A15 integration review

Main baseline: `98cb3bdd8f50910b8917f888990859b9a389e9e0`.
Source: `112586ecc..3fac4df1c`, five commits and 19 paths.
[Path accounting](integration-accounting.json) records every source blob,
merged blob and disposition. This integrates A15 only; A01–A14 are not replayed.

## Changes and responsibilities

- The WOW32 lifecycle graph now checks the existing worker producer once per
  consumer invocation. BYPRODUCTS and existing object dependencies let Ninja
  refresh changed or absent objects before linking. No parallel compilation
  recipe, runtime queue or second state machine is added.
- `CMAKE_OBJECT_PATH_MAX=230` bounds object path components in this graph.
  Main's shorter root passing does not independently reproduce the historical
  long-worktree failure.
- `registered_init_task` retains its first lifecycle initialization and removes
  only the second call with no intervening provider callback. Thread retry,
  registration checks, publication and failure rollback remain intact.
- Three F-layer headers own existing entry, thunk and window declarations.
  The composition root consumes those declarations. The 18 provider tables
  and DLL entry body remain unchanged; BOOLEAN is not silently widened to BOOL.
  The existing ABI fixture extracts the declaration from its new owner.
- The redundant edit layout include is removed. Fixture providers follow the
  actual declared window/thunk interfaces.

## Main-specific reconciliation

The two dialog creator/keyboard fixture files already have stronger identity
and destroyed-window checks in main. A15 introduced duplicate definitions in
an otherwise automatic merge. Only the duplicate additions were discarded;
both final files exactly equal main HEAD. README keeps both evidence indexes.
The newer main CMake and composition changes remain. Source-range evidence is
preserved, not used to substitute for final-package acceptance.

## Evidence and validation

[Build review](build-review.md), [source review](source-review.md) and
[evidence review](evidence-review.md) are independent read-only reviews.
[Preservation receipt](preservation.json) identifies the 1,523 retained raw
files (80,122,867 bytes), their full hash manifest and the fixed-range Git
bundle. Source worktree and unrelated symbol research remain untouched.

The six-stage dependency experiment passed: warm, unchanged, changed fixture
provider, restored source, missing outward object and unchanged again.
Each invocation checked the producer once. The observable fixture mutation
changed the provider and consumer within that same invocation; the altered
fixture was never executed. Source bytes were restored exactly. Missing
output was recreated without recompiling its underlying object. Both unchanged
runs retained output hashes and timestamps without compilation/linking.
Verbose nested builds report compiler actions differently; the receipt keeps
raw-line counts and Ninja action counts separately, not a false zero-compile
claim for the changed-source case. Evidence: build/t487/p1/dependency-verified.json.

Cached full build and dual publication have completed. Final package is
`BAB976BD-60C6-4DEA-B309-CCA6B2F07700`. Final targeted, painting and Full33/33 results
are recorded in the [delivery receipt](p1-result.json). No historical
A15 or T486 Full is counted as the merged package's Full.

## Mirror and guest scope

No mirror source or original guest changes. Non-guest baseline remains 1,417
files; 879 byte-identical; 1,187 identical after evidenced #error exclusion;
230 different; 1,722 points / 32,593 changed lines (26,368 removed / 6,225 added).
This batch delta is zero for every mirror count. Existing 1,746 byte-exact
guest source files, 73 archive members and 17 addon products are unchanged.
No new full guest-source comparison is implied by this zero-change check.

No overall application speedup is claimed from the single historical Custom
pilot or interrupted ABBA comparison. Broader performance investigation remains
separate from this fixed A15 integration and acceptance.
