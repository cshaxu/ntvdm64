# T510 implementation order

The [S1 evidence](../evidence/t510-s1.md) records the original estimates
and later isolated native experiments. This order supersedes both earlier
priority lists. Only [Current](../../states/CURRENT.md) admits work.

| Stage | Scope | Decision and evidence |
|---|---|---|
| S1 | Architecture audit, closed | Fixed the baseline, reviewed T501 and tested native controls in isolation. |
| S2 | [x87 status reads](../../proposals/proposal-compat-non-mvdm-reduction-002.md#s2-x87-status-reads) and [physical WORD read](../evidence/t510-s2.md#approved-physical-word-read) | Limit exceptions to PostCheckOUP, CheckOUPForIntel and one phy_r16 site. Give no reduction credit. Record the actual starting tree for S4 without resetting the S1 denominator. |
| S3 | Build and test efficiency | Audit duplicate compilation and linking across all entry points. Preserve required variants. Measure actual work and unchanged reruns before changing build ownership. |
| S4 | Native EDIT | Test real Win16 Local16 writes, undo, selection, notifications and reentry before replacing the seven C1 files. Keep a single editing owner. |
| S5 | Native Dialog | Reuse native controls. Verify child creation, templates with and without fonts, initial focus, guest procedure order, mnemonics and modal cleanup. |
| S6 | WOW objects, task lifetime and bindings | Recompute private readers after S4 and S5. Retire unused state and interfaces while checking handle reuse, nested callbacks and object lifetime. |
| S7 | USER declarations and SDK | Follow the surviving readers. Check packing, both host widths, assembly and generated consumers before removing private declarations. |
| S8 | RAP and network conversion | Test direct typed output for eight layouts. Retain guest offsets, encoding, partial results and errors. Remove the generic converter once no caller depends on it. |
| S9 | Remaining host services | Review BaseSrv startup, COMMAND, Console, shadow registry, guest paths and VM ownership. Preserve VDM protocol and failure semantics. |
| S10 | Final review | Reconcile the full physical census, net savings, mirror changes, closure and applicable delivery evidence. Explain remaining costs and the gap to the target. |
| S11 | [XP USER16](../evidence/t510-s11.md) | P4 closed on main after removing WND and CLS projections. Large t510s11g passed at 55699 lines. |
| S12 | [Empty B+C1 build](../evidence/t510-s12.md) | Closed on t510s12c Large. Production ownership and one shared research subset verified separately. |
| S13 | First boot | Move completeness checks to delivery, check selected peers at runtime and verify DOS output, receipts, reuse and cleanup. |
| S14 | VM and device services | Recover the required DOS, V86, file, registry, redirector, device and multimedia behavior from native services. |
| S15 | WOW execution | Start the original XP USER16 and run real Win16 programs with native USER/GDI, callbacks, task switching and cleanup. |
| S16 | Contract closure | Resolve remaining tests and application failures including non-happy paths. Prove the absence of legacy dependencies. |
| S17 | Minimum and release | Remove every remaining optional unit, remeasure the working set and deliver only the accepted implementation. |

## Reopened S12 closure

Keep the [original inventory](../evidence/t510-s12.md) as historical
evidence. S13 was suspended during the production refactor.
Consolidate frame preview and commit in the existing receiver, with
surface preparation and repaint in NTCON. Review VM channel dispatch,
guest acknowledgement, cancellation and lifetime. Keep the existing
thread and process boundaries and justify each changed dependency.
Verify real consumers, per-component costs and Large before closure.
P4 measures the historical S12 refactor only. During S12 the owner authorized
parallel research on one shared empty build. The launcher, guest and
WOW groups contribute to the same implementation and ABI. Use separate
object directories per architecture, count the shared source once and
check cross-group consumers together. Keep production delivery on the
working B+C1 until the replacement qualifies. S13 retests the shared subset against the final S12 release.

The owner approved a separate production change during S13. Delivery
continues to require all 13 images. Scope capture uses the caller's own
identity and actual launches and loads check the selected image. Exercise
missing and mixed unused WOW32, rejected selected components and the
unchanged default guest startup files. Record the authorized source overlay
on the pinned S12 tree and account for its cost separately. Do not stage a
partial package for release.

## First-principles reconstruction after S11 P4

The old S12 through S15 incremental sequence is superseded. Start with
empty implementations, not a list of files presumed necessary. Treat the
released P4 source as reference only. Keep its working build and releases
available until the candidate passes. Do not link it as a fallback.

For S12 through S17 the owner set a stretch goal of **at most 5000
physical lines combined**. Rebuild exclusively from the S12 release
e3da99b1fd24a5a84a0e17d44633c996519bf298 (B 32058 and C1 23649).
Recover at least 50707 lines for the goal. Regenerate all objects,
libraries and generated inputs from that snapshot with the joint B+C1
replacement. Earlier probes and overlays cannot count toward acceptance.
Through S16 each other component must stay level or shrink relative to S12. Compare individually, without
offsetting one component's growth against another's savings. Include
generated equivalents and supporting implementation. Keep C2 and guest
closure intact. Do not claim a release reduction for an isolated subset.

1. Use an isolated source and build root. Keep the existing delivery tools,
   CPU variants and public product entries. Begin with the actual C2 and
   outer consumers. Enumerate includes, definitions, calling conventions,
   imports, dynamic entry points, resources and link failures by consumer.
   An empty build is expected to fail. Save and classify each dependency.
   Prefer SDK declarations and native imports. No dummy returns, unresolved
   imports or borrowed private headers to obtain a green link.
2. Charge every new block to a consuming operation. Keep only proven
   missing XP semantics in C1 and necessary conversions in B. One owner
   for each piece of mutable state. Preserve the existing mirror, guest
   and isolation boundaries. No growth by shifting work into outer
   components, generators, build flags, tests or runtime dependencies.
3. Record each working milestone independently. S13 must show real exit
   status and cleanup, including exclusive and shared execution. S14
   includes short and long paths, shadow writes, errors and guest variants.
   S15 includes exact callback generation across destruction and reentry,
   external aliases, control state, resources, DDE and menus. Reuse the
   staged XP binary evidence. Do not assume the NT4 desktop graph.
4. Treat a missing operation as a gap even when an application happens
   to start. Exercise required success and error paths with existing tests.
   Replace representation-only checks with observable contract checks,
   preserving the failures they cover. Verify the normal and delayed
   import sets, emitted link maps, build dependencies and loaded modules.
5. The owner reopened S16 for the production switch. Keep the old sources
   only in an ignored build archive. Require layered Large and dual
   publication before calling the new tree a release. Record the
   [switch evidence](../evidence/t510-s16-production.md).
6. For S17 only, follow the [project-wide consolidation rule](../../proposals/proposal-compat-non-mvdm-reduction-002.md#s17-cross-component-consolidation).
   For S17 report the smallest candidate demonstrated to pass, with
   marginal costs and retained consumers. Count all physical production
   code and charge any new supporting implementation wherever located.
   A passing size is an upper bound on the minimum. A failure after a
   deletion proves only that the tested implementation needed it. Keep
   combined limit of 5000 and disclose any shortfall. Require full
   layered Large, both releases, hashes and repository synchronization.

Retain the [baseline and accounting](../../proposals/proposal-compat-non-mvdm-reduction-002.md).
Charge replacement cost across layers and apply per-service limits. Report
B and C1 physical files, lines and bytes, C1 and C2 mirror points and lines,
guest closure and actual credited savings each round. Follow the current
[layered delivery rules](../../rules/EXECUTION.md).

## S3 approved design

Keep the public entry points and the existing CMake and Ninja graphs.
A graph owns artifact freshness. A suite can request the union of targets
it actually consumes in that graph. Each case owns execution, assertions
and evidence. Never treat a previous run, file existence or a process-wide
ready flag as proof of freshness.

### P1. Attribute time before changing scheduling

Use [the S3 inventory](../evidence/t510-s3.md) as a shortlist. On the
same machine, collect command start and end, graph, requested targets,
VS setup, lock wait, configure, generate, Ninja work and test execution
from the existing runners. Correlate overlapping intervals by process and
parent. Keep wall time and summed work separate. Count cache hits and
misses separately where the compiler launcher provides them. Instrument
only the experiment under build initially.

S2 t510s2b Full/unit-tests/checkpoint.json reports 178.028 s elapsed,
138.769 s aggregate build time and 105.320 s aggregate execution time.
The CPU SPC386 CTest suite spent 32.891 s building and 0.854 s executing.
The addon build counter includes three sequential entries plus two
machine builds. The first entries took 21.274 s together by subtraction.
The compat and ios instruction receipts record 8.206 and 7.891 s.
All five logs end in Ninja no work. Their displayed configure and
generate durations sum to about 5.2 s. The balance needs attribution.
Do not deduct it from the 552 s test wall time.

### P2. One machine fixture preparation per suite

Start in test/addon/verify-units.mjs and test/integration/addon/verify-machine.mjs.
Extract the existing machine build and case execution into callable
functions. Keep the CLI as the standalone owner when invoked directly.
For the addon suite request win95-machine-tests and ios-payload together
through the existing build-win95-machine-tests.cmd target mapping.
Compat still reads the supplied SYS and listing. IOS still reads ios.bin.
Keep the two native test processes, timeouts, distinct output directories,
hashes and assertions. Record the actual shared build once in suite timing
and reference it in both receipts. Check receipt consumers before changing
the accounting. Do not inject a fictitious zero-duration build.

Check a missing IOS payload, changed SDK, changed SYS or listing, failed
build, failed second case and both standalone invocations. Compare the
case list and input hashes with independent executions. Only extend to
other targets if the same graph, options and inputs are established.
Do not combine x86 and x64 environments. Measure the two x86 contract
entry points before sharing their VS setup. Keep the addon source and
tool hash check for backdated inputs in BuildFixtureGraph.cmake.

### P3. Narrow the configure dependency of ccpusas4.c

Inventory every consumer in each of the eight graphs before removing any
configure dependency. The parent graphs have three independent readers
in test/mvdm-host/dos, test/ntvdm-exe/command and
test/mvdm-host/softpc.new/base/ccpu386. The BIOS width header has its
own extraction code. Changing SourceProjection.cmake alone cannot work.
The fixtures use the complete coordination body. The worker requests a
shorter body ending before the copy chunk definition. Keep these distinct.

Use one build rule per graph for the requested slices of this source.
Reuse the existing extraction logic in CMake script mode. Declare the
source, extractor and slice definitions as dependencies. Declare all
generated C, headers, includes and required SHA256 records as outputs
or byproducts. Make the first compilation depend on generation, including
indirect includes. Use a successful generation stamp where needed to
avoid rerunning after unchanged output. Keep writes content-stable and
verify Ninja restat. Keep whole-source provenance separate from compiler
dependencies on the selected text. Preserve line directives, preambles,
anchor failures and the BIOS reader's actual contract. Configuration
still owns graph topology and build options. A source-dependent reader
that decides topology must keep its configuration dependency.

Exercise clean and warm builds, touch only, unrelated body edit, line
movement, selected edit, missing output, invalid anchor and repair.
An edit outside a slice may change its line directive. Rebuild that
consumer if the generated text changed. The product object still follows
the real C source. Require no stale success after a generation failure.

### P4. Reuse objects inside one graph

In tools/build/fixtures/CMakeLists.txt first share the matching coordination
object between guest_memory_lease_test and guest_memory_coordination_test.
Use one OBJECT target per architecture and include its objects in both
custom link commands and their file dependencies. Preserve link order,
maps, CL versus LINK policy and all executables. Build either test alone,
both concurrently and both after editing a dependency. Expect eight
coordination builds to fall to six across the four consumers on two
architectures in the equivalent dirty scenario. Do not assume the C11
and DEM include variants match. Admit further sources only after checking
effective flags, generated inputs, symbols, relocations and behavior.

### P5. Resolve the remaining groups and accept

Review archive membership and consumers before reusing the redirector
archive. Check the independent x86 CPU parent links and the optional OLE
graph against the selected map. Preserve independent CPU coverage,
negative cases and standalone entry points. Do not create a shared
cross-graph object directory or a second cache. Classify groups by
production or test consumer, options, actual selection and measured cost.

For each candidate compare at least three alternating warm pairs with
identical inputs, toolchain and concurrency. Record all samples, medians,
ranges and actual commands eliminated. Use separate identically primed
build trees for dirty comparisons. Repeat noisy cases. Reject changes
that only move time outside the measured interval. Validate the same
layer, target set and test identities. Include standalone, parallel and
failure paths. Finish with the applicable delivery and Full. Report
end-to-end timings separately from local wins. P5 concluded with t510s3i.

### P6. Physical RAM

The owner reopened S3 for the [same-page RAM change](../evidence/t510-s3.md#s3-p6-physical-ram).
Use the existing physical address provider, both CPU profiles and full
integration coverage. Record the C2 cost without reduction credit.
The S4 through S10 sequence and S1 denominator remain unchanged.

### P7. Shared test orchestration

The owner reopened S3 after [P6](../evidence/t510-s3.md#s3-p6-physical-ram).
The immediate deliverable is a plan. Keep the S4 to S10 order. The
scope runs from one named case to delivery, retry and cleanup. Use
the [existing execution rules](../../rules/EXECUTION.md) throughout.
A proposed change to a rule takes effect with its tested implementation.
Preserve P6, the product ABI, the guest media and the S1 denominator.

#### What to align

Read-only SoftPC reference ee9f5c6f. No reference checkout, build product
or runtime may be required by this repository.

| Reference | NTVDM64 application |
| --- | --- |
| tools/qualify.mjs and tools/coverage.mjs | Discover once per selected graph. Select, write the plan, run it and reconcile actual identities. Keep CTest JSON, tests-from-file and JUnit for CTest cases. |
| CMakeLists.txt | Use labels for ownership, working directories for isolation, COST for priority, PROCESSORS for capacity and RESOURCE_LOCK for exclusive resources. Preserve supervisor, timeout, failure and cleanup contracts. |
| S39, 4344b877, test/suite.c.in | Share homogeneous links. Each registered case starts its own process with an exact selector. |
| S40, d299a1a7, tools/Clean-Build.mjs | Batch expensive checked listings where measured. NT already walks directories in Node. Check which metadata calls actually repeat before changing it. |
| S41 qualification budget draft in the comparison working tree | Research only. One scheduling trial was interrupted. Keep release order, journal recovery and resource exclusions. Neither its timings nor its experimental slot reductions are NT acceptance evidence. |

#### One contract from selection through cleanup

Keep tools/delivery.cmd as transaction owner and tools/test.cmd as test
entry. A standalone command selects the same case and calls the same
implementation. Preserve public arguments, exit codes and evidence.
Use CMake for target and test registration, Ninja for freshness, CTest
for eligible case execution, and existing Node owners for package,
supervisor, device and guest lifetimes. Keep CMD wrappers thin. Remove
superseded loops and duplicated lists in the change that switches owners.
Do not introduce another scheduler service, package manager or cache.

1. **Select.** LayerScope.cmake supplies owners. Project the existing
   CTest registrations, native and host profiles, addon cases and integration
   gates to a run-local plan. Each producer owns its fields once. A case
   key includes owner, suite, case, architecture, effective CPU variant
   and input variant. Carry its executable, argument vector, fixture,
   work root, expected outcome and resource claims separately. Bind the
   final plan to the selected source, toolchain, package and input digests.
   Never collapse distinct assertions because they share an EXE or source.
2. **Prepare.** Validate names before setup. Determine unique prerequisites
   per graph, architecture, options and generator inputs. Union targets
   and hold one writer per mutable graph. Request shared immutable
   artifacts once. A standalone case prepares missing prerequisites through
   the same function. Invalidate on changed headers, generated inputs,
   flags, provider map, compiler, layer, package or CPU selection.
3. **Run.** Prefer one CTest queue for cases with equivalent lifetimes.
   Keep standalone CTest trees independently usable. Across separate
   invocations a CTest lock has no effect. Have the existing parent reserve
   shared resources and split the total slot budget before launching
   children. Include nested build jobs in that budget. Start long ready
   tasks first within each eligible set. Never hold a slot while awaiting
   another resource. Preserve the existing support check barrier, mandatory
   prerequisite order, real RPC serialization and CPU replay dependency.
4. **Reconcile.** Compare planned and executed keys with multiplicity,
   actual inputs, architecture, owner, expected exits and assertion markers.
   Reject missing, extra, duplicate, skipped or stale results even on exit
   zero. Retain independent logs per case. Record results in stable plan
   order. On failure join all started work before cleanup. Keep first
   failure and environment classification. Resume only under the sealed
   retry contract and reference every retained success.
5. **Retire.** Only clean verified owned roots after exit. Preserve private
   O:/tmp guest lifetimes and check for residue. A shared input may live
   through its last reader. Never share writable Windows copies or a live
   broker between cases. Keep destination checks, rollback journals and
   hash verification on both sides of testing.

| Entry | Required selection |
| --- | --- |
| Standalone | Exactly the named case or suite and its dependency closure. Retain negative controls. |
| Small | All in-scope units once. Replay the profile-sensitive subset on the other CPU. |
| Medium | Small plus exactly the requested valid integration gates. One union of prerequisites. |
| Large | Small plus all in-scope integration gates. Keep required combined cases, explicit exclusions and the A/B library boundary rule. |
| Retry | Same scope and frozen inputs. Reuse only permitted passed receipts. Never infer success from a cache hit. |

#### Implementation order and acceptance

The following are planned checkpoints. Deliver sequentially under S3.
Drop a candidate when its controls fail or its cost just moves to another
phase. Record the disposition and continue independent work.

**P8. Make the cost and selection observable.** Start with
Delivery.cmake, Test.cmake, verify-audited-unit-checkpoint.mjs and
Invoke-ProductVerification.mjs. Correlate monotonic intervals to a single
run origin. Capture owner, phase, prerequisite, process, requested and
actual work, resource wait, active time and cleanup. Account separately
for cold tools, VS sessions, CMake regeneration, Ninja checks, CL/cache,
link, child startup, staging, hashing, assertions, evidence and Git.
Report wall, aggregate work, critical path and unclassified time. Avoid
a trace per file in the normal path. Start with offline P5/P6 receipts.
Prove the report against overlapping intervals and failed runs.

**P9. Unify planning and result checks.** Reuse the existing layer and CPU
manifests, environment-requirements.json and fixture definitions. Compare
selection-only output for all scopes, both primary CPUs, standalone,
Medium subsets, Large and retries. Compare exact key sets and arguments
with the old entry. Include invalid names, duplicate labels, aliases,
zero selected CPU replays, missing provider and malformed JUnit.
Identify overlapping assertions within and across test kinds. Remove
one only after demonstrating identical inputs, assertions and lifecycle.
Preserve independent direct and real guest coverage.

**P10. Remove preparation overhead.** Audit graph setup and activation,
bootstrap, target requests, profile discovery, generated slices, repeated
manifest reads, command startup and full JSON rewrites. Reuse one VS
environment per exact toolset and architecture in a run. Test compact
progress records with durable completion and one final aggregation.
Reuse reads only inside an immutable phase. Mutable environment checks,
publication and cleanup must detect changes. Verify a cold standalone
run, unchanged rerun, dirty leaf, changed tool or header, concurrent
readers, rejected build, interruption and recovery.

**P11. Shorten the measured guest path.** First replay the schedule offline.
For each of the eleven gates in the [P7 timing audit](../evidence/t510-s3.md#s3-p7-schedule-audit),
separate true predecessors from script order. Begin with preparation for
patch relocation and the independent WOW inputs. Test earlier dispatch
only after proving isolation. A private desktop requirement is a capability,
not proof that clipboard, audio or foreground state is isolated. Classify
desktop, keyboard, MIDI, waveform endpoint, broker, package, cache, drive,
port and install root separately. Keep exclusive use until verified.
Experiment with 1, 2, 4 and at most 8 total slots where hardware permits,
stopping when cost rises or correctness changes. Never multiply eight
slots by the number of runners. Check contention, failed preflight,
timeout, cancellation, cleanup and actual guest exits. No shorter
observation windows or relaxed idle assertions.

**P12. Reduce compile, link and process costs.** Start with the worker
test links downstream of ccpusas4.c and the 22 matching archive command
pairs. Compare effective flags, response files, object order, generated
headers, libraries, symbol visibility, entry point and maps. Group only
same-owner, same-ABI, same-profile tests without incompatible stubs or
initializers. Keep per-case process isolation. Verify selectors, missing
and unknown arguments, symbol collisions, standalone targets, both CPU
graphs and cold and dirty link counts. Preserve intentional differences
and independent graph ownership. No shared cross-tree object store.

**P13. Finish the transaction path.** Measure package extraction, guest
copying, destination checks, release hashes, evidence size and cleanup.
Check Clear-BuildOutput.mjs and DeliveryEvidence.mjs for repeated walks.
Reuse validated data within one snapshot only. Test aliases, junctions,
path replacement, changed bytes, rejected ownership, interrupted publication
and recovery. Never remove the final independent checks or change INIs.
Keep the current publication transaction. Consider overlapping independent
work only when resource and rollback behavior are proven.

**P14. Consolidate rules and close.** Update EXECUTION.md, CODING.md and
tools/README.md alongside each accepted change. Finish by checking that
each executable rule has one enforcement point, one documented owner
and a negative test. Remove stale flags, duplicated policy and temporary
measurement code. Audit all public entry paths for bypasses. Run an
all-layer Large on the final package, retain the exact coverage diff,
six review dimensions, longest outstanding costs and before/after stage
table. Leave the next S unadmitted.

Use the P5 measurement protocol for individual candidates. Require zero
unexplained duplicate executions, no avoidable fresh-tree rebuilds on
unchanged inputs and no coverage loss. Report actual command counts and
distributions. Use historical successful controls first. Restrict repeated
timing to the smallest discriminating path. Do not repeat entire passing
deliveries solely for statistics. Record slower or noisy cases. Show the
total observed wall time alongside any local gain. A reduction in summed
work alone does not establish a faster delivery.

### S3 P15 display cadence

Compare the same x86 SPC486 worker with a one- or two-tick video flush.
Use isolated Win95 and Me installations, opposite run orders, a moving
outline and a solid fill control. Keep independent mode, palette, cursor,
blocked and streaming tests. Require an improvement in distinct observed
outline positions per second in both systems and orders. Do not apply
the SoftPC latency or FPS estimates to this project. Recheck the mirror
charge against XP and require C2 Large before closing the exception.

### S3 P16 WinMM startup continuity

Use the old package as a negative control. Separate guest transfer
completion from WinMM header return. Compare worker playback against
the original startup WAV on private Win95, Win98 and Me installations.
Require physical DMA tests, envelope controls, all layers and Full.
Keep the backend, IRQ ownership and guest byte counts unchanged.

### S3 P17 through P22 Sound Blaster convergence

One integrated delivery. P17 compare DMA increment and original state.
P18 unify completion and audit EOI ownership. P19 isolate the WinMM
buffer contract. P20 align service and completion arming. P21 measure
position and wake feasibility before changing reserve. P22 verify
against XP and SoftPC, both CPU profiles and all-layer Large. Prefer
correct behavior, minimal XP differences and then shared code shape,
in that order. Reject speculative runtime branches and extra workers.

## S11 component baseline

Git tree 08e1f317e. Group tracked blobs by first directory under src.
Exclude README names case-insensitively. Count bytes before decoding.
Use bytes.splitlines() for text and zero lines for blobs containing NUL.
This size inventory differs from the mirror population, which includes
README inputs where applicable. Track new directories from zero.
Compare each stage with both its parent and this baseline. Include
outside-source wiring and generated equivalents in the cost review.

| Directory under src | Files | Lines | Bytes |
| --- | ---: | ---: | ---: |
| addon | 84 | 17578 | 496424 |
| common | 61 | 4605 | 211357 |
| compat | 381 | 36271 | 1561888 |
| frontend-base | 4 | 398 | 18265 |
| lib-nxvm | 82 | 5922 | 326522 |
| lib-win32 | 71 | 4448 | 186596 |
| mvdm-guest | 1742 | 780545 | 26946902 |
| mvdm-host | 1038 | 411373 | 10511813 |
| mvdm-templates | 74 | 254829 | 12255530 |
| non-mvdm | 150 | 24211 | 839247 |
| ntcon-exe | 23 | 5029 | 244187 |
| nthook-dll | 7 | 387 | 18486 |
| ntmon-exe | 3 | 666 | 33750 |
| ntsrv-exe | 22 | 9312 | 480446 |
| ntvdm-exe | 38 | 3318 | 132056 |
| ntvdmd-dll | 2 | 46 | 2545 |
| ntvwm-exe | 9 | 2025 | 98624 |
| run16-exe | 11 | 951 | 43922 |
| vdmredir-dll | 2 | 31 | 1054 |
| vjoy-dll | 1 | 9 | 619 |
| worker-base | 7 | 434 | 20661 |
| wow32-dll | 10 | 327 | 13090 |

WOW and USER account for 18365 lines of B and 6856 of C1 by primary
file responsibility, including w32inc and excluding public headers.
Even removing all 25221 would leave 35261. Review non-USER costs in
parallel with the size budget. Do not forecast the entire family as
removable. In S11 start at wow_window_words_binding.c graph projection,
wow_user_object_bindings.c window views and wow_menu_client_bindings.c
menu views. Check whether each needs its own copy and lifetime against
mvdm_softpc_wow_page_domain.c. Test native destruction during callbacks,
pinned reads, handle reuse and partial failure before withdrawing state.
