# WOW32 A15 handoff

Owner requested on 2026-12-03: stop further visible performance testing,
close and commit the remaining A15 records, and leave the work for the main
worktree to take over. No production changes or publication were made in the
main worktree. This record does not close the main worktree's active packet.

## Commits and scope

Branch: `codex/wow32-architecture-remediation`.
Code tip: `bada14c857a1b45da05d279ee2ca58a2be1ccd2f`.
The ordered A01–A15 findings, measurements, tradeoffs and prior verification
are in the [remediation ledger](wow32-architecture-remediation.json).

| A15 commit | Delivered change |
| --- | --- |
| `8b4015c00` | One worker-owned producer dependency for lifecycle fixtures; source changes and missing outputs propagate in the same build invocation without duplicate compile recipes. |
| `65ad190f7` | Remove duplicate include and redundant fresh InitTask ensure; restore two fixture identity-revalidation providers; shorten generated object paths for MSVC. |
| `bada14c85` | Give original window/thunk entry declarations shared outer-composition owners; update ABI projection to read its declaration owner and track that dependency. |

The last commit alone is not the complete A05–A15 repair series. Twenty
independent A05–A15 commits are reachable from the code tip. Main should
identify its common ancestor and import only missing commits in dependency
order, preserving its own work. This handoff does not authorize an automatic
merge or claim that a future merged package has passed these tests.

The complete audit repair range is `b0e437121..bada14c85`: 24 commits including
the four A01–A04 prerequisites. The observed main tip was `fcdc9a09e`; its
common ancestor with this branch is `277ca306a`. Compare existing changes
before importing this range; do not blindly replay the older performance
handoff/merge commits preceding `b0e437121`.

For `bada14c85`, production/composition changes are three headers plus one
template: 122 added / 92 removed lines. Two fixture headers and fixture CMake
change by 6 added / 20 removed lines. Evidence JSON is counted separately.
Original-mirror changes: zero files, zero diff points, zero added/removed lines.

Runtime time complexity, space and computation counts are unchanged by this
declaration move. Eighteen duplicate window/thunk declaration copies are
removed from fixtures; guards/includes increase total text. All 18 provider
initializer blocks and DllMain remain textually identical. Production `.text`
is byte-identical before/after. There is no runtime speedup claim for this
part. The other A15 changes' measured build costs, fresh-init counts and
correctness tradeoffs remain recorded in the ledger.

## Verified package

Package `80CFFF87-4082-4F86-8B90-7F910BC49AA4`:

- Cached complete build and isolated staging passed.
- Full: 33/33 passed. Nine gates retained from the identical package after
  identity recheck; 24 gates completed in the final continuation.
- Nine lifecycle/extension contracts passed. Actual BOOLEAN and Windows
  loader fixtures passed, including eight attach/unload rounds.
- Library boundary and documentation governance passed.
- Final identity: 4044 source files byte-identical; three new headers changed
  only from CRLF to LF, with exact reversible byte proof. All 26 build/staged
  image hashes match. The compiled-input manifest is retained separately.
- 1650 registered build/measurement evidence files were checked: none missing
  and no hash mismatch. This does not mean every possible test has been run.

Win95 tests use the owner-selected main-tree `compat95.sys`, 5741 bytes,
SHA-256 `B40BFBE00E5C2D6A135A3D7D328D3453AA279BF668381894C2E47262F865A8A1`.
They do not require or load `ioscmp95.sys`. The separate `.386` inputs are not
the retired `.sys` driver. Selected test launch/copy wrappers live under the
isolated evidence directory; the side branch did not partially import the
main tree's newer addon source or release toolkit.

Retained failures are not hidden: the first Full attempt found a fixture
declaration extraction dependency on the old template, which was repaired.
The next attempt found two Win95 audio cases still using the old `.sys`
launcher. Their isolated wrappers were corrected and both audio cases passed.

The [handoff receipt](wow32-architecture-a15-handoff.json) includes final gate
results, identities, selected input provenance and the owner-stop receipt.

## Visible acceptance: stopped by owner

Screen capture recovered: native BitBlt returned success/error 0. A completed
single Custom smoke run showed eight controls, correct OK label/border and
values 16/30/99. See the retained [actual frame](wow32-a15-custom-pilot.bmp)
and [probe log](wow32-a15-custom-pilot.txt). The tracked log uses LF line
endings; the receipt records both its hash and the original raw log hash.

The first observed complete client frame was at 266 ms after the open command;
the 219 ms frame still lacked the Mines value. Later changes near 14 seconds
were focus-border changes, not loading. This is one observation with sampling
bounds, not a repeated performance result or an A12/A15 speedup claim.

The subsequent ABBA series was interrupted at the owner's request during
`a12-sol-restored-abba-1`. Its partial data is excluded from acceptance.
The exact disposable runtime was removed and no owned observer remained.
There are no unfinished uncommitted production repairs. Repeated SOL Options,
Custom and Best Scores open/close/all-painted acceptance was intentionally
left to the takeover; the Full SOL functional gate does not replace it.

## Evidence location and takeover

Retain this worktree and its build evidence before archiving or removing it.
The exact machine-local root is recorded as `source_worktree` in the handoff
receipt; the branch name and code tip above identify the Git checkout.

- `build/wow32-architecture-remediation/checkpoint-a15`: package, complete
  build/Full logs, selected-input wrappers, manifests and identity receipts.
- `build/wow32-architecture-remediation/a15`: dependency experiments,
  declaration/ABI proofs and targeted results.
- `build/wow32-architecture-remediation/final-dialog`: observation executable,
  sources/protocol identities, smoke screenshots, interrupted series and
  `owner-stop.json`. Do not resume tests without the owner's direction.
- `build/wow32-architecture-remediation/completion-audit.json`: prior checklist;
  its pending-paint state predates the owner-stop decision in this handoff.

The prepared comparison is A12 versus A15, therefore measures A13–A15
cumulatively, not the full A05–A15 series. If resumed, use identical guest
inputs, explicit package identities and balanced ordering. Inspect real
complete frames including Custom OK; distinguish first/repeated opens,
capture overhead and focus/caret changes. Do not infer full paint from window
visibility, metadata or the last changed pixel alone.

Retained algorithmic bounds and opportunities (including O(R) publication and
unproven invalidation coverage) remain explicit in the ledger. Delivered
bounded repairs do not claim that all future architectural costs disappeared.
