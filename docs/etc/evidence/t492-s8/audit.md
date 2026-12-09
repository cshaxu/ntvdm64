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

## Addon tools and publication

The eight addon entries are reviewed. The publication runner needs the
real filesystem lock and independently proves staging and rollback. Its
lock helper has no standalone case. Format and registry runners validate
different parser, encoding and refusal contracts. The INI and WINPATH
runners also exercise the actual setup commands, so those cases belong to
host integration and can run without booting a guest. Keep the shared
sparse-file helper and existing focused entrypoints.

## Shared Windows audio sessions

P5 paired WAV and MIDI for each of Win3.1 enhanced
and Win95. The old focused gate names still select their single cases. The
paired probe uses the same MCI sequence for each kind and separate guest
markers, logs and host endpoint captures. Its final exit receipt covers the
single session. Each result still requires two complete open/seek/play/close
rounds and both rendered tones. A failed or unexecuted phase remains visible.

The initial isolated runs both passed. Win3.1 took 118.739 seconds and Win95
took 154.617 seconds, including runner preparation and cleanup. S7's paired
gate sums were 220.973 and 284.070 seconds respectively. The initial runner
timings and S7 gate timings use different boundaries. The targeted Full gate
run passed Win3.1 in 122.237 seconds. Win95 passed WAV, both MIDI MCI rounds
and its accepted exit. Its MIDI endpoint witness failed the existing
consecutive-window condition despite recorded spectral energy near both
frequencies. The Win95-only retry passed in 139.676 seconds with the same
criteria. The [P5 receipt](p5-verification.json) retains both attempts, per-case
results, package identity and the passed Win3.1 receipt. Successful gate time
totals 261.913 seconds versus 505.043 seconds in S7, down 243.130 seconds and
two guest starts. This comparison excludes the extra failed attempt and
does not measure aggregate Full time yet.

P6 puts the existing DOS window/fullscreen roundtrip before audio. Each
combined gate requires the same window on return, the full guest handshake,
both playback receipts and the normal or accepted Win95 exit. The original
standalone desktop gates and per-kind audio gates remain targetable.

| Guest | S7 desktop + WAV + MIDI | P6 combined | Starts |
| --- | ---: | ---: | ---: |
| Win3.1 enhanced | 348.839 s | 134.203 s | 3 to 1 |
| Win95 | 445.344 s | 160.602 s | 3 to 1 |
| Total | 794.183 s | 294.805 s | 6 to 2 |

The first P6 attempt stopped before either guest started because setup used
the report directory in place of the copy ownership directory. The corrected
run passed both gates, with both attempts in the [P6 receipt](p6-verification.json).
The comparison uses passing gate elapsed times and excludes the setup failure.
The unchanged package identity and final unfiltered Full remain separately
tracked. Windows standard mode and driver-specific scenarios retain their own
installations and boots.

## App fixtures

The 47 app entries are reviewed. Native Console fixtures have real provider
coverage, while pointer dispatch and input batching use controlled leaves.
Build-only link witnesses and target-side CMD helpers belong to the cases that
consume them. Audit actions remain for the overlapping native frontend and
transport selectors, the duplicated keyboard return harness, and two manual
historical probes with no current build or test entrypoint. The exact keyboard
return matrix must survive any consolidation.

## Broker fixtures

All ten entries are reviewed. Keep the selected original classifier and
server-policy fixtures for their bounded success and failure assertions.
The package lifecycle and isolation scenarios, and the native RPC resource
attachment test, exercise real process or transport boundaries. Shared RPC
helpers, the resource schema and the package identity DLL are fixture inputs.
Cold startup and separate package/session ownership require distinct instances.

## Build, common, compat, frontend-base and integration

Build/12, common/9, compat/38 and frontend-base/3 are reviewed. Selected
provider fixtures preserve bounded state and failure coverage. Real local RPC,
native pixel checks and optional desktop symbols have placement actions.
The first 32 integration baseline entries and the audio runner/probe are
classified. Snapshot merging, selected DLC initialization and standalone
profile edits can move without requiring a Windows boot. Record moves after
updating callers and testing the selected paths.

The integration review has also reached the VM identity/editors and initial
private-drive builders. The guest identity, wake, reuse, display and editor
scenarios keep separate witnesses. Several historical pass-through diagnostic
wrappers and direct compiler recipes still need their documented callers
reconciled before keeping or retiring their current paths.

P6 moved the synthetic snapshot and Win95 launch profile tests to build tests
and the DLC worker fixture to its component tests. The snapshot and launch
profile paths passed their checks. The selected DLC fixture passed 33 checks.
Five historical sound experiment files, including the standalone build
recipe, were retired from the active suite. The historical input receipt and current
synthetic WAV remain in the tree. The retired sources remain at `617dda6a8`.

## Reused evidence and component-test consolidation

P7 reconciled 226 earlier source reviews by exact Git blob and current
compile/include references. These cover bounded fixtures, test resources and
authored guest witnesses. Host-dependent cases and unresolved callers require
separate review. This reuse establishes purpose and ownership, rather than a
new runtime result for each unchanged fixture.

The keyboard return fixture now exercises the six requested/present pairs
from the retired standalone executable. It verifies write count, record
type, order and cleanup with the actual history carrier. The first attempt
exposed a missing replay selection in the test setup. Populating that
selection restored the input contract of the previous test double. The
corrected return, BIOS join and device fixtures all passed.

Redirector queue, provider load, unavailable-provider and WOW file cache
fixtures moved to component tests with identical source bytes. Their
independent guest integration paths remain available. The original targeted
build/runner checks passed after the move. The historical manual menu and
font experiments have no current consumer and remain in Git at `7807e06a6`.
See the [P7 verification receipt](p7-verification.json).

## Private-drive command path fixtures

The direct application and launch-directory CMD recipes still referenced the
old `src/compat/application_search.c` path. The cached
`command-path-contracts` target now builds the existing composition test and
both specialized path tests from one shared input archive. The application
fixture belongs to compat. The launch-directory fixture exercises a real
native child, including COMSPEC, and remains with host integration.

The [P8 receipt](p8-verification.json) records all 11 passing cases and the
initial seed errors. The corrected missing-directory case opens a valid map
before rejecting its absent working directory. The encoding check uses
unsupported UTF-16BE. The initial data used supported UTF-16LE. Production
behavior and assertions were unchanged.

The private-drive review also separates real DOS/Win95 mapping and Setup
execution from static application, cabinet, profile and evidence checks.
The FATADD missing and duplicate profiles retain independent launches because
they load different inputs. Manual diagnostic callers and misplaced bounded
fixtures remain open where explicitly recorded.

Progress through P9: 712/1,398 baseline files reviewed for purpose/coverage,
including the six Win95 setup tool checks reclassified and verified in P9.
Delivered and local verification states are separate fields in the inventory.
The WOW instrumentation and app actions remain pending. Cumulative changes
remove 22 duplicate service selections, one Console process launch and six
unused default build artifacts. Final Full is outstanding.

## Win95 setup tool checks

The CAB, disabled VxD, setup profile, setup handoff, installed profile, and
original media verifiers are under `test/tools/build`. None launches Windows.
All seven invocations passed, including both installed-profile modes. The
handoff and initializer checks shared a presence-only source tree, then
copied it for independent mutations. The original media check examined
1,968 cabinet members and verified unapply and preservation of the source.
The first media call was refused before staging because the output was
outside `build`. The retry used the required owned evidence path.
The setup-stage receipt verifier remains with guest Setup diagnostics.
See the [P9 verification](p9-verification.json).

## Early Windows setup and OEM component tests

The Win1.01/Win2.03 setup verifier is an offline CMD/PIF tool check.
The synthetic install now supplies WIN.INI and a COMMAND presence input
for the startup profile and verifies its generated files and WIN.INI entry.
Both versions pass the 22 command steps and descriptor checks. The original
mouse bytes are restored and owner files preserved. Both UNAPPLY scripts
still leave INI.EXE, PEHKW101.CMD and PEHKW101.EXE, an open tool cleanup issue
recorded in the [P10 receipt](p10-verification.json).

Eight remaining OEM entries cover distinct conversion, failure, font,
PIF and media owner contracts. Their selected builds remain component
tests and need no guest boot. All 14 files in `test/mvdm` are reviewed.
Progress through P10 was 721/1,398 baseline files reviewed.

## Library test registration

All 34 lib-nxvm baseline entries are reviewed. One registration loop
keeps the 25 bounded component cases and the capture case's four fault runs.
Linux-specific cases remain outside the Windows preset. Modal and retirement
use real desktop windows and retain their separate integration labels.
All 27 registrations have identical names, order and CTest properties.
The cached x86 component run passed 25/25 in 6.74 seconds. This run
did not execute the two unchanged desktop tests.
See the [P11 verification](p11-verification.json).

Progress through P11 was 732/1,398 baseline files reviewed.

P12 completes all 36 lib-win32 entries. Standalone build support, pinned
source identity, provider contracts and the two-architecture library
matrix have independent purposes. The matrix uses fixture-owned host
processes and consumes both architecture outputs. It stays at component
scope. The CRT runner checks selected source ownership and expected link
failures in addition to the formatting behavior. No test executable or
runner changed in this audit batch.

Progress through P12 was 752/1,398 baseline files reviewed.

## Existing live fixtures

P13 reconciles 147 existing entries using the exact reviewed T485 S25
source object plus an active build or runner reference for each file.
This covers 67 guest probes, 28 support files, 21 bounded provider
fixtures, 21 host/guest integration fixtures and 10 optional diagnostics.
A retained probe is an input or witness for its runner; it does not add
a default guest boot. Historical timing and input diagnostics remain
opt-in. Startup modal, text geometry and the native job research pair
still need direct caller and overlap review.

Progress through P13 was 899/1,398 baseline files reviewed. P13 changes audit
records only and does not record new runtime results.

## Component presentation gate

`presentation-contracts` uses the existing aggregate build once and
executes both startup and font fixture pairs. The four corrected and
negative-control outcomes still run. The old two gate labels are replaced
by one. The component gate has no private-desktop prerequisite, and
`--kind startup` or `--kind font` remains available on the standalone runner.
The [P14 verification](p14-verification.json) used the Full runner with only
the new gate selected and the same published package inputs as S7.

P14 also classified 68 entries, including the selected CCPU and SoftPC
component fixtures, the shadow registry inputs and the bounded command
fixtures. Their paths and roles are in the inventory. Progress through
P14 was 967/1,398 baseline files reviewed.

## Setup profiles, launch inputs and native link tool

P15 moves four offline checks and their shared profile helper from
integration to `test/tools/build`. The Win3.x and Win95 launch profile tools
run actual CMD files with a launcher double. The launch preparation
test covers eight owned-input cases. The LNK utility passed six synthetic
controls and 26 original Win95 shortcuts. The initial
Win3.x output path exceeded the PIF limit. Both versions passed after
the retry in a shorter directory. No guest boot was needed.
See the [P15 verification](p15-verification.json).

P15 also reviewed 47 integration/support entries. Their scope, current
runner attachments where applicable and retained boundaries are in the
inventory. Progress through P15 was 1,019/1,398 baseline files reviewed.

## Win95 addon instruction fixtures

P16 moves the shared instruction fixtures under `test/addon`, updates their
CMake source path and keeps the existing selector and pinned SDK. These
cases emulate selected instructions with controlled services. The real Win95
startup, display and RMM integration suites still run in their existing
scope. The [P16 verification](p16-verification.json) records the successful
IOS, RMM and COMPAT95 cases. KRNLEXEC and PDB compiled with the same
executable; their special-input cases were not run in this batch.

P16 also records 69 integration, probe, support and optional performance
entries. Progress through P16 was 1,097/1,398 baseline files reviewed.

## WOW edit and patch utility contracts

P17 moves the source-linked WOW edit fixture group into `test/mvdm-host`.
The first run reproduced the four original recorded word-break failures.
The fixture expected OpenNT selector tags and callback ordinal 535,
while the selected XP objects use two marker bits and ordinal 537.
The final test uses XP-correct inputs and retains callback, cache and
decode assertions. All 30 cases passed. The independent Win16 guest
runner remains available.

The patch utility check passed 63 cases. The installed Win1.01 and
Win2.03 SETVER copies passed read-only archive identity and table-only
checks. Both verifiers now live under `test/tools/build`. See the
[P17 verification](p17-verification.json).

Progress through P17 was 1,101/1,398 baseline files reviewed.

## Observation inputs and obsolete diagnostics

P18 audits 112 files with the current build, reader and runner references
recorded in the inventory. The old Console/text timing wrappers and the
private-path DEM trace have no callers. The managed volume oracle had
a build entry only; the guest-path component fixture already checks host
volume information directly. The `fatal-dialog` selector had no source.
Those two targets and four sources were removed. Dynamic build resolution
still reaches `window_inspector.cs` and `tabstop_reader.cs`; both retained
targets built in the existing x64 cache.
See the [P18 verification](p18-verification.json).

Progress through P18 was 1,213/1,398 baseline files reviewed.

## WOW output component and guest separation

P19 uses the existing component profile runner for embedding, fax and font
output. The profile preserves the explicit fixture environment and asserts
that the embedding input is retired. Eight provider, DIB and output
fixtures moved to `test/mvdm-host`; all passed their 816 assertions.
The remaining Win16 GDI integration runner boots its guest once and passed
with its real GDIOK.DAT receipt and normal exit. Running component checks
alone now needs no staged runtime or guest.
See the [P19 verification](p19-verification.json).

Progress through P19 was 1,283/1,398 baseline files reviewed.

## Baseline census completion

P20 classifies the last 115 baseline files. Manual or historical probe
sources without a verified selectable route receive no default-suite
credit. The old S34 pipe script assumed installed fixture names that the
current build does not provide and would write into the live runtime by
default. Current isolated mixed-batch and native-output checks preserve the
supported stream behavior. The dormant WOW name-allocation hooks had no
build selector. Normal creation and unwind both passed after their removal.
See the [P20 verification](p20-verification.json).

All 1,398 baseline files are audited.

## Remaining placement and optional-runner decisions

P21 resolves the fifty follow-up rows. Five duplicate native front-end
cases now run through the private transport runner and the two-architecture
scope lifetime check stays with the launcher ABI runner. The remaining six
native front-end cases, five transport cases and eight launcher cases all
passed. The two real UI fixtures belong with integration inputs and the
FATADD/LFNCMP95 provider tests belong under addon contracts. All four
passed. The FATADD fixture initially rejected an out-of-prefix output path;
the required owned prefix passed on retry.
See the [P21 verification](p21-verification.json).

The existing private-drive host controls remain scoped to their own
documented or explicit setup recipes. Historical observers and standalone
controls do not create default Full runs.

## Entrypoints and helpers outside test

The 119 baseline paths under `externalRunnerCandidates` are still present.
Their roles are recorded separately from the 1,398 files in `test/` and from
the default gate count.

| Paths | Count | Caller and disposition |
| --- | ---: | --- |
| `tools/build/fixtures/*.cmake` | 47 | Included by the fixture build. Individual targets supply bounded checks, guest probes, or opt-in measurements. Retain the selectors for their recorded consumers. |
| `tools/build/native-family/*.cmake` | 7 | Used by the native-family project. Five are chosen by component name, diagnostics is included by the family, and the service includes its cleanup fixture. Retain the component and fixture build responsibilities. |
| `tools/build/SourceProjection.cmake` | 1 | Shared source-selection helper for fixture, command, worker and WOW32 builds. Retain as build support. |
| `tools/build/worker/*.cmake`, `tools/build/wow-controls/*.cmake`, `tools/build/wow32/*.cmake` | 42 | Included in their respective projects. Cover mixed production composition, test target definitions and diagnostic targets. Retain the live definitions. An included CMake file is not a runtime result. |
| `tools/build-fixtures.cmd` | 1 | Common fixture builder used by the test runtime and focused runners. Retain shared selection and build caching. |
| `test/integration/setup/*.cmd` in the baseline list | 9 | The memory builder has an explicit documented manual entry. The other eight support guest probe build, DOS identity, guest witness, keyboard, PIF, Win31 editors/matrix, or guest launch selection. Their consumers are the corresponding integration or build checks, including the Full desktop matrix. Retain as input preparation. |
| `tools/audit/Invoke-ProductVerification.mjs`, `Verify-CommandExitStatus.mjs`, `Verify-ProductVersions.mjs` | 3 | Default orchestration and invoked command/version assertions. The command checker is also used by observation and performance runners. Retain the shared checker and the two independent assertions. |
| `tools/audit/audit-guest-archive.mjs`, `inventory-host-mirror-diffs.mjs`, `inventory-mirror-conditions.mjs` | 3 | Guest archive and mirror census tools. Retain outside the test case count. |
| Other baseline `tools/audit` verifiers | 5 | Broker attachment has a documented standalone native-probe route. Frontend link ownership, generated-input stability, non-worker compiler closure and worker thread boundaries are selectable build/source audits. Keep these specialized tools outside the default runtime gate count. |
| `tools/governance/Verify-DocumentationGovernance.mjs` | 1 | Documentation delivery check. Keep separate from runtime coverage. |

Evidence is the current CMake include relationships, fixture build selection,
the default product verifier's calls, and the focused runners' preparation
calls. The specialty audits remain separately invocable. No new runtime pass
is inferred from this source review.

## Addon input receipts after fixture relocation

The first unfiltered Full passed its first five gates, then rejected the
FATADD VDD's stale input receipt before running the FATADD cases. The
LFNCMP95 VDD had the same stale receipt. P21 changed the paths of the two
`EXCLUDE_FROM_ALL` C test fixtures in their respective CMake projects.
The driver targets, compiler/linker arguments and C implementation inputs
are unchanged. The build has current source/tool receipts for both VDDs.
For each, byte comparison of the rebuilt DLL against the published DLL
finds differences only in the COFF and debug-directory timestamps.

The addon manifest records the two current CMake input hashes. Its image
hashes and the actual released driver bytes retain their baseline identities.
The Full verifier's source/image checks remain active. The five completed
gate receipts remain valid for the same package and unchanged gate inputs.

## Final verification and closure

The cached x86/x64 build completed from `63e7b6b9b`. All 13 build inputs
before version stamping match the S7 host publication. SHA-256 verification
of the existing host publication passed for all 13 images at both release
destinations and in the isolated runtime. There was no host image republish.
The two addon source-input receipt updates preserve the original DLL bytes.
No product source, original guest or guest archive changed in S8.

The [final receipt](final-verification.json) preserves the unfiltered run,
the FATADD preflight failure, and the 26-gate continuation. All 31 required
gates passed on the same product package. The retained gate names and
replacement rows account for every one of S7's 36 gates, including real
Win3.1 standard-mode startup and DOS4GW/NESticle. Optional diagnostics and
manual probes remain outside this count.

