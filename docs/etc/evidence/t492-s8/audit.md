# T492 S8 test audit and Full reuse

## Admission and counting

Baseline: ccb4047b4 and the S7 package EB51321D-A58B-4675-B206-18B687A93519.
The owner admits all-test review, not merely optimization of the Full runner.
The [ordered inventory](inventory.json) starts with 1,398 tracked files in
test, including 340 script files and 25 top-level directories. Scripts include
helpers and build entrypoints, not 340 independent tests. Root metadata files
are separate from the directory count. External runner candidates are also
listed for review. Initial static discovery does not mark a file audited.

For each family in directory/file order, resolve actual callers and selected
providers; list unique assertions and environment requirements; then decide
retain, remove, merge, split or relocate. Record explicit coverage replacements
before deleting a case. Textual references are candidate edges, not proof of
execution, duplication or absence of consumers.

## Timing baseline and first source findings

S7's 36 completed Full gates sum to 2,107.406 seconds (35m 7s), excluding
outer preparation and gate cleanup. This replaces the older S6 timing as the
performance comparison baseline; the original receipts remain unchanged.

The Full setup runner invokes separate desktop startup, Windows WAV and MIDI
runners. Its Win95 FATADD runner starts another guest with its own profile.
Thus shared Windows preparation/session reuse is a concrete opportunity,
but identical Windows versions do not prove compatible boot profiles.

| Candidate | Current gate time | Required investigation |
| --- | ---: | --- |
| Win95 desktop, WAV, MIDI | 445.344 s combined | Compare driver/profile state and combine compatible scenario controllers in one guest, retaining independent receipts and final exit. |
| Win31 enhanced, WAV, MIDI | 348.839 s combined | Check profiles and reset requirements; standard mode remains a distinct boot configuration. |
| FATADD | 203.178 s | Separate bounded provider assertions from guest scenarios; retain distinct missing/duplicate driver configurations. |
| guest-audio | 170.005 s | Separate native provider checks from actual guest output and multimedia-timer acceptance. |
| compat95-version | 158.042 s | Review its version/driver matrix before claiming any guest boot is redundant. |

Full also includes static export and bounded provider checks. Their placement
and frequency need review rather than deleting their unique assertions.
The test guide contained two stale PowerShell command examples; both now name
the existing JavaScript runners.

## Execution order

1. Directory-ordered test inventory and source review, starting with
   adapter-basesrv. Distinguish fixture sources from independent case entrypoints.
2. Apply clear removals and classification corrections with callers updated.
3. Implement reuse in existing runners, starting with compatible Windows audio
   and desktop scenarios; avoid a second framework or broad shared global state.
4. Validate affected cases, then final Full with coverage mapping and measured
   boot counts and stage timings. Use unchanged published product identity
   unless a separately justified product change is admitted.

## First family: adapter-basesrv

All fourteen baseline files have source-level dispositions in the
inventory. Bounded reservation, cleanup, observation, idle, capture, layout and
wait tests retain their distinct assertions. Owned native process/event/pipe
objects do not make their controlled provider assertions guest acceptance.
The reservation test also has a real Console-handle subcase; its environmental
requirement must remain visible when arranging the suite.

`monitor_rpc_test.c` instead starts the real service, calls the real launcher
and checks actual RPC/task lifetimes. It moves to `test/integration` without
changing its executable name or assertions. Both native-family and worker
build selectors follow the new path. Native x64 and x86 monitor targets build;
the actual RPC gate passes against the S7 isolated package. Relocated source
bytes match the previous source exactly. Product source and images are unchanged.

The remaining two implementations have now been inspected: the service
image-identity case creates a suspended native process, not a running service;
the reservation fixture owns a message-only window for its handle-ownership
checks, not a guest WOW application. Keep these bounded native-resource checks
with their existing provider fixture and declared desktop requirement rather
than duplicating its setup in another runner. This corrects the preliminary
suggestion to split solely because a process/window API appeared. The runner
selection review is complete: their union has 50 unique service cases instead
of 42 plus 30 selections across the service and close runners (22 repeats).
One service catalogue now owns the union; the close runner retains its three
unique callback/hung-callback/pipe-error cases. No unique case was removed.
Neither prior runner has a discovered live Full call, so this change does not
claim a saving in the measured Full runtime.

The [P2 targeted receipt](p2-verification.json) records 50/50 service cases in
8.621 seconds, 3/3 close cases and the RPC gate passing. The existing deliberate
failure returns fixture code 91 and runner failure as expected. The runner now
retains FAIL and NOT_RUN rows rather than dropping unexecuted selections.

## Console and first host-adapter entries

The first eleven adapter-mvdm-host-out entries are dispositioned in file order.
Command scalar state, task frames, thread alert/start, guest-location leases,
DEM file lifetime and XMS allocation cover different contracts and remain.
The declaration fixture is compile-only, and the thread-start DLL is support
for its paired test, not another acceptance case.

The two native Console fixtures are consolidated in
`test/integration/console_input_contract_fixture.c`. The removed display-toggle
fixture's blocking two-record Alt+Enter/A read is preserved in
`verify_blocking_input`, after session binding. NOWAIT/NOREMOVE, key release,
native geometry, cursor and cell readback, invalid inputs and session disposal
remain. The fixture owns its Console and uses the existing private-desktop
runner. This is host integration, not evidence of guest Alt+Enter behavior.
CMake and the existing Console runner select one executable instead of two.

The [P3 targeted receipt](p3-verification.json) records the merged executable
identity and exit 0. Product source, published binaries and original guest
inputs are unchanged. No final Full timing improvement is claimed yet.

## WOW adapter coverage and selected builds

The remaining 145 WOW adapter files have purpose/coverage dispositions,
including support headers, failure leaves, import cells and resources. These
are not 145 independent runtime tests. Their distinct conversion, rollback,
callback, allocation, ownership and lifetime checks remain; neither matching
names nor shared fixture support proves duplicate coverage.

Six actual native font/GDI/input fixtures and their shared input witness move
unchanged to `test/integration/wow-host`. The controlled membership fixture
remains a unit. The ETM and font-tracking sources each produce controlled and
native variants; their runner now records the classification per executable
instead of duplicating the source or labelling both variants identically.

The native button focus program is different: it only researches USER API
behavior and calls no product provider. Its unchanged suppression hypothesis
fails on this host (22 assertions, exit 1). It moves to observation, remains
opt-in, and is explicitly not a passing integration result or a product
regression. The [P4 receipt](p4-verification.json) preserves this result.

The 42-case default control runner formerly built six research artifacts it
never ran. They are removed from that target's dependencies; explicit research
requests build their own existing target. No default case is removed. The
input fixture target also no longer builds the complete WOW32 product first:
CMake already owns the actual membership object required by these fixtures.

Verification on the final affected paths: 42/42 default control cases,
the selected style research entry, five font cases, one GDI case and all five
input cases passed (the terminal case correctly expects exit 91). The final
input-only run passed after removing the full-product prerequisite. These
results do not replace the outstanding guest reuse and final Full run.

One audit action remains in this family: the unselected name-allocation
instrumentation has conditional failure assertions in the creation fixture;
its retirement must account for those before removing the header alone.

Current progress: 173/1,398 baseline files reviewed for purpose/coverage,
with the instrumentation action above still pending. The delivered and local
verification states are separate fields in the inventory. Cumulative changes
remove 22 duplicate service selections, one Console process launch and six
unexecuted default build artifacts; no selected regression assertions removed.
Session-sharing implementation and final Full are outstanding.
