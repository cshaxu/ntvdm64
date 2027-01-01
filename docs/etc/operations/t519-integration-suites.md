# Integration suite work plan

[S24 closed](../evidence/t519-s24.md#p14-large-acceptance) after the earlier [failed attempt](../../history/m0-t519-closure.md). The following plan
records historical decisions. The owner ended the component census at B.
[Current](../../states/CURRENT.md) controls admission. Each stage reviews
ownership, dependencies, duplication, performance, failure handling and
the complete code quality rules. Use the local test.ini root for temporary output.
Only .ccache and .ninja persist in build. Never write test output to source installations or host profiles.

| Stage | Exit condition |
| --- | --- |
| S1 | Closed. Inventory and verified relocation. |
| S2 | Single small, medium and large plan with shared CLI, receipt and retry semantics. Remove legacy route selection. |
| S3 | Merge standalone unit logic. Map every retained test to one scheduled owner. Delete superseded tests and unreachable helpers. P6 imports the four shared SoftPC trees verbatim and verifies the small suite. |
| S4 | Closed after P59. L0 and L1. Reconcile the unit suite and NTDOS program gates. P15 stays one change. Reopened for P16 and P17. |
| S5 | Closed after P18. L2 WOW and Win16 applications. Reconcile all 19 groups, including mixed launch paths. |
| S6 | Closed after P14. L3 NTDOS with Windows 1.01 and 2.03. Preserve PEHOOK16, input, native handoff and exit. |
| S7 | L4 VDMBOOT and VDMFAT with DOS 3.30, 5.0, 6.22, 7.0, 7.1 and 8.0 and DOS 6.22 with Windows 3.0, 3.1 and Chinese 3.2. |
| S8 | Reconcile host-only and mixed checks from S4 P10. Run the complete Medium selection on one candidate, including L0 and Host once. Verify delivery, timing and cleanup. |
| S9 | Closed by owner with [Win95 and timing defects](../evidence/t519-s9.md#p21-dependency-ready-dispatch). |
| S10 | Closed. [Full L0](../evidence/t519-s10.md) including setup and cleanup within 30 s. Host assertions follow their real execution owners. |
| S11 | Closed. L1 NTDOS applications and mixed host journeys within 30 s including startup and cleanup. |
| S12 | Closed. L2 WOW and Win16 active within 20 s, complete within 25 s. [Large retry](../evidence/t519-s12.md#formal-win95-retry). |
| S13 | Closed P9. L3 Windows 1.01 and 2.03 installations on NTDOS under the shared budget rules. |
| S14 | Closed P7. L4 native DOS and Windows 3.x on VDMBOOT within 120 s. |
| S15 | Closed P4. L5 Windows 95, 98 and Me on VDMBOOT within 240 s. Reconcile S9 failures. |
| S16 | Closed P1. [Dynamic Large](../evidence/t519-s16.md) qualified in 427.932 s including build and publication. |
| S17 | [Closed after P37](../evidence/t519-s17.md#historical-closure) by owner direction. Six DOS journeys, verified install reuse, real Windows 3.x modes and dual editors. |
| S18 | Closed P36. L0 active ≤10 s. [Evidence](../evidence/t519-s18.md). |
| S19 | Closed P5. [L1 workflow cost](../evidence/t519-s19.md). Run all user journeys and validate seven infrastructure contracts by input. Cold and hot ≤10 s active, retaining L0. |
| S20 | Closed [P22](../evidence/t519-s20.md). L0–L2 jointly qualified at 10 s active each. |
| S21 | [P8 L3 audit](../evidence/t519-s21.md). Both installations verified. Carry timing misses into S22. |
| S22 | Closed by owner after [P68](../evidence/t519-s22.md#final-owner-closure), timing debt retained. |
| S23 | Closed with [timing debt](../evidence/t519-s23.md#p6-large-verification). [Historical handoff](#s23-readiness). |
| S24 | [Closed at P14](../evidence/t519-s24.md#p14-large-acceptance). Prior [failed measurements](../../history/m0-t519-closure.md). |
| S25–S29 | Withdrawn before admission. No automatic follow-up survey. Retain concrete defects in the [debt ledger](../../states/TODO.md). |

Count each entire command including common preparation and cleanup. Preserve
the prior tiers at each step. The final measurement uses a single graph with
four shared slots and private desktops. Never sum standalone commands.
Before closing each stage, audit the cost of each remaining launch,
wait and preparation step. Record why further changes would lose a
required observation or fail to reduce work. Return to the earliest
regressed tier before starting the next one.

The owner superseded the S1 proposal to restore NTDOS add-on runs and
retain separate diagnostics. Only Windows 1.01 and 2.03 retain NTDOS and PEHOOK16.
Windows 3.x and 9x use VDMBOOT and VDMFAT. OS-independent unit, host and native WOW contracts retain their
real consumers. A failed migration remains open. No separate test tier,
silent omission, weaker assertions or successful receipt for missing media.

## S4 execution history

| Packet | Required evidence |
| --- | --- |
| P1 | Close S3 on its 1592 unit executions. Reconcile integration registration and exclusions. |
| P2 | Check DOS faults, real return codes and six kernel profiles. Share prepared inputs and compatible boots. |
| P3 | Check WOW callback lifetime, message peers, DDE, dialogs and task retirement. |
| P4 | Verify NTDOS 1.01 and 2.03, VDMBOOT 3.0, 3.1 and Chinese 3.2. Preserve distinct driver profiles. |
| P5 | Review graph owners, desktop and audio isolation, dependency reuse, timings and the eight quality rules. |
| P6 | Exercise the medium selection with a single candidate. Record each group and account for failures. |
| P7 | Overlap independent DOS, batch and host groups. Keep graph, slot and audio isolation. Compare elapsed times and identical selections on the S4 package. |
| P8 | Classify by highest dependency, enable standalone tiers L0–L5 and measure active intervals. |
| P9 | Preserve unsuccessful parallel scheduling experiments as evidence. Do not increase concurrency. |
| P10 | Apply the [capability boundaries](../../rules/ARCHITECTURE.md). Separate host-only checks from NTDOS program coverage and timings. Audit mixed RPC and frontend cases individually. Retain all original assertions. |
| P11 | Apply [L0 correspondence](../../rules/CODING.md) using SoftPC ad302e60 as a read-only reference. Reconcile actual targets, owners, variant identities and resource use. Include the authorized file size changes. [Results](../evidence/t519-s4-medium.md). Keep P10 open. |
| P12 | Audit L0 receipt integrity, VM fixture boundaries and shutdown handle ownership. Keep all selected variants and the same concurrency ceiling. |
| P13 | Verify test.ini migration and cache-only build. Audit cross-volume output paths and retain the sealed historical delivery. |
| P14 | Audit L1 against actual NTDOS behavior. Separate host and guest assertions, observed runs and possible savings. No extra launches or concurrency. |
| P15 | [Single change](../evidence/t519-s4-l1.md) for L1 ownership, path policy, fixture preparation, runtime reuse, waits, redirector coverage, timing comparison and quality review. No extra concurrency. |
| P16 | Reopen S4, pause S5. Audit L0 against the SoftPC corpus, fix gaps, check identity, ownership and all eight findings. Verify L0 independently. |
| P17 | Review all 19 L1 groups, shared resources, build and launch counts, exit and negative cases. Add permanent checks and verify L1 alone. |
| P18 | Sync the four SoftPC trees first. Scope L0 by component and keep integration tiers complete. Verify the shared import, selectors and product viewport. |
| P19 | Compare both CTest registrations. Share identical architecture-independent Lib/KVM source checks and retain both coverage identities. |
| P20 | Remove redundant L0 preparation, execution and waits within four slots. Compare warm runs against the P18 selection. |
| P21 | Audit CPU replay images, inputs and witnesses. Share proven equivalent runs only. |
| P22 | Batch independent WOW fixture cases. Preserve fault boundaries. |
| P23 | Review compiler setup and reuse validated fixture graphs. |
| P24 | Reduce repeated inventory work. Verify full L0 under four slots and measure the 30 s stretch goal. |

The owner moved the original P16–P19 topics to S5–S8 before authorizing
the replacement packets. Run L0 and L1 separately. P19 through P24 cover L0
only. Retain coverage and use at most four concurrent gates.

## Independent tier acceptance

S5 through S7 each own a separate audit, implementation and tier receipt.
Run only the selected tier during its review. Keep four concurrent gates at most,
including cleanup. Count cooperating processes separately and review inner
scheduling before execution. Do not increase concurrency to improve timing.
For each stage report actual builds, package staging, launches, waits,
overlapping time and total elapsed time. Preserve independent negative,
lifetime and exit assertions. Carry forward incomplete work explicitly.
A tier receipt does not certify the combined Medium or Large suite.

## S5 WOW

| Packet | Required evidence |
| --- | --- |
| P1 | Inventory L2 by real Win16 consumer. Check the fixture graph, shared receipts and nested scheduling against the four-gate budget. |
| P2 | Review the 41 additional controls cases, idle, timers and service fixtures. Reuse compatible builds and preparation. Preserve DLL variants, default and wait launches. |
| P3 | Review frontiers and window lifetime. Retain all four observation times and the survival deadline. |
| P4 | Check messages, DDE, mixed program transitions, cold launch, loss and retirement. Verify every L2 group and report wall time and actual launches. |

[P2-P4 evidence](../evidence/t519-s5.md) records both standalone runs.
P4 passed all 19 groups in 200.602 s with four slots.
[P5](../evidence/t519-s5.md#p5-results) combined observer calls and replaced
fixed input and reentry waits. L2 passed in 178.198 s at the same limit.

[P6](../evidence/t519-s5.md#p6-acceptance) independent WOW scheduling and worker discovery passed all 19 groups in 141.710 s.

[P7](../evidence/t519-s5.md#p7-l1-revisit) revisits L1 at the owner's
request. Target 90 seconds from the Full executor entry, four slots,
unchanged candidate and checks. L2 and other tiers stay outside this run.

### S5 P1 starting evidence

The L2 selector in test/environment-requirements.json has 19 groups.
Six mixed groups cover audio, long filenames, batch launch, native worker,
monitor and nested recovery. The other 13 are WOW groups including routing
and FORCEDOS. Classify each by its Win16 assertion before changing ownership.
[Earlier mixed run](../evidence/t519-s4-medium.md) s4p7b measured 100.537 s
for guest controls, 67.804 s for frontiers, 36.612 s for messages and
24.496 s for DDE, excluding cleanup. These are not standalone L2 timings.

Invoke-ProductVerification runs the controls suite before verify-wow-additional.
The latter selects two queues via runCaseLanes. Service, multimedia timer
and idle cases can overlap the UI queue within one outer gate. Account for
this before launching L2. Check gate-plan target receipts before counting a
second fixture request as another compilation. No L2 execution at handoff.

## S6 Early Windows on NTDOS

| Packet | Work |
| --- | --- |
| P1 | Inventory L3 coverage and time both original flows after correcting source relocation. |
| P2 | Verify read-only installations and setup patch contracts. |
| P3 | Share immutable preparation and keep each startup profile independent. |
| P4 | Verify keyboard, mouse, selected programs and visible state in Executive. |
| P5 | Exercise resident PEHOOK16 and request instances, allowed and denied native launches. |
| P6 | Verify NE exit, observer success and cleanup on success and failure. |
| P7 | Audit dependencies, duplication, performance and all other quality rules. |
| P8 | Verify only L3, budget four. Compare actual launches and timing per version. |
| P9 | Install both original ZIPs via APPLY and PATCH/SETUP under NTDOS. Run all desktop checks from those installations alone. |
| P10 | Trace original 1.01 setup time and measure process launches by version. |
| P11 | Batch repeated observation and input without dropping event confirmations. |
| P12 | Overlap denial observation with desktop return checks. |
| P13 | Audit hot build preparation, dependency scope and evidence I/O. |
| P14 | Verify only L3 with four slots and full coverage. Compare timings and launch counts. |

## S7 L4 audit

P1 covers all six L4 gates at four slots. Audit the actual graph, execution costs and launch contracts before implementation.

[P1 evidence](../evidence/t519-s7.md). P2-P9 approved and completed. See the final s7p9b receipt.

| Packet | Scope and acceptance |
| --- | --- |
| P2 | Resolve the drive mismatch first. Derive guest reachability from actual controller paths. Retain the failing evidence and verify every enhanced profile. Establish a passing reference. |
| P3 | Narrow native dependencies, propagate subtarget receipts, build the six unique COM probes incrementally and partition audio outputs. Verify cold and warm counts. |
| P4 | Complete the loss handshake, synchronize on actual DOS and WOW state and combine compatible ownership checks. Preserve each negative and cold launch. |
| P5 | Share immutable package preparation and schedule by dependencies. Measure slot occupancy and keep mutable roots separate. |
| P6 | Batch desktop input with screen predicates. Keep register, profile, DDE and mini VGA checks. |
| P7 | Reuse the owned frontend within each lifetime, batch editor input by focus and synchronize on content, close and prompt receipts. Preserve all three enhanced boots. |
| P8 | Reconcile early-media ownership with S6 and tie Win3 APPLY, SETUP and UNAPPLY to the original ZIPs. Reuse each verified install across all profiles. |
| P9 | Verify L4 alone at four slots. Publish measured group, preparation and critical-path costs, launch counts, assertion inventory and cleanup. Defer combined tier validation to S8. |

## S7 L4 second pass

The owner approved P10-P16 against s7p9b. L4 only, four slots including
installers, no changes to the product or reduction in assertion coverage.

| Packet | Exit check |
| --- | --- |
| P10 | Prioritize ready long desktop work over relocation and account for slot usage. |
| P11 | Trace 3.1 VMGRID and audio milestones and eliminate redundant waits. |
| P12 | Batch stable input sequences and preserve acknowledgment and focus boundaries. |
| P13 | Attribute DOS 7 and 8 native launch time to actual guest stages. |
| P14 | Consolidate compatible DOS lifecycles while preserving independent cold and policy checks. |
| P15 | Minimize media and installation I/O while retaining fresh installations and reversal checks. |
| P16 | Measure the integrated L4 selection, audit coverage and verify cleanup. |

## S7 L4 third pass

P17 trace the 3.0 command interpreter confirmation. P18 measure media
preparation and original SETUP. P19 target peer waits and redundant input
round trips. P20 compare the full L4 run with s7p16f. Retain all six
groups and all four slots. No product or original guest changes.

## S7 L4 follow-up

P21 reconcile the pending VDMBOOT stack candidate with the release and
validate the original COMMAND state boundary through L4. P22 isolate
DOS 7.x/8 execution costs. P23 check media staging and measure total L4.
Keep four slots. Deliver each P separately.

P24 exercise DOS4GW using short staged PIF inputs under a long report root.
P25 require guest consumption of both Win3 editor commands before changing
focus. Retain all existing editor, input, return and installation checks.

## S8 Combined Medium

P1 close S7 and reconcile the inventory. P2 bound graph preparation and
reuse per-run toolchains, environment and private desktop checks.
P3 retain each WOW lifetime witness under the common slot budget and
release mixed shell observation on visible window confirmation.
P4 run Medium, reconcile all groups, report timing and verify delivery.
P5 remove unreachable lifecycle build commands after the shared graph returns.
P6 require a clean worktree after every P commit under the execution rules.

P7 measure queue and execution intervals. P8 share a bounded, resource-aware
queue. P9 split early Windows reservations. P10 release each Win3 profile
after its own installation. P11 serialize shared playback only. P12 budget
DOS and WOW branches. P13 release independent Host work. P14 prioritize
ready chains across tiers. P15 verify complete Medium against t519s8b,
including solo tier selection and failure cleanup. The scheduling changes
share one contract and ship together in one reviewed commit.

P16 advance the serialized Host and DOS control chains based on the
t519s8d queue trace. Preserve private tier ordering, the exclusive control
runtime, and all four slots. Verify Medium and compare the serial tail.

## S9 Windows 9x

P1 audits all L5 registrations and unscheduled Windows 9x checks.
Measure standalone L5, count builds and guest launches, and assess
consolidation against the eight quality rules. Preserve the four-slot
ceiling, layer ownership, coverage, timeouts and guest baselines.

P2 owner amendment. Remove machine-specific temporary paths from build,
cleanup, test and guest contracts. Preserve real installation paths. Run
Large with four slots and no retained gates. See [evidence](../evidence/t519-s9.md).

Every integration launch (full, individual layer, direct case or retry)
must enter a private, non-interactive desktop before starting the scheduler,
observers, console helpers or guests. Verify the inherited desktop in a
child process. Fail closed on isolation failure. Never switch the user's
desktop, fall back to Default or rely on hiding windows alone. A case may
create a further private desktop. The launcher owns descendant cleanup.

P9–P14. Dispatch ready work in L0 through L5 order. Later tiers use
spare capacity only. Keep one definition for standalone and combined
execution, four slots including nested work and no repeated verification.
Use lease spans including gaps for diagnosis. Apply the [execution rules](../../rules/EXECUTION.md)
to standalone and combined runs. Derive each standalone ceiling from the tier limit plus common overhead. Apply overhead once to the combined execution interval union. Keep all
original assertions.

Measure each required selection once per candidate. Accept a passing
measurement within budget immediately. Repeat only a failed or over-budget
measurement. Recheck affected earlier layers before advancing.

P21 uses a shared four-slot queue with explicit data dependencies.
Earlier layers take precedence among ready tasks. Unavailable resources
do not block other ready tasks. Do not introduce cross-tier dependencies.

## S10 Shared host coverage

P1 admission inventory from the registry and run g. These are audit
directions. No deletion is credited yet. L0 remains component units only.
Prefer deleting an execution when its distinct faults already have tests.
Otherwise isolate the basic assertion at its owner. For interactions,
check an existing real guest journey before extending its observations.

| Legacy groups | First comparison |
| --- | --- |
| rpc | Separate 50 service scenarios, worker waits and 21 RPC scenarios. Isolate state transitions. Compare actual loss and wait behavior with L1 lifecycle receipts. |
| host-contracts | Reverse-map the 107 integration and five native reference exclusions. Verify which references still provide independent verdicts. |
| host-handoff | Distinguish transport units from real desktop transfer, close and restoration in L1 and L2. |
| Console-native, Window-native | Compare direct-seven once per distinct environment. Preserve the different indirect COMMAND return. |
| host-batch, host-tools, interactive-relaunch | Compare command parsing and error units with L1 batch, tools and relaunch outcomes. |
| native-gui, host-retirement, session-isolation | Compare wait, worker loss and sibling survival with actual mixed L1 and L2 launches. |
| console-input-batch, version-negatives, library-boundary | Isolate input conversion, version decisions and machine contracts. Check real rejection paths separately from static rules. |
| guest-media, package-stage, ntvdm-export-ordinals | Assign package and image checks to build or preparation once. Preserve ownership, rollback, ABI holes and failure protection. |

P2–P4 audit the three highest-cost groups and replace basic checks.
P5 reconciles the remaining native scenarios. P6 consolidates package
and environment prerequisites. P7 removes the Host selector and tests
selection parity. P8 measures the final matrix and publishes the ledger.

Compare each old assertion, independently detected fault, environment
and execution path against L0 through L5. Record its owner and evidence
before removing any duplicate. Split RPC, host contracts and handoff
first. Keep real disconnects, process deaths, package rejection and
desktop transfers observable. Check native reference value and unit
exclusions. Consolidate compatible preparation and launches.

Reconcile manifests, prerequisites, scheduling, reports and architecture
rules. Test standalone, combined and Large selection parity and prevent
reintroduction of a separate Host tier. Report builds, starts, slot
seconds and elapsed cost per group under the existing S9 limits.

## S11 ordered user journeys

Work in the following order. Each packet records the previous entry points,
observable outcomes, launch boundaries and measured cost. The order governs
review and commits. Runtime dispatch still uses the shared four slots, real
dependencies and isolated desktops. Do not introduce scenario dependencies
solely to force this order. Attach unusual checks to the normal journey
when possible. Identify any unmatched behavior before retiring a fixture.

P49 restarts design with an empty inventory. P47 and P48 supply historical
observations only. The old column maps the previous plan, including items
never implemented. Start budgets count additional root sessions, run16,
NTVDM, NTVWM and observer processes in that order. They are hypotheses,
not measured limits. Count child processes even inside an existing session.

| Step | Old | New | User action and observable result | Starts | Session |
| --- | --- | --- | --- | --- | --- |
| 1 | P47 | P51 | Start COMMAND.COM, check directory, inherited value, echo, recover from a typo and exit | 2/2/2/0/2 | One Console and one Window input route |
| 2 | P48 | P54 | Read MEM, edit and save a file with keyboard and mouse, return to the prompt and check bytes | 0/0/0/0/0 | Both shells from 1 |
| 3 | P49 | P55 | Pass arguments to a child batch, pipe and redirect data, check file contents and error levels | 0/0/0/0/0 | In-process DOS commands in 1 |
| 4 | P50 | P56 | Start Windows programs from DOS, call DOS from 32/64-bit CMD and return with output and status | 2/4/2/4/2 | Two CMD roots of different widths and two outbound calls from 1 |
| 5 | P51 | P57 | Run a large DOS program, use DPMI, XMS and EMS, check memory after exit | 0/0/0/0/0 | After ordinary commands in 1 |
| 6 | P52 | P58 | Play a graphical game, verify visible VGA output, sound and controls, return to text | 0/0/0/0/0 | Last interactive action in 1 |
| 7 | P53 | P59 | Use two independent DOS sessions, change directories, close one, keep the other usable | 2/2/2/0/2 | Two deliberately overlapping roots with separate state |
| 8 | P54 | P60 | Interrupt a program, close the session and reopen to work again | 2/2/2/0/2 | One interrupted root and one fresh launch |

Initial total 8/10/8/4/8. Initial incremental estimates in seconds for
steps 1–8 are 2–4, 3–5, 2–4, 6–12, 3–6, 10–18, 4–8 and 3–6.
Measure the actual warm L1 command including setup and cleanup. The
hard limit is 30 seconds and active L1 must fit 10 seconds. Do not add the
estimates to claim a pass. One owner runs each shared session, including
its exit. An action borrows a session only when it leaves subsequent
actions usable. Include separate cold starts where an observable contract
requires them. Record the reason and update the budget before adding one.
On each step report actual starts, timing, replaced assertions and gaps.
P50 is historical. P51 retires all previous L1 owners before step 1.
P52 separates publication fault tests from guest sessions and restores layer selection.
P53 shares per-suite inputs in the two process-isolated L0 groups.
Only the rebuilt paths are runnable. Partial runs cannot qualify L1.
Never schedule both owners. Maintain one L1 selector and scheduler.

Reconcile the L1 inventory against these outcomes and requalify L0 and
the combined prefix before advancing. Keep delivery checks visible.

## S12 Win16 journeys

P2 starts with an empty design budget. Numbers are proposed additional
root lifetimes. Charge each shared start once. Separate executable
invocations inside a lifetime still count. The order below tracks design
and review. The scheduler releases ready work by dependencies in four
shared slots. Keep private desktops and the existing L2 selector.

| Step | User outcome | Roots | Candidate sources to reconcile |
|---|---|---:|---|
| 1 | Open WINMINE, flag, reset, uncover, verify visible board | 1 | wow-frontiers, wow-window-lifetime |
| 2 | Drag a card and toggle SOL options on the live desktop | 1 | wow-sol-options, wow-bitmap, wow-frontiers |
| 3 | Edit WRITE, use clipboard and font, save, close and reopen the document | 0 | wow-frontiers, wow-controls, wow-guest-controls, guest-lfn |
| 4 | Switch among live applications and close a sibling while another responds | 0 | wow-window-borrow, wow-window-lifetime, wow-routing |
| 5 | Verify independent ownership using the second root from step 2 | 0 | wow-forcedos, wow-routing, native-monitor |
| 6 | Launch across Win16 and native boundaries in both directions and exchange data | 2 | mixed-batch-hooks, wow-messages, wow-dde, wow-ole-descriptors, wow-native-launch, native-worker |
| 7 | Play audio and use normal files during a live session | 0 | guest-audio, guest-lfn |
| 8 | Lose a client or worker, observe survivors and successfully restart | 2 | nested-recovery, native-monitor, native-worker, wow-dde |

Initial limits for engineering estimates are six roots, eight NTVDM,
twenty RUN16, twenty-five observer launches and two hundred processes
overall. Before increasing a budget, name the distinct observable outcome
and why an existing session cannot provide it. Verify VM reuse by PID.
A zero does not waive any operation. Do not count a timeout as evidence
of successful interaction.

P3 checks actual L0 witnesses and L1 overlap for all nineteen owners.
P4 defines the shared harness and measurement. P5 tested reuse. P6
archives the old runners and rebuilds steps 1 and 2. SOL uses the
independent instance budget from step 5. P7 supplements L1. P8 handles WRITE. P9 covers shared and independent
application lifetimes. P10 through P12 cover steps 6 through 8, including shared-worker interaction and ownership. P13 reconciles process costs and remaining assertions.
P14 checks the prefix and standalone gates. Keep displaced checks on the reconciliation ledger until verified. Never schedule two owners for
one check. Preserve live session, loss, architecture and isolation
differences that a unit assertion cannot exercise.

P23 assigns Windows-only message destruction and COPYDATA controls to
L0. L2 shares one runtime for message exchange and DDE and another for
controls and callbacks. Media uses independent playback and provider
leases. Keep the full timer-free observation before periodic delivery
and a fresh local provider. Target 12 seconds of L2 execution, stretch 10.

## S13 Early Windows journeys

P1 completed the design review. P2 covers media and capture. P3 combines the approved remaining changes and checks P4 through P8 as acceptance steps. NTDOS only. Use two independently
selectable installation chains. The four current jobs are two real
desktop chains and two setup contract runners. Never bootstrap the
installed checks with preinstalled Windows. See S6 for earlier evidence.

| Packet | Proposed outcome and evidence |
| --- | --- |
| P2 | Start with the user ZIP in assets/setups and one private test.ini tree per version. Preserve archive identity, APPLY, reapply, UNAPPLY, backup and exact restoration. Compare inventories before sharing the patched copy. |
| P3 | Fold matching setup contract checks into the real installation. Retain collision, upgrade, custom path, options and failure rollback. Keep script behavior in L3. Only src implementation contracts belong in L0. Preserve wrapper-specific invocation checks. |
| P4 | Run PATCH/SETUP.CMD and the shipped SETVER path. Choose EGA option 6 for 1.01 and standard VGA for 2.03. Preserve version-specific exits, file checks, SETVER table and media independence. Measure original setup screen waits separately. |
| P5 | Run the installed WIN.CMD for both real isolated launches. Verify the selected instance before use. Prove boot after removing media. Distinguish launcher argument evidence from running the actual wrapper end to end. |
| P6 | On each normal desktop exercise keyboard and mouse File/Run, automatic PEHOOK16, two 32-bit receipts and one 64-bit receipt, NE activity, exit and cleanup. Reuse capture and input controllers while retaining fresh frames and acknowledgements. |
| P7 | Start a fresh DOSONLY session per installation for startup-only CONFIG.NT. Verify denials, responsive desktop, no late receipts through exit and cleanup. Use event evidence and retain necessary observation intervals. |
| P8 | Reconcile all original faults. Verify the prefix before qualifying L3 independently and jointly. Report complete time, active time, starts, slot seconds, quality review and remaining risks. |

P9 follows the sealed Large delivery. Audit proof identity and requalify the L0 through L3 prefix before advancing.

Starting budgets per version are four root RUN16 launches (SETUP,
SETVER, normal, DOSONLY), one extraction and at most five observer
processes. Explore three observers only if capture and input retain
independent evidence. Children of PEHOOK16 count separately. Target
one or fewer extra media copies and four inventories per version
instead of two and six. Keep a separate copy if setup mutates its input.
Share immutable tools through dependencies. No fixed dispatch order,
new VM, VDMBOOT path or extra slots.

P24a measured 48.604 s active and 86.392 slot seconds. Preparation
and install, normal and denied were 34.082/6.733/6.856 for 1.01 and
7.312/7.177/7.697 for 2.03. Historical setup analysis identifies
03DAh polling during screen output as a cost inside original 1.01.
Estimate 42–49 s active and 45–54 s complete, with a 50 s optimization
goal and a 120 s limit. No claim of a 30 s installation. Timing labels
include different preparation and cleanup boundaries.

P24b confirms 48.337 s active and 83.924 slot seconds. For 1.01
the three intervals were 33.790/6.784/6.781 s and for 2.03 they were
6.384/7.299/7.544 s. The probe receipts count 1+25+17 and 1+26+24
controller, capture and input launches. The latter two call execFileSync
for every command. Retaining all 51 captures and 41 input commands
while holding ten controllers across both chains could remove 84 starts.
Exclude the four desktop launcher observers from this comparison.

## S14 VDMBOOT journeys

P1 measures L4 and reviews cold boot coverage, install state and the
enhanced editor handoff. P2 reuses existing input and frame observers
across Windows 3.x setup steps. P3 reconciles independent DOS profiles
and verified cold remounts. P4 restores L0 after the first prefix miss.
P5 qualifies the L0 through L3 prefix. P6 resolves the L4 critical path
and shared overhead before final qualification.
Keep real setup, desktop interactions, version-specific modes and returns.

## S15 Windows 9x

P1 qualify independent L5 and audit the S14 Large evidence. P2 assess
Me startup, guest handoff and the shared audio device. P3 eliminate
redundant preparation and observation, then verify earlier budgets.
Keep independent original systems, input, sound and shutdown assertions.

P4 qualified the hot tiers after the cold miss. See [evidence](../evidence/t519-s15.md).

## S16 Dynamic Large

P1 require continuous build, publication and the hot graph within 480 s.
Check independent limits and actual overlap before closing.

## S18 Pure units

After S17 P37 the owner requested a dedicated L0 review. P1 measured
observed filesystem activity. P2 supersedes the filesystem exception.
Keep every separable assertion in L0 with memory inputs or mocks. L1
owns basic DOS, text Win32 and actual basic tool integration. Verify
L0 only for this packet. See [measurements](../evidence/t519-s18.md).

## S23 readiness

The owner closed historical S17 after S22. This is an intermission review
of 6cd67d3822, with no implementation or fresh performance sample.
Use the [S22 Large receipt](../evidence/t519-s22.md#owner-directed-closure)
and the P1–P16 ownership ledger. L0–L4 passed 18 of 18 groups in that run.
Functional coverage does not certify every quality target.

| Direct JS scope | Files | Lines | Peak function lines / CC / nesting | Active s / hot target s |
| --- | ---: | ---: | --- | --- |
| L0 support/unit | 19 | 4677 | 178 / 34 / 5 | 8.878 / 10 |
| L1 dos | 5 | 723 | 82 / 12 / 3 | 7.267 / 10 |
| L2 win16 | 15 | 1499 | 166 / 18 / 4 | 10.252 / 10 |
| L3 early-windows | 6 | 722 | 115 / 13 / 4 | 21.556 / 20 |
| L4 l4 | 11 | 1348 | 95 / 22 / 4 | 42.336 / 35 |
| Shared ntvdm64-386 | 8 | 838 | 112 / 35 / 5 | Included in the consuming tiers |

1. Direction. Following literal JS imports, exports and dynamic imports
   recursively from each directory found no imports of another integration
   tier's private scripts. The L1 catalog uses tool-proof and then
   support/unit/proof.mjs. This shared proof API requires no L0 execution
   but belongs in shared support. Review its fingerprint inputs with any move.
   This check cannot see arbitrary subprocess arguments or native linkage.
2. Responsibility and lifetime. L0 still exercises real RPC cancellation,
   pipe EOF and process death in selected component cases (A01, A06 and
   service reservation). Retain their fault coverage until equivalent
   substitutes are verified. A08 directory completion is build qualification.
   L1 owns native carriers. L2 checks WOW recovery and its surviving peer.
   L3 uses installed WIN.CMD. L4 uses separate DOS disks and verified setup reuse.
3. Duplication. All 22 registered names are distinct. L0 selected 1620,
   including 44 proof hits. Preserve distinct fault checks per S22.
   Unique names alone do not prove semantic independence.
4. Complexity. P11 JS method, independent maxima above. Review checkpoint
   orchestration, WOW recovery and the shared frame matcher before extending
   them. Counts cover direct mjs files, not every product test or fixture.
5. Defensive behavior. Preserve cleanup joins, owner checks, ordered
   input acknowledgements, DOS receipts, repaint and text checks. A visible
   status line alone did not establish document identity in the 98 failure.
6. Organization. Keep setup script contracts in L3, disk lifecycle in L4,
   and the six fixed controller images on their shared binding path. No
   historical diagnostic entry is required to execute these groups.
7. Size. Across the six listed directories against aa48a61c84, excluding
   Markdown, 35 files changed +1145/-2226, net -1081. No new product
   images, ABI, resident memory or runtime changes in this review.
8. Performance. Joint misses L2 +0.252, L3 +1.556 and L4 +7.336 seconds.
   Check the earliest miss first. No independent speed claim from one run.

Before L5 implementation, reconcile the above exceptions and preserve the
failed-test-sErp4u evidence until diagnosed. Proposed S23 starts with
Windows 98 request 53, first fullscreen document, comparing focus, menu
dismissal and seedB visibility. Keep separate 95, 98, Me and relocation
verdicts, startup and MCI audio, dual VM isolation and shutdown.
Maintain four slots, dependency ordering and isolated desktops.
L5 targets are 180 cold and 100 warm seconds. Large remains 480 seconds
on one shared graph. No relaxation or new admission follows from this review.

### Reopened S22 review after P19

Use the P17–P19 records in [S22 evidence](../evidence/t519-s22.md) for the
eight-slot results. The four-slot review above remains historical.

1. Dependencies. L1 now imports the proof owner through shared support.
   Tier selection and prerequisite readiness remain independent. Four now
   bounds the common pool, including nested leases.
2. Responsibility. RPC classification is local to L0. Real transport
   cancellation and deadlines remain mandatory in platform qualification.
   EOF and handle lifetime tests use owned kernel objects to observe those
   effects. L1 retains native integration, L2 owns WOW message exchange,
   L3 owns real SETUP and WIN.CMD, L4 owns guest disk and mode transitions.
3. Repetition. Aggregate the L0 checkpoint once after graph settlement.
   Persist full details for delivery or failure only. Do not share state
   between desktop-sensitive probes to save a launch.
4. Complexity. Checkpoint owner 178 to 128 lines, WOW recovery 166 to 125.
   Shared 386 peak CC 35 to 24. Native profile dispatch remains CC 34
   across build rejection, module identity and execution modes.
5. Failure handling. Drain WOW peers, observe early boot failures, retain
   missing peer diagnostics and verify native text geometry and glyphs.
   The single LOCAL failure remains a stability risk.
6. Organization. One scheduler, one proof implementation, one final unit
   receipt owner. No new tier or product dependency.
7. Size. Against aa48a61c84 the same six directory scopes excluding
   Markdown changed +1286/-2438. That local count excludes the proof file
   moved to shared support and cannot measure project-wide savings.
8. Performance. Hot L1 and L2 missed their limits. Retain the measured
   costs and the P16 Win98 failure. Do not mark performance complete or
   infer a controlled speedup from runs with different inputs.

## S24 assertion review

At admission rebuild the inventory from the selected graph and actual
case registrations. The S22 P35 [baseline](../evidence/t519-s22.md#p35-schedule-the-assertion-review)
is a starting point. Include dynamic dispatch, manual consumers and shared
identities. Partition the review among agents and run one verification graph.

| Part | Required evidence |
| --- | --- |
| P1 | Freeze per-tier identities, launch counts, input versions, proofs and costs. Assign each assertion a consumer, detectable fault, inputs, environment and required isolation. |
| P2 | Pin the latest stable local SoftPC revision. Verify source policy, clean trees, manifests and full differences. Import src/lib, test/lib, src/kvm and test/kvm together verbatim when compatible. Update provenance, verify registration and invalidation, then measure the import alone. No local edits in shared trees. |
| P3 | Trace project reads across processes. Reuse immutable batch inputs where proven safe. Separate live component checks from checker self-tests. Replace needless source copies with minimal fixtures. Verify invalidation, independent selectors and delivery boundaries. |
| P4 | Trace every L0 variant across native contracts, host objects, CPU replay, CTest, support, tools and addon. Start with the 24 candidates. Preserve distinct architecture, privilege, exception and state checks. |
| P5 | Audit L1 DOS, DOS/4GW, NTVWM, tool CLI and the seven infrastructure proofs. Check the manual survival option separately. Keep actual user journeys on every run. |
| P6 | Compare WOW controls with documents and media, recovery with idle. Share preparation and tree queries where state is unchanged. Preserve USER and WinMM timing, message reentry, concurrent LFN searches, normal exit and service death. |
| P7 | Compare L3 synthetic and real setup assertions. Keep conflicts, user settings, recovery, idempotence and restore. Install both versions from ZIP each run and exercise WIN.CMD, both PE widths and DOSONLY. |
| P8 | Compare L4 commands, tools and migration with L1. Keep six DOS versions, remounts, ownership, disk state, modes, encoding and three real dual-editor sessions. |
| P9 | Separate L5 registry corruption, MULTI_SZ, shortcuts, driver identity and media patching from real Windows 95, 98 and Me sessions. Check unit and delivery owners before merging. Preserve boot, audio, dual VM input, display and shutdown. Media preparation alone cannot prove installation. |
| P10 | Reconcile all identities, eight quality checks per tier, net lines, launches, slot seconds and cold and warm timings. Compare like inputs, including proof hits and misses. |

### L0 ownership review before P9

The owner redirected P8 to the [inner coverage review](../evidence/t519-s24.md#l0-ownership-review)
before further outer-tier work. Follow [coverage ownership](../../rules/ARCHITECTURE.md#test-coverage-ownership)
from A through F. Exclude src/lib, test/lib, src/kvm and test/kvm.
Resolve ownership and missing regressions before removing any outer checks.
The earlier L4 timing miss remains open.

### File access and digest accounting

The owner advanced the baseline, import and project I/O work from S24 P1–P3 to S22 P40 onward. S24 consumes these results and audits remaining L5 and delivery paths.

Capture the original cold and warm measurements in S22 before import or
cleanup. Repeat at the import boundary and on the final tree. Use the
same selection, compiler caches, proof state definitions and measurement
method. Partition collection among agents without parallel suite runs.
Cover build preparation, discovery, proof lookup, L0–L5, delivery and cleanup.
For each phase and tier record actual reads, unique files, logical bytes
read, copies and copied bytes, digest operations and bytes hashed, elapsed
time and deltas. Count repeated opens, reads and hashes separately. Track
cross-process overlap and charge shared work once. Report instrumentation
cost, excluded processes and unknowns. Tree sizes cannot establish traffic.

For each reusable input identify its producer, readers, stability interval
and invalidation rule. A separately invoked command must reestablish trust.
Test hits, content changes with preserved timestamps, missing, added,
removed or replaced files, configuration and tool changes and damaged
proofs. Recheck mutable inputs at trust boundaries. Keep genuine destination
checks, writable installations, rollback, ownership and filesystem fixtures.
Separate the MSVC path from optional GNU checks and first proof creation
from reuse. Apply this accounting to P4–P9 and reconcile it in P10.

Record each decision and its evidence. Distinguish removal, equivalent
assertion, shared execution, complete dependency proof and independent run.
For each replacement identify the exact surviving check and the failure it
detects. Explain each separate launch and per-run requirement. Remove retired
helpers, registrations, obsolete guard checks and current instructions together.
Keep selectors independent, four shared slots, dependency-ready dispatch and
isolated integration desktops. Verify, push and check the clean tree per part.