| Comparable gate execution | S7 | S8 |
| --- | ---: | ---: |
| Win3.1 enhanced desktop/fullscreen, WAV and MIDI | 348.839 s / 3 starts | 162.863 s / 1 start |
| Win95 desktop/fullscreen, WAV and MIDI | 445.344 s / 3 starts | 186.624 s / 1 start |
| Startup presentation and Console font | 41.511 s / 2 gates | 23.015 s / 1 gate |
| All passing gate execution | 2,107.406 s / 36 gates | 1,546.137 s / 31 gates |
| Cleanup for passing gates | 5.548 s | 4.772 s |
| Runner preparation | 62.122 s / 1 attempt | 100.933 s / 2 attempts |
| Elapsed time inside Full runner | 2,182.342 s | 1,665.849 s across both attempts |

The 561.269-second reduction (26.6%) compares passing gate execution.
The elapsed-time comparison includes the second preparation and the failed
FATADD preflight on S8. It excludes time between the two attempts.
Individual guest readiness and direct completion times are in the receipt,
separate from staging and cleanup. Both combined gates observed a
window/fullscreen round trip, real WAV and MIDI output, two reopen rounds
and guest exit. Win95 retains its approved exit-code-1 boundary. The
Win1.01/2.03 tool cleanup observation remains outside this test-refactor
scope and is recorded under P10.

## Unit-test rework

The owner rejected P22 as incomplete and ordered unit-test rework first.
The initial inventory counted 1,398 files. It labeled 511 surviving rows
as unit/provider/native component candidates or their runners. Neither count
is the count of independent unit behavior cases. The two configured CTest
graphs have the same 47 names, including two explicitly labeled desktop
integration tests. Custom runners add cases outside CTest, such as the 50
separately named BaseSrv service cases.

The configured Ninja graphs examined have 732 executable or DLL target
names with test source inputs, or 777 distinct source/target combinations
after separating different link compositions. The set includes guest
probes, host observers, helpers and unrelated variants. Each active CMake
target and named runner case still needs ownership and assertion review.
Use the link graph to detect outward production dependencies, and inspect
the call under assertion to decide ownership and redundancy. A generated
source projection must be assigned to its original provider.

| Initial rework group | Ownership and assertion decision | Verification |
| --- | --- | --- |
| NTVDM session | Move lifecycle into `ntvdm-exe/session`. Fold the unselected backend-selection file into the existing lifecycle test, preserving reject/accept/active-state assertions. | The rebuilt x86 lifecycle executable passed. |
| BaseSrv | Move service and cleanup fixtures to `ntsrv-exe`. The capture ABI fixture primarily exercises `non-mvdm/base/ntdll/csrutil.c`; the compatibility capture heap is its dependency. | 50 service modes passed; capture, observation, idle and native cleanup fixtures passed in the selected architectures. |
| Console handle | Extract the direct Console/pipe/file predicate assertions from the NTSRV reservation test to the `compat` provider. The x86 mixed target previously could not link `ShowWindow`; the reservation fixture now links without that UI dependency. | Reservation and both x86/x64 provider variants passed. |
| Firmware/package resource | The media fixture uses `compat_host_context` directly, eliminating its outer NTVDM session link and keeping SYSTEM.INI shadow and root selection assertions with the provider. | Ten x86/x64 package resource cases passed after removing the outward dependency. |
| Guest memory | B retains lease validation, capacity and epoch assertions. C2's CCPU test uses the current C projection and an inner-owned fake address-space provider, with no NTVDM session header or linked session. F asserts session admission and finalization. Remove redundant range, flag, forged-lease and capacity assertions from outer cases where already covered below. | The three targets passed on x86 and x64. Reported CCPU checks went from 75 to 58; the B witness still reports 44. |

Remaining ownership groups include the legacy adapter, app, broker, OEM,
OpenNT and observation families. Their source paths, target ownership and
assertions still need disposition. The Full priority and 600-second work
starts after unit cleanup.

P24 moves 20 `test/app` sources and support files to their matching
`compat`, `ntcon-exe`, `ntvdm-exe`, `ntvwm-exe`, `run16-exe` and
`worker-base` components. This batch preserves their assert bodies.
The existing x86 NTVWM close-events target was missing the inner Win32
process-observation archive. Linking that existing archive fixes its unit
build. The focused x86 units, five native window-contract processes, ten
package-resource cases and AMD64 frontend controls/frame-failure selection
passed. Mixed-owner app cases remain open for assertion separation.

