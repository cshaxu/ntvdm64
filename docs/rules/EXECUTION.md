# Execution Rules

## Five-step delivery levels

Select the delivery level once for the final change set. Apply the destination and addon exceptions below.

- Small runs the incremental build, publication and all in-scope units before commit and push.
- Medium adds every integration case independent of Windows 95, 98 and Me.
- Large adds all Windows 95, 98 and Me cases to Medium, including offline checks that need their system files.

Use one [gate registry](../../test/environment-requirements.json). Each
retained functional check belongs to the unit checkpoint or a registered
integration gate. Combine compatible checks within a boot and retire
duplicates only after proving equivalent assertions. Windows 1.01 and 2.03 run only on NTDOS with PEHOOK16.
Windows 3.x and 9x run only on VDMBOOT and VDMFAT, without the former
NTDOS add-on route. Keep native host and
WOW contracts at their actual boundary. Record missing coverage until
migration and verification are complete.

Every level runs the selected CPU units on both SPC386 and SPC486. Small does not run integration tests. Existing S-closure requirements
select Large unless the owner explicitly specifies another level. Publication precedes acceptance tests;
failed tests prevent claiming delivery complete.

## Publication destination boundary

Owner clarification 2026-12-16. Default to both host destinations.
Only when the installed host set is in use may the delivery publish to
`assets/release` alone. In that case leave the installed set and manifest
intact, record the occupied target and report the single destination.
A build, validation or other deployment error does not grant this exception.
Each host destination is its own transaction. Commit the repository first.
A write failure rolls back only that destination, preserving any successful
publication at the other. Never count a failed write as an occupied skip.
A failed product gate invalidates that build at every selected destination.
Keep the selected targets stable across verification and rollback.

VDMBOOT.COM, VDMFAT.DLL, VDMBOOT.PIF and W9XTIMER.DLL form the boot runtime.
Their build and digests remain in the addon manifest. Host delivery publishes
the first three to assets/release/addon.vdmboot and the timer to assets/release/addon.drivers,
installs all four in O:\WINNT\SYSTEM32, includes them in isolated
packages and restores them together. A first publication must roll back
to absence on failure. The occupied-runtime exception above still applies.
Only these four authored addons are exempt from the destination rule below.

Owner correction 2026-12-04: `O:\WINNT` is exclusively the host/guest runtime
publication target. Do not publish or copy project `src/addon` products or
`tools` packages into it, including SYSTEM32, a packages directory, or nested
test/release copies. Do not recreate `O:\WINNT\packages`.
`assets/WINNT.zip` must likewise exclude authored addons and tool packages;
same-named original guest files remain original, verified against the guest
manifest, and must never be replaced by addon builds.

Setup entrypoints remain under `tools/win*-setup`. Authored addon products
remain in the repository's `assets/release`, consumed by those tools for
explicitly selected installation PATCH directories outside `O:\WINNT`.
Owner clarification: tools patch packages are delivered directly from their
repository directories under tools. Do not create or publish ZIP archives
for these packages, or maintain a separate package-copy entrypoint. Use the
existing package entrypoints and repository assets/release payloads.
For Windows 3.x and 9x use only tools/windows-setup/APPLY.CMD and UNAPPLY.CMD.
The original guest Setup owns installation. Never patch the installed disk in tests.
Original guest archives and installation CAB media are outside this rule.
Historical ZIP receipts describe past deliveries, not current instructions.

The host dual-publication requirement does not apply to tools or other addons.
Their targeted delivery must not create a second runtime publication just
to imitate the host five-step procedure. Historical receipts documenting
such copies are not authorization to repeat them; S11 removed those copies.


## First-principles necessity of mirror adaptations

Owner clarification 2026-12-03: a compilation or test failure after restoring
original code is not, by itself, proof that a mirror difference is necessary.
First reconstruct the original behavior, invariants and complete producer /
consumer contract. Identify the actual modern-host boundary independently of
the current adaptation. Then examine whether the observed failure instead
comes from this project's selected branch, ABI binding, caller assumptions,
resource ownership, or an incorrect test expectation.

Distinguish a necessary responsibility, an original mechanism that cannot
serve the admitted host, and the necessity/minimality of this exact difference.
Tests validate that reasoning; they do not define the product contract or
make current implementation choices mandatory. A restore candidate's failure
must be attributed before retaining the difference. Prefer repairing an
incorrect surrounding adaptation/test when that restores the original contract.
Do not justify capture, cleanup, callbacks or state merely because another
part of the same local design requires them. Prior valid evidence may be
reused, but its assumptions must still hold in the current complete call chain.

## Layer selection

