# Partial observation updates with retained window identities

## Decision and scope

The owner accepted retaining this optimization after the 12-run visible
comparison. Work remains confined to the independent performance worktree.
Existing-identity relation/field updates no longer imply replacing every
observed window. Omitted identities, their backing and existing aliases remain
published. New/replaced identities and native capture failures retain complete
acquisition; explicit full views and destruction cleanup remain supported.
This is not complete elimination of desktop-scale work.

The host prepares names before the worker transaction, then performs its
existing non-failing field/name swaps. Worker full and partial preparation
share one implementation. The partial path resolves exact staged/retained
identities, rejects cycles, and commits links and fields without native calls
or allocation in the commit section. Existing full-view behavior is retained.
Worker-private update_window_observations uses new stable ordinal 312; old
ordinals are unchanged. No original source mirror or guest binary is modified.

## Prototype visible ABBA

Two runs per variant per dialog, all 12 passed. Every changed frame was
reviewed. Complete-frame times are upper bounds; a first complete capture has
no earlier incomplete bound. Focus changes are not control-loading time.

| Dialog | Open ms, baseline/candidate | Complete controls ms | Close ms |
| --- | --- | --- | --- |
| SOL Options | 483.61 / 421.59 | 726.5 / 711.5 | 250.93 / 177.36 |
| Custom | 230.89 / 195.06 | 390.5 / 344 | 112.75 / 112.04 |
| Best Scores | 199.53 / 174.15 | 304.5 / 226.5 | 111.72 / 109.58 |

SOL opening full transactions fell 29 to 2 and their submitted rows 22670 to
1555, with 27 partial commits covering 491 local rows. Fresh checks remained
48293 to 48676 and local precheck captures rose 5162 to 5494. Thus other costs
remain; this is not an overall 14.5x speedup. Custom OK and values 16/30/99,
all score records/buttons and all 13 SOL controls were visibly complete.
The separate single-entry materialization candidate is excluded.

## Linear relationship validation

The first prototype repeatedly walked overlapping next/parent/owner paths,
with O(K*N) worst-case row work. Matched chain tests exposed 1184 edge reads at
32 nodes and 17024 at 128. A transaction-local gray/black state per relation
reduces these to 291 and 1155, while cross-node cycles remain rejected.
Validation row work becomes O(H+K+R), H=65536 handle slots and R the union of
reachable relation paths; existing lookup costs are unchanged. Temporary
storage adds H bytes (64 KiB); no persistent cache/identity owner is added.
Retained object space and remaining full/client paths still depend on N.
This is a bound for validation, not a whole-operation O(K) claim.

Both variants passed the same retained-identity, low-word/full-handle,
generation rejection, alias-read, cycle and failed-field-commit checks. Added
long-chain native refreshes initially invalidated an intentional retained-help
field test precondition. The harness now saves/restores native help state
around the added work, preserving the original final assertion. The first
failed run and corrected logs are retained.

## Lifecycle and integration verification

Prototype coverage: 11 initial lifecycle passes plus two corrected overlap
passes. The initial witness configuration first linked callback-only symbols
into terminal-schedule, then omitted terminal hooks needed by callback/hook
scheduling. Corrected fixtures retain the original witnesses; no product
assertion was weakened. Three visible smoke flows also passed before ABBA.

Formal source uses shared full/partial preparation and linear validation.
Cached full build and fixture build returned 0. All 13 actual-source lifecycle
fixtures passed, including 291/1155 edge reads for 32/128 nodes. The initial
sandbox run could not create its private desktop (error 5, exit 2); the same
executables passed outside the sandbox. The final coherent isolated package
passed all 12 visible ABBA runs; every changed frame was reviewed. The package
manifest and executable hashes are retained in the structured evidence.

| Dialog | Open ms, baseline/integrated | Complete controls ms | Close ms |
| --- | --- | --- | --- |
| SOL Options | 459.49 / 359.64 | 695.5 / 601.5 | 250.18 / 188.20 |
| Custom | 239.19 / 192.44 | 406 / 336 | 94.33 / 85.10 |
| Best Scores | 187.01 / 158.48 | 289 / 265.5 | 103.89 / 120.22 |

These are medians of two runs per variant, not stable latency guarantees.
The Best Scores close median increased 16.33 ms; this remains a timing
counterexample to any claim of improvement in every phase. Retention rests
on reduced redundant work, boundary correctness, and the other measured
improvements; further close-path attribution remains open.

Opening full transactions were consistently SOL 29 to 2, Custom 15 to 4,
and Best Scores 17 to 3. SOL full submitted rows were 11186/22728 in baseline
and 765/753 integrated, with 27 partial commits and 410 local rows in each
integrated run. Baseline row totals vary with observed desktop population;
the transaction reduction repeats independently of that variation. Custom
full rows were 5688/5658 to 1499/1499; Scores 6451/6536 to 1123/1135. Full
freshness checks remain substantial: SOL 49116/48804 to 49497/48735. This
repair does not eliminate client-side graph-wide work or new-identity costs.

The accepted repair is selected for a separate local commit. No main-tree
merge, shared publication or push is authorized by this delivery. The
unaccepted single-entry experiment is excluded.

[Structured evidence](wow-performance-partial-relations.json) retains source
hashes, package identities, per-run counters, frame reviews and limitations.