The owner-directed [unit-test hierarchy](../../../rules/ARCHITECTURE.md#unit-test-hierarchy)
now governs the rest of the audit. A lower-layer source compile including
an outer production header or a linked outer implementation needs
disposition even when the case already has the right directory name.

### P25 registered-unit timing

CTest registers 47 named cases per architecture. Two lib-nxvm real-desktop
cases remain labeled integration. The remaining 45 names run in both
architectures. The CTest baseline completed all 90 instances and took
20.558 s of test invocation wall time; its cached builds took 38.171 s.
The two separate native runner catalogs for native contracts and host
objects alone contain 43 and 23 executable-profile entries, with 85 and
97 case rows before architecture expansion. These are discovery counts:
they include shared case identities and require scope and duplicate review.

The CTest build now groups only required unit binaries under one target per
architecture. The NxVM bounded registrations use independent process-local
state or isolated temporary inputs and can run concurrently. Real-desktop
tests keep the original serial registration. In the first current-code
comparison all 90 unit instances passed with a combined 5.481 s of test
invocation wall time. The source relocation triggered CMake regeneration;
the 60.560 s build observation is not comparable to the previous warm build.
The raw build and per-case JUnit reports are under
`build/t492-s8/unit-ctest-baseline` and `unit-ctest-final-first`.

The VM ingress and text tests exercise Compat implementations, so both
move into `test/compat`. The ingress test now obtains its types from the
existing Compat headers and no longer includes the NTVDM executor header.
It still checks real admission, token, same-thread delivery and rollback
using its executor double.

The warm rerun of the final CTest composition passed all 90 instances in
17.978 s wall time, including 12.002 s in cached build commands (including
Visual Studio command setup), 5.968 s in CTest, and 0.002 s preparing the
result directory. The slowest registered test was NXVM frame damage and
mouse, at 1.648 s on x86 and 1.478 s on x64. The next was the four-fault
window capture contract, at 0.496 s and 0.434 s. These figures apply solely
to the registered CTest lane.

### P26 coverage density and native fixture startup

| Component and contract | Disposition |
| --- | --- |
| Compat guest location construction | Added five checks for a null output, splitting the far value and preserving both 16-bit halves. These run in the existing lease resource fixture (44 to 49 checks) and require no extra build invocation or process. |
| CCPU guest location and addressing | Moved the existing real-address, bounds, zero-byte, commit failure and wrong-context cases to the CCPU source directory. Replaced the outer session setup with the existing Compat host context and bounded-memory fixture provider. The x86 and x64 host-object runs now execute this fixture with the other guest-memory tests. Removed the uncalled duplicate worker build target. |
| VJOY game port | Added a missing deterministic test in the source owner's directory. It links the same VJOY object as the product DLL and exercises unavailable data, active-low buttons, ordered analog deadlines, timer wrap and rearming. Hardware discovery and the polling thread are outside this unit. The packaging DLL remains covered by package checks without another copy of the port tests. |

The CTest and native-contract runners now use the same cache build helper.
It configures a missing graph using the existing build entry points and
batches targets that share an architecture and build graph. Execution still
validates each fixture's own exit code, output and evidence where required.
The four-profile native sample used two build invocations instead of five.
Its 14 architecture-specific runs passed in 14.048 s wall time, including
12.013 s for builds and 0.017 s for preparation. It is a mixed runner sample
and is not a count or timing of the full unit suite.

Verification evidence is saved in `build/t492-s8/unit-ctest-p26b`,
`native-contracts-p26b`, `guest-memory-p26-final`, and `native-worker-p26-final`.
The shared default release gate and remaining unclassified test owners are
still open. This batch changes tests and their build routes only.

### P27 host object coverage and fixture setup

The host-object runner shares the native-contract runner's grouped build
implementation. It has three build invocations for 30 profile/architecture
selections over x86 fixture, x64 fixture and x86 worker graphs. Each result
retains its own output, input receipts, expected exit and elapsed time.
Explicit alternate worker builds still use their own build path.

The first sweep found two missing test endpoints for DS and ES in the
debug-register binding fixture. Both are referenced by the real registration
table and both now fail the fixture if unexpectedly called. The common
runner caught the missing link without changes to production bindings. The
fixture still mixes Compat assertions with F registration and remains on
the component separation list.

The planar painter test now lives with the C2 host renderer. Removed one
deliberately false oracle comparison that tested the harness rather than a
new product behavior. Kept coverage across 256 byte values, 16 plane masks,
all scalings, EGA high/medium and CGA lane parity, plus initialization,
publication order, frame/dirty boundaries, source preservation and mutex
release. This preserves 26,114 actual renderer invocations and 182,801
assertions within one process.

The 112-run baseline after the fixture link repair took 59.138 s wall,
including 43.823 s of builds, 0.020 s preparing inputs and 15.295 s of
execution and evidence collection. The x86 worker graph regenerated in
that measurement. The removed oracle self-check took 1.230 s in that run.
The final 111 runs all passed in 52.725 s wall, with 41.120 s for builds,
0.020 s preparing inputs and 11.585 s of execution and evidence collection.
That build also regenerated the worker graph. The reports are in
`build/t492-s8/host-objects-p27-final`.
The grouped native-contract sample passed 10 runs across all supported
selected graphs, with evidence in `build/t492-s8/native-p27b`.

### P28 NTMON trace view and registered component timings

The existing trace-view fixture had two build definitions and no
registration in the CTest unit selection. It now runs under the NTMON
component on both x86 and x64. Assertions cover stable ties, unknown
order, confirmed exits, malformed inputs, and the original display
format. The two uncalled build-only definitions were removed. The
real-console monitor layout fixture is a different case and remains open
for separating renderer assertions from its console dependency.

The runner reads CTest's selected registrations before execution and
requires the same case names in the JUnit report. Each case has a
component derived from its registration file. The table records sums of
individual case durations, which overlap under parallel execution.

| Component | Unique registrations | x86 sum | x64 sum |
| --- | ---: | ---: | ---: |
| lib-win32 | 14 | 1.070 s | 0.851 s |
| lib-nxvm | 25 | 3.374 s | 3.077 s |
| ntvdm-exe | 3 | 0.383 s | 0.344 s |
| compat | 3 | 0.177 s | 0.165 s |
| ntmon-exe | 1 | 0.037 s | 0.032 s |

All 92 registered instances passed in 14.698 s wall including 9.368 s
cached build, 0.292 s discovery and 5.023 s execution. Evidence:
`build/t492-s8/unit-ctest-p28-warm/result.json`. The count applies only
to the CTest lane; the external fixture owners still need reconciliation.

### P29 split Compat register behavior from worker wiring

Replaced the mixed CCPU/Compat/worker fixture with a Compat CTest unit
and a worker composition fixture. Compat retains bounded span checks,
copy rejection, descriptor projection, keyboard IRQ cancellation and
suspended debug-state lifecycle. Its provider double accepts six
registers without reproducing the physical register-index mapping.
That mapping was previously exercised only inside the double. The
Compat fixture no longer includes any CCPU or worker production headers.

The worker fixture now links the actual production DPMI registration
object and checks the published callback identities, including DS/ES,
and repeated initialization against the Compat registry. It retains the
interface rejection checks for null, incomplete and conflicting providers.
The existing selected CCPU halt/debug execution is a separate fixture.

The x86 and x64 registered runs passed 94 instances
(`unit-ctest-p29b`); the worker composition and CCPU halt/reset passed
(`worker-binding-p29c`). The production CCPU, worker and Compat files
are unchanged.

### P30 consolidate native file/DDE coverage and record admission

The native file and DDE selections ran the same two converter executables
with the same arguments. The DDE selection now runs both cases once and
retains the original file selection's exact four-scenario output check.
The file selection still exercises attribute/cleanup, known DLL and
filename boundary behavior. All seven C2 fixtures live in the WOW32
mirror component's test directory. Compat input membership and SoftPC
observer error source also moved to their production owner's test root.

The native runner now offers the explicit `audited-units` selection.
It classifies at the case level for mixed input and font families, and
records each outside case as host integration or pending review. The
report also lists compile-only selections. This is an audit lane and
does not establish the complete project unit gate.

The measured selection passed all 25 architecture-specific runs
(Compat 15, MVDM host 8, Common 2), with 57 named cases pending further
review, 8 identified host integration cases and two compile-only
selections. Wall time was 67.018 s including 63.199 s of builds with
regeneration, 0.042 s preparing the selection and 3.777 s of execution
and evidence collection. The per-case and per-cache logs are in
`build/t492-s8/native-units-p30`.
The warm repeat passed the same 25 runs in 25.007 s, with 23.271 s
of cached builds, 0.036 s of preparation and 1.700 s of execution and
evidence collection. Its case-duration sums were 1.022 s for Compat,
0.433 s for MVDM host and 0.090 s for Common. Evidence:
`build/t492-s8/native-units-p30-warm/timings.json`.

### P31 admit reviewed native contracts and trim mixed builds

Moved 29 fixture or companion sources to their owning components:
Compat transaction boundaries, C2 WOW32 and CCPU contracts, C1 NetLib
packing, NTVDM dialog error decoding, and the WOW32 DLL entry bridge.
The shared test process, exact-source projections and assertion content
remain the same. The CCPU fixture still exercises extracted consumer
and producer intervals against local state; it does not run a guest.

Classified 41 previously pending native cases. Controlled clipboard,
keyboard, dialog, alias, file/cache, DIB cleanup, accelerator, print
failure and asynchronous socket bookkeeping cases run with owned
resources or service doubles. Tests requiring real desktop or system
providers remain outside the unit selection, including native window
capture, bitmap display/resource composition, installed-font output and
native shell. The user32 queue, common dialog and Winsock references
report host behavior separately.

Mixed input, resource, output, font, session and dialog selections now
build just the chosen unit case targets through the grouped build. The
runner saves the expected architecture/component case identities and
requires the passing receipt to match them exactly.

The rebuilt native selection passed 53 runs with 16 named cases still
pending review, 18 host integration cases, three host references and
two separate compile-only selections. Wall time was 101.024 s, including
93.035 s in cached builds with regeneration and 0.078 s preparing inputs.
The first warm repeat passed in 28.532 s, including 22.801 s in build
commands and 5.685 s in execution and evidence collection. Evidence:
`build/t492-s8/native-units-p31` and `native-units-p31-warm`.

### P32 common component-audit checkpoint

The host-object audit selects named cases with an established production
owner. It separates the B-owned shutdown and mapping tests from the
thread-start composition test and the direct Windows alert reference.
The C2 renderer, timer, interrupt and protected-mode entry fixtures now
live alongside the corresponding component and subsystem paths. The
existing individual suite selectors remain available.

One checkpoint runs CTest, the audited native contracts and the audited
host-object cases. It preserves each runner's raw report, checks successful
case receipts, and records overall wall time, preparation, cached builds,
execution, component totals and slow cases. A failed lane fails the command;
later lanes are explicitly unexecuted. This checkpoint still records
unresolved cases and is not the delivery gate.

The three lanes passed 94, 53 and 26 runs respectively, for 173
architecture-specific runs. The first aggregate run took 113.691 s,
including 97.434 s in builds with regeneration and 15.046 s in execution
and evidence collection, at `build/t492-s8/audited-unit-p32/checkpoint.json`.
The outstanding host-object review is concentrated in the 62 CCPU monitor
cases, whose shared fixture imports worker session and guest-memory headers
and links the worker objects. Those cases still need dependency separation.

The final warm checkpoint passed the same 173 runs in 58.400 s.
It recorded 0.351 s preparing selections and discovering CTest cases,
44.330 s in cached builds, and 13.263 s executing cases and collecting
evidence. The remaining wall time is child-launch and report overhead.
The slower individual cases were lib-nxvm frame damage and mouse on
x86 (1.467 s) and x64 (1.356 s), and the C2 planar painter (1.326 s).
The checkpoint lists 96 pending named cases across its two external
catalogues, 18 host integration cases, four host references and two
compile-only selections. Additional standalone runners remain outside
this checkpoint's inventory.

| Execution owner | x86 runs | x64 runs | Sum of case duration |
| --- | ---: | ---: | ---: |
| lib-win32 | 14 | 14 | 1.689 s |
| lib-nxvm | 25 | 25 | 5.637 s |
| ntvdm-exe | 6 | 4 | 1.116 s |
| Compat | 26 | 15 | 2.959 s |
| ntmon-exe | 1 | 1 | 0.118 s |
| mvdm-host | 34 | 3 | 4.756 s |
| wow32-dll | 2 | 0 | 0.102 s |
| Common | 1 | 1 | 0.068 s |

### P33 Redirector coverage and ownership

| Production owner | Unit | Coverage decision | Verified x86 |
| --- | --- | --- | ---: |
| `mvdm-host/vdmredir/vrdlc5c.c` | DLC event initialization | Retain both event failure cases and thread failure because ownership differs at each step. Use local events and an injected thread creator. | 33 checks, 0.183 s |
| `mvdm-host/vdmredir/vrinit.c` | Async completion queue | Assert the second interrupt is delivered only after the first completion, the last completion emits no interrupt, and the queue works again after a failed allocation. The historical deliberate fault invocation is removed. | 11 checks, 0.180 s |
| `mvdm-host/softpc.new/host/src/nt_bop.c` | Redirector loader | Keep each of the nine partial-load rollback and retry cases. Exercise the complete successful export table once with the fixture DLL. Keep the no-retry BOP failure assertion. | 86 checks, 0.910 s |

All three units exercise the selected production bodies. Their dependencies are
fixture providers and stock Win32 APIs, and execution requires no installed
redirector, guest or network adapter. The test sources now follow the owning
source directories. No product binaries or integration gates were changed.

The audited checkpoint passed 176 architecture-specific runs (94 CTest,
56 native, 26 host objects). It took 87.049 s including native graph
regeneration, with 0.523 s for selections and discovery, 69.925 s for builds
and 16.116 s for execution and evidence. The prior warm run is not a matched
comparison. See `build/t492-s8/audited-unit-p33/checkpoint.json` for per-case
timings and the 93 named cases still pending across the two external catalogs.

The CCPU monitor fixture is still outside the unit checkpoint. Its link map
confirms actual F symbols for session initialization, guest-memory lifetime
and DPMI binding, while the monitor provider is selected from C2
`dpmiint.obj`. Split eligibility on actual providers and test responsibility.
The 62 fixture modes alone are not evidence of 62 independent C2 units.

### P34 Separate monitor provider checks from Compat behavior

The old monitor case 184 combined C2's original TIB field projection with
Compat's provider admission, per-thread binding and printer handling. The
C2 case now checks the exact original provider's pointers, stride, count
and mode values. The Compat unit binds a controlled provider and checks
its real thread-local binding and printer operations. It adds coverage
for rejecting a different provider, delivering close only on the
matching handle and writing to a nonzero adapter's buffer. Neither unit's
assertions require Win16 or DOS to start. Case 184 still resides in the
mixed fixture until its build dependency is separated.

The independent C2 breakpoint matching executable joins the checkpoint and
moves under the CCPU source directory. It links the production
`c_debug.obj` with the test and native C runtime and exercises breakpoint
matching and status separately from exception delivery.

The final cached checkpoint passed 179 runs: 94 CTest, 58 native and
27 host objects. It took 62.788 s including 0.428 s preparation,
47.812 s builds and 14.110 s execution and evidence. The Compat monitor
unit took 0.125 s on x86 and 0.120 s on x64. CCPU matching took 0.044 s
on x86. Compat accounted for 43 runs and 3.277 s of aggregate case time.
MVDM host accounted for 41 runs and 4.951 s. Detailed timing is in
`build/t492-s8/audited-unit-p34-final/checkpoint.json`.
All 62 existing CCPU monitor modes also passed separately, including the
updated layout witness, at `build/t492-s8/p34-monitor-boundary/timings.json`.

### P35 Admit DPMI object units and remove duplicate fault selectors

The existing DPMI fixture links the selected `dpmiint.c` and `stack.c`
objects with local register/memory fixtures and Windows system libraries.
Move it under `test/mvdm-host/dpmi32` and include its six named executions
in audited units. The executable checks the original linkage map for the
software, hardware and fault handlers, stack-frame builder and TIB provider.
It has no worker session, executor or product startup dependencies.

Move the TIB layout witness from CCPU case 184 into this same executable
under `monitor-tib-layout`. The old dispatch path is removed. Retire
the three unreferenced case selectors that each repeated one portion of
`pm-fault-failure`. The latter still checks missing handler, first and
nested frame failure under both flags modes. A mistyped selector now
fails instead of running the default suite.

The remaining CCPU fixture still runs the actual page tables, CPU
instruction loop and registered exception boundaries. Its 61 cases are
kept as a separate check while their setup dependencies are reviewed.

The cached checkpoint passed 185 architecture-specific runs (94 CTest,
58 native, 33 host objects). It took 58.356 s: 0.492 s for preparation,
43.250 s for builds, and 14.166 s for execution and evidence. MVDM host
accounted for 47 runs and 5.136 s of aggregate case time. The new
TIB layout witness took 0.039 s. See the full component and case timing in
`build/t492-s8/audited-unit-p35-verified/checkpoint.json`.

### P36 Isolate page translation and admit the CPU leaf executables

* CCPU monitor cases 49 and 76 are consolidated into one address-translation
  executable. The link map requires the same production `c_tlb.obj` for
  cached CPU translation, external translation and flush. The fixture supplies
  only control registers, two page-table pages and a fail-fast fault boundary.
  It preserves the duplicate mapping, cached protection, write miss and
  missing page checks. It also checks that a normal external lookup leaves
  page-table flags alone and an update request sets the accessed and dirty
  flags while preserving the address offset.
* NEG64 and event notification were previously executed only through the
  standalone CPU contract runner. Admit the runtime cases to the unit
  checkpoint with source ownership under CCPU. The arithmetic fixture links
  only the selected helper, keeps both pointer orders and validates guards.
  The notification fixture runs the production projection with local Win32
  events and covers atomic competition between producers and consumers.
  Its concurrency assertions remain separate from the existing event
  consumer tests that cover individual dispatch branches.
* The declaration fixtures follow the same owning source path. The negative
  compiler controls, deliberately wrong oracle and host instruction reference
  remain in the standalone diagnostic runner.

The checkpoint passed 188 architecture-specific runs (94 CTest, 58 native,
36 host objects). With build graph regeneration, wall time was 84.694 s:
0.486 s preparation, 67.749 s builds, and 16.012 s execution and evidence.
The TLB case took 0.046 s, NEG64 0.523 s and event notification 0.672 s.
MVDM host contributed 50 runs and 6.508 s of aggregate case time.
See `build/t492-s8/audited-unit-p36/checkpoint.json` for timings by owner
and case. The remaining 59 CCPU composition cases all passed separately.
The external catalogs still contain 85 named cases pending review, in
addition to standalone runners outside those catalogs.

### P37 Admit isolated memory, redirector and NLS cases

| Case | Selected production behavior and scope |
| --- | --- |
| DPMI buffer/state | Real selected buffer and saved-state bodies. Controlled selector and register inputs exercise direct access, copy-back, exhaustion and nested restore. |
| NIDDB | The compiled virtual-device object, with only allocator symbols intercepted. All five allocation failure points are verified for each of the two cleanup routes. |
| XMS allocation | Selected block provider and suballocator exercise zero-byte allocation, ordinary allocation, reallocations and release. Two consecutive zero-byte requests preserve repeat coverage, and the request with a live block stays separate. |
| XMS move | Selected move entry with controlled memory and termination. Covers ordinary forward copy, overlap, zero length and two failure boundaries. |
| Redirector computer name | Selected redirector object exercises name conversion, provider invocation and free behavior with fake NetAPI data and no remote transport. |
| WOW ThunkNLS | Selected initialization body with a controlled registry result and locale. Covers successful overrides, absent values, wrong type and denied lookup. |

The five moved sources now follow their production directories. The NIDDB
fixture's build moved into the graph that produces `virtual.obj`. The
intercepted object has an explicit dependency on the original object.
The standalone NIDDB and DPMI commands still run with their original
evidence interfaces. No production object is rewritten in place.

XMS startup remains outside this batch. Its fixture currently starts an
outer worker session even though the covered code uses only allocation
and SAS callbacks. It needs a separate dependency removal.

The checkpoint passed 194 architecture-specific runs (94 CTest, 58 native,
42 host objects). It took 109.612 s with build graph regeneration, including
92.840 s in builds, 0.594 s in preparation and 15.732 s in execution and
evidence. The six cases were 0.139–0.189 s each. MVDM host contributed
56 runs and 6.661 s aggregate case time. See
`build/t492-s8/audited-unit-p37/checkpoint.json` for component timings.
The two external catalogs still contain 81 named cases pending review.

### P38 Remove worker sessions from XMS and Compat copy units

* Move XMS startup into the XMS source owner and link the original initializer,
  memory callbacks and suballocator only. Replace the unused memory/session
  arrangement with assertions on reservation size, callback routing and SAS
  address and size. Both the reservation path and preallocated fallback run.
* Move the XMS mapped-memory fixture to the same owner. Commit, decommit,
  reuse and overlap operate on the original routines against controlled
  backing. Verify the one overwrite notification's address and length.
  The removed worker lease pressure was unrelated setup for these direct
  SAS calls. The actual lease capacity boundary remains in the Compat lease
  test.
* Move redirector guest copy to Compat, which owns the implementation.
  Use a bounded fixture lease provider without CCPU or worker objects.
  Preserve no-provider and end-of-address-space checks. Add insufficient
  OEM output capacity, CD field read and second-chunk release rejection
  checks. The latter verifies the first committed chunk and retirement.

The generated x86 link rules confirm the XMS executables use only their
fixture, original XMS sources and suballocator. The Compat executable
uses exactly its fixture and `mvdm_redirector_guest_copy.c`.

The focused runs passed for both x86 XMS cases and the x86/x64 Compat case.
The cached checkpoint passed 198 architecture-specific runs (94 CTest,
58 native, 46 host objects) in 61.274 s. Preparation took 0.515 s,
builds 44.636 s and execution and evidence 15.686 s. XMS startup and
mapped-memory cases took 0.048 s and 0.045 s. Compat copy took 0.057 s
on x86 and 0.046 s on x64. See
`build/t492-s8/audited-unit-p38/checkpoint.json` for full timings.

### P39 Consolidate redirector asynchronous staging and publication

The asynchronous adapter is owned by Compat. Combine the former contract
and publication executables into one Compat fixture and remove the old
C2-only test header. The executable uses the production Compat context and
lease lifetimes with a controlled address space. It has no original CCPU
object, worker session, DOS request struct or desktop dependency.

Keep normal and Type2 packing, detached write staging, read completion,
payload/error/count ordering, each of three destination failures, rejected
oversize reads and zero-length completion. Owner mismatch, stale epoch,
cancelled owner and ended memory are covered separately. The ended-memory
case now restores the owner to active before removing the memory lease,
so the cancellation check cannot satisfy it. Parent binding behavior
remains tested by the Compat thread fixture. This test checks the
redirector-specific result that a bound child can publish.

The existing `redirector-contract` build target still checks original
redirector objects and builds the merged executable. Those original-object
compile checks remain distinct from the portable unit.

Both architectures passed 26 assertions. The x86 original compile target
also built all seven witnesses after including the NetAPI header directory
needed by `ntstatus.c`. The generated fixture link rules list only Compat
and lib-win32 production inputs, and the CPU access callback resolves to
the test object. The first dual-architecture run found a shared artifact
name, so the runner now executes the build-owned image directly and writes
architecture-specific receipts.

The checkpoint passed 200 architecture-specific runs (94 CTest, 60 native,
46 host objects). It took 81.610 s including 0.593 s preparation, 60.341 s
cached builds and 20.114 s for execution and evidence. The async fixture
took 0.067 s on x86 and 0.060 s on x64. The two catalogs now record
80 cases pending review. See `build/t492-s8/audited-unit-p39/checkpoint.json`.

### P40 Consolidate redirector capacity and lifecycle coverage

| Owner | Change |
| --- | --- |
| Compat | Merge the standalone OEM capacity matrix into the guest-copy unit. Retain two-byte OEM encoding plus terminator, short and exact capacities, empty and null sources, unbounded caller capacity, range rejection and successful and rejected second-chunk commits. This uses the same real Windows DBCS converter with a controlled code page. The obsolete worker/session fixture is removed. |
| MVDM host | Run failed VDD registration, no premature device initialization, clean uninitialization, DOS-process pipe/mailslot cleanup and unsupported dispatch in one executable. Both original source files are linked. |
| non-mvdm | Move the controlled server enumeration tests into the XACTSRV owner. The unit build selects only the original handlers and converter with test-provided NetAPI results. The guest integration build target still includes its separate host provider comparison. |

The former `redirector-capacity` build name and suite selector still reach
the merged copier. The host provider round trip has real named-pipe I/O and
outer-layer dependencies. Its full fixture remains pending the separate
classification of those behaviors.

The focused run passed both lifecycle and copy cases on x86 and x64.
The x86 server enumeration unit passed 84 assertions. It selects the
`server-enum-unit` build target so the host comparison executable is
outside its build and execution.

The cached checkpoint passed 203 architecture-specific runs (94 CTest,
60 native and 49 host-object runs) in 75.011 s. Preparation took 0.536 s,
builds 54.461 s and execution and evidence 19.505 s. The C1 enum unit took
0.177 s. See `build/t492-s8/audited-unit-p40/checkpoint.json` for individual
and component timings. The two catalogs have 76 cases pending review.
The separate existing provider target also linked after the OEM header move.

### P41 Consolidate the WOW32 callback frame runs

- Move the three wcall16 fixtures into `test/mvdm-host/wow32`. The frame
  unit selects the original C2 callback and inward Compat lease and native
  extension objects. Guest memory, CPU state and task ownership use controlled
  providers. The selected run covers all four resolver phases and all eleven
  abort scenarios in one invocation, with independent allocations and resets.
- Keep rejection in a separate executable because it links the same original
  public wrappers against a rejecting CallBack16 provider. It checks exact
  false and error returns, the normal size store, invalid-size output
  preservation and no guest entry.
- Classify the callback-cost and page-cost fixtures as diagnostic controls.
  They exercise the instrumentation and readers with local data and Windows
  process/module APIs. The diagnostic selectors and their assertions remain.
  The native extension and original Multimedia cases still require review.

The cached checkpoint passed 205 architecture-specific runs (94 CTest,
62 native, 49 host object) in 91.021 s. Preparation took 0.533 s, builds
69.353 s and execution and evidence 20.602 s. The two WOW32 runs took
0.148 s and 0.169 s. The two catalogs have 71 pending cases. See
`build/t492-s8/audited-unit-p41/checkpoint.json` for receipts and timings.

### P42 Split cursor and icon resource routing from host rendering

The Compat unit links the production adapter and interposes the two Windows
image API calls. It checks cursor and icon resources from both memory and a
module/name pair, exact flags and argument forwarding, rejection without
dispatch, and provider failure propagation. The unit compiles with Compat
headers and the source root for qualified Compat includes.

The real Windows rendering fixture remains a host integration test. It
checks six DIB layouts, default size, scaled hotspots and monochrome cursor
conversion, stock handle sharing and rejection of malformed DIB data. The
second run that called the same host API directly repeated the rendering
assertions and is removed. The extra memory-resource creation that only
printed handle equality is also removed. The two C2 cursor and bitmap thunk
tests retain their independent output and alias-order checks.

The targeted host profile passed all three x86 runs, including the real
rendering comparison at 0.184 s. Evidence: `build/t492-s8/p42-cursor-host`.

The cached checkpoint passed 207 architecture-specific runs (94 CTest,
64 native and 49 host object) in 64.866 s. Preparation took 0.435 s, builds
47.148 s and execution and evidence 16.847 s. Compat routing took 0.161 s on
x86 and 0.095 s on x64. Both link maps show the controlled image providers.
There are 69 pending cases in the two checkpoint catalogs. See
`build/t492-s8/audited-unit-p42-final/checkpoint.json`.

### P124 Unit-phase final ownership and coverage checks

The original-classifier, VDM environment and monitor-layout unit targets now
link five repository objects each. They reuse the object providers already
identified in the linker maps. This removes the build closure through
unselected Common, NTVDM and NTSRV archive members. Monitor layout uses the
same selection on x86 and x64. No production target or guest binary changes.
The final source/target census found 239 of 239 audited C entry sources in
the default unit build, with zero outward or peer candidates under its
repository link-input check.

The complete default unit checkpoint passed 561 executions. This is 374
distinct production cases in 527 x86/x64 executions and 34 test-support
executions. The baseline has 1,389 unique audited DIR entries, zero
unreviewed inventory records, and zero missing live inventory paths. The
additional 97 catalog entries are explicitly scoped as 89 host integration
cases, four host references, two diagnostic controls and two compile-only
checks. The Windows host suite leaves Linux-only NXVM fixtures to that
library's Linux entrypoint. The manifest and unit phase do not count those
entries as passes.

The final direct checkpoint took 114.500 s (0.384 s preparation, 82.960 s
cached builds including graph regeneration, and 30.651 s execution and
reporting). Portable and x86-only owners have separate architecture
counts. The longest case was NXVM KVM frame damage/mouse (1.544 s x86 and
1.438 s x64), followed by Compat guest-path concurrency (1.380 s x64 and
1.335 s x86). The component case times below can exceed wall time in
aggregate because CTest runs cases concurrently.

| Owner | x86 | x64 | Host | Aggregate case time (s) |
| --- | ---: | ---: | ---: | ---: |
| addon | 1 | 0 | 0 | 0.024 |
| lib-nxvm | 30 | 30 | 0 | 6.674 |
| lib-softpc | 1 | 0 | 0 | 0.023 |
| lib-win32 | 25 | 24 | 0 | 2.652 |
| compat | 92 | 59 | 0 | 14.452 |
| non-mvdm | 16 | 2 | 0 | 1.929 |
| mvdm-host | 139 | 9 | 0 | 8.637 |
| common | 6 | 1 | 0 | 0.192 |
| frontend-base | 2 | 2 | 0 | 0.128 |
| worker-base | 4 | 2 | 0 | 0.530 |
| ntcon-exe | 6 | 6 | 0 | 0.366 |
| nthook-dll | 1 | 0 | 0 | 0.024 |
| ntmon-exe | 2 | 2 | 0 | 0.297 |
| ntsrv-exe | 4 | 6 | 0 | 0.298 |
| ntvdm-exe | 28 | 7 | 0 | 1.386 |
| ntvwm-exe | 5 | 4 | 0 | 0.251 |
| run16-exe | 2 | 1 | 0 | 0.121 |
| vdmredir-dll | 1 | 0 | 0 | 0.022 |
| wow32-dll | 7 | 0 | 0 | 1.501 |
| Test support | 2 | 2 | 30 | 0.117 |

Evidence: `build/t492-s8/audited-unit-p124/checkpoint.json`,
`build/t492-s8/p124-unit-source-reach.json`, and
`build/t492-s8/p124-link-owner-review.json`.

Both delivery entrypoints ran the same 561 case identities as the direct
checkpoint. In Product the shared unit gate ran before the selected export
ordinal check. The Full invocation selected its unit gate.

| Entry | Preparation | Cached build | Execution and reporting | Wall time |
| --- | ---: | ---: | ---: | ---: |
| Product | 0.402 s | 60.285 s | 30.870 s | 92.066 s |
| Full | 0.521 s | 59.677 s | 32.539 s | 93.240 s |

The detailed entrypoint receipts are in
`build/t492-s8/p124-{product,full}-entry/unit-tests/checkpoint.json`.
The integration structure and full-suite time target remain in S8's
integration phase.

### P123 Deterministic component coverage

The fixed DIR count stays at 1,389 of 1,389. The final inventory/target join
found all 239 C unit entry sources in the selected Ninja build closures.
The component-tree cross-check also inspected 21 sources outside that
direct reach. These cover real file and package operations, a loaded VDD,
cross-width process fixtures, controlled native comparisons, Linux-specific
NXVM cases, compile-only declarations, benchmarks and included fixture code.
The original mouse text-cursor source runs through its direct inclusion in
the restoration unit. The CRT provider test now runs the object selected
for WOW32, with link-negative checks available separately.

- Worker-base input watching and WOW32 FNID are default owner units. Input
  watch retains eight ownership iterations and one bounded stale-readiness
  check. The targeted run passed 137 assertions.
- Separate PCM stream, native hook classification and VDMREDIR loader
  entry units exercise the real component functions at controlled boundaries.
  PCM verifies failed attach rollback, ordered delivery, flush, discard and
  shutdown using the real imported worker without requiring a sound endpoint.
- FATADD's controlled drive mask, in-memory boot sectors and session
  teardown are selected by the default unit gate. The file, OEM and
  multi-volume scenarios retain their standalone entry. The independent
  filesystem fixture passed from the current addon test binary.
- Full's guest audio and LFN scenarios still run their guest integration
  scripts. Their redundant native MIDI and counted OEM invocations are
  removed because the common unit gate now executes those same cases.

The final direct checkpoint passed 374 distinct product cases, 527 product
executions and 34 test-support executions. Total elapsed time was
106.126 s with 0.392 s preparation, 67.728 s cached builds and 37.484 s
execution/reporting. The Product entry passed the same set in 93.318 s
(0.423 s preparation, 60.193 s builds and 32.203 s execution/reporting)
before the export ordinals check.
The Full entry selected only its unit gate and passed the same 561
identities in 96.454 s (0.516 s preparation, 63.034 s builds and 32.381 s
execution/reporting). Both invocation receipts are in
`build/t492-s8/p123-{product,full}-final-entry/unit-tests/checkpoint.json`.

| Owner | x86 | x64 | Host | Aggregate case time (s) |
| --- | ---: | ---: | ---: | ---: |
| addon | 1 | 0 | 0 | 0.148 |
| lib-nxvm | 30 | 30 | 0 | 6.158 |
| lib-softpc | 1 | 0 | 0 | 0.035 |
| lib-win32 | 25 | 24 | 0 | 2.718 |
| compat | 92 | 59 | 0 | 17.149 |
| non-mvdm | 16 | 2 | 0 | 2.005 |
| mvdm-host | 139 | 9 | 0 | 9.763 |
| common | 6 | 1 | 0 | 0.732 |
| frontend-base | 2 | 2 | 0 | 0.119 |
| worker-base | 4 | 2 | 0 | 1.067 |
| ntcon-exe | 6 | 6 | 0 | 1.391 |
| nthook-dll | 1 | 0 | 0 | 0.021 |
| ntmon-exe | 2 | 2 | 0 | 0.303 |
| ntsrv-exe | 4 | 6 | 0 | 0.332 |
| ntvdm-exe | 28 | 7 | 0 | 1.388 |
| ntvwm-exe | 5 | 4 | 0 | 0.390 |
| run16-exe | 2 | 1 | 0 | 0.111 |
| vdmredir-dll | 1 | 0 | 0 | 0.022 |
| wow32-dll | 7 | 0 | 0 | 1.651 |
| Test support | 2 | 2 | 30 | 0.121 |

The longest case was NXVM KVM frame damage and mouse (1.534 s x86,
1.414 s x64), followed by the Compat guest-path concurrency x86 case
(1.398 s). The direct checkpoint recorded 89 host integration cases,
four host references, two diagnostic controls and two compile-only checks
outside default execution.

Evidence: `build/t492-s8/audited-unit-p123-final/checkpoint.json`,
`build/t492-s8/p123-unit-source-reach.json`, and
`build/t492-s8/p123-fatadd-filesystem/result.json`.

The final dependency scan found three broad-library candidates. Link maps
show that the environment fixture selects original VDM and RTL objects
plus Compat RTL support. The original classifier selects its original
classifier/error bodies and Compat path/RTL support. Monitor layout
selects its own trace view and stub, Common RPC allocation and the A-layer
RPC binding. The peer and outer objects are absent from these image maps.
Separate minimal relinks passed for all four architecture/target
combinations. Actual graph reduction remains the final delivery step.
Evidence: `build/t492-s8/p123-selected-object-links`,
`build/t492-s8/p123-narrow-links`.

### P122 Final DIR entries and default unit coverage

D1281-D1389 complete the remaining 109 entries of the fixed 1,389-entry
inventory. Every ordinal appears exactly once. The detailed ledger includes
preserved historical diagnostics, maintained integration inputs and the
component cases admitted to the default unit gate.

- The WOW x86 assembly helper and original thunk now have two mvdm-host
  units. The former links the actual assembly object. The latter projects
  the current thunk body before compiling, so unrelated WOW32 dependencies
  do not enter the fixture.
- The original VGA mode unit moves into mvdm-host and runs on x86 and x64.
  The maintained graphics tick test now verifies the cadence, repaint and
  palette transitions with constants read from current production sources.
  The duplicate executable and its standalone build entry are removed.
- The non-mvdm character conversion unit inherits the useful assertions
  from the obsolete standalone CHARTRAN fixture. The environment and RTL
  cases move to their non-mvdm subsystem paths. The declaration compile
  check moves under compat.
- Run16 launch-option parsing and both WOW32 close-ticket cases now run
  through the common host unit gate. The controlled close case passes
  its required failure-selector argument and checks the handles actually
  opened and closed by the tested code. The Product replay exposed exit 10,
  which combined process-wide handle counts with the fast-arm count. The
  revised fixture checks owned thread handles, wait objects and allocations
  per cycle and separately checks the exact fast-arm count.

The verified checkpoint ran 367 distinct production cases, 520 executions
across x86 and x64 and 34 support executions. It passed all 554 executions
in 138.091 s, including 0.463 s for preparation, 100.094 s for cached builds,
and 36.968 s for execution and reporting. The sum of component case times
below can exceed execution wall time because cases run concurrently.

| Owner | x86 | x64 | Host | Aggregate case time (s) |
| --- | ---: | ---: | ---: | ---: |
| lib-win32 | 24 | 24 | 0 | 3.322 |
| lib-nxvm | 30 | 30 | 0 | 7.236 |
| compat | 92 | 59 | 0 | 16.627 |
| mvdm-host | 139 | 9 | 0 | 11.249 |
| non-mvdm | 16 | 2 | 0 | 2.137 |
| common | 6 | 1 | 0 | 0.347 |
| frontend-base | 2 | 2 | 0 | 0.224 |
| worker-base | 3 | 2 | 0 | 0.684 |
| ntcon-exe | 6 | 6 | 0 | 0.507 |
| ntmon-exe | 2 | 2 | 0 | 0.158 |
| ntsrv-exe | 4 | 6 | 0 | 0.469 |
| ntvdm-exe | 28 | 7 | 0 | 1.742 |
| ntvwm-exe | 5 | 4 | 0 | 0.349 |
| run16-exe | 2 | 1 | 0 | 0.522 |
| wow32-dll | 6 | 0 | 0 | 1.658 |
| Test support | 2 | 2 | 30 | 0.196 |

The longest executions were the x86 NXVM KVM frame damage/mouse case
(1.637 s) and the Compat guest-path concurrency case (1.598 s x64,
1.542 s x86). The checkpoint records 89 host integration cases, four
host references, two diagnostic controls and two compile-only controls
outside its host unit selection. Evidence:
`build/t492-s8/audited-unit-p122-final/checkpoint.json`.

The Product replay after the handle-count fix passed the same 554 case
identities in 104.972 s (0.336 s preparation, 69.790 s cached builds,
34.353 s execution and reporting), followed by the export ordinal gate.
The Full entry with only its unit gate selected matched all 554 identities
in 89.150 s (0.474 s preparation, 57.602 s cached builds, 30.559 s execution
and reporting). The gate selection was used only to verify the shared unit
entrypoint. Both checkpoints are in
`build/t492-s8/p122-{product,full}-final-entry/unit-tests/checkpoint.json`.
The final component reconciliation covers standalone candidates independently
of the fixed DIR count. The direct worker input-watcher and WOW32 FNID
fixtures still require default-catalog reconciliation. The FATADD contract
requires OEM code page 437 and a real directory. The LFNCMP95 VDD contract
requires a real directory and loaded DLL. Their environmental input
requirements must be separated from deterministic assertions before
considering a unit registration. NTVDMD and VJOY target directories build
original mvdm-host providers, and the VJOY gameport unit is counted there.

### P121 Windows fixture ownership and keyboard coverage

D1185-D1280 complete 96 entries, bringing the fixed DIR audit to 1,280 of
1,389 with 109 remaining. The Win1.01 mouse observer and two guest workloads
move under their integration suite. The x64 observer rebuilt at its new path,
and the two workload blob hashes match their previous versions.
The Win3.1 keyboard diagnostic reduces to the previously uncovered native
right-Control assertion under lib-nxvm. Existing component tests exercise
ordinary keys, Pause and Ctrl+Break. The obsolete Win95 prompt probe and
include had no active caller and are removed.

The checkpoint passed 359 distinct product cases in 511 architecture runs
and 34 support runs. Wall time was 195.572 s, with 0.934 s preparation,
156.947 s cached builds and 37.086 s execution and reporting. See
`build/t492-s8/audited-unit-p121/checkpoint.json` for component timings.
The Win1.01 integration scenario was outside this unit checkpoint.

### P120 WOW message unit coverage and narrow SoftPC builds

D1147-D1184 bring the fixed DIR audit to 1,184 of 1,389 entries, leaving 205.
The original WOW message fixture moves under mvdm-host and the default
suite runs its complete transaction profile once. It covers the base
construction checks, 19 transaction families, eight hook outcomes, and the
dialog entry and cleanup controls. The existing focused script uses the
same witness reader and builds only the selected profile.

The SoftPC object diagnostic now builds only the requested worker targets
through the common driver. It still verifies the compiler's expected ABI
rejection, keeps source and object identity checks, and runs the requested
native control cases. Existing positive SoftPC units stay in their catalog.
Targeted runs passed for QEVNT and NIDDB, including the ABI refusal controls.
The respective build receipts list only their requested target. Both WOW
message profiles also passed through the standalone diagnostic entry.

The final checkpoint passed 358 distinct product cases across 509
architecture runs plus 34 test-support runs. Wall time was 137.205 s,
with 0.418 s preparation, 100.743 s cached builds and 35.423 s execution
and reporting. The newly registered message fixture ran 191 internal
scenarios without failure. See `build/t492-s8/audited-unit-p120/checkpoint.json`.

### P119 Unit catalogs and delivery entry points

D1120-D1146 bring the fixed DIR audit to 1,146 of 1,389 entries, leaving 243.
The DOS redirector workloads stay in the guest integration build. The two
retired wrapper entries D1135 and D1142 are now recorded at their original
positions.

Classify all 61 previously unassigned catalog cases. The 59 CCPU monitor
cases initialize the real NTVDM session, CCPU, SAS and DPMI providers. The
HALT/reset case also runs a real producer thread and verifies the VM callback
with the live instruction loop. The WOW callback-abort fixture checks actual
CCPU and WOW thread/selector cooperation. These 61 cases retain their
integration entry points. Both unit catalogs reject an unclassified case
outside the unit selection.

The mouse callback fixture uses bounded register, stack, input and PIC
controls. Its two sources move under mvdm-host and its existing assertions
run as one x86 unit, including both receipt markers. Delete the duplicate
standalone runner and the former Full-only invocation. The common unit
entry also runs the presentation cases that previously had a dedicated gate.
Product and Full invoke the same unit entry once before the selected
integration gates, and an integration selection cannot filter those units.

The Product entry was invoked with only `ntvdm-export-ordinals` selected.
The Full entry was invoked with only `unit-tests` selected. Both ran the
same 542 component, architecture and case identities. This includes 357
distinct product units in 508 runs, plus 34 test-support runs. The Product
ordinal check also passed after the unit gate. No full integration run
was attempted.

| Entry | Preparation | Cached build | Execution and reporting | Unit wall time |
| --- | ---: | ---: | ---: | ---: |
| Product | 0.440 s | 65.912 s | 35.218 s | 102.089 s |
| Full | 0.578 s | 65.336 s | 35.450 s | 101.988 s |

See `build/t492-s8/p119-product-entry/unit-tests/checkpoint.json` and
`build/t492-s8/p119-full-entry/unit-tests/checkpoint.json` for component
and slow-case timings. The catalog's 97 outside entries comprise 89 host
integration cases, four host references, two diagnostic controls and two
compile-only profiles. There are no unclassified entries in these catalogs.

### P118 Timer order and deterministic evidence readers

D1075-D1119 bring the fixed DIR audit to 1,119 of 1,389 entries, leaving 270.
Preserve the runtime preparation, Setup diagnostic graph and retained guest
workloads. Move the serial device-list reference to DOS integration, where
its existing x64 target still builds and enumerates the current host.

Assign the timer order fixture to mvdm-host. Its test uses the exact selected
service body and six controlled call-order, priority and thread checks on
both architectures. Bring the typeahead output attribution reader and its
ten cases into test support. Extract the existing WOW callback timing
correlation unchanged and register eleven named controls in the same
test-support lane. The diagnostic uses those tests directly, records their
inputs and retains the normal measurement summarizer.

The final checkpoint passed 356 distinct product cases across 507
architecture runs plus 34 test-support runs. Wall time was 114.744 s, with
0.408 s preparation, 77.906 s cached builds and 35.805 s execution and
reporting. The product verification lanes still have 61 candidates pending
review. See `build/t492-s8/audited-unit-p118-final/checkpoint.json`.

### P117 DOS layout, publisher coalescing and Run16 boundary ownership

D1043-D1074 bring the fixed DIR audit to 1,074 of 1,389 entries, leaving 315.
D0251 and D0737 are updated at their original positions. The x86 layout
unit now includes the old detached probe's extended-error, mailslot and
named-pipe field checks. The publisher unit retains the dirty-epoch boundary
with a counted real event and 32 same-epoch signals instead of a million timed
operations. It also asserts delivery and order of the explicit frame and the
pending capture. Both detached fixtures are removed.

Add a Run16 CTest case for the admission entry point. It drives a controlled
image provider and checks the call boundary, propagated error, type and
unsupported metadata. The installed-image and child observations remain in
the native launcher group along with the direct COMMAND observer and the
paired CUI/GUI build inputs.
The relocated launch fixtures built on their supported architectures. The
x64 installed-image comparison passed 424 assertions with no handle delta.
The initial batch command passed the Windows path expressions incorrectly.
The successful rerun passed the four resolved paths as discrete arguments.
See `build/t492-s8/p117-launcher-abi-final.txt`.

The checkpoint passed 355 distinct product cases across 505 architecture
runs and 13 support runs. Wall time was 186.553 s, including 1.215 s of
preparation, 148.658 s of cached builds with regeneration and 36.070 s of
execution and reporting. The remaining 61 candidate cases still require
review. See `build/t492-s8/audited-unit-p117/checkpoint.json`.

### P116 Native Console fixture ownership and compat frame units

D1014-D1042 bring the fixed DIR audit to 1,042 of 1,389 entries, leaving 347.
D0283 is corrected in this batch and counted once, at its original position.
Remove a detached native wait experiment and an unregistered-worker stub
with no build or runner. Move 14 host-dependent fixture files to native
Console integration, retaining their current executable and template names.
Building the moved fixtures exposed two dormant x86 errors. Rename the
geometry witness report variable to avoid the CRT declaration and link the
capture-race target with the existing Console membership provider.

The native frame packer and mouse composer exercise the compat implementation
without a desktop, broker or guest. The receiver previously grouped with
frontend-base also calls only the compat buffer implementation. Run both
through compat CTest on x86 and x64. Keep 113 producer assertions per run and
the independent receiver tests for commit, cancellation, invalid styles,
configuration isolation and serial order. The receiver also verifies that
the legacy data entry point publishes only when the final chunk arrives.
Remove the duplicate receiver assertions from the producer and the old
private-desktop invocation of the producer.

The checkpoint passed 354 distinct product cases across 503 architecture
runs and 13 test-support runs. Wall time was 162.617 s, with 1.198 s of
preparation, 129.812 s of builds including regenerated targets and 31.062 s
of execution and reporting. The two compat units each ran in both
architectures. The checkpoint still lists 61 cases pending review.
See `build/t492-s8/audited-unit-p116-delivery/checkpoint.json`.

### P115 Input milestone unit and integration fixture ownership

D0980-D1013 bring the fixed DIR audit to 1,013 of 1,389 entries, leaving 376.
Move the input milestone self-test and its shared headers into test support.
The self-test now controls the window PID and verifies that a mismatch causes
zero process opens. Keep the prompt, cursor, echo and stale-output assertions,
and register the self-test for x86 and x64.

Restore fixture ownership by moving the FORCEDOS parent, no-I/O frontend
lifetime, mixed batch and live NTMON sources to their integration suites.
Update the CMake targets and mixed-batch template lookup. The affected
integration targets and native observers built successfully. The live
integration cases retain their existing runtime entry points.

The checkpoint passed 353 distinct product cases across 501 architecture
runs and 13 test-support runs. Wall time was 87.300 s, with 0.326 s of
preparation, 58.973 s of builds and 27.518 s of execution and reporting.
Outside this checkpoint are 61 entries pending review, 28 host integration
cases, four host references, two diagnostic controls and two compile-only
profiles. Evidence is in `build/t492-s8/audited-unit-p115/checkpoint.json`
and `build/t492-s8/p115-milestone/timings.json`.

### P114 DOS/DPMI guest inputs and close-before-resume coverage

D0939-D0979 bring the fixed DIR audit to 979 of 1,389 entries, leaving 410.
Keep authored DEM, disk, audio, DPMI and EMS workloads with their existing
runtime gates and diagnostic builds. Move eight DOS and DPMI scenario
batches next to their integration owners, update each caller, and compare
the moved contents with their committed inputs. The two generated COMMAND
batches still match their templates after newline normalization.

The detached event-startup reproducer had one running mode already covered
by the compat lifecycle unit and one distinct suspended mode. Add the latter
to that unit and remove the two-process wrapper and its OEM build target.
The case checks repeated shutdown, rejected late resume, no guest worker
start and the preserved native suspend count. It passed in both architectures.

The checkpoint passed 353 distinct product units across 501 architecture
runs and 11 test-support runs. Wall time was 113.440 s: 0.345 s preparation,
84.750 s builds, including CMake regeneration, and 27.833 s execution and
reporting. It records 97 cases outside selection. Evidence:
`build/t492-s8/audited-unit-p114/checkpoint.json` and
`build/t492-s8/p114-batch-identities.json`.

### P113 COMMAND, Console wire and snapshot ownership

D0915-D0938 bring the fixed DIR audit to 938 of 1,389 entries, leaving 451.
Move the clean Console launch, three native command-stream inputs, paired
wire observers and real Console grid regression into their integration
directories. Preserve their existing executable names and build entries.
Keep the communications, TSR and build-only trace inputs
in their existing diagnostic or guest integration roles.

Move the snapshot helper and its native self-test to test support. Remove
the unused rectangle variant, verify invalid and oversized geometry fails
before reads, and register nine scenarios on each of x86 and x64
without a real Console. Both run in the common checkpoint's host-object
lane under test-support.

The moved command/observer targets and both x86 wire observers rebuilt.
The three callers of the snapshot helper compiled on all their existing
architectures. The private real Console resize fixture passed with its own
written crop/grow/cursor/error witness plus the observer exit receipt.
Evidence: `build/t492-s8/p113-snapshot/timings.json` and
`build/t492-s8/p113-resize-final/result.json`.

The checkpoint passed 352 distinct product units across 499 architecture
runs and 11 test-support runs. Wall time was 90.402 s: 0.334 s preparation,
60.034 s cached builds and 29.527 s execution and reporting. It records 97
cases outside the selection in `build/t492-s8/audited-unit-p113/checkpoint.json`.

### P112 Observation probes and test-support unit ownership

D0891-D0914 bring the fixed DIR audit to 914 of 1,389 entries, leaving 475.
Move the real launched-image identity and audio observer inputs into their
integration directories and update source identity reporting. Both x64
fixture targets compiled and linked. The BIOS and CPU guest workloads,
native ALU reference producer, live NTMON capture, static build checks and
controlled runtime probes retain their existing integration or diagnostic
roles.

Move the mixed-batch journal helper and self-tests into test support. Remove
its unused CLI parsing path while keeping the exact receipt contract and
integration source hash. Add coverage of invalid expected definitions. The
checkpoint discovers test-support files and records their outcomes once on
the host, separately from x86/x64 product units. All nine targeted host
self-tests passed. Evidence: `build/t492-s8/p112-support/result.json`.

The audited checkpoint passed 352 distinct product unit cases across 499
x86/x64 executions and nine host self-tests. Wall time was 101.343 s:
0.342 s preparation, 71.993 s cached builds, and 28.498 s execution and
reporting. The checkpoint records 97 cases outside selection.
Evidence: `build/t492-s8/audited-unit-p112/checkpoint.json`.

### P111 NTVWM native Console and join ownership

D0884-D0890 bring the fixed DIR audit to 890 of 1,389 entries, leaving 499.
Split the synthetic join fixture into NTVWM membership, guard and execution
assertions, worker-base input-watch assertions and compat frame publication
assertions. All three share one controlled join seam and run on x86 and x64.
Select NTVWM carrier order on both architectures using the current bodies
without compiling the unrelated entry or generating an unused font.
Select the x86 close-event fixture with eleven different cases. Remove
its sixteen repetitions of the same inputs. The existing NTVWM geometry
unit retains its native-contract registration.

Move real Console capture, palette and child close-priority scenarios to
native Console integration. Keep the worker-backed observer build. The
standalone window batch runs the instrumented palette variant once, which
also executes the shared capture assertions and eliminates the duplicate
plain capture invocation. The nine focused unit executions, both x64
window checks and the x86 capture observer passed. Evidence:
`build/t492-s8/p111-focused-final/timings.json`,
`build/t492-s8/p111-native-window/result.json` and
`build/t492-s8/p111-capture/results.json`.

The audited checkpoint passed 352 distinct unit cases across 499
architecture runs in 97.230 s: 0.336 s preparation, 64.009 s cached builds
and 32.465 s execution and reporting. It records 97 cases outside the
selection in `build/t492-s8/audited-unit-p111/checkpoint.json`.

### P110 NTVDM lifecycle and compat Console publication ownership

D0879-D0883 bring the fixed DIR audit to 883 of 1,389 entries, leaving 506.
Extract 14 NTVDM lifecycle cases that only need test service events and
owner callbacks into a separate x86 unit executable. Share the test service
seams with the relocated native Console client integration, which retains
the actual Console, process and NTCON transport. Drop the duplicate
lifecycle dispatch from the component integration runner.

Move the graphics and text publication cases to compat. The graphics DIB
fixture runs in both architectures, and the existing x86 worker target
supplies the text packer fixture. Remove the standalone graphics runner.
D1135 will record that removal in its fixed DIR position. Retain the
existing combined WOW hard-error decoder and mocked request fixture.

All 17 newly selected architecture runs passed. The rebuilt Console
transport fixture passed its normal, broken-pipe and bounded hung-close
paths on the native private desktop observer. Evidence:
`build/t492-s8/p110-focused-final/timings.json` and
`build/t492-s8/p110-transport/results.json`.

The audited checkpoint passed 347 distinct unit cases across 490
architecture runs in 105.620 s: 0.365 s preparation, 71.133 s cached
builds and 33.671 s execution and reporting. It separately records 97
cases outside selection. Evidence:
`build/t492-s8/audited-unit-p110/checkpoint.json`.

### P109 Presentation, relative mouse and standalone cleanup ownership

D0871-D0878 bring the fixed DIR audit to 878 of 1,389 entries, leaving 511.
Move the font template and relative mouse adapter fixture to their original
host owner. Select both presentation projections and their exact failing
controls through the shared unit runner. The current Full gate uses the same
runner, so the standalone presentation runner is removed. The explicit
mouse-coordinate observer generator still resolves the moved fixture.

Verify the earlier compat mouse bridge and original text-video moves.
Register the original host relative mouse adapter alongside its coordinate
units, and register the independent NTVDM V7 ABI adapter. Update the
standalone cleanup fixture for the guest filesystem API now called by the
projected worker cleanup. Its refusal branch retains the session and drives
and retries before releasing them, verified on x86 and x64.

The focused run passed 12 architecture executions, including four original
mouse cases already in the gate. Evidence:
`build/t492-s8/p109-focused-final/timings.json`.

The audited checkpoint passed 331 distinct unit cases across 473
architecture runs in 112.303 s: 0.438 s preparation, 77.301 s cached
builds, and 34.101 s execution and reporting. The 97 cases outside the
selection remain separately recorded in
`build/t492-s8/audited-unit-p109/checkpoint.json`.

### P108 SoftPC executor and notification ownership

D0865-D0870 bring the fixed DIR audit to 870 of 1,389 entries, leaving 519.
Move the NTVDM session guest-memory fixture to its session directory. Keep
the existing DPMI provider binding case. Move the IRQ reservation, EOI,
acknowledgement and close cases into a compat-only unit. Retain the old
producer and generation-reuse check in the existing compat wake unit. The
renamed NTVDM executor fixture retains the executor, provider and BOP
composition checks and the I/O failure seam.

The execution fixture now uses CTest for the four cases that never launch a
child. The existing component integration runner exposes the four real
child wait and cleanup cases as `--suite vm-execution`. Both architectures
passed the integration case with 56 assertions each. Evidence:
`build/t492-s8/p108-vm-execution/results.json`.

The audited checkpoint passed 324 distinct unit cases across 465
architecture runs. Wall time was 147.134 s: 1.363 s preparation, 110.269 s
builds including CTest regeneration, and 35.031 s execution and reporting.
It recorded 97 cases outside selection. Evidence:
`build/t492-s8/audited-unit-p108/checkpoint.json`.

### P107 NTVDM package, command and frontend ownership

D0859-D0864 bring the fixed DIR audit to 864 of 1,389 entries, leaving 525.
Select NTVDM package root validation on x86 and x64, and NTVDM frontend
binding and session lifecycle on x86. Remove the duplicate frontend
registry invocation from the integration runner. Keep command capture
on its existing x86/x64 CTest path and retire its duplicate worker build
and integration execution. The actual child launch and stream fixture
moved to `test/integration/ntvdm` with the same executable and runner.
The targeted unit run passed all four architecture executions, and the
actual child launch integration passed. Evidence:
`build/t492-s8/p107-focused/timings.json` and
`build/t492-s8/p107-command-integration/results.json`.

The audited checkpoint passed 323 named unit cases across 463 architecture
runs in 114.075 s: 0.458 s preparation, 78.955 s cached builds, and
34.193 s execution and reporting. The 16 NTVDM runs took 1.547 s in
aggregate. The checkpoint records 97 cases outside its selection.
Evidence: `build/t492-s8/audited-unit-p107/checkpoint.json`.

### P106 NTSRV state units and process lifecycle integration

D0847-D0858 bring the fixed DIR audit to 858 of 1,389 entries, leaving 531.
The audited unit entry runs idle deadlines, reservations, DOS observation
and native CSR layouts on x86 and x64. It also runs the x64 GET and Connect
cleanup fixtures with their assertions enabled. The reservation and DOS
observation binaries expose separate real-process modes. Both modes passed
alongside all ten architecture runs of the six added units.

The shared service scenario fixture, its 50-case catalogue and runner, real
native observation, and the process wait fixture now live in
`test/integration/ntsrv`. The moved C targets compiled and linked on their
existing architectures. The service desktop scenarios were outside this
unit-test verification. Focused evidence: `build/t492-s8/p106-focused/timings.json`.

The audited checkpoint passed 320 named unit cases across 459 architecture
runs. Wall time was 102.667 s, with 0.414 s preparation, 68.310 s cached
builds, and 33.514 s execution and reporting. NTSRV's ten runs took 0.393 s
in aggregate. The checkpoint records 97 cases outside its selection,
including the two explicit NTSRV real-process modes. Evidence:
`build/t492-s8/audited-unit-p106/checkpoint.json`.

### P105 NTCON frame and keyboard ownership

D0830-D0846 bring the fixed DIR audit to 846 of 1,389 entries, leaving 543.
Move seven real Console or private-desktop sources and support headers into
NTCON integration. Keep their existing binary names and integration entry
points.

Select the NTCON frame-decoding and keyboard-state cases on x86 and x64.
Run the real host layout and cooked Console keyboard cases through explicit
integration modes. Execute the reset sequence once because the former loop
did not change any inputs. Keep NTCON's conversion and verifier assertions,
while independent geometry, frame exchange, hotkeys and rollback belong to
lib-nxvm. Preserve the tall text and large graphics allocations and the
invalid-options output guarantee at that owner. Retire the duplicate NTCON
lifetime executable after matching its normal and four fatal cases to the
existing lib-nxvm tests.

The two new cases passed on x86 and x64. The x64 host layout mode also
passed separately. The unit checkpoint passed 314 named cases in 449
architecture runs. Its wall time was 101.113 s, with 1.167 s preparation,
68.956 s cached builds and 30.543 s execution and reporting. It records
95 cases outside its selection. Evidence: `build/t492-s8/p105-focused/timings.json`
and `build/t492-s8/audited-unit-p105/checkpoint.json`.
The relocated integration targets compiled and linked in both architecture
graphs. Build evidence: `build/t492-s8/p105-integration-build.log`.

### P104 WOW32 and non-MVDM provider contracts

D0791-D0829 bring the fixed DIR audit to 829 of 1,389 entries, leaving 560.
Check the selected WOW32, XMS and non-MVDM owner profiles. Register original
WOW environment cloning, original local CSR capture on both architectures,
and original x86 RAP conversion. Remove the unreferenced standalone RAP
wrapper and the unrelated build dependency from the WOW provider bundle.
Trim CSR capture from sixteen passes through the same nine widths to two,
retaining initial allocation, reuse, cleanup and exception assertions.

Classify the two WOW extension runs that load and invoke private host
WinMM entries as host integration. The original callback frame and rejection
units remain selected with their existing providers.

All four new architecture executions passed. The checkpoint passed 312
named cases in 445 architecture runs, with 95 cases outside its scope.
Wall time was 113.366 s. Preparation took 0.532 s, cached builds 78.457 s
and execution and reporting 33.865 s. The slowest three executions were
Compat guest path concurrency on x86 and x64, then the lib-nxvm x86
frame-damage mouse case, at 1.831 s, 1.789 s and 1.770 s.
Evidence: `build/t492-s8/p104-focused/timings.json` and
`build/t492-s8/audited-unit-p104/checkpoint.json`.

### P103 Original mouse and FM unit ownership

D0743-D0790 bring the fixed DIR audit to 790 of 1,389 entries, leaving 599.
Move twelve VDD and shadow-registry inputs beside their integration runners.
Verify their byte identity and live staging paths. Move the real-worker
redirector provider and its binding header to integration. The tab-stop
companions at their fixed DIR positions were already delivered in P102.

Replace three standalone mouse build runners with the shared fixture build.
The restore-dispatch unit calls the same text-cursor assertions, eliminating
the second executable and invocation. The coordinate fixture moves to the
host owner. Both the shared projection and the retained guest diagnostic take
the default video mode from current source. The dedicated guest diagnostic
still builds its observer input and passed against the controlled guest
memory and IRQ seam.

Move the FM fixture link into the worker graph that already owns its
production FM object. Attach it to the shared unit selector without requiring
an object to be staged from a separately configured build. Audio hardware
still stays outside the selected FM unit.

The five newly selected cases passed in isolation. The checkpoint passed
309 named cases in 441 architecture runs, with 95 cases outside its selection.
Wall time was 106.200 s, including 0.752 s preparation, 71.353 s cached
builds and 33.634 s execution and reporting. The relocated redirector
provider target compiled and linked. Evidence:
`build/t492-s8/p103-focused-cursor-state/timings.json`,
`build/t492-s8/audited-unit-p103-cursor-state/checkpoint.json`,
`build/t492-s8/p103-mouse-diagnostic/result.json` and
`build/t492-s8/p103-redirector-build.log`.

### P102 WOW edit, COMMAND and DOS layout ownership

D0715-D0742 bring the fixed DIR audit to 742 of 1,389 entries, leaving 647.
Consolidate the original WOW tab-stop and word-break runner into the shared
unit selector. It runs the same 24 tab-stop and six word-break invocations
using the selected production `wmsgem` object. Move the three associated
sources from D0755-D0757 together with the runner change.

Register the existing COMMAND service, tail and temporary-file checks,
the DEM search layout and the x87 structure layout. Keep compiler rejection
checks separate from runtime unit counts. Move the worker/USER-backed
fixtures into integration and their shared provider headers into test support.
Retire two palette comparison files with no generated-body or runtime
producer. The maintained PALTEST integration still checks returned palette
counts, copied output and boundary cases. No original guest or production
source changed.

All 35 newly selected cases passed in the focused run. The updated
checkpoint passed 304 named cases in 436 architecture runs, with 95 cases
outside the selection. Wall time was 117.045 s, including 1.655 s preparation,
74.504 s cached builds and 40.469 s execution and reporting. The separate
DEM source contract passed. Evidence: `build/t492-s8/p102-focused/timings.json`
and `build/t492-s8/audited-unit-p102/checkpoint.json`.
The affected worker, WOW32 lifecycle and native output targets built.
The relocated mode guard runner passed its two selected branches and
reported both expected compiler rejections at the original source lines.
Evidence: `build/t492-s8/p102-composition-build.log` and
`build/t492-s8/p102-modesw-guards/results.json`.

### P101 Serial, multimedia, VDD and Compat ownership

D0691-D0714 bring the fixed DIR audit to 714 of 1,389 entries, leaving 675.
Relocate 22 sources and fixture headers. Remove the orphaned host serial
diagnostic while retaining the guest serial-discovery scenario. The earlier
BIOS width verifier retirement reaches its original DIR position in this batch.

Register serial transport and baud controls, three SoftPC object contracts,
Compat remote provider and VDM control, MIDI completion, COMMAND keyboard and
OEM wrappers. Keep worker-backed audio and interrupt checks in integration.
Retire the duplicate unreferenced x86 VDM control build. Its existing fixture
build is shared by the x86 and x64 checks.

The first run with release assertions enabled found a stale baud expectation.
XP's `HOST_COM_BAUD` arm calls `FastCommSetBaudRate`, which sends
`IOCTL_SERIAL_SET_BAUD_RATE` to the device. The original arm leaves the cached
port state untouched. Update the fixture to check forwarding, error ordering
and unchanged cached state against that contract.

The RAP provider fixture also mixed pure return-status assertions with
`NetServerEnum`, which hit the unit runner's deadline. Keep the native
comparison as an explicit mode of the existing redirector integration
runner. The Compat unit covers both RAP flag values, all four provider
entry points and untouched outputs without repeating the same checks
1,000 times.

The COMMAND keyboard unit places its executable in an owned `system32`
directory. This satisfies the private overlay's package-relative lookup
without requiring an installed product. It checks COMMAND's fallback path
and capacity handling. Compat's `system_root_test.c` covers directory resolution.

The final checkpoint passed 269 named cases in 401 architecture runs.
Wall time was 91.243 s, with 0.481 s preparation, 62.039 s cached builds and
28.299 s execution and reporting. The checkpoint records 95 cases outside
its selection. Evidence: `build/t492-s8/p101-focused-package/timings.json`
and `build/t492-s8/audited-unit-p101-package/checkpoint.json`.
Relocated composition targets built successfully. The build log is
`build/t492-s8/p101-composition-build.log`.

### P100 COMMAND and SoftPC provider ownership

D0676-D0690 bring the fixed DIR audit to 690 of 1,389 entries, leaving 699.
Move COMMAND initialization and five SoftPC object fixtures to their owners
and select the six x86 checks in the audited unit checkpoint. The NIDDB
case checks VM allocation reuse and cleanup, while the existing no-retry
case checks injected allocation failures. The standalone object verifier
retains its negative ABI and process-termination checks.

Move debugger, DEM and video/keyboard worker fixtures to integration or
observation according to their runtime dependencies. Keep the SAS video
adapter in support. Delete the historical heartbeat reproduction and its
build dependency from the thread lifecycle target. The earlier investigation
receipt remains in `docs/etc/evidence/t491-s1/heartbeat-stop.json`.

The six focused executions passed. The updated audited checkpoint passed
259 named cases in 390 architecture runs. Wall time was 81.921 s, with
0.429 s preparation, 54.938 s cached builds and 26.144 s execution and
reporting. The checkpoint separately records 95 cases outside its selection.
The relocated composition targets built successfully. All eight standalone
SoftPC object comparisons passed, including their negative ABI checks.
Evidence: `build/t492-s8/p100-focused/timings.json` and
`build/t492-s8/audited-unit-p100-final/checkpoint.json`,
`build/t492-s8/p100-composition-build.log` and
`build/t492-s8/p100-softpc-comparison/result.json`.

### P99 Organize CCPU fixtures and register BIOS width coverage

D0659-D0675 bring the fixed DIR audit to 675 of 1,389 entries, leaving
714. Move fourteen worker-linked sources to CCPU integration, the shared
worker seams to test support, and the native comparison to observation.
Move the bounded BIOS width fixture to its CCPU owner and retire the
standalone verifier. CMake takes the two BIOS read bodies from the current
owner source and CTest runs the existing assertions on x86 and x64.

The fifteen affected x86 composition targets built successfully. The
audited unit checkpoint passed 253 named cases in 384 architecture runs,
including both BIOS width runs. Wall time was 124.818 s, with 1.035 s
preparation, 97.141 s cached builds and 26.233 s execution. The existing
95 cases outside the checkpoint selection remain separately recorded.
The relocated composition targets were build-checked in this batch.
Evidence: `build/t492-s8/p99-composition-build.log` and
`build/t492-s8/audited-unit-p99/checkpoint.json`.

### P98 Move OEM, PIF and allocator fixtures to their owners

D0645-D0658 bring the fixed DIR audit to 658 of 1,389 entries, leaving
731. Move the OEM, DEM, COMMAND and PIF fixtures out of the old
`test/mvdm` category. The underlying Compat path conversion fixture goes
to Compat. The real-session fixture goes to integration. The DEM media
comparison against an original source tree goes to observation.

Register seven bounded MVDM host OEM/DEM/PIF cases and the supported
allocator lifecycle in the x86 host unit selection. Keep environment-bound
OEM/ANSI and short-path checks available as explicit comparisons. The
allocator's opt-in original-limitations characterization remains separate
from the positive lifecycle receipt.

The complete legacy OEM fixture build still succeeds from the new
locations. The eight newly selected cases passed separately and in the
audited checkpoint. The checkpoint passed 252 named cases in 382
architecture runs. Wall time was 80.831 s: preparation 0.420 s, cached
builds 54.487 s, and execution and reporting 25.497 s. The eight newly
selected executions took 0.029-0.074 s each after the warm build.
Evidence: `build/t492-s8/p98-oem-all-build.log` and
`build/t492-s8/audited-unit-p98/checkpoint.json`.

### P97 Register process observation, RPC and thread units in lib-win32

D0618-D0644 bring the fixed DIR audit to 644 of 1,389 entries, leaving
745. Keep the separately runnable cross-width matrix and source identity
checks. The local process launch case already runs in CTest.

Move six existing fixtures from standalone worker build targets to the
lib-win32 CTest build: three process-observation cases, two controlled RPC
cases and the thread lifetime case. The thread test is enabled for both
MSVC architectures because the actual owner uses structured exception
handling. Remove the six old worker build recipes and the unused
duplicate process launch test recipe. Assertions and production
implementations are unchanged.

The audited checkpoint passed 244 named cases in 374 architecture runs.
Wall time was 145.119 s: preparation 3.527 s, cached builds 112.657 s,
and execution and reporting 28.512 s. The six promoted cases took
0.079-0.462 s per architecture. lib-win32 ran 24 cases per architecture
with 7.250 s aggregate case time. The regenerated x86 worker graph had
no link rules for the seven retired test executables. Evidence:
`build/t492-s8/audited-unit-p97/checkpoint.json`.

### P96 Give file, pipe and handle tests one component build owner

D0600-D0617 bring the fixed DIR audit to 617 of 1,389 entries, leaving
772. Retain the focused lib-nxvm unit registrations, the platform-specific
Linux source, and the independently runnable lib-win32 width matrix and
CRT link checks.

Register the existing lib-win32 file identity, pipe-pair and controlled
transfer fixtures on x86 and x64 in their component CTest suite. The file
fixture uses its build directory for temporary files. Remove the five
unused worker test recipes for those three units, the already-registered
handle test, and D0636's already-registered process attribute test. The
manufactured inputs, pipe behavior, and existing assertions are unchanged.
No production library target or runtime asset is changed.

The audited checkpoint passed 238 named cases in 362 architecture runs.
Wall time was 147.142 s: preparation 2.600 s, cached builds 112.473 s,
and execution and reporting 31.612 s. The three added registrations
took 0.102-0.384 s per architecture. lib-win32 ran 18 cases per
architecture with 5.090 s aggregate case time. The slowest case was
x64 concurrent guest paths at 1.899 s. The generated x86 worker graph
had no entry for any of the five retired test executables.
Evidence: `build/t492-s8/audited-unit-p96/checkpoint.json`.

### P95 Make lib-nxvm capture lifetime outcomes individually visible

D0561-D0599 bring the fixed DIR audit to 599 of 1,389 entries, leaving
790. Keep real WOW windows, fonts, pixels, input queues and performance
replay in integration. The Linux-specific source stays with its platform.
The Windows lib-nxvm component currently builds 25 unit binaries and
keeps its two real desktop integrations separately labeled.

Give the capture fixture's four existing fatal startup/shutdown stop
and join modes independent CTest cases. Each checks exact exit status
and the fatal-boundary marker, including the absence of its unexpected
cleanup marker. Run the ordinary case directly. This makes 29 lib-nxvm
registrations per architecture, with the same binaries, process invocations
and assertions. No lib-nxvm production source changed.

The audited checkpoint passed 235 named cases in 356 architecture runs.
Wall time was 132.665 s: preparation 0.704 s, cached builds 104.537 s,
and execution and reporting 26.969 s. The eight separately reported
fault runs took 0.180-0.334 s each. lib-nxvm cumulative case time was
6.575 s over both architectures. The slowest overall case was x64
concurrent guest paths at 1.641 s. Evidence:
`build/t492-s8/audited-unit-p95/checkpoint.json`.

### P94 Separate Win95 setup helpers and retire stale fixture inputs

D0542-D0560 bring the fixed DIR audit to 560 of 1,389 entries, leaving
829. Move the offline setup receipt verifier to observation and the
owned setup fixture helper to build tests. All four helper callers now
import it from the owning directory. Remove the unused SYS observer and
three attribute rules for absent audio research sources. The active WAV
hash matches its recorded digest.

The ScanDisk/option fixture and LFN installed-profile fixture passed in
2.494 s and 6.758 s, respectively. The relocated receipt verifier
accepted synthetic stage 1 and stage 2 reports and rejected a readiness
report without its required handle. Evidence:
`build/t492-s8/p94-setup-profile/result.json`,
`build/t492-s8/p94-lfn-profile/result.json`, and
`build/t492-s8/p94-retained-o1fmvA`. No guest boot or product unit
registration changed. The latest product unit selection remains 231
cases in 348 architecture runs from P93.

### P93 Separate fixed/floppy caller assertions from Compat disk policy

D0528-D0541 bring the fixed DIR audit to 541 of 1,389 entries, leaving
848. D0539-D0540 were already moved in P89. The DOS and Windows runners
retain their guest receipts and shared process/package setup. The native
SearchPath comparison remains opt-in.

D0528 moves to the original disk caller's component and enters the x86
host-object unit selection. The fixture calls the existing checked source
projections with counted in-process I/O substitutes. Direct policy
assertions for mapped drives, alias creation and removal, invalid index,
and selection errors move to the existing Compat provider profile. That
profile selects an unused alias instead of assuming a particular host
drive letter. Production source and published assets are outside this
batch.

The audited selection passed 231 distinct cases in 348 architecture
runs. The three-lane run took 148.314 s. The final CTest refresh of the
Compat change took 19.288 s, including 13.241 s cached build and 5.742 s
execution. Its 132 results replace the original CTest lane for the final
count. The x86 MVDM host case took 0.232 s. Evidence:
`build/t492-s8/audited-unit-p93/checkpoint.json` and
`build/t492-s8/p93-ctest-final/result.json`.

### P92 Add the worker-owned NIDDB selector unit and retire an unused probe

D0519-D0527 bring the fixed DIR audit to 527 of 1,389 entries, leaving
862. The original NIDDB slot and real mapped-file compositions keep their
opt-in runners. D0521 and D0524-D0527 retain staging, reference or guest
setup roles. D0522 retains the native OEM boundary. D0523 has no maintained
builder or receipt consumer, so its source is removed with a Git blob
reference in the inventory.

The NTVDM worker unit exercises the actual filesystem selector against
controlled NIDDB and Compat providers. It checks admission and provider
publication, foreign thread rejection before dispatch, propagation of
clone failure without fallback, and shutdown ownership of clones versus
the base map. Both architectures compile the same fixture. The manual
original-object and guest witnesses keep their own scope. The first unit
build exposed an incorrect test header path; the final revision includes
the owner-qualified path.

The audited checkpoint passed 230 distinct cases in 347 architecture runs.
Wall time was 143.999 s: preparation 0.912 s, cached builds 113.876 s,
and execution and reporting 28.723 s. The selector ran in 0.146 s on x86
and 0.093 s on x64. The slowest case was x64 concurrent guest paths at
1.863 s. Evidence: `build/t492-s8/audited-unit-p92-final/checkpoint.json`.

### P91 Separate Compat path contracts from native host comparisons

D0507-D0518 bring the fixed DIR audit to 518 of 1,389 entries, leaving
871. D0509's bounded launch preparation cases were delivered in P90.
The guest copy helper and the DOS and Win16 payloads stay with their
live guest consumers.

D0507's nine bounded assertion groups now run under four Compat
profiles on x86 and x64: path and isolated context behavior, temporary
names and handles, bound file APIs, and controlled provider failure and
retry. The CTest profiles share the existing owned-file runner. The
native comparison keeps the actual host image, installed device names,
free drive letters, volume behavior and host alias checks. Its existing
x86 build and explicit invocation passed after the split, including an
existing short alias identity comparison. Evidence:
`build/t492-s8/p91-host-U9vQ0f/test.stdout`.

The audited checkpoint passed 229 distinct cases in 345 architecture runs.
Wall time was 146.423 s: preparation 0.708 s, cached builds 116.532 s,
and execution and reporting 28.700 s. The new cases took 0.231-0.685 s;
x64 concurrent guest paths was slowest overall at 2.101 s.
Evidence: `build/t492-s8/audited-unit-p91/checkpoint.json`.

### P90 Register Compat command preparation and concurrent guest paths

D0498-D0506 bring the fixed DIR audit to 506 of 1,389 entries, leaving
883. The native device-table comparison, authored guest witnesses, and
setup controls keep their independent integration or harness roles.

Move the concurrent paired-path case to Compat and retire D0481's manual
compiler recipe. The two file users wait for their own context's first
directory switch and the test still joins all threads before closing the
contexts. The optional split-pair sensitivity control remains available.
The concurrency and search cases now share the owned-file test runner.

Move D0509's command directory and image preparation fixture to
`test/compat/command` while addressing the same unit build. Register six
bounded cases and check the exact provider rejection, missing directory
and missing image statuses. The ordered audit cursor stops at D0506.
The optional x64 child and COMSPEC controls both returned the expected
directory and exited successfully. Four additional x64 concurrent-path
runs passed. Production code and release assets stay at the existing
revision.

The audited checkpoint passed 225 distinct cases in 337 architecture runs.
Wall time was 147.953 s: preparation 1.167 s, cached builds 116.623 s,
and execution and reporting 29.705 s. Concurrent paths took 1.757 s on
x86 and 1.876 s on x64, the slowest case in this run. The twelve command
preparation executions took 0.023-0.161 s each.
Evidence: `build/t492-s8/audited-unit-p90/checkpoint.json`.

### P89 Register Compat search tests and retire their manual builders

D0478-D0497 bring the fixed DIR audit to 497 of 1,389 entries, leaving
892. D0491 and D0492 are standalone build recipes for Compat search
assertions. Move the corresponding sources D0540 and D0539 to Compat,
remove both recipes and register the units on x86 and x64. Their source
moves are recorded without advancing the sequential cursor past D0497.

Both cases use a fresh build-owned directory and a synthetic native file
outside the mapped root. The core case checks explicit resolution and the
binding case checks the bound and unbound Win32 API surface. One static
fixture library compiles the three common sources for the search and
command-path units. Guest/host integration and native reference entry
points retain their own responsibilities.

The final checkpoint passed 218 distinct cases in 323 architecture runs.
Wall time was 82.065 s: preparation 0.342 s, cached builds 56.379 s, and
execution and reporting 24.932 s. The four new executions ranged from
0.191 s to 0.295 s. The slowest case was x86 KVM frame damage and mouse
at 1.538 s. Evidence: `build/t492-s8/audited-unit-p89-delivery/checkpoint.json`.

### P88 Share the VM identity build entry

D0456-D0477 bring the fixed DIR audit to 477 of 1,389 entries, leaving
912. The guest controller and launchers are integration cases. The trace
wrappers are opt-in instrumentation and contribute no runnable unit case.

Win95 now calls the same owned VM identity assembly helper as Win3.1,
removing one extra Node process per probe build. Existing assembly options,
output bytes, per-image logs, timeout and native exit receipt are retained.
Failure messages point to the per-image stderr file.

Compare actual builder output for DOS identity, reuse, a reuse/shutdown
controller and an initialization-failure controller. All four byte
comparisons passed and a pre-existing output was refused with status 2
without replacing its bytes. The runner passed Node syntax checking.
Evidence: `build/t492-s8/p88-identity-gLfIDG`. This verifies the build
setup change. Neither guest boot nor the unit checkpoint ran again in
this batch. The last unit checkpoint remains 216 cases and 319 runs.

### P87 Separate Compat VM wake assertions from NTVDM composition

D0441-D0455 bring the fixed DIR audit to 455 of 1,389 entries, leaving
934. The guest editor controller already shares the core routines and the
three worker diagnostic inputs retain distinct live guest uses.

The host-wake trace exposed lower-layer assertions in D0870. Move sequential
registration, queue order, stale generation rejection and reset to
`test/compat/mvdm_vm_wake_test.c` and register it in the CTest unit build.
The new unit uses the actual Compat wake implementation and a controlled
notification provider. A rejected post must leave the queue empty.
D0870 still checks bridge close and synchronized publisher retirement and
reuse. P46 and P45 now point to P47 for the delivered thread and drawing
fixture corrections. No production source, published runtime or guest
change is part of P87.

The audited checkpoint passed 216 distinct cases in 319 architecture runs.
Wall time was 132.155 s, with 1.061 s preparation, 105.984 s in cached
builds and 24.698 s in execution and reporting. The Compat wake case took
0.121 s on x86 and 0.087 s on x64. The slowest case was x86 KVM frame
damage and mouse at 1.475 s. See
`build/t492-s8/audited-unit-p87/checkpoint.json`.

### P86 Consolidate lib-nxvm frame test inputs and allocation coverage

D0416-D0440 bring the fixed DIR audit to 440 of 1,389 entries, leaving
949. Keep the actual guest, desktop, driver and scheduling witnesses.
The two real lib-nxvm window cases now share the byte-identical frame
helper already used by the library tests.

Retire the NTCON payload fixture and its standalone build targets. Its
assertions concern lib-nxvm frame allocation and exchange, already checked
with held readers in the owner suite. Add the one independent transition
to that suite: after preparing graphics in the writer, fail the replacement
text allocation, reject commit and then retry successfully. No production
library source changed.

The audited unit checkpoint passed 215 distinct cases in 317 architecture
runs. Wall time was 129.240 s, including 1.025 s preparation, 99.886 s
cached builds and 27.575 s execution and evidence. The consolidated frame
case passed on x86 and x64. The two real x64 window cases also passed in an
isolated desktop. See `build/t492-s8/audited-unit-p86/checkpoint.json` and
`build/t492-s8/p86-window-integration/result.json`.

### P85 Separate StartGlass forwarding from the private desktop case

D0395-D0415 bring the fixed DIR audit to 415 of 1,389 entries, leaving
974. The actual guest, graphics output, session and broker cases retain their
integration scope. The WOW performance runners are kept as measurements and
stay outside the unit count.

The Compat `wow-start-glass-forwarding` fixture uses the same production
body with controlled USER module and export lookup. It checks three
timeout values, error propagation and both missing-provider failures. The
original x86 `wow-start-glass` target now only runs the real private desktop
case. It passed native invocation, restoration and desktop cleanup. See
`build/t492-s8/p85-start-glass-desktop/observer.txt`.

The audited unit checkpoint passed 215 distinct cases in 317 architecture
runs. Wall time was 115.201 s, with 0.525 s preparation, 84.125 s cached
builds and 30.073 s execution and evidence. The two StartGlass unit runs
took 0.296 s combined. See `build/t492-s8/audited-unit-p85-final/checkpoint.json`.

### P84 Register the Compat mouse bridge and move the offline paging comparator

D0381-D0394 bring the fixed DIR audit to 394 of 1,389 entries, leaving
995. Retain real mouse, desktop, loader, graphics, WOW and Clipboard checks
with their existing runtime requirements. The Win95 paging comparator runs
offline and moves to `test/integration/observation`. Its relocated entrypoint passed a
synthetic positive receipt and rejected a wrong commit result. No new guest
paging run was performed. See `build/t492-s8/p84-paging-control`.

Move the relative mouse bridge fixture to Compat and run it through CTest on
x86 and x64. Remove the old x86-only standalone link target. The case keeps
the production bridge, queue and context, with controlled IRQ delivery.

The audited unit checkpoint passed 214 distinct cases in 315 architecture
runs. Wall time was 155.354 s, with 0.941 s preparation, 126.682 s cached
builds and 27.218 s execution and evidence. The two Compat mouse bridge runs
took 0.349 s combined. See `build/t492-s8/audited-unit-p84/checkpoint.json`.

### P83 Separate text-video binding and provider units

D0365-D0380 bring the fixed DIR audit to 380 of 1,389 entries, leaving
1,009. The observed text/graphics transport, guest BIOS, Win16 windows,
printing, services and Windows profile checks retain their runtime paths.

The original text-video provider fixture moves to `mvdm-host`. It checks
the provider table directly under the x86 original-layout build, with a
synthetic EGA plane. This preserves font, cursor, palette, routing and
pause/flush assertions. The derived Compat case checks provider admission,
repeated binding, rejection of replacement, and call arguments, results and
order. It runs on both CTest architectures with a controlled provider.
No production source or guest binary changes are required.

The audited unit checkpoint passed 213 distinct cases in 313 architecture
runs. Wall time was 168.063 s, including 1.175 s preparation, 134.369 s
cached builds and 32.022 s execution and evidence. CTest's two build graphs
regenerated after the registration changed. The three new executions took
0.893 s combined. See `build/t492-s8/audited-unit-p83/checkpoint.json`.

### P82 Register NTVWM command ownership and input geometry units

D0351-D0364 bring the fixed DIR audit to 364 of 1,389 entries, leaving
1,025. Keep the real guest, runtime-package, broker and provider checks.
The production next-command object is now tested against controlled RPC
replies in the NTVWM component unit profile on x86 and x64. Its tests
exercise transferred handles, failure cleanup and the completed request ID.

The input geometry fixture checks which records need a viewport query,
and validates read and partial-write failures against controlled providers.
Run it as an NTVWM unit on both architectures. The legacy window observation
runner and its build group omit this bounded fixture.

The audited unit checkpoint passed 211 distinct cases in 310 architecture
runs. Wall time was 128.288 s, with 0.459 s preparation, 103.130 s cached
builds and 24.188 s execution and evidence. The four NTVWM runs took 0.528 s
combined. See `build/t492-s8/audited-unit-p82/checkpoint.json`.

### P81 Split NTMON logic from real Console observation

D0337-D0350 bring the fixed DIR audit to 350 of 1,389 entries, leaving
1,039. Native routing, process observation, window lifecycle and VT fidelity
retain their integration witnesses. The three Windows-only Console references
move to `test/integration/observation`. Prepend, Inheritance and WowHidden passed from
the new entrypoint. See `build/t492-s8/p81-native-reference/result.json`.

The monitor layout source now lives with `ntmon-exe`. The `--logic` mode
checks formatting, task selection and mocked management without attaching a
Console. The default mode verifies the actual Console layout and input-mode
restoration. Both paths passed on x86 and x64. See
`build/t492-s8/p81-monitor-console-x86` and `build/t492-s8/p81-monitor-console-x64`.

The audited unit checkpoint passed 209 distinct cases in 306 architecture
runs. Wall time was 85.071 s, with 0.408 s preparation, 60.039 s cached
builds and 24.199 s execution and evidence. The two NTMON logic runs took
0.186 s combined. See `build/t492-s8/audited-unit-p81/checkpoint.json`.

### P80 Run bounded Console dispatch checks as NTCON units

D0325-D0336 bring the fixed DIR audit to 336 of 1,389 entries, leaving
1,053. The private-desktop transport runner no longer launches the two
bounded pointer/layout and video dispatch fixtures. The new NTCON dispatch
profile builds and runs both against the existing x86 and x64 production
build graphs. The earlier synthetic mouse case now runs only in its unit
profile within these two runners. Actual Console and Window routes stay in
integration.

The first unit checkpoint exposed an uninitialized reply payload pointer
in the test fixture. Give the fixture reply its own caller-owned storage
before invoking the production dispatcher. All three surviving Console
close contracts passed through the narrower transport runner. See
`build/t492-s8/p80-console-close/results.json`.

The corrected checkpoint passed 208 distinct cases in 304 architecture
runs. Wall time was 103.242 s, with 0.357 s preparation, 79.268 s cached
builds and 23.214 s execution and evidence. The four NTCON dispatch runs
took 0.452 s combined. See `build/t492-s8/audited-unit-p80-final/checkpoint.json`.

### P79 Register the Worker Base publication unit

D0315-D0324 bring the fixed DIR audit to 324 of 1,389 entries, leaving
1,065. Retain the end-to-end task trace, DLC, DOS4GW, COMMAND, media, frame,
state, recovery and observation checks. The DOS identity capture runner moves
to `test/integration/observation` as an instrumented diagnostic. Its imports and argument
validation were checked. This batch did not rerun the guest experiment.

The existing Worker Base publisher fixture now runs against the production
worker archive on x86 and x64. The x86 link drops unused libraries. The case
holds a controlled consumer and checks queue order, overflow reporting and
cancellation/join without a broker. The DEM directory reset remains a host
integration case because it uses actual filesystem and native monitor APIs.

The audited unit checkpoint passed 206 distinct cases in 300 architecture
runs. Wall time was 71.688 s, including preparation 0.341 s, cached builds
49.506 s, and execution and evidence 21.430 s. Worker Base publication took
0.162 s on x86 and 0.123 s on x64. See
`build/t492-s8/audited-unit-p79/checkpoint.json` for all component timings.

### P78 Register NTCON units and consolidate Console close checks

D0308-D0314 bring the fixed DIR audit to 314 of 1,389 entries, leaving
1,075. Register the NTCON session argument parser and mouse converter as
component units using the existing x86 worker and x64 frontend objects.
Neither case needs a running guest, input capture or a private desktop.
The mixed component runner retains the composition and pinning checks.

Remove the separately staged close runner. The maintained frontend
transport runner selects the same three invocations with `--only
console-client-test`. Normal closure (`49` hex), pipe failure (`0`) and
hung closure (`c000013a` hex) passed. See `build/t492-s8/p78-console-close`.

The audited unit checkpoint passed 205 distinct cases in 298 architecture
runs. Wall time was 90.076 s, including preparation 0.646 s, cached builds
65.844 s, and execution and evidence 23.148 s. The four new NTCON runs
used 0.151 s in aggregate. The slowest individual case was the x86 KVM
frame-damage mouse case at 1.538 s. See
`build/t492-s8/audited-unit-p78/checkpoint.json` for component totals and
the existing out-of-selection catalog. The complete unit inventory and
default delivery gate are still in progress.

### P77 Remove repeated application search launches

D0302-D0307 bring the fixed DIR audit to 307 of 1,389 entries, leaving
1,082. Remove six end-to-end application search launches that repeat the
lib-win32 resolver assertions for explicit suffix, drive-relative lookup,
directory precedence, empty PATH and quoted entries. Keep the real Run16
image checks and both DOS COMMAND handoff checks. All 13 remaining scenarios
passed in a private run package. The matching x86 and x64 unit cases also
passed. See `build/t492-s8/p77-application-search/results.json` and
`build/t492-s8/p77-lib-win32-search/timings.json`. Unit registration is unchanged.

### P76 Retire unused observation payloads

D0284-D0301 bring the fixed DIR audit to 301 of 1,389 entries, with 1,088
remaining. Retain the actual RPC, Console, launcher and guest checks as
integration. The frame validator, media staging helpers and guest assembly
inputs stay with those callers. They do not add runnable unit cases.

Remove the historical WIN.COM counter wrapper from the active test tree.
The authored Git blob and earlier acceptance receipts preserve the experiment.
Remove the obsolete native observation executable, whose remaining runner
only asserted its own missing-argument exit. The narrowed native payload
check passed 24 process steps across x86 and x64. See
`build/t492-s8/p76-native-payloads/result.json`.
The cached `guest-api` target also passed. The runnable unit selection is
unchanged and its latest timed checkpoint remains P75.

### P75 Register command, WOW and Frontend Base units

D0271-D0283 bring the fixed DIR audit to 283 of 1,389 entries, with 1,106
remaining. Register the existing Compat clock, window graph and BASE
dispatch x86 fixtures. The mapped application test now runs under CTest
against synthetic mapped-drive and unsupported-BOM configurations on
both architectures. The separate launch-directory fixture keeps its
original entrypoint.

Frontend Base channel, service and video assertions use the existing x86
worker and x64 frontend builds. The default component-runner invocation
uses the same unit registration. Caller-supplied fixture roots and explicit
case selections remain available for isolated checks.
The default compatibility entrypoint passed with the shared Frontend Base
runner. See `build/t492-s8/p75-frontend-entry`.

The audited unit checkpoint passed 203 distinct cases in 294 architecture
runs. Wall time was 170.236 s, including preparation 11.233 s, cached builds
118.488 s, and execution and evidence 40.044 s. The slowest single case was
the x86 KVM frame-damage mouse unit at 1.471 s. The run used the main worktree
with concurrent NTCON changes outside P75. See
`build/t492-s8/audited-unit-p75/checkpoint.json`.

### P74 Register bounded WOW registry and trace tests

D0258-D0270 bring the fixed DIR audit to 270 of 1,389 entries, with 1,119
remaining. Keep GDI alias scaling, input plan scaling and native export
resolution as explicit probes. Existing cursor, alias, hook, membership,
wait-publication and owned-read unit coverage stays with its owning provider.

Registry lease and shutdown share only shadow-provider stubs. The bounded
lease mode checks close and shutdown while a token is pinned, unrelated
token progress, exception release and 4,096 identities. It omits repeated
performance sampling, which remains available through the existing benchmark
mode. Register the private registry provider test on both architectures and
the registration trace LastError test on x86. All five focused architecture
runs passed. See `build/t492-s8/p74-targeted/timings.json`.
The audited unit checkpoint passed 195 distinct cases and 281 architecture
runs. The wall time was 86.250 s, including preparation 0.465 s, cached
builds 58.159 s, and execution and evidence 27.104 s. The slowest case was the
x86 KVM frame-damage mouse unit at 1.579 s. This checkpoint used the main
worktree with concurrent NTCON changes outside P74. See
`build/t492-s8/audited-unit-p74/checkpoint.json`.

### P73 Separate Compat media units from package checks

D0247-D0257 bring the fixed DIR audit to 257 of 1,389 entries, with 1,132
remaining. Windows package layout and media/shadow assertions stay with the
staged package check. Firmware rejection and WOW environment projection now
run independently on both architectures. The WOW fixture gets the expected
root from its runner and sets its own host environment.

The software video publisher is also selected on both architectures. The
package root and V7 pointer fixtures run in the existing x86 worker group.
All 12 focused executions passed, including eight newly registered
architecture runs. See `build/t492-s8/p73-targeted/timings.json`.
The reduced package check passed all six architecture runs, covering stage
layout, media lookup and shadow cleanup, and refusal of a flat media copy.
See `build/t492-s8/p73-package/result.json`.
The audited unit checkpoint passed 192 distinct cases in 277 architecture
runs. Wall time was 72.815 s, including preparation 0.570 s, cached builds
47.718 s, and execution and evidence 24.087 s. The slowest case was the x86
KVM frame-damage mouse unit at 1.646 s. This run used the main worktree with
concurrent NTCON changes outside P73. See
`build/t492-s8/audited-unit-p73/checkpoint.json`.

### P72 Consolidate Compat physical mapping coverage

D0237-D0246 bring the fixed DIR audit to 246 of 1,389 entries, with 1,143
remaining. One Compat executable now checks owner isolation, the 1,000-step
mapping model and 32 EMS cycles. This retires two standalone sources and
removes the old unused worker-shell link path. The allocation-failure test
stays separate because it substitutes the allocator. Its existing unit
invocation moves from thread lifecycle to the mapping profile.

All six targeted architecture runs passed. Each architecture checked
131,000 model queries and 524,288 recommitted bytes. The counted-string and
OEM fixture also passed on both architectures and is now in the audited
unit selection. The existing release gate retains this coverage until the
aggregate unit entry is wired in. The focused receipt took 36.120 s. See
`build/t492-s8/p72-targeted/timings.json`.

The aggregate's CTest and native lanes passed 179 runs. Its final worker
build stopped with a termination status, before the host cases executed.
The independent host retry passed all 90 runs in 62.248 s: preparation
0.057 s, cached builds 51.520 s, and execution and evidence 10.671 s by
subtraction. Across the two receipts this covers 187 distinct cases and
269 architecture runs. Evidence: `build/t492-s8/audited-unit-p72-final`
and `build/t492-s8/p72-host-retry`.

### P71 Register Compat contracts and separate SoundSentry ownership

D0222-D0236 bring the fixed DIR audit to 236 of 1,389 entries, with 1,153
remaining. D0225a is a derived test and leaves the baseline count unchanged.
The Compat SoundSentry test owns BOOL-to-NTSTATUS conversion. The original
caller unit separately owns NTSTATUS-to-BOOL conversion with a controlled
provider. Neither test signals the desktop. Console handle, packed bitmap,
guest environment, keyboard history and I/O contracts now run with the
audited units. The guest environment fixture seeds its own `SYSTEMROOT`.

All 12 affected architecture runs passed, including 68 I/O completion
assertions. See `build/t492-s8/p71-targeted/timings.json`.
The final audited unit checkpoint passed 185 distinct cases and 265
architecture runs. Wall time was 91.759 s, including 0.577 s preparation,
63.978 s cached builds and 26.663 s execution and evidence. The slowest
individual run was the x86 KVM frame-damage mouse unit at 1.677 s. See
`build/t492-s8/audited-unit-p71-final/checkpoint.json`.

### P70 Assign resolver and Common RPC test ownership

D0213-D0221 bring the fixed DIR audit to 221 of 1,389 entries, with 1,168
remaining. Windows executable resolution now exercises the actual lib-win32
provider on x86 and x64. The old launcher ABI run no longer duplicates
those assertions. Put Session test setup in shared test support and retain
the registered Common packet unit.

Register the Common VDM payload check, with linker-map ownership assertions,
and four Common RPC client tests that use controlled peers. The old broker
protocol entry calls the same unit runner. The interface query test connects
to a real Windows RPC server and exercises real deadline and cleanup behavior.
Its standalone runner remains outside the unit selection.
The focused RPC run passed 33 checks, the redirector passed 29 checks with
the moved Session helper, and the original broker protocol entry passed
through the shared unit runner. See `build/t492-s8/p70-rpc-and-redirector`
and `build/t492-s8/p70-broker-protocol`.

The audited unit checkpoint passed 177 distinct cases and 253 architecture
runs. Wall time was 147.320 s, including 1.349 s preparation, 115.147 s cached
builds and 30.240 s execution and evidence. This run used the main worktree,
which also contained pre-existing console graphics changes outside P70.
See `build/t492-s8/audited-unit-p70/checkpoint.json`.

### P69 Finish the build-directory ownership review

D0193-D0212 bring the fixed DIR audit to 212 of 1,389 entries, with 1,177
remaining. The WOW thunk macro assertion now follows `mvdm-host/wow32`.
It still compiles once under each existing production profile and does not
add a separate execution. Both targets compiled. The WOW32 SoftPC profile
audit passed for 91 authored/generated commands and one original table
generation path.

The Win95 prepare-only PIF checks and the Win3.1 and Win95 offline Setup
and launcher suites passed. Keep their assertions on tool behavior outside
the production unit count. The three suites exercised distinct boundaries
from installation media to configuration of synthetic installed copies.
No runnable unit registration changed. The latest timed aggregate remains
P68. The maintained-unit selection still requires complete review before
it can serve as the default delivery gate.

### P68 Host register byte order and tooling boundaries

D0182-D0192 bring the fixed DIR audit to 192 of 1,389 entries with 1,197
remaining. The SoftPC register byte-order fixture now follows its owning
header. Both architectures run the default branch in the audited unit
checkpoint. The product-build control still checks the legacy macro and
the explicitly excluded CPU30 branch, without repeating the default case.
The other entries in this range own tooling contracts, run integration
checks or provide fixture infrastructure. They add no product unit cases.

The snapshot merge controls, 21 CAB CLI commands and seven VxD settings
cases passed on synthetic inputs. The audited unit checkpoint passed 171
named cases in 246 architecture runs. Wall time was 102.728 s, including
0.747 s preparation, 77.174 s cached builds and 24.328 s execution and
evidence. See `build/t492-s8/audited-unit-p68/checkpoint.json` and the
`p68-*` receipts.

### P67 Classifier unit and broker integration ownership

D0172-D0181 bring the fixed DIR audit to 181 of 1,389 entries, with 1,208
remaining. The XP classifier moves to `test/non-mvdm/base/win32/client` and
runs in the audited unit suite with pinned guest inputs and synthetic suffix
samples. Its previous manual mode is merged into that entry. The original
server lifecycle runner, package fixtures and resource transport fixtures
move together under `test/integration/broker`. All consumers share the RPC
completion header from `test/support`.

The cached build passed for the relocated fixtures and updated header
consumers. Original server lifecycle and registry modes, package identity,
copied-package conflict handling, fresh-package broker and DOS isolation,
and nine resource-attachment checks passed.
The audited unit checkpoint passed 170 named cases in 244 architecture runs.
Wall time was 88.094 s, including 0.828 s preparation, 62.546 s cached builds
and 24.108 s execution/evidence. The classifier case took 0.232 s. The 94
cases outside the checkpoint selection remain separately recorded. See
`build/t492-s8/audited-unit-p67/checkpoint.json` and the `p67-*` receipts.

### P66 Keyboard, graphics and worker shutdown units

D0162-D0171 complete the ownership audit of 171 of 1,389 fixed DIR entries,
leaving 1,218. The old `test/app` directory has no remaining tracked files.
Three keyboard units now follow their original BIOS/controller source areas.
The redundant keyboard-only runner was retired after its cases were added
to the audited host fixture runner. The Video7 unit uses Compat declarations
and the worker shutdown unit links only the actual close implementation.

The audited unit checkpoint passed 169 distinct cases in 243 architecture
runs. Wall time was 139.314 s, including 1.118 s preparation, 107.724 s cached
builds and 29.862 s execution and evidence. Nested native Console and
WOW-hidden Console references passed.

The two older Run16 integration witnesses still expose behavior gaps on
the isolated S8 package. The native lifetime fixture now requests explicit
`--wait` so it can exercise forced launcher exit, but the direct target
remained active. The GUI wait fixture passed its first ten checks and
returned 87 for the locked image where the expected shell status is 1.
The assertions remain in place. Evidence is under
`build/t492-s8/p66-launch-native`, `build/t492-s8/p66-launch-run16` and
`build/t492-s8/audited-unit-p66`.

### P65 Console and launcher fixture ownership

D0148-D0161 complete 161 of the 1,389 fixed DIR entries, leaving 1,228.
Console batching and frontend scope are bounded integration checks because
they exercise real implementations across components. Ten files moved into
their integration groups. Four historical standalone probes without a live
consumer were removed with their build rules.

The console batching fixture passed all seven witness groups. Frontend scope
passed under the x86 worker and x64 launcher build graphs. Native prepend,
capability inheritance and hidden-console references passed on the private
desktop. The input driver self-test passed both the visible-prompt and
missing-prompt cases. GUI boundary and three-segment identity routing passed
on a fresh stage from the existing S8 isolated build package. The audited
host-unit checkpoint selection is unchanged. Evidence is in
`build/t492-s8/p65-*`.

### P64 Addon machine fixture ownership and WINPATH integration

D0138-D0147 complete 147 of the 1,389 fixed DIR entries, leaving 1,242.
Each driver instruction fixture now sits under its production driver.
The shared machine executable, declarations and SDK instructions sit in
test support. The addon-wide runner still verifies the same pinned SDK
and admitted input identity. WINPATH's cross-tool and package runner is
under integration.

IOS, RMM, COMPAT, PDB and KRNLEXEC passed. KRNLEXEC used six kernel images
and three ordinary NE applications from installed copies. The five runners
spent 43.480 s in cached builds and 1.898 s executing cases in aggregate.
These cases use explicit fixture inputs, so the audited host-unit checkpoint
selection is unchanged. WINPATH passed its six selectors including package
application and exact undo for 30, 31, 32 and 95. Machine receipts are under
`build/t492-s8/p64-*/receipt.json`.

### P63 Addon tool ownership and driver staging

D0129-D0137 complete 137 of the 1,389 fixed DIR entries, leaving 1,252.
The publication integration and its lock helper have one directory.
Standalone CLI cases now follow their production tools, and both Shell
Link callers use the same sparse-file helper in test support. The INI
editor's 68 assertions run independently of the DRVCFG staging checks.
FATADD retains its matching component path, while the LFNCMP95 contract
now follows its production driver path.

The owned publication rollback, GRP/LNK/PIF, all six REG selections,
WINPATH Win95 relocation, INI CLI, DRVCFG, FATADD and LFNCMP95 targeted
checks passed. The first LNK oversized-file read timed out; the same
sparse-file assertions passed on rerun with the cached target checked
against current sources. The audited host-unit checkpoint selection
did not change in this batch. Evidence directories are under
`build/t492-s8/p63-*`.

### P62 WOW test inputs and missing lease ABI execution

D0116-D0128 complete 128 of the 1,389 fixed DIR entries, leaving 1,261.
The former WOW adapter test directory no longer supplies any tracked test
or live build path. Lifecycle imports and control headers now sit with their
consuming integrations. The unused dialog-template declaration stand-in
was removed, and both companion runners record inputs from the new paths.

The previously build-only x86 worker lease ABI executable is now selected
and run as a WOW32 unit. Both the stdcall/cdecl stack witness and the
task-parent lease witness passed. The existing cross-architecture Compat
lease unit remains responsible for the protected resource behavior.

The audited checkpoint passed 164 distinct cases across 238 architecture
runs. Wall time was 113.424 s, with 0.823 s preparation, 90.421 s cached
builds and 21.658 s execution and evidence. The ABI check itself took 0.178 s.
All 40 native control diagnostic cases, task lifecycle and class procedure
passed. Evidence is in `build/t492-s8/p62-*` and
`build/t492-s8/audited-unit-p62/checkpoint.json`.

### P61 Window access, native class lifetime and obsolete probes

D0107-D0115 complete 115 of the 1,389 fixed DIR entries, leaving 1,274.
The Compat client-message fixture is part of the bounded unit set. The
control diagnostic no longer builds or runs that case. Window-access
provider declarations share test support, and the original thunk fixture
uses a separate object to keep its original precompiled declarations from
colliding with the client layout declarations.

Two unused executables were removed. The active USER declarations gate
still passes positive layout checks and rejects the overflow projection.
The historical destroy notification probe carried no regression
expectation and its companion DLL and build target were also removed.

The class capture fixture now uses distinct WOW instance tokens to exercise
native removal rejection. Its prior executable instance allowed native
removal before the retained-class assertions. Class lifetime, thunk scope,
window procedure, task lifecycle, native dispatch and init notification
passed. All 40 cases of the resulting native control diagnostic passed.
The audited checkpoint passed 163 distinct cases in 237 architecture runs.
Wall time was 107.871 s, with 0.551 s preparation, 85.767 s cached builds and
21.070 s execution and evidence. Evidence is in `build/t492-s8/p61-*` and
`build/t492-s8/audited-unit-p61/checkpoint.json`.

### P60 Native profile and USER capture coverage

D0102-D0106 complete 106 of the 1,389 fixed DIR entries, leaving 1,283.
The native registry scenarios share the production profile implementation and
exercise one policy rejection check. The native text and procedure fixtures
remain with their integration callers. The original USER capture unit now
runs once through its own audited boundary, outside the control diagnostic.

The final native control diagnostic passed all 41 cases. The WOW class
procedure case passed its native and guest-typed assertions. The audited
checkpoint passed 162 distinct cases in 236 architecture runs. Wall time
was 76.096 s, with 0.483 s preparation, 53.583 s cached builds and 21.568 s
execution and evidence. The capture case took 0.152 s. The checkpoint
JSON records component timings and 94 entries outside its selection.
Evidence is under `build/t492-s8/p60-*` and
`build/t492-s8/audited-unit-p60/checkpoint.json`.

### P59 Shell and task lifecycle fixture ownership

D0095-D0101 complete 101 of the 1,389 fixed DIR entries, leaving 1,288.
The Compat Shell adapter fixture, five WOW class/lifecycle sources and shared
headers, and native style probe moved to their owning test directories. Build
inputs, evidence inputs and including tests were updated. The batch changes
fixture paths only and adds no independent unit case.

All four Shell callback variants, the opt-in style probe, standard-class,
start-notification, task-order, process-retirement, init-notification and
task-lifecycle passed. Evidence is under `build/t492-s8/p59-*`.

### P58 Native lifecycle, menus and original read/data units

D0083-D0094 complete the first 94 fixed DIR entries. One unused modal
support object and its excluded build definition were removed. The retained
modal and ending fixtures passed. The read-probe logic now has a standalone
non-mvdm unit and the original capture case still passes independently.
Original DDE data ownership also enters the unit selection. The compile-only
WOW ABI check stays separate and passed under the actual x86 profile.

The creation/unwind, native dispatch, hook cleanup, menu-resource and
retirement cases passed. The extension cohort passed, including the moved
native extension case. Evidence is under `build/t492-s8/p58-*`.
The audited checkpoint passed 161 distinct cases in 235 architecture runs.
Wall time was 70.099 s, with 0.493 s preparation, 50.827 s builds and
18.335 s execution and evidence. See `build/t492-s8/audited-unit-p58/checkpoint.json`.

### P57 Font and task callback fixture ownership

D0075-D0082 complete the first 82 fixed DIR entries. Both shared font
sources move to Compat; their controlled and native build variants remain
distinguishable in the existing runner. Creation, idle, initialization
and rollback fixtures remain compositions. The mnemonic drawing fixture
is grouped with the native controls tests.

The five font cases and five affected composition cases (mnemonic drawing,
hook callback, idle forwarding, initialization rollback and notification)
passed on x86. The private queue exercises idle forwarding without
requiring foreground desktop notifications. Logs are under
`build/t492-s8/p57-*`. The audited unit selection is unchanged from P56.

### P56 Edit control dispatch and component units

D0067-D0074 complete the first 74 fixed DIR entries. Dispatch, edit scope,
original drawing, lookaside composition and the native popup view remain
integration cases and passed as five x86 runs. The independent conversion
transport and drawing resource checks belong to Compat. The edit memory
callback check belongs to original non-mvdm USER. All three are registered
in the audited unit entry. See `build/t492-s8/p56-edit.log` and
`build/t492-s8/p56-dispatch` for the composition receipts.
The audited checkpoint passed 159 distinct cases in 233 architecture
runs. Wall time was 69.527 s, with 0.425 s preparation, 50.831 s builds
and 17.815 s execution and evidence. See
`build/t492-s8/audited-unit-p56/checkpoint.json`.

### P55 Dialog navigation, lifecycle and template parsing

D0058-D0066 complete the first 66 fixed DIR entries. The native keyboard,
modal lifetime, mnemonic, creation, owner and navigation checks stay with
their composition inputs. The original dialog resource template parser is
now an audited non-mvdm x86 unit, using a controlled manager to observe
the standard and extended template sizes and forwarded flags.

Seven affected x86 compositions passed. The controls receipt records
keyboard, modal lifetime, mnemonic, native owner and navigation. The
worker receipts confirm native creation and restored context and ownership
after the forced cleanup failures. See `build/t492-s8/p55-dialog.log`,
`build/t492-s8/p55-creation` and `build/t492-s8/p55-lifecycle`.
The audited checkpoint passed 156 distinct cases in 230 architecture
runs. Wall time was 70.174 s, with 0.476 s preparation, 51.490 s builds
and 17.743 s execution and evidence. See
`build/t492-s8/audited-unit-p55/checkpoint.json`.

### P54 Dialog creation, state and retirement

D0050-D0057 complete the first 57 fixed DIR entries. Controlled Compat
creation and keyboard-entry checks join the audited units. Native or
original cross-component creator lifetime, dialog ending, finalization,
get/set and initialization remain under integration. Their five x86 runs
passed, including 22 end scenarios and 14 initialization scenarios. The
associated fault declarations now sit next to initialization. See
`build/t492-s8/p54-dialog.log`.

The audited checkpoint passed 155 distinct cases and 229 architecture
runs. Wall time was 70.277 s, with 0.501 s preparation, 51.356 s builds
and 17.959 s execution and evidence. See
`build/t492-s8/audited-unit-p54/checkpoint.json`.

### P53 Default-window and dialog ownership

D0044-D0049 complete the first 49 fixed DIR entries. The real native hit
test and system-state capture remain integration cases. Both passed with
zero failures (see `build/t492-s8/p53-default.log`). The default-window
procedure test with controlled inputs belongs to original non-mvdm USER.
Default-window binding, dialog call scope and dialog context belong to Compat.
These four existing targets now run through the audited unit entry on x86,
using one shared controls build.
The checkpoint passed 153 distinct cases in 227 architecture runs. Wall
time was 71.573 s, with 0.396 s preparation, 53.667 s builds and 17.037 s
execution and evidence. See `build/t492-s8/audited-unit-p53/checkpoint.json`.

### P52 Creation lifecycle and default message units

D0038-D0043 complete the first 43 fixed DIR entries. The creation menu
case and the native destruction/unwind injection stay with their integration
fixtures, using a shared test-only owner. The menu run passed six load and
six sizing callbacks. The unwind run passed exact borrow release, restored
state, zero outstanding hooks and retry. See `build/t492-s8/p52-menu`
and `build/t492-s8/p52-unwind`.

Two existing x86 checks enter the audited unit selection without a guest
or window: original default message table construction and fault rollback
(non-mvdm), and the consumer's bounded output bitmap (WOW32). The separate
checks retain distinct obligations: table contents and publication, versus
zeroing the output and preserving bytes outside the admitted span.
The checkpoint passed 149 distinct cases in 223 runs. Wall time was 73.776 s,
with 0.375 s preparation, 55.602 s builds and 17.350 s execution and evidence.
The two x86 cases took 0.156 s and 0.188 s. See
`build/t492-s8/audited-unit-p52/checkpoint.json`.

### P51 Bounded original strings and the native reference

D0036 and D0037 complete the first 37 fixed DIR entries. D0036 keeps native
window procedure and text behavior in integration. D0036a links the
original RTL string providers and exercises bounded copies and counted
conversion without a window. Both passed. The controls cache now supplies
the independent x86 case to the audited unit checkpoint.

The checkpoint passed 147 distinct cases across 221 runs. Wall time was
66.690 s, including 0.306 s preparation, 48.411 s builds and 17.551 s
execution and evidence. The x86 string case took 0.142 s. See
`build/t492-s8/audited-unit-p51/checkpoint.json` and `p51-string.log`.
D0037 built and reproduced the four known encoding differences (exit 1)
in `p51-reference.log`. They match the earlier rejected dialog decoder
experiment in the T447 source audit.

### P50 Lifecycle and drawing composition

D0031-D0035 are complete, bringing the ordered total to 35 of 1,389.
The lifecycle link seams, common-dialog callback, brush and DrawState
fixtures have explicit integration homes. Their shared original control
provider declaration moved to test/support. The draw-state failure header
now sits with the original composition; D0012a still owns pure setup failure
assertions. No unit selection changed.

Four x86 checks passed: common-dialog callback, class-procedure lifecycle,
control brush and draw state. Evidence is in `build/t492-s8/p50-dialog`,
`build/t492-s8/p50-lifecycle` and `build/t492-s8/p50-control.log`.

### P49 Button resources and WOW class providers

D0024-D0030 are complete. This reaches 30 of 1,389 fixed DIR entries.
The original button resource renderer and Compat atlas remain one native
composition case. The Windows class reference is an observation case.
Registration, class procedure and logical/native query compose original
providers with real host USER and live WOW bindings under integration.
Their shared test-only provider declaration is used from test/support.
D0030 records the earlier P46 clipboard source move without adding a case.

Five affected x86 runs passed: button resources, native class reference,
class client, class procedure and class query. See `p49-control.log` and
the three `p49-class-*` run directories under `build/t492-s8`. The
class procedure run covers the page-domain consumer of the moved header.
The audited unit selection remains the 146 cases verified in P47.

### P48 Button DC and lifetime composition

D0020-D0023 are complete, giving 23 reviewed and completed inputs out of
1,389. The original button DC and native lifetime cases and their fail-fast
seams now live together under integration. The test-only resource provider
declaration is shared from test/support. The combined runner fingerprints
both destinations. All four affected x86 executions passed: button DC,
button lifetime, button resources and original draw state. The DC test
acquired and released three DCs. See `build/t492-s8/p48-button.log`.
No unit case or unit selection changed. The last unit receipt remains P47.

### P47 Separate thread and drawing assertions

D0006 now keeps session ownership and DLL, suspended-join and original
exit behavior in the composition test. D0006a verifies generic initialization
and argument precedence in Compat using the actual thread wrapper. The
thread-lifecycle profile passed ten executions across x86 and x64.

D0012a moves both DC allocation failures into a Compat test and adds initial
bitmap allocation failure. The standalone test checks the error, TLS state
and GDI lifetime without loading the original drawing body. The original
composition still checks scratch bitmap selection and replacement through
DrawState and reported zero failures. The first run of the new 32-bit test
hit EACCES at process start with a name ending in setup. The target is now
named wow-control-draw-resources.

The final audited checkpoint passes 146 independent cases in 220 runs. The
two new tests each passed x86 and x64. Wall time was 95.585 s, with 0.480 s
preparation, 74.988 s cached builds and 19.602 s execution and evidence.
See `build/t492-s8/audited-unit-p47-final/checkpoint.json`. All 19 ordered
baseline entries reviewed through D0019 have completed dispositions.

### P46 Resolve earlier DIR dispositions

D0014, D0015 and D0017 are complete. The associated clipboard source D0030
moved with its runner; the sequential cursor remains D0019. P47 delivered
the D0006 and D0012 changes recorded above. The callback resource lease checks use a Compat
context and retain the checked address-space provider. The original clipboard
caller still exercises 56 assertions and six clears and now uses the shared
runner. Both pass on x86 and x64. The bitmap unit owns pure provider and
nesting assertions; the actual conversion and cleanup checks pass separately.

The audited checkpoint passes 144 named cases and 216 runs. Preparation took
0.497 s, builds 58.358 s, execution and evidence 19.707 s, and wall time
79.094 s. See `build/t492-s8/audited-unit-p46/checkpoint.json`,
`build/t492-s8/p46-focused` and `build/t492-s8/p46-bitmap`.

### P45 WOW bitmap ownership in DIR order

The counts below are the P45 snapshot. P46 and P47 closed the four remaining
dispositions at that checkpoint: D0006, D0012, D0014 and D0015. P46 also
finalized the D0017 bitmap integration split.

D0011-D0019 add nine reviewed inputs, with six dispositions complete and
three follow-ups. The running totals are 19 reviewed, 15 complete and four
follow-ups, with 1,370 directory inputs yet to walk. The bitmap conversion
chain and resource inputs move together under integration. The Compat-only
rollback fixture independently checks initialization failure, DC acquisition
failure, exception unwind and retry. Both paths passed the bitmap profile.

The audited checkpoint passes 142 named cases in 212 architecture runs:
94 CTest, 68 native and 50 host-object. Preparation took 0.692 s, builds
56.204 s, execution and evidence 19.537 s, with 76.949 s wall time. The
added x86 Compat case took 0.062 s. The catalogs list 94 cases outside the
selection, including 67 pending review. Receipts are under
`build/t492-s8/p45-bitmap` and `build/t492-s8/audited-unit-p45`.

### P44 Fixed DIR order and DEM ownership

The [fixed directory register](dir-audit.md) preserves all 1,389 input paths
and stable IDs. D0001-D0010 are classified: nine dispositions are complete;
D0006's generic thread-wrapper extraction was delivered in P47. Another 1,379
baseline inputs have not been walked in this new order. These are file counts,
not unit-case counts or a claim that the earlier audit never happened.

DEM command-directory tests now link only inward Compat support instead of
the worker session. Live far-pointer resolution, two invalid reads, owner
isolation and epoch retry pass. Two obsolete fixtures were removed: one
compiled a production-unused WOW implementation, the other exercised
fixture-owned file operations rather than DEM. Native thread integration
and its DLL input moved under integration; the NTDLL control moved under
observation. Their eight architecture runs pass in 40.010 seconds.

The DEM compile-only fixture moved to its source component and initially
failed on an obsolete 36-byte DOSWOWDATA expectation. Current doswow.h and
lmstub.asm agree on eleven DWORD fields (44 bytes). Correcting the test and
adding CDS/extended-error offsets passes compilation. No guest or production
source changed. The build log is `build/t492-s8/p44-dem-declarations.log`.

The audited checkpoint passes 141 distinct named cases in 211 architecture
runs: 94 CTest, 67 native and 50 host-object. Preparation took 0.883 s, builds
56.528 s, execution/evidence 19.663 s and total wall time 77.614 s. Evidence:
`build/t492-s8/audited-unit-p44/checkpoint.json`. Of 95 catalog cases outside
this selection, 67 remain pending review. Other standalone runner families
still require reconciliation; 141 is not the complete repository unit count.
This test-only batch does not rebuild or republish unchanged product images
and does not run Full. S8 remains active.

### P43 Run WOW lifecycle registration at its Compat boundary

The binding fixture now uses Compat's host context and thread hooks directly.
It links only the binding, runtime and host-context production objects. The
plain runtime executable still links independently and owns the callout
release/reacquire assertions, so that sequence is removed from the binding
fixture. New cases check installation rollback when a different binding
already owns the thread, and terminal failure that leaves the registration
available for retry while clearing the temporary terminal marker. The
other-thread guard and explicit retirement and disposal retries still run.

Both executables passed on x86 and x64. The cached checkpoint passed 140
named cases in 210 architecture-specific runs (94 CTest, 67 native, 49 host
object). Wall time was 83.236 s, including 0.559 s in preparation, 64.980 s
in builds and 17.258 s in execution and evidence. Four Compat WOW executions
took 0.555 s altogether. Of the 95 catalog cases outside the selected unit
runs, 68 need review (59 CCPU monitor cases and nine other cases).
See `build/t492-s8/audited-unit-p43/checkpoint.json`.

#### Order for the remaining unit audit

Use the Windows `dir /s /b /a-d /o:n test` order to walk the source
inventory. Reconcile each file with the actual CMake and standalone runner
entries, including system-level prerequisites and non-unit dispositions.
Keep the existing inventory identity across moves. A merge points each
original entry at the surviving test. A split records all replacement
entries under the original identity. Enumerate new sources at their
directories and keep their predecessors linked when the audit created them.
Report named cases, architecture runs and files separately. Cases in
standalone runner families outside the checkpoint count toward repository
coverage once mapped and must be reconciled before enabling the unit gate.
| non-mvdm | 1 | 0 | 0.038 s |

The case durations overlap where CTest runs cases in parallel.
Evidence: `build/t492-s8/audited-unit-p32-warm/checkpoint.json`.