Use the [component order](ARCHITECTURE.md#production-component-dependency-layers)
A, B, C1, C2, D, E, F. Select the innermost changed owner and all
outer layers. Never request separate builds or tests for unchanged inner
owners. Reuse their up-to-date outputs. A missing object or invalidated
input is a required dependency, not an excuse to rerun its unit suite.
Keep Ninja dependency validation, actual link inputs and package checks.
Do not use clean builds to defeat reuse.

Agents must review tracked, deleted and new inputs including forced
headers, generators and test registrations. Use the same from-LAYER
on all three entries when automatic classification cannot infer the
correct scope. An explicitly wider scope needs an affected dependency.
Top-level test/integration/verify-*.mjs runners do not widen a known product scope.
Shared build or test infrastructure, unknown owners and no working-tree
delta default to the complete checkpoint. Never narrow an unclassified
delivery without establishing the affected owners. Addon-only work
retains its existing route. Host work from D outward reuses verified
addon artifacts. Keep each staged run bound to one scope.

The unit boundary applies before compilation and execution. Record
the selected layer and actual cases. Preserve both CPU profiles for
selected units. Verify cross-layer integration with real dependencies.
Apply A–F ownership to L0 compilation and unit execution only within the test
plan. L1–L5 and their nested integration and reference cases must not
consult the unit owner filter. Run every case of a requested tier on a complete
matching package. Medium adds L1–L4, Large adds L5. Explicit tier unions
must select exactly the same gates. No independent Host class is allowed.
Use owner units for basic behavior. Before adding an outer scenario,
check inner tiers for the same fault, input, path and verdict. Record
the distinct assertion or reuse the existing witness. Retain
the same matrix on retry, running only outstanding gates. Build the required
integration fixtures without pulling in their providers' unit suites.
Report the L0 scope separately from integration coverage.

## Host product version by T

The active numeric T in [Current](../states/CURRENT.md) determines the
compiled host product version. For T<n>, set `APP_VERSION` in
`src/common/protocol/version_interface.h` to `0.0.<n>` using the unpadded decimal
task number. T515 therefore builds as `0.0.515`. Keep that value throughout
the T, including all S and P deliveries, rebuilds and retries. Td work
does not allocate a version. Keep `APP_PROTOCOL_VERSION` independent.

Before the first host build for a T, align the header with the admitted
task. Before publication verify that every host product image carries the
expected application version in its `NTVDM_VERSION` resource. A mismatch
blocks publication. Correct the build input and rebuild through the normal
delivery flow. Never relabel a tested package or reuse a receipt for
changed inputs. Identify distinct builds within a T by their existing
revision, delivery ID and manifest hashes. Preserve historical versions
in baseline and delivery evidence.

## Mandatory host delivery entry

Every session must use `tools\delivery.cmd` for host five-step delivery.
Follow the [operator procedure](../../tools/README.md). Use `full` with a
review file or run `build`, `publish`, `test` and finish with `full` under
one run ID. Never assemble a parallel release from individual commands.
The action `full` includes commit and push. The test level controls coverage.

Every session must automate repeatable build and test steps in the owning
repository scripts. This includes prerequisite checks, environment and
desktop selection, fixture setup, execution, evidence and cleanup. If a
step can be scripted, manual preparation and temporary patches to sources,
binaries, scripts, installations or generated outputs are prohibited.
Fix the shared entry, keep its checks permanent and verify through that
entry. Report an unavailable prerequisite explicitly. Reserve manual
steps for observations or decisions that genuinely require a person.

| Level | Test step after publication |
| --- | --- |
| Small | Audited checkpoint for selected layers, including both CPU profiles. |
| Medium | Small plus every integration gate except the registry's `win9x` group. |
| Large (default) | Medium plus the `win9x` group. |

Apply the [integration test tiers](ARCHITECTURE.md#test-foundation-and-tiers)
by capability under test. Account separately for NTDOS and real NTVWM
checks within L1. Only L1 validates live native carriers. L2 can involve a
native peer for a WOW outcome. Keep both tiers independent of each other’s
private scripts and assertions. Use L0 for Small and L1 through L5 for
[independent integration runs](../../test/README.md#test-tiers). Preserve the same gate bodies and prerequisites
in tier and aggregate runs. Report active time without double-counting overlaps.
Tier filters cannot qualify a delivery.

During tier optimization start at L0. Advance only after the current tier
passes alone and the full prefix from L0 through that tier passes together.
Check every included tier against its budget and last accepted performance.
Read Base and L0 through L5 in seconds from the cold and hot sections
of the local test.ini. See [configuration](../../test/README.md#local-temporary-storage).
Record the selected profiles with the measured limits. Use the first
output allocation after clearing the root for cold entry and subsequent
allocations for hot entry. L0 uses cold with zero proof reuse and L4
uses cold on an actual installation. Other tiers follow entry.
Use the checkpoint for L0 and active lease time for each integration tier.
Enforce each selected limit independently. The common allowance is 5 s,
including the configured Base limit to queue readiness. Standalone command limits equal
the pure limit plus this allowance. Charge overhead independently through
cleanup. For combined selections subtract the union of all active intervals
once. The complete Large run has a separate 480 s ceiling. Base, active tier time and the Large ceiling are hard limits.
On expiry stop the isolated suite Job immediately, then recover only
its own slots. Cleanup and reporting do not extend test execution.
Keep the failure even when cleanup succeeds.
On any failure, overrun or regression, return to the earliest affected
tier. Freeze later work until the prefix qualifies again. Compare the same
coverage and clock, recording preparation and cleanup separately.

Run only the requested tiers during tier work. Selection changes only the
jobs admitted to one queue. Standalone L0 and combined suites use the same
unit job, dependency scheduler and four shared slots by default, including child work and cleanup.
The default and ceiling are four for test builds and execution. Reject limits outside 1–4. Child work must use its assigned share. Validate the selected graph before dispatch.
Declare producer dependencies within the owning tier. A failed producer
blocks its consumers. An exclusive resource is a lease, not a dependency.
Dispatch ready work by tier. L0 preserves its component layer priorities.
Each executable test holds exactly one slot through cleanup. Reject
multi-slot requests. Cooperating participants required for a single
interaction share that test's lifetime. Independent cases enter the queue
separately. Interleave ready integration children by submission round and
registration order. Direct readers of one leased input use their submission
round on that producer. Skip resource-blocked work and
fill idle slots without a completion barrier between tiers. Coordinators
waiting for children hold no slots. Record ready, start and release times.
Hold the integration suite lock across run IDs
so separate invocations cannot multiply the budget. Do not raise concurrency
to improve timings.

Delivery takes an unfiltered level. For diagnosis, `tools\test.cmd targeted
RUN "gate,gate"` filters that same registry against a matching published
package. Its output cannot satisfy a delivery step. There is no separate
test track. The `full` action finalizes the selected level. A requirement
for Full coverage always means Large.

Preserve the level and closure requirements below. Select the level before
testing. Keep the package, inputs and gate selection fixed across phases.
Serialize host deliveries and installed tests. Verify all selected host destinations
and the addon release manifest before testing and committing. Stop on failure,
inspect rollback and preserve unresolved backups. Diagnose interruptions or
changed inputs before starting a new run. Never turn a failed Full into a
pass by narrowing gates.

Review the exact release set, subject and literal task paths. Exclude unrelated
work and resolve overlapping changes before delivery. Preserve unrelated staged
files. Require documentation checks, a scoped commit and matching remote HEAD.
Capture the manifest digest, test receipt and timings from the delivery output.
After remote verification, full delivery must reclaim its locked slot, including
completed retry archives and rollback copies. Standalone tests release their
own outputs on success or failure. Nested checks leave receipts to delivery.
Intermediate stages, interrupted deliveries and unresolved rollback inputs
remain protected until consumed or reviewed. Never sweep other runs.
The addon-only exception below and focused development checks remain available.

## Stop after acceptance

Owner direction 2026-12-18. Once the requested behavior passes on the
intended inputs, accept that result and move on. Do not add a control run,
repeat a passing case, rebuild an old revision, swap providers or replay
a guest merely to increase confidence or prove a more specific cause.
Use existing evidence first. Report any unproven causal claim as unresolved.

An additional comparison is justified only by an explicit owner request,
a required test contract, or a concrete unresolved failure or contradictory
result that changes the next decision. Before running it, state the question
and how the outcomes change that decision. Use the smallest discriminating
case and stop once answered. An owner stop cancels optional work immediately.
Keep mandatory delivery gates, their assertions and required repetitions intact.
Reuse eligible receipts under the rules below.

## Scratch cleanup before S closure

Account for the S's own paths under the configured temporary root, including
exploratory runs outside delivery slots. After all consumers exit, remove
disposable copies, probes and intermediate outputs using verified ownership.
Recheck the paths and record remaining counts, reasons and release conditions
in the S evidence. Preserve active or rollback inputs, reusable fixtures,
required receipts and explicitly retained investigations. Do not create an
archive of disposable files or infer ownership from a directory name.
A clean Git status alone cannot establish scratch cleanup.

## Clean worktree after every P commit

Every P commit must leave the entire worktree clean, including test,
tooling and documentation commits. Immediately after each commit and
again after push and delivery cleanup, run the following from the
repository root without a path filter.

```sh
git status --porcelain=v1 --untracked-files=all --ignore-submodules=none
```

Require exit code zero and empty output. A check limited to reviewed
paths cannot establish this. Any staged, unstaged, conflicted or untracked
entry blocks P completion and the next P. Report the remaining paths.
Resolve task-owned changes within the reviewed scope and coordinate
unrelated changes with their owners. Never stage unrelated files, stash,
discard or delete another contributor's work to satisfy the check.

## S and T closure delivery

Owner clarification 2026-12-16. Reuse the latest successful Full when
it covers the current code. Compare against the revision and inputs
actually tested, including relevant test and build inputs. Record the
matching release inputs and prior receipt. Documentation, closure
bookkeeping or a package restamp alone do not require a new Full.
If subsequent production changes lack Full coverage, apply the closure
rule below. Targeted tests alone cannot stand in for a successful Full.


When new Full coverage is needed, use the full five-step delivery,
in order: cached full build, dual-location publication, Full regression,
commit, and push. Full must identify the final published package; targeted
tests alone cannot close an S. Ordinary P deliveries within an S retain their
applicable targeted-test cadence. This supersedes plans that defer all Full
verification to a later S; previously recorded closures remain historical facts.

## Addon-only delivery override

The owner permanently authorizes publication of the complete applicable
component set as part of an approved task, including the full addon
publisher when one driver changes. Do not request separate approval
for routine publication. Review the resulting files and verify the
manifest and applicable tests. This does not expand the scope of
source changes or supersede an explicit publication hold.

Changes to any boot runtime file require host dual publication.
For all other addons, addon-only work does not
require the full five-step host delivery or Full at S closure. Build and
publish the affected addon and run its related targeted verification, then
commit/push. If the work changes any of the ten host product components,
apply the host delivery and Full rules above. Addon acceptance must still
identify the actual published binaries and preserve original guest inputs.

Record the three boot files separately in assets/release/addon.vdmboot/manifest.json.
The runtime uses those same bytes at both destinations. Keep retired driver images out of
publication. See the [T521 record](../etc/evidence/t521-s1.md).

## Production-file Full checkpoint

The test step runs the complete in-scope unit suite once at every level.
Medium and Large also run their registered integration sets. Record the unit run's setup, cached
build, execution and total elapsed time. A bounded development retry can
select affected unit cases, with final delivery requiring the complete selected scope.

Register reusable regression probes under the normal test entry. Use the
audited unit checkpoint for single-owner assertions, including tool logic
with synthetic inputs. Exercise real cross-component cases through a named
integration gate with declared environment needs and a failure receipt.
Record the covering case when one already exists. Fold reusable installation
and diagnostic assertions into the appropriate gate. State any uncovered contract.

Owner update 2026-12-10: SPC486 is the default product CPU configuration.
All Small, Medium and Large five-step deliveries must run every
in-scope SoftPC/CCPU CPU unit under both SPC386 and SPC486. The common
verify-audited-unit-checkpoint entry consumes the primary selection. Prepare
the corresponding worker graphs in the explicit build phase. Execution must not compile missing inputs. Only selected x86 worker
cases with profile-dependent inputs run under both CPUs. Include the SPC486-only case on its own CPU.
Build and discover both CTest architectures. Execute every binary per
architecture. Share only reviewed Lib/KVM source checks with identical
owner, command and properties after normalizing owned scratch directories.
Keep both registrations in the selection digest. Count one execution and
link the other registration to its successful receipt. Preserve linked sets.
Run fixed images once each, including both explicit NPX variants. Recheck
this partition when changing profile inputs or adding a CPU-specific graph.
Record both profiles and actual worker compile flags. A reviewed replay
may share its primary execution only when the two built images match
apart from linker and debug timestamps, runtime inputs and assertions
agree and the primary receipt passes. Keep both identities in the digest.
Run the second image when equivalence is unproven. Either
missing or failed required profile fails the checkpoint. An environment
override cannot omit a profile.
Keep an explicit SPC386 preset in a separate cache; do not relabel an existing
SPC486 object as a SPC386 test. Profile-independent fixture bodies remain
identified as such; the original worker CPU objects use the selected profile.

Run Full after changes to ten distinct production code files have accumulated
since the last Full, and at S closure when coverage is missing. Complete the current file before
starting the checkpoint. A production file counts once per checkpoint.
Tests, test fixtures, tools, documentation and generated publication assets
do not increment that count. Ordinary batches that change only tests or
tools run only the targeted checks for the affected code. Record the
production-file count, last Full checkpoint and exact published package.

### T497 checkpoint cadence

Owner update 2026-12-15, T497 only, from S2 P12 onward. Replace ten
with **30 distinct production code files** since the last successful
Full. Keep the counting and exclusion rules above. Every S closure
still requires Large delivery even below 30. A qualifying Full at closure
satisfies both obligations for the same final package.

- Check each candidate with targeted compilation, relevant unit cases,
  positive and negative controls and a baseline comparison.
- Group related changes for an isolated cached build and complete
  component tests. Candidates do not require individual publication.
- At main-tree delivery use Small or Medium according to the affected
  behavior, upgrading to Large at the threshold or S closure. Keep the
  complete in-scope unit suite for each delivery. Record the six review areas at
  closure and preserve each batch's evidence.

## XP guest migration delivery and test inputs

Owner clarification 2026-11-28: migrating an XP-provided guest binary is not
complete when only its source-mirror copy changes. Integrate the approved
original into assets/WINNT.zip, update its manifest, publish the actual runtime
copy, and run the affected binary. Preserve original bytes; do not rebuild or
patch guest images. Test guest inputs must come from the audited XP originals
in WINNT.zip, not an older runtime or fixture directory that silently replaces
them. Verify extracted identities against the archive manifest. Test-specific
probe binaries remain distinct from original guest media.

For guest source/build-metadata changes without runtime payload changes,
targeted verification is raw-original identity, path/dependency and consumer
checks. A changed guest binary needs its directly affected runtime tests;
host or shared loading/ABI changes justify broader regression. Do not add
unrelated runtime tests merely because a source mirror file changed. The
task's final audit must reconcile source baseline, archive and actual test
inputs, exposing unresolved older-baseline files instead of claiming XP
completion from source hashes alone.

Runtime files belong to assets/WINNT.zip. The package contract in
tools/build/guest-media.json also identifies the separate test applications
in assets/DOS.zip, assets/WIN16.zip and assets/WIN32.zip. Never publish these test applications.
Collect media requirements from selected tiers before dispatch. Expand each
requested input once in the owned batch. Consumers copy mutable files to
their own stages. MS-DOS kernels come from assets/setups/msdosNNN.zip.
Windows installation kits remain private to the corresponding setup action.

Fixed test programs live in assets/test/{host,dos,win16} with matching
sources in src/addon/test. Never declare a normal build, fixture or test
target that compiles them, even conditionally. Missing inputs must fail
without a build fallback. Only an explicit maintainer refresh may produce
these files. Keep tests linked to the current product and generated
product data in the live graph.

## Installed Windows sources for integration tests

Use the [integration test source table](../../test/README.md#installed-windows-sources)
for the installed Windows inputs. Treat the disk roots under
`<temp-root>/fixtures/vdmboot/` as read-only. The runners prepare and clean up their own
working copies under `<temp-root>` and use an independent staged product package.

Record the actual source roots and the product manifest digest in the
verification evidence. If an expected installation is unavailable, report the
affected gate as blocked unless an explicitly selected and recorded alternate
source is available. A previous test copy is never an implicit substitute.
The installed Windows sources are distinct from the guest payload supplied by
`assets/WINNT.zip` and from the two product publication destinations.

## Full retry scope

For a live, uncommitted publication, a test-only edit invalidates test
evidence without rolling back or republishing. Resume test or full with the
same RUN, revision, scope and level. Verify the staged and published bytes,
retain old evidence separately and rerun the selection. Check mixed worker
graph edits against all staged host binaries. A changed production input,
unknown input or mid-run edit cannot authorize a stale pass.

For a rolled-back Medium or Large gate failure with a sealed report,
use `tools/delivery.cmd [from-LAYER] retry RUN` after diagnosis. Keep
the original layer, RUN and level. The tool verifies the rollback,
republishes the identical package and revisits the original suite. Carry
forward only proven successes. Preserve the archived failures and backups
under attempt-N until review. Finish with the original full command.
Never edit a receipt, pass a narrower selection or retry until green.
Missing or changed inputs, incomplete reports and rollback conflicts
require investigation before a new delivery.

For a single outstanding Large gate, the owner may explicitly authorize
a reviewed observation change confined to that gate. Use
`tools/delivery.cmd retry RUN review-file` only after checking that
passed gates retain their verified behavior. Supply the prior retry
seal on line one, the sole failed gate on line two and each additional
relative path and its lowercase SHA256 separated by one space on
subsequent lines. The script requires all original inputs, the full
gate roster and a verified rollback. It accepts only reviewed additions
to the integration test input list and the two delivery retry scripts.
Archive the original input list and review alongside the failed report.
No production, ABI, assertion relaxation or cross-gate behavior change
qualifies. The ordinary retry still requires identical inputs.

Interactive tests must declare their actual environment capabilities in
test/environment-requirements.json and the applicable entrypoint. Reuse the
shared native observer preflight for private/input desktop access, real
Clipboard access and WAV/MIDI endpoints. Do not equate a connected RDP session
with an available audio endpoint, or require foreground RDP for every private
desktop test. Record missing prerequisites as environment-blocked, never pass
or an established product regression. Before debugging a known desktop/audio
failure, inspect and repeat its native environment check under the same token.
Restore missing capabilities and retry only affected/unexecuted gates; keep
prior failures and valid passing evidence. A ready preflight is not runtime
acceptance and does not rule out later disconnection or a real product defect.

Owner update 2026-11-26: after a Full run, when code has not changed, do not
rerun the complete suite. Retry only failed gates and retain passing results
for the same published package and unchanged gate inputs. If a fail-fast run
left gates unexecuted, run those outstanding gates once; they are not passes.
Record the initial failure, each targeted retry and package/input identity in
one consolidated Full receipt. Full passes only when every required gate has
passing evidence; a retry never erases a failed attempt or proves its root
cause repaired. Documentation-only changes do not invalidate runtime evidence.
Code changes require explicit affected-gate analysis under the existing
verification rules, not an automatic reason to repeat unrelated passing gates.
## Mirror-change commit census

Owner update 2026-11-27: every commit that changes mirrored code reports the
entire current non-guest mirror population, its pre-commit values, and the
commit delta. Required fields: total files, byte-identical files, identical
files after excluding supported #error branch bodies, differing files after
that exclusion, and remaining diff points and changed lines. The two
post-exclusion file counts must sum to the population. For C1, differing
files comprise deletion-only and locally edited files. Keep line endings,
EOF and #line differences in the byte-sensitive calculation.

### XP subset accounting

Owner update 2026-12-18. This scope rule takes precedence over general
two-sided accounting below. Keep the fixed alignment, raw byte identities,
proved exclusions and full lexical totals for audit. Score `src/mvdm-host`
as before. For `src/non-mvdm`, the retained source is an ordered subset of
the pinned XP source. First prove any complete ordered subsequence with
exact line bytes and distinct increasing XP positions. Keep the historical
raw alignment. Use it for scoring when the subsequence check fails.
Count only local lines in each surviving edit block,
even in retained branches. Count an insertion or replacement once, using
its full added width. An XP-only deletion costs zero points and zero lines.
Never offset additions against deletions in the same or another block.
Apply this rule also when reporting effective differences after their
separate exclusions. Guest accounting is unchanged.

Report omitted XP lines separately, including the removed side of replacements.
Keep deletion-only files distinct from identical files. A retired file adds
no subset diff and remains a population change. Scoring alone does not
authorize deletion or waive provenance, functional review or tests.
The owner's T501 S3 instruction authorizes retiring verified unused C1
files and units, including obsolete conditional scaffolding and line
compensation. Apply the [C1 exception](CODING.md) instead of the general
restoration and placeholder rules below. Check indirect consumers, tools,
tests, generated inputs, resources and every supported profile first. Recount
both sides of a comparison under the same rule. Never report a scoring
change as a source reduction.

Use the pinned XP SP1 object for each migrated file and its registered pinned
OpenNT object for each not-yet-migrated file. Record paired dependencies that
lead their directory migration individually. Do not switch an entire directory
because one prerequisite header has migrated. Identify original objects and
current hashes per file; reuse old measurements only for identical file hash
and identical baseline/exclusion evidence. Report baseline transitions and
mirror additions/removals separately from edit-only changes. Never substitute
batch-only or newline-normalized totals for this full-population report.

### Effective XP mirror differences

Report this separately from the byte-sensitive census. Count tracked host
and non-mvdm source and compare new templates against original templates.
Exclude ignored generated output, excluded #error bodies, necessary #line
compensation and wholly omitted functions or independent data.

Exclude an omission-boundary alignment from both point and line totals
only when the pinned XP text survives unchanged in a uniquely matched
source context and the apparent change has no independent edit. Record
the path, XP and retained ranges, matching context and omitted neighbor.
Recheck after source changes. A blank line, absent ID or held status alone
does not qualify. In a mixed group remove only the proven alignment lines
and count the group if any effective edit remains. Recount distinct files
from the surviving groups. Report accounting changes separately from code
reductions. See the [S17 reconciliation](../history/m0-t495-s17-closure.md#effective-scope-after-p192).

## Request Lifecycle

1. Read the task reading set in [docs/README.md](../README.md) and re-read the
   owner request.
2. Keep unapproved candidate packages in [QUEUE.md](../states/QUEUE.md). A candidate
   becomes a numeric T only after owner approval and admission to the one
   active [STATUS.md](../states/CURRENT.md) packet.
3. Record one bounded S brief in Status, select Ordinary or Coordinated
   Dual-Session Mode, and implement only its admitted scope.
4. Gather the stated evidence and run the packet verification.
5. Review the actual diff and every requirement against the owner request.
6. Make a sequential P delivery: update authorities/evidence, commit, push,
   and record any acceptance limitation.

For any S that changes production code, local source review or focused tests
are **not** completion. Do not report the S as completed or invite owner
acceptance until its required coherent package has been built, exercised,
published to both `assets/release/` and the configured `system32` target,
hash-verified, committed and pushed. Report an earlier state only as
"local verification complete; delivery pending".

Owner permanent approval dated 2026-10-14 authorizes reviewed task commits
and pushes for this project to main on its existing origin remote
(https://github.com/cshaxu/ntvdm64.git), without asking again for each delivery.
This does not waive verification/publication gates, authorize unrelated
changes, force pushes, destructive history rewrites or a different remote.

An active numeric T may reopen for its next sequential S after the preceding
S has reached its bounded conclusion.  Status must link the preceding S
evidence and state any deferred P delivery and its limitation; that deferral
does not make the P delivered or authorize a scope expansion.  The reopening
must retain one active S and be verified mechanically before work proceeds.

Owner permanent approval dated 2026-11-13 authorizes ending running product
instances whose executable paths are under `O:/winnt`, including manual-test
instances, when needed to continue delivery or verification. Verify the exact
process image paths before termination and record the affected instances.
Do not ask again for those runtime instances; this does not authorize deleting
installation files or terminating unrelated processes.

A material scope expansion, changed boundary, or failed stop condition pauses
work. Revise the S brief and obtain renewed owner approval before proceeding.

## MTSP And Td

The binding hierarchy is M<milestone> T<task> S<subtask> P<part>.

- **M** is a major roadmap outcome with a closure audit.
- **T** is an owner-approved, medium-sized package. T numbers are global,
  unpadded, strictly ascending, and assigned only at Status admission.
- **S** is the smallest bounded implementation/review goal within the active
  T. At most one S may be active.
- **P** is one sequential, reviewed delivery of an S: its accepted diff,
  committed revision, and pushed repository state.
- **Td** is standalone documentation/governance work. It may use S and P but
  never allocates a numeric T or displaces the active numeric packet.

The current product package, when one is admitted, is recorded only by the
active packet in `STATUS.md`. Between an owner-directed closure and the next
admission, Status must state explicitly that no M/T/S packet is active and
link the latest closure/debt disposition; implementation must not proceed in
that state. T95's legacy r1--r23 labels remain
run/evidence iterations, not T, S, or P identifiers. Their classification and
the Td exception are in
[task-identifier governance](../../docs/etc/operations/task-identifier-governance.md).

An owner-directed parallel-worktree admission may reserve the immediately
preceding numeric T without declaring it closed. Record `Parallel Task
Reservation` in Current and link the inspected worktree, revision and actual
state in the admission evidence. Only the next number at S1 is admitted by
this exception; it never creates a second local active packet.

## Owner-authorized parallel S worktrees

Owner direction 2026-12-02 explicitly admits S26 in an independent linked
worktree while S25 remains active in the main worktree. Each worktree retains
one local active packet. The later packet records a `Parallel S Reservation`
for the immediately preceding S and links admission evidence. This does not
close that S, waive verification, or authorize merging/shared publication.
All other preceding S closure records remain required. Integration waits for
owner instruction after the preceding work completes.

## Active S Packet

Before source, build, governance, or documentation implementation, Status
must contain these fields for the one active S:

| Field | Required record |
| --- | --- |
| Identifier Mode | Exact M/T/S identifier and execution mode. |
| Admission And Approval | Owner request, admission decision, and scope authority. |
| Objective | Observable result. |
| Non-goals | Explicit exclusions. |
| Reference Baseline | Current facts and prior evidence. |
| Files And ABI Surface | Expected owned files and interfaces. |
| Applicable Rules | Authorities that constrain the work. |
| Verification | Commands, reviews, and acceptance checks. |
| Expected Markers | Evidence that demonstrates the objective. |
| Asset Needs | Required source, fixtures, tools, or declared absence. |
| Reporting Requirements | Results, limitations, and out-of-scope disposition. |
| Stop Conditions | Events that require pausing or re-admission. |
| Exit Criteria | Closure facts required before a P. |
| Original Owner Request | Verbatim or faithfully scoped request. |
| Similar-Issue Sweep | Adjacent surfaces checked for the same problem. |

## Execution Modes

Every numeric T selects one mode:

- **Ordinary Mode:** one implementer owns the brief, evidence, verification,
  diff review, and P formation.
- **Coordinated Dual-Session Mode:** the coordinator owns T/S admission,
  replanning, independent worktree review, and P formation. The executor
  independently reviews the S brief, implements only admitted scope, gathers
  evidence, and raises material evidence, scope, or risk objections before
  continuing. The coordinator resolves those objections in Status before P.

Both modes retain one active S, the same evidence bar, and an independent
review of the final changed files. A coordinator cannot use an executor's run
log as a substitute for this review.

## Evidence, Verification, And Closure

Each implementation S delivers reproducible test source/scripts in the
repository under test/, alongside the implementation they verify. Each
capability checklist row links an exact test entrypoint/case/arguments,
expected assertions, prerequisites and source/artifact/run evidence. Exercise
the selected production caller/provider and real guest boundary where
applicable, including normal, negative and lifecycle behavior. Research notes,
symbols, trace hits, unused wrappers and test-only provider substitutes do not
prove production closure. Native fixtures/mocks supplement guest acceptance;
approved external or immutable-guest limits remain explicit non-pass outcomes.
Missing tests/assertions keep the row open. Documentation/research-only S
deliveries are labelled as such and never claim runtime capability completion.

Every investigation records exact inputs, procedure/commands, observed output,
interpretation, confidence, and follow-up in etc/ or an appropriate history/
record. A failed or unavailable check is evidence with a limitation; it is
never a passing result.

### Minimum host evidence

When a change affects host dependencies, record the affected release
images and check their imports and runtime API use against the
[minimum Windows host](ARCHITECTURE.md#minimum-windows-host). Reuse
existing evidence for unchanged layers. Exercise changed behavior and
any fallback on the minimum host before claiming runtime verification
there. If that host is unavailable, identify the untested paths and
report static checks and newer-host results separately.

### Verification throughput

Use one [six-area review](CODING.md#six-areas-of-code-review) for the
affected components. Link the same baseline, evidence and remaining risks
from checkpoint and closure records when the inputs are unchanged.

| Boundary | Required action | Reuse |
| --- | --- | --- |
| T admission or handoff | Read the governing rules, active packet, worktree ownership and baseline. | Keep one evidence index. Check for changed instructions, inputs and concurrent writers before continuing. |
| S admission | Map cases to assertions, architectures, CPU profiles, fixtures, resources and delivery level. | Reference the index and record deltas. Preserve distinct negatives and variants. |
| P delivery | Select the highest applicable level once. Run the union of required checks against one frozen input set. | A coincident checkpoint and closure share a qualifying Full. A new receipt ID alone requires no rebuild. |
| Retry or closure | Check identities and coverage, join all writers, review and clean owned outputs. | Carry forward successes only under the retry rules. Re-run invalidated, failed and unreached cases. |

Run standalone L0 under the suite lock. Reserve standalone-units for failure
diagnostics only. Preserve pending delivery receipts and rollback inputs. Do not
overlap two runs on the same mutable build tree. Nested L0 uses its delivery
directory. Require distinct execution classes for each host fixture. Report
transfers to host integration separately from execution speedups.

Run the audited unit checkpoint once per delivery. When its complete receipt
matches the same inputs and both CPU profiles, use --skip-unit-tests 1 with
Full and reference both receipts together. Missing or partial evidence cannot
satisfy this condition. Validate gate names before preparing fixtures. Build
selected test dependencies explicitly with tools/build-test-inputs.cmd.
Delivery owns this build step. Test execution consumes the ready images,
reads CMake registrations in place and rejects missing dependencies.
Publish owner and addon inventories and architecture qualification at build
time. Do not initialize a compiler environment or rediscover those inputs
when consuming the publication. Check the actual desktop on each run.
Run support, addon and host checks independently. Collect successful unit
reports through pipes. Mock filesystem operations in unit cases.
Keep incrementally validated proofs separate from failure diagnostics.

The L0 execution framework must create no temporary result files. Use pipes
for stdout, stderr, timing and coverage. L1 basic tools may create real
files for integration contracts and must reclaim them after success.
Keep independent delivery locks and validated incremental proofs outside
the disposable evidence tree. Preserve a single authoritative delivery
receipt where required for retries. L1 through L4 use real installations,
writable disks, interprocess handoffs and consumed observer records. Do not
duplicate successful output into logs or manifests. Across L0–L5, capture and
verify screenshots in memory through shared test support. Never stage captured
pixels or text frames in files, even for failures. Keep diagnostic measurements
and mismatch details on failure. Image fixtures and tool conversion outputs
are distinct from screenshots.

Check writer ownership statically. During execution also observe changes
under the managed suite output using the existing event loop. Reject
unapproved writes even if a writer deletes, renames or restores the file.
An observation error or reported overflow invalidates the check.
Do not introduce another monitor process, a timed wait, polling, a disk
scan or a per-operation audit log. Report observer cost separately when
profiling. Directory events can coalesce and do not identify the writer.
They do not audit arbitrary paths outside the observed tree.
Preserve CTest resource constraints and
both registration plans. L0 shares the same four slots including any supplementary
fixture lanes. Grant slots before use and hold them through cleanup.
The other CPU can run in its own build tree
once the primary worker selection is available. Compare complete case identities
when changing scheduling and report wall time separately from overlapping work.
Serialize each mutable graph, publication,
guest, exclusive device and desktop resource. Join outstanding work on failure
before cleanup. A timeout or interrupted lane supplies no success evidence.

For every component and phase, the first owner of a check publishes its
result for that input and assertion. Later phases consume it once, including
on warm runs. Run checks without a current result or applicable proof.
Only the build qualifies source closures, generated graphs, compiler and
linker results and CPU aliases. Publish the selected set only after success.
Rebuild after input changes. Missing or invalid build receipts fail closed.
Test execution checks actual behavior and new state, including changed
runtime files at retirement. It must not re-hash build inputs.

Within L0 admit owners in A through F order from the selected scope.
Only ready nodes compete for slots. Validate build and selection milestones
in the dependency graph. An earlier blocked task cannot hold a slot or
force a barrier. Count selected identities, executions, incremental proofs
and cross-architecture aliases separately. A pure check may reuse only
a successful proof keyed by its complete input content and membership,
tool and rule identities, relevant environment and arguments. Missing or
unverifiable dependencies require real execution. Never infer a lifecycle,
timing or native execution result from a matching build or file hash.

L1 may reuse successful infrastructure self-checks registered in
test/support/tool-proof.mjs under the same content and dependency rules.
This covers synthetic cleanup, publication, path ownership, SAS generation,
supervision, staging and build environment exercises only. Unknown inputs,
a changed key or incomplete evidence require execution. Report hits and
executions separately. Always run the actual package checks, ownership and
supervision, DOS and native sessions and tool CLI workflows. Report first
proof creation separately from a fresh runtime with retained build caches.

Use the outstanding gate set for fixed fixture selection. Prepare each
architecture once per delivery and bind reuse to the successful producer
and its output hashes. Recheck before consumption. Keep standalone and
parameterized builds independent. Relocation may overlap the RPC witness
because it uses read-only inputs and private outputs without a broker.
Keep live broker users behind that witness. A private desktop alone does
not isolate audio, clipboard or input.

Record each required group's contract, prerequisite/input hashes, isolation,
actual elapsed time and coverage before changing its schedule. Reuse validated
dependency-selected build caches; do not recompile unrelated closures merely
to allocate a fresh evidence ID. Product packages and sealed evidence remain
immutable. Focused selection must map every omitted gate to unchanged input
identity or an explicitly approved scope, never simply to its elapsed time.
The every-P runtime/publication gate below still applies.

### Background build and test execution

Every compiler, linker, package-staging, unit, integration, product-regression
or diagnostic test invocation must run as an owned **background** process.
The foreground agent action may only start that process, record its PID, exact
command, working/build root and stdout/stderr locations, then observe
completion and read its captured result. Do not run a build or test
synchronously in a foreground interactive command, and do not treat an
interactive command's 30-second observation slice as a build/test timeout.

Each background run records its start time, owned PID and eventual exit code in
the active evidence. The runner must impose the test's real contract timeout
(or an explicitly recorded diagnostic deadline), preserve its child-process
ownership boundary, and terminate only its own stalled tree. Polling the
process result is an observation mechanism, not a substitute for the test
timeout or a reason to declare it passed. A new build/test may not start
against the same mutable build root until the prior owned run has completed or
been explicitly stopped and recorded.

In-process service fixtures run serially in their RPC slot through
test/integration/ntsrv/verify-service-fixtures.mjs.
Real-package RPC/frontend/session scenarios must remain serial. A runner must
propagate actual fixture/assertion failures, enforce per-case time budgets,
clean only its pinned owned processes, and restore its environment even on
failure. Tests must not create or depend on `subst` drive mappings. Explicit
fixture cleanup is not evidence of normal retirement.

### Private-desktop test token

Every integration launch (full, individual layer, direct case or retry)
must enter a private, non-interactive desktop before starting the scheduler,
observers, console helpers or guests. Verify the inherited desktop in a
child process. Fail closed on isolation failure. Never switch the user's
desktop, fall back to Default or rely on hiding windows alone. A case may
create a further private desktop. The launcher owns descendant cleanup.
Require a private desktop verified by actual name and UOI_IO clear.
Keep the original window station for keyboard layouts and GDI. Request hidden console creation before allocation.
Keep GUI presentation assertions inside the private station. Require
the dedicated console, reallocated console and negative event tests
before dispatch. A detected job-owned show on the launch desktop stops
the job. No display, focus, input or terminal-preference changes on the
user desktop are allowed.

Tests that create a private desktop are valid only when their checked-in
runner is launched from a desktop-capable, medium-integrity modern `pwsh`
token. A constrained or low-integrity command executor that returns
`CreateDesktopW` access denied is a runner-configuration failure, not an
unavailable desktop, a product result, or authority to skip the test. Reuse
the normal private-desktop runner and record its host path, token class, PID,
script hash and child-case results in the evidence. Do not substitute legacy
Windows PowerShell: tracked runners derive their child host from the parent
and require the modern `pwsh` command surface. The runner still owns its
private desktop and cleanup; this rule grants no foreground interaction or
desktop-control requirement.

For an agent invocation, the authoritative launch is the configured modern
`pwsh.exe` in the desktop-capable execution context, running the checked-in
test script with `-NoProfile -ExecutionPolicy Bypass -File <script>`.  The
agent must request that execution context before launching the runner; it must
not run the same script directly from a restricted tool token and then report
that no desktop is available.  A `result=not-started` artifact is evidence of
the wrong parent token, not a runtime verdict.  This is a launch rule only:
tests remain isolated, background-owned, and may not use desktop automation.

Generic input-queue membership/lifetime tests must use test-owned, nonactive
private desktops and actual USER queue state (for example distinct caret-owner
windows). They must not require RDP unlock, foreground activation or an active
input-desktop keyboard table merely to observe queue association. Preserve
positive and negative membership, detach, retirement and rejoin assertions;
record the witness actually tested rather than claiming keyboard-table coverage.
Tests specifically of keyboard-state APIs must establish their own prerequisite
at execution time and distinguish prerequisite failures from product assertions.
A parent desktop snapshot before compilation is insufficient. Do not switch the
user desktop, suppress locking or ask the user to maintain desktop readiness for
an otherwise isolatable generic test.

### Pre-blocking execution reconstruction

This is a rule for **every task-affecting action** and every external
dependency. It is not a Clipboard, desktop, token, UI, build or test
exception. It covers source or document mutation, build, test, runtime launch,
deployment, process management, package staging, cleanup and their required
diagnostics.

Task and delegated audit briefs must state the concrete maintenance context:
this is the owner's local retro-computing compatibility project, with named
repository files, isolated test-owned processes and the original behavior to
preserve. Source inspection, debugger observations and bounded memory or
failure probes are ordinary correctness work in that context. Assess an
action from its actual target and effect; low-level terminology alone is not
evidence of a blocker. Distinguish an actual tool rejection from an untested
assumption, continue other authorized work, and report only the concrete
operation and reason if execution is genuinely unavailable. Uncertainty in
evidence limits the conclusion; it does not by itself stop the next authorized
diagnostic step.

Before declaring **any** capability, service, process, broker, token, media,
guest input, device, permission, path, configuration, tool, runner, test host
or other external facility unavailable, failed or blocked, the agent must
first reconstruct and reuse its most recent real successful path. It may not
invent a local runner, scope, staging path, cleanup method, environmental
substitute or acceptance substitute merely because the first path is more
convenient. Before selecting an exception path or recording any blocker, it
must, in order:

1. find the most recent successful checked-in case for the same capability;
2. recover its checked-in runner, host command path, parent-token class and
   stage/scope construction from retained evidence and source;
3. invoke that same modern `pwsh.exe` runner through the desktop-capable
   execution context; and
4. record the actual parent PID, mandatory-integrity class, script hash and
   case result.

The supervising command must also propagate the invoked runner's exit status
and inspect its declared result artifact.  A detached child that is reaped when
its short-lived parent exits, or a shell that returns success after an invoked
script wrote its own nonzero result, is likewise a runner-configuration error
rather than evidence about the product.

A direct restricted-executor failure is only a runner-configuration error. It
must not be described as a product failure, an unavailable capability, a
reason to skip the case, or an S closure/blocker. Only after the reconstructed
historical path itself fails may the failure be classified from its actual
evidence. This rule does not authorize desktop automation, foreground input,
token brokers, helper windows or a substitute test implementation.

When that runner exercises an immutable DOS/WOW guest, build-root staging is
also not a valid substitute for its runtime root. Use the checked-in
`New-PhysicalRuntimeStage` helper: it makes a short, real, helper-owned
physical directory and records its marker before launch. This preserves the proven
legacy path budget without `subst`, junctions, or a drive alias. Keep the
stage on a failing run for diagnosis; remove it only through the helper after
its identity checks pass.

Test only the approved timed policies in the
[lifecycle boundary](../design/ARCHITECTURE.md#approved-lifecycle-target-boundary)
at their production owner, using explicit time inputs where supported. Cover
before/at expiry and applicable cancellation, rearm and shutdown notification;
separately verify real process/event/receipt wiring. Event-driven operations
must not acquire product deadlines merely to bound a test. Diagnostic budgets
belong to the test runner and do not authorize product timeout or retry policy.
Do not shorten product waits, remove meaningful input pacing, waive negatives
or weaken output assertions as a throughput optimization.

## Build And Debug Output Hygiene

### Every-P regression and side-test publication gate

#### Current host release and committed assets

Deliver the complete coherent host set from current production inputs.
The ten images are run16.exe, ntsrv.exe, ntcon.exe, ntvdm.exe, ntvwm.exe,
ntmon.exe, WOW32.DLL, VDMREDIR.DLL, nthook32.dll and nthook64.dll. Commit assets/release/core/manifest.json with
the corresponding release images and production changes. Compare SHA-256
of every published image at both destinations against the tested manifest,
including unchanged members. Preserve a recoverable previous package.
A mismatch blocks delivery. Record and diagnose it against the active
inputs. Never downgrade to match an old receipt or substitute a diagnostic
image. Restoring a failed transaction is distinct from an owner-directed
rollback to an earlier release. Guest archives have separate identities.

The release root contains only core, addon.drivers, addon.tools and
addon.vdmboot. Each directory owns its manifest.json. Ship the hook license
in core. The driver manifest records source and binary hashes and acceptance
for MOUSE.DRV and the other six driver images. Keep the original SETVER.EXE
in assets for the early Windows kits. COMMAND.COM comes from WINNT.zip. A driver-source
delivery rebuilds and verifies its affected guest add-on before synchronization.
Setup preparation consumes these release artifacts, not a disposable driver
build directory. Authored installer additions stay in media/PATCH, and installed
runtime profiles/add-ons stay in installed/PATCH without media/repository
dependencies. Keep original media unchanged and retain the accepted Win1.01
original-Setup workflow. Reproducible publication uses `tools/publish-addons.cmd`.
It preserves acceptance only for unchanged source and artifact identities;
changed outputs are candidates. Publication never upgrades acceptance; a
verified designation requires reviewed, identity-matching runtime evidence.

Record the source, AMD64 architecture and binary SHA-256 of each utility
in assets/release/addon.tools/manifest.json. Consumers must copy the declared
release artifact rather than a disposable build output.

Owner clarification dated 2026-09-24: before **every P that modifies
production code**, not only S closure, pass this runtime gate. Pure
documentation/planning P commits require documentation governance, link and
diff review/checks only; no build, runtime tests or redeployment. Mixed P
commits containing production changes remain subject to the runtime gate.

1. Record the previous P's source, artifact/guest/configuration hashes,
   ordinary launch conditions and deepest verified runtime milestone. Preserve
   cumulative accepted capabilities too. Recover incomplete baseline evidence
   from retained artifacts and observations; do not silently lower the bar.
2. Build/verify the MSVC Win32/x86 /MT CCPU40 package and pass affected
   capability positive, negative and lifecycle tests. Unchanged artifacts may
   be reused only with proven source/build-input identity; changed inputs
   require rebuilding the affected closure.
   Prefer dependency-driven incremental builds and retain valid object/library
   caches under build/.ninja/. Record compiler/SDK/CRT/architecture, flags, generated
   graph, source/header and generated-input identity. Invalidate affected
   dependents when these change; use a clean build when dependency integrity
   is uncertain or a required clean-build milestone applies, not for every
   edit by default. New run evidence IDs may reference a validated cache;
never overwrite sealed artifact/evidence snapshots. Incremental compilation
does not waive runtime tests or publication of the complete host set.
When fixtures update an inner Ninja tree, explicitly build that tree's selected
product link targets before staging; an outer build's "no work" result alone
does not prove inner image freshness. Keep compiler environment initialization
inside the build process. Run runtime gates from their established test-parent
environment, not an inherited compiler shell, and bind evidence to the actual
linked images.
3. Pass all 17 established text-gated DOS routes: COMMAND, MEM and EDIT,
   direct, interactive and supported nested COMMAND execution, including EDIT
   exit followed by MEM at the same prompt. Read guest output and verify
   interaction/cleanup; an exit code alone is insufficient.
4. Reproduce at least the previous P's deepest verified behavior under
   comparable conditions and retain previously accepted behavior. Playable
   WINMINE may not regress to a merely created window. Diagnostic bypasses or
   reduced profiles cannot prove ordinary-product non-regression. Record
   expected/actual results and fix regressions before submission. In WOW32
   recovery, run WINMINE.EXE, SOL.EXE and WRITE.EXE separately for every P;
   maintain three independent frontiers against both the preceding P and
   each application's historical best verified behavior. Improvement in one
   cannot offset regression in another. Preserve demonstrated capabilities,
   not merely a numeric depth or a later crash. Existing failures may remain
   explicitly open within the admitted scope, never counted as functional
   passes. Unknown or unexecuted comparisons do not pass this gate.
5. Apply the publication boundary above to the complete tested set.
   Preserve original guest files and approved package-relative configuration.
   Verify the published manifest before acceptance. Never deploy a different
   combination from the one tested.
6. Record source/diff identity, build/run evidence, deployed hashes,
   configuration changes and the non-regression verdict. Only then review,
   commit, push and verify a clean synchronized worktree. Further changes to
   tested inputs invalidate their affected evidence before commit.

Preserve a recoverable coherent last-known-good package and configuration
before replacement. Never leave locked-file mixtures or a partial host
update. If deployment/validation fails, restore the coherent usable baseline
and report it; do not publish an unverified or regressed candidate. Respect
active owner sessions and desktop restrictions. Unavailable GUI access means
pending verification, not a waived gate; continue safe background work.

Owner permanent approval dated 2026-10-02 permits ending running project
processes that block publication/replacement of its EXEs without another
confirmation. Resolve the exact package paths and targets first, preserve the
coherent recovery package, and verify the final host set. This does not
authorize terminating unrelated host applications or changing product task-
termination semantics.

Owner extends this permanent approval during T446: agents may close relevant
project processes both for replacing published files and for autonomous
testing, without requesting approval again. Resolve and verify each exact
executable path and process identity first; restrict closure to the required
project installation or owned test package. Record targets and preserve
recoverable publication inputs. This does not authorize closing unrelated
host applications, broad name-only process kills, or changing product
lifecycle semantics. Notify the owner when existing project sessions are ended.

Owner exception dated 2026-09-26 for the active T423 frontend work and its
subsequent S stages: physical desktop interaction, foreground activation and
pointer clipping/release observation may be skipped when source-logic review
and relevant unit tests cover the contract. Lack of permission to manipulate
the owner's desktop is not a stop condition under this exception. Record the
review and tests, and label physical observation as owner-waived, never passed.
Continue automatically through sequential S admission after other exit gates
are met. This does not waive implementation, known defects, safe background
integration tests, production-P build/publication, or final owner T acceptance.

Owner exception for T423 S9: the reproduced horizontal-wheel failure on
host conhost 10.0.26100.1 may be registered in TODO while publishing and
committing the otherwise verified migration. Preserve the raw reproducer
and strict failing test; do not report horizontal wheel passed, add a helper,
modify Windows, or generalize this exception to other regressions.

Guest binaries remain immutable original media: verified copies are allowed,
rebuilding or patching them is not. Preserve user data and NTVDM.REG state;
review configuration changes and retain recovery copies rather than blanket
overwrites. Restore temporary diagnostic profiles before ordinary publication.
Follow the output placement and retention rules below.

This forward rule neither retroactively certifies prior commits nor claims
automation already enforces it. A saved research checkpoint, compile or local
fixture cannot be called a delivered P until this gate passes.

### Output placement

Keep staging, diagnostics, logs and recovery inputs below repository build/.
The short-path integration exception below applies only to owned runs.
Never use an installation or a release directory as a scratch tree.

#### Build cache and disposable lifetime

Owner's Td build-hygiene policy supersedes older task-specific build-root and
build/output retention instructions throughout this document. Use two reusable roots for build output: `build/.ninja/` for stable configuration
trees, and `build/.ccache/` for the compiler cache (temporary files
in `.ccache/tmp`, maximum 5G). Objects, libraries, generated sources, CMake
metadata and dependency logs stay within their configuration's Ninja tree.
Use actual compiler/architecture/profile names, for example
`build/.ninja/msvc-x86-release` and `build/.ninja/msvc-x64-release`.
Cache-enabled and ordinary builds of one configuration use the same tree.
Do not create M/T/S/P copies, move old CMake trees, clear valid caches on a
commit/task switch, or delete/migrate the user's global ccache.

Use Ninja and repository-local ccache for production, tools, all unit and
integration test C/C++ compilations and their native helpers. Only the
worker ABI negative compile targets bypass the launcher. They require
fresh compiler diagnostics on each run and produce no cacheable object. Route custom
compile steps through the same launcher, with separate compile and link
actions. Reserve uncached presets for explicit comparison or diagnosis.
Keep assembler, resource, link and legacy guest-only compiler actions on
their required toolchains. Never count those actions as compiler cache hits.

The real [CMake configuration](../../tools/build/BuildTree.cmake) owns Ninja
directory validation and compiler-cache routing, including explicit per-
compile ccache arguments `cache_dir`, `temporary_dir` and `max_size` that
override caller environment settings. Non-cache presets clear
old compiler launchers. Direct cmake --build must obey the same routing;
statistics explicitly select this repository's cache. Existing source-owner
generators reuse that configuration, not another preset parser or validator.

All build, test and gate scripts must admit outputs through the ignored
[`test.ini`](../../test/README.md#local-temporary-storage). Only compiler caches
may reside under build/.ccache and build/.ninja. Reject all other build entries.
Keep permanent offline dependencies under ignored assets/toolchains and owner media under assets/setups.
No irreplaceable input may live only in scratch. All work files, evidence, TMP, TEMP and TMPDIR use
the configured tree. Use the Path field as the sole temporary root for
builds, test runners, observers, guest payloads and cleanup. Do not pin the
drive or directory name. Distinguish mapped guest drives and product
installation paths from scratch paths. Count recursive logical bytes against MaxMB
in decimal MB. Never delete evidence on overflow. Nested processes may reuse
admission for the same checkout and configuration. Protect fixtures and .tools
as inputs. Publication and Git retain separate destination checks. Individual
test files including sparse files must stay within 512,000,000 bytes.

### Test I/O by tier

Resolve every path below relative to `[temp] Path` in `test.ini`.
Apply the same layout to targeted runs, combined runs and retries.
Route writable case data for L0–L2 to `test-io/`, L3 to `test-l3/`
and L4 to `test-l4/`, except for the media and disks listed below. Allocate space only when needed. Pure L0 cases
and their runner still use memory and pipes without creating files.

| Tier | Guest | Extracted setup media | Installed system |
| --- | --- | --- | --- |
| L3 | Windows 1.01 | `ewin101` | `w101` |
| L3 | Windows 2.03 | `ewin203` | `w203` |
| L4 | Windows 3.0 | `ewin30` | `w30c` |
| L4 | Windows 3.1 | `ewin31` | `w31c` |
| L4 | Chinese Windows 3.2 | `pwin32` | `w32c` |

For L3, extract each ZIP at the configured root, apply the patch in place
and run the medium's PATCH/SETUP.CMD under NTDOS. Pass the corresponding
installation path above. L3 does not use VDMBOOT.

The L4 installed system paths are the mapped C drive roots. Place MS-DOS
6.22 at each root. Run original SETUP.EXE directly from the host media
path in DOS. Never copy or move the kit into the mapped C drive. Install
Windows in the WINDOWS directory at the root of guest drive C. Use a
DOS-accessible host volume distinct from guest C for the setup media.
Use these exact host paths without intermediate slots or suffixes.
Schedule conflicting users of a fixed path after its owner releases it.
Keep guest-visible paths unchanged. Fixed names do not authorize reuse
of prior installation results. Apply the existing cleanup and proof rules.
Use Path directly for TMP, TEMP and TMPDIR. Place locks, delivery-N slots
(including receipts and rollback inputs), standalone tests and failure
records directly under Path. Clean only the owned output for each operation.
Keep shared inputs separate.
For L5 installed VDMBOOT systems, copy the entire boot disk under the
owned slot in `<temp-root>/`. Keep the guest Windows directory and
hives unchanged. Never map or boot the original disk directly.
Apply the same ownership, reuse and immediate cleanup rules.
Repeated Windows runs can leave kernel directory handles and associated
memory resident after exit. Prefer stable subdirectories and filenames
across rounds. Overwrite owned, inactive outputs in place where safe.
Do not create a new scratch tree per timestamp, task or retry by default.

Keep the persistent caches above. Use the existing runners and ownership
checks. Validate the destination before creating directories, locks or files.
Build tools must anchor outputs to this checkout. Node fixtures and CMD
launchers share test/support/output-path.mjs. Reject traversal, aliases
and linked destinations. For nonfixed paths, allocate another slot only for a live
owner. Recover abandoned disposable slots at the original path after
checking ownership, directory identity and applicable process checks.
Unknown ownership, unsafe contents and unreviewed receipts stop reuse.
Use one product tree per batch in the configured winnt directory.
NTDOS needs a short root of at most 14 bytes for its SHELL record.
Extract WINNT.zip there and place host images in system32. Expand requested
DOS.zip, WIN16.zip and WIN32.zip into sibling dos, win16 and win32 directories under the configured temp root. Use assets/test directly
where possible. Private writable media, required guest names and paths
unrepresentable in DOS justify individual copies. Never clone the runtime
to separate instances. Keep each case in its own Job and check membership
before retirement. Retain the suite lock through final cleanup.
The Win31 physical system-drive control
is disabled under this storage policy. A mapped drive does not qualify it.
Preserve required fresh run IDs, sealed receipts, rollback inputs and
guest path constraints. If a runner requires an empty directory, clean
and reuse the owned path when allowed. Never accept stale output as a
new result or overwrite another run's files. Reuse the path, not the
disposable contents. Release handles and remove transient files immediately
after their last use, including on failure, timeout and cancellation.

The active task records its temporary root, owner, wall-clock/size/no-progress budgets
before running. Remove each disposable output as soon as its last consumer
finishes. Reusable tools belong in tracked test/integration/setup,
not a permanent build directory. Cache trees cannot hide evidence/test media.

Use the shared staging and guest-copy helpers for short DOS-addressable
working paths under the assigned tier root. Do not introduce parallel
copies or execute integration fixtures from long repository paths.

Owner clarification 2026-12-14. Every test and diagnostic run must clean
its own temporary files under `<temp-root>` on success, failure,
timeout or cancellation. Join owned processes, record only necessary results,
hashes and failure diagnostics, then remove the run's disposable files and
marked directories. This includes Windows installation and media copies,
staged runtimes, screenshots, dumps, traces and raw logs. Do not accumulate
copies across retries or defer cleanup until task closure. A fixture shared
by a running suite belongs to the suite until its last consumer finishes.

Use scoped scratch for temporary probes. The final consumer must join all
writers and release its lease in a finally block. Explicit evidence destinations
transfer cleanup to the caller. Verify absence of the owned output after
cleanup. Report cleanup failures even after a successful push and never
repeat a completed publication solely to recover space.

Verify resolved paths, ownership, links and active use before deletion.
Protect persistent caches, original installations, user data and other
tasks' files. Check for residuals in both locations after each run and
before each P handoff. If cleanup is blocked, record the path, size, owner
and reason. After an interruption, recheck those paths and the interrupted
run's temporary roots before allocating new copies. Remove confirmed stale
output and report any unresolved residue.

[Clear-BuildOutput.mjs](../../tools/build/Clear-BuildOutput.mjs) is the single
default-preview deletion and residual-inspection tool. Run it with Node.js.
Use --inventory for the reviewed target list. At T closure, require
--check-residual to pass so build contains only stable cache directories.
Record any remaining active or unsafe paths as cleanup blockers.
Supply exact reviewed
targets relative to Path (repository-relative for Ninja) and an ownership manifest; Apply requires actual
process quiescence and explicit --tasks-exited attestation, not an assumption
that the switch detects processes. All targets pass safety inspection before
deletion. Reject traversal, persistent cache roots/configured Ninja trees,
links/junctions and Git data;
unknown/configuration/media content requires exact hash/provenance review.
Verify an old Git checkout's origin/status/unique commits separately, never
classify it as ordinary output. Do not kill unrelated processes or force-delete
unknown/user data to achieve an empty listing. Report retained exceptions.
The documentation gate checks documents only; safety tests call the real
cleanup tool in-process. No background cleaner or recovery framework.

Do not emit build products into the repository root, src, test, tools or publication directories. These lifecycle rules do not remove the existing explicit runtime
deployment exceptions below, or authorize product/guest changes during tooling
work. Build/governance-only Td deliveries need risk-proportionate build and
safety verification, not an unrelated runtime rebuild or release refresh.

The host runtime destination accepts only the coherent package and approved
guest media and configuration. Preserve existing owner tests, logs and
versioned runtime history there. Record concise reviewed evidence before
cleaning owned disposable outputs. Owner-requested reports belong in the relevant
`books/` topic, indexed evidence in `docs/etc/`, and explicitly published runtime
deliverables and their manifests in `assets/release/`. No configure tree,
retry root, object cache, probe or raw observation log belongs in those
publication locations. The owner retired the former root publication directory
on 2026-12-03; do not recreate it.

### Product Executable

The active packet selects the coherent host-image package and its exact
architecture, executable names, manifest and publication destinations. The
historical ntvdm32.exe-only and standalone WOW32 publishers are retired;
they must not be used to replace or delete members of the current package.
Follow the complete-package publication and hash-verification rules above.
Retiring obsolete tools does not certify completion of the remaining
staging/publication migration.

`O:\winnt` is a runtime-package root, not a build or diagnostic workspace.
`O:\winnt\tests\` is the sole runtime location for test artifacts; JSON, TXT,
LOG, MAP, PDB and other observation/debug records belong below
`O:\winnt\logs\`, never beside product executables or guest media.
`O:\winnt\builds\` is reserved for retained runtime-package history.
Descriptive diagnostic image names may remain in owned disposable build
roots, but must never replace a formal product image during publication.

### Historical Recovery Audit Gate

Before admitting or changing a recovered OpenNT, guest, or host-service
behavior, the active S evidence must classify the proposed implementation
against this mandatory order: (1) directly composable original OpenNT source;
(2) that source composed through the smallest OpenNT-shaped compatibility
facade, adapter, compatibility seam, or
build shim; (3) a registered exceptional intrusion into adopted external
code; (4) newly authored behavior only when no usable historical source
remains.  The record names the original owner and source path, preserves or
explicitly accounts for layout, ordering, and failure behavior, and explains
why every earlier applicable level cannot compose.  A CLI product requirement,
the Bochs-for-SoftPC substitution, approved host-mutation modes, or the
unpack-and-run host non-intrusion rule may constrain a decision only when the
owner has explicitly recorded that exception.  Convenience, a trace hit, or a
temporary capacity limit is never a reason to skip a level.

The audit must record the disposition of every rung, including whether the
original translation unit was actually attempted or is excluded by a named
unavailable historical dependency.  It must identify the smallest retained
source fragment or compatibility seam before proposing a rehost, and must
record why a registered external-code intrusion or newly authored behavior is
unavoidable.  A passing fixture and the availability of a convenient modern
Win32 API validate a selected seam; neither substitutes for this source-first
analysis.

For a BOP/provider closure, a functionally similar local provider is not
evidence that original OpenNT source has been recovered. The evidence must
state whether the original translation unit is formally composed directly or
through an OpenNT-shaped facade; if not, it must record the exact unavailable
dependency, the retained source fragment and why a facade cannot preserve the
reached contract. Every imported-source divergence and every retained
non-mirror provider must have an explicit migrate/replace/retain-as-generic-
mechanics/delete disposition.

When the reached source uses `GetVDMAddr`, `Sim32GetVDMPointer`,
`Sim32FlushVDMPointer`, or `Sim32FreeVDMPointer`, provider closure records the
selected direct synchronous lease, copied/bounce lease, or explicit refusal;
address/span, access direction, epoch/teardown, and focused positive and
negative proof are mandatory. A provider may not introduce a generic guest
pointer manager. Native pointers are local implementation state only and never
cross the bx↔machine ABI, enter guest state, or survive the admitted call.

Any project-defined replacement interface or logic additionally needs a
registered recovery exception before implementation. That exception names the
failed direct and same-shaped-facade routes, exact unavailable dependency,
minimal replacement ABI, retained original observable contract, negative
behavior, focused verification and a future migration disposition. Otherwise
the implementation must retain the original interface shape and follow the
reached source ordering and layout.

### CPU Compatibility Profile Completion Gate

CPU and machine-mechanics compatibility work is admitted and delivered as one
complete, source-defined compatibility profile, never as an opcode or trace
leaf patch. Before implementation, the active S must name the profile
predicate, owner boundary, source/current semantic difference, and every
affected mechanical group. A profile that touches instruction execution must
cover the applicable scalar, read-modify-write/string, stack, and
fetch/control groups; an inapplicable group requires an explicit source/ABI
justification, not omission by default.

The implementer may work continuously within that admitted profile and run
focused tests during its implementation. The group-level evidence record,
governance update, and post-package native guest trace occur only after the
entire profile has passed its focused group regressions. That native trace is
integration evidence for the completed profile: it may reveal the next owner
domain, but cannot select a new opcode-level repair, change the completed
profile's boundary, or create a trace-derived task list.

### Source-Recovery Audit Criterion

Every recovered behavior must carry a reviewable four-rung ledger: **original
source reuse**, **smallest adapter/shim retaining that source contract**,
**registered external-code intrusion**, then **newly authored behavior**.  The
first usable rung is mandatory.  The ledger must cite the original owner and
paths; state whether its translation unit was practically composable; identify
the exact historical ABI, ordering, data layout, and failure rule retained; and
name the concrete dependency that prevents every earlier rejected rung.  The
only permitted policy constraints are an explicitly approved CLI requirement,
Bochs-for-SoftPC substitution, one of the approved host-mutation modes, or
the unpack-and-run rule that forbids changing the host merely to install this
product.  A supported Win32 API is normally a capability behind the selected
OpenNT owner—it is not authority to replace that owner with a new adapter
policy.

For every P or Td closure:

1. Re-read the owner request and map each requirement to changed files and
   evidence.
2. Inspect the actual worktree diff; run git diff --check and focused boundary
   checks.
3. For documentation work, run
   node tools/governance/Verify-DocumentationGovernance.mjs.
4. Update Status, Queue, history, and supporting evidence according to their
   separate roles. Record out-of-scope findings.
5. Commit the reviewed result and push it. If no remote or push is available,
   report the local commit as pending delivery; it is not a fully accepted P
   unless the owner grants and the record states a bounded deferral.
6. Verify the [clean worktree requirement](#clean-worktree-after-every-p-commit)
   after each commit and at handoff. Record the commit, remote status
   and whole-worktree result.

## Third-Party Runtime Backend

Before Bochs code enters an internal research target, the active packet must
record the exact Bochs 2.6 origin, source identity, local patch series, enabled
feature set, build recipe, and boundary tests. Preserve upstream notices with
the source; distribution and license review are deferred until release work.
A source tree labelled only by directory name or newer upstream snapshot is
not an admitted Bochs 2.6 input. The feature manifest is deny-by-default:
every enabled feature identifies its reached OpenNT caller, Bochs owner,
boundary rationale, and negative test.

## Toolchain Islands And ABI Admission

Build ownership follows source ownership; this repository is not one compiler
or CRT graph.

| Island | Required toolchain | Permitted responsibility |
| --- | --- | --- |
| Host runtime components and in-process fixtures | MSVC Win32/x86 `/MT` | The selected x86 graph links app, session, broker client, adapters and selected `mvdm-host` units with one ABI/CRT. Native x64 is not built, linked or accepted. |
| DOS/WOW16 guest source and products | Matching historical Microsoft toolchain or explicitly evidenced compatible island | Load-only guest images and provenance; guest objects/libraries never satisfy a host symbol. |
| Broker process and IPC fixtures | Same MSVC architecture/CRT policy as its selected host target; wire ABI is fixed-width and architecture-neutral | Cross-process registration, identity, queues, notifications, leases and cleanup only. |
| PowerShell tools and retained cross-toolchain evidence | Their recorded host/toolchain | Inspection, historical evidence and non-runtime probes only; they never supply an object to a host runtime process. |

Each island produces and verifies its own artifacts. Cross-island integration
uses only a versioned C ABI of fixed-width copied values, explicit status
codes, and checked guest-memory address/length records. It never passes C++
objects, STL types, exceptions, raw function pointers, host pointers,
CRT-owned memory, FILE*, or implicit Windows-handle ownership. Before a new
bridge or artifact is admitted, the active packet records toolchain,
architecture, CRT, build command, artifact hash, ABI surface, dependency
direction, and positive/negative boundary tests.

## Owner-approved mixed task labels

For the current owner-approved mixed T, the same S number may identify
separate topics. Every such record must include a workline/topic and retain
its original source T/S/P and commits when imported. Keep one consolidated
Current packet and separate scope, evidence, progress and closure per topic.
A bare S number cannot identify a delivery or prove another topic complete.
This exception does not waive build, regression, publication or review gates.

## Original-first mirror diff audit

The owner's consolidated rules supersede older approval and batch-cadence
instructions for this audit:

1. Follow the latest main diff register in file order, then point order.
2. Presume original code valid. Guesses, old comments and dependencies created
   by the current adapter do not prove a deviation necessary.
   Trace the complete call chain and separately establish that the responsibility
   is necessary, that the original implementation cannot fulfill it in the
   supported context, and that this specific deviation is necessary. Do not
   substitute evidence for one of these claims for evidence of another.
3. Restore original code directly where feasible. Remove purely formatting,
   newline and comment differences without retaining exception registrations.
4. A necessary deviation requires specific source, ABI, build or runtime
   evidence. Insufficient evidence is unfinished investigation, not a decision
   for the owner.
5. When restoration is disproved but a smaller mirror deviation is supported,
   implement the reduction directly as a substantive change. It does not need
   another original restoration in the same file as a prerequisite.
6. Complete restoration and necessary-adaptation minimization together within
   each file. Do not move equal complexity to autonomous code or a shim merely
   to lower the mirror count.
7. Minimization is not approval to retain the remainder. The existing pending
   backlog inventories every actual residual difference, including approved
   retention; it is not a queue of items awaiting permission. Keep current
   size, evidence, investigation state and authorization separately.
8. Obtain approval before increasing the original-relative mirror difference.
   This measures differences from original, not total source line count.
   Owner standing approval (2026-11-19) covers an implementation batch with
   a net increase of fewer than five original-relative non-excluded diff lines and at most
   two additional diff points. Record both metrics and necessity evidence;
   larger increases still require prior approval. This does not waive tests
   or permit hiding outward dependencies through callbacks.
9. Formatting, newline and reference-only changes without behavior or binding
   effects may accumulate without immediate build or test.
10. After the whole file containing substantive restoration or minimization
    is complete, deliver the entire accumulated batch through cached full
    compilation, publication, tests, commit and push.
11. Verification must identify final source/artifact identity. A passing prior
    candidate does not validate later edits. Record source review, compilation,
    runtime results and publication separately.
12. Preserve excluded-branch #error directives and correct original #line
    mapping. Do not modify or rebuild original guest components.
13. Synchronize the main register and pending backlog as one registration
    system; do not create a third register. Only differences that have actually
    disappeared leave the backlog. Partial reduction updates the remaining
    size/evidence; approval to retain never removes a surviving difference.
14. Before each point report ID, file/location, added/deleted size, problem,
    whether the original rationale is evidenced, and restoration impact.
15. After each point report disposition, actual edits, diff delta, #error/#line
    checks, verification state and cumulative progress.
16. Separate total, audited, restored-and-delivered, locally-restored-awaiting-
    verification, approved-retain, pending-decision, unfinished-investigation
    and unreviewed counts. Audit completion is not repair or delivery completion.
17. Finish every current-file point and coupled edit before triggering a batch
    build. Do not build while another reducible difference in that file remains
    unhandled. There is no numerical file-count threshold.

Owner clarification: this whole-file boundary also covers diagnostic and
negative-control compilation or execution. They are not exceptions permitting
intermediate builds before all points in the current file have been audited
and all reducible differences handled. Source-only investigation continues
until the file is ready for the cumulative delivery batch.

Owner delivery-order clarification: the required order is build, publish,
test, commit, push. After a successful coherent build, publish and hash-verify
both destinations immediately so owner testing can run in parallel. Do not
wait for Full runtime tests before publication. Clearly label tests as pending;
commit/push and completion still require the applicable final-code test results.

Owner file-level reporting clarification: report before starting and after
finishing every diff-bearing file, in addition to the per-point reports.
The start report states register position, path, point IDs, original-relative
added/deleted scope and audit objective. The end report states restored,
minimized, pending-decision and unfinished points; original-relative diff
before/after; #error/#line checks; build/publication/test/commit/push status;
and cumulative file and point progress. A file is not reported complete while
its investigation or known reducible differences remain unfinished. Never
substitute source-line reduction for mirror-diff reduction, or point counts
for completed-file counts. Report the file end before starting the next file.

Every diff-file end report includes the current file result AND cumulative
file/point totals: sequential files completed/remaining/total; points restored
and delivered, locally restored pending verification, approved retain, qualified
pending decision, historical classifications requiring requalification, and
unreviewed. Do not count coupled edits as entire later-file audits.

Owner cumulative-diff reporting clarification: retain the full existing per-point,
file-end, verification/delivery and progress reports. Add the current file
original-relative before/after/net reduction and the cumulative net mirror-diff
reduction against the fixed re-audit source baseline. State the file population
and line-accounting convention, report diagnostic #line changes separately,
and never substitute total source lines or sum overlapping historical batches.

### Current mirror measurement and complete-unit evidence

The current primary metric is raw-byte-sensitive comparison against each
registered original object, excluding only proved original conditional branch
bodies replaced by #error. Count line endings, terminal newline/EOF and #line.
Report total files, byte-identical files, identical/different after exclusions,
difference blocks, added/deleted lines and their sum, with batch delta.
Use the [XP subset rule](#xp-subset-accounting) for scored totals.
Use the same alignment for before/after totals. Each non-equal SequenceMatcher
(autojunk=False) operation is one block; context grouping is not the metric.

Earlier instructions to normalize CRLF, ignore diagnostic #line or normalize
terminal empty lines apply only when reconciling the historical measurements
that used those conventions. They are not the current primary metric. Separate
auxiliary classifications may identify newline, formatting, #line and remaining
source differences. Independently realigned metrics cannot be added or
subtracted to manufacture a unified total or hide raw differences.

Unconditional omissions must identify complete functions, declaration groups
and data tables, with a disposition for each unit. An excluded whole USER
kernel or OLE subsystem is not evidence that every omitted unit must disappear.
Unused, uncompiled or no-product-caller status alone is not deletion evidence.
Outside the C1 exception, restore original units when they do not break modern-host integration.

For each retained difference distinguish three claims: the responsibility is
needed; the original cannot provide it at the actual boundary; this particular
minimal difference is necessary. Require actual compile/ABI failure, observed
functional defect or a concrete integration boundary. Existing adaptations
relying on themselves and diagnostic line drift are not retention evidence.

Batch equivalent mechanical restoration and checks within the complete current
file; do not repeatedly investigate the same #line pattern. Mixed semantic
changes still need individual evidence. Continue DIR order and reuse valid
completed evidence; revisit only invalid conclusions and direct dependencies,
without restarting the whole audit or creating parallel registers.

Never invent exclusion guards to hide unconditional omissions, delete original
text to merge blocks, or transfer equal complexity to compat/shims. Retiring
an entire mirror file outside the C1 exception requires a separate architectural decision and is not
original-code restoration. No arbitrary target diff total replaces correctness.

Every file-end report lists restored code units, remaining adaptations and
omissions, concrete necessity/minimality evidence, before/after points and
added/deleted lines, cumulative/global totals and verification/delivery state.
Unresolved investigation prevents file completion, but does not remove an
actual difference from the residual inventory. Owner clarification: every
actual residual remains in the existing pending list, whether approved,
under investigation or awaiting an actual decision. Only evidenced and
minimized items qualify as retention proposals; inventory membership is not
proof of necessity. Evidence-backed bug fixes already within explicit or
standing authorization do not require repeated approval. Material changes
outside that authorization still require approval under the existing rules;
this clarification does not change mirror-increment thresholds.
Audit completion is neither
restoration delivery nor approval to retain. Report fully restored register
points separately from partial reduction or merged alignment blocks.

### Mirror minimization: block count and line count

Owner requires both original-relative lexical difference-block count and
added-plus-deleted line count to decrease in principle. Do not treat lower
line count alone as a completed minimization when isolated comment, blank-line
or declaration restoration fragments a file into many more blocks. Audit and
restore complete original units and their conditional structure. Do not delete
valid original content merely to merge blocks, or hide changes by altering the
fixed metric. Explain any unavoidable tradeoff before accepting it for delivery.
Report both before/after counts and separately report retired register points.
The owner authorizes revisiting earlier block-growth files in the active batch;
this does not increment the completed-file count a second time.

Owner clarification: withdrawing an unaccepted local experiment does not need
new approval merely because it reverses that experiment's claimed reduction.
Verify the exact preimage and preserve unrelated or delivered changes;record
the withdrawn metrics. This does not authorize reverting delivered repairs or
implementing a new net-increasing mirror adaptation.

This two-metric requirement applies to every audit/delivery batch, not just
the current experiment. Before delivery compare total lexical blocks and
changed lines over the fixed re-audit file population against both the pinned
audit baseline and the preceding delivery. Register-entry retirement is a
separate measure and cannot conceal newly fragmented source differences.

Owner retained-branch clarification: do not re-audit the contents of branches
already excluded by #error. In retained mirror branches, preserve original
code units even when unused. Non-use is not evidence for deletion. A retained
deviation needs concrete bug-fix, compilation/ABI, or external-integration
boundary evidence; the adaptation relying on itself is not such evidence.

Owner clarification: restoring original line endings, terminal-newline or
formatting is approved even when a whole-file formatting difference splits
into multiple real residual blocks. Record the byte-sensitive before/after
counts and preserve conditional-path #line correctness. This approval does
not authorize new behavioral differences or hiding format differences from
the census; remaining functional adaptations keep their evidence and review.

### Owner-directed compressed exclusion representation

Owner2026-12-11 admits T495 S14 to replace physical-line padding in overlapping
SoftPC mirrors with one explicit error per proved excluded branch, plus only
necessary verified diagnostic controls. This supersedes any earlier requirement
to retain blank padding or remove a necessary #line merely to reduce mirror
counts. Preserve active original bytes and existing functional repairs. Shared
placeholder text contains configuration information, not project-specific IDs.
Keep those IDs, historical explanation and residual accounting in the existing
register pair. Compare raw XP and SoftPC differences separately; normalization
is analysis only. Necessary line-control growth is reported, never hidden as
zero diff or offset by unrelated functional changes. All supported production
and test configurations, exclusion rejection and diagnostic paths require proof.

### Instance and file isolation

Use a nonzero Run16Id for live automated tests. Exercise default zero in
a nonconnecting scope test. Prefer a shared immutable short product root.
Do not relink, stamp, duplicate or hash a whole package to obtain a new
endpoint. Keep short physical stages for mutable resources, required fixture
layouts and exclusive process observations. Confirm ownership separately
before cleanup. Never terminate unrelated users of shared binaries. Audit
NTVDM.REG, NT startup files, guest disks, TEMP, output, desktop, input,
audio and named objects before overlapping tests. Keep release hash and
architecture checks independent from broker selection. Exercise same-image
dual service isolation and version rejection in the RPC gate.
