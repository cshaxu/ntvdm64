# M0 T510 closure

The owner accepted S19 and closed T510 successfully at a753e5f70.
The [entry census](../etc/evidence/t510-s1.md) had 93799 B+C1 lines.
The final 12993 lines are 80806 fewer (86.1%). The owner accepted
the shortfall against the later 5000-line stretch goal.

Reuse [t510s19b](../etc/evidence/t510-s19.md) for closure. No production,
build, test or published inputs changed since the verified revision.
Manifest SHA256 0a91a90e20bfcd8b83a1a7b8f7e675a45658706ce93f66f9dc8c475ec76824e9.
Large passed 47/47 with 705 selected unit runs and verified dual publication.

The production census excludes mvdm-guest (780545) and the original
C-VID templates (127490) from the historical src total (1515125).
This leaves 607090 lines. The host mirror accounts for 411357 (7173
difference lines), production templates 127339 (281) and C1 436 (0).
The mirror total of 7454 includes deletions, not additional source lines.

## S19 Closure Record

[S19 reverse audit](../etc/evidence/t510-s19.md) covers all 83 B C files.
t510s19b Large 47/47, dual hashes verified. B 12557, C1 436, joint
12993 (-9), src 1515125 (-11). C1 0/0, C2 2723/7173 unchanged.
The 5000 stretch remains unmet by 7993 lines.

## S18 Closure Record

[S18](../etc/evidence/t510-s18.md) 363d6fc3e. t510s18b Large 47/47 and dual hashes passed. B 12603, C1 399, strict
C1 0/0. B+C1 and src -23. Stretch gap 8002.

## S17 Closure Record

[S17](../etc/evidence/t510-s17.md) b060c1b00 synced. t510s17d Large 47/47.
B+C1 13025, src -302 vs S16. Stretch target missed by 8025.

## S16 Closure Record

[Production](../etc/evidence/t510-s16-production.md) 278619899 synced.
t510s16f Large 47/47, dual release, B+C1 13332 lines. No later code changes.

## S15 Closure Record

[Win16](../etc/evidence/t510-s15.md) ran WINMINE, SOL and WRITE,
callbacks, external peers and DDE on isolated candidates. The final
12001 lines include all binding costs. Production remains unchanged.

## S14 Closure Record

[S14](../etc/evidence/t510-s14.md) passed 27 DOS and 64 V86 cases per
CPU. Isolated B+C1 11536 lines. Production is unchanged.

## S13 Closure Record

[DOS](../etc/evidence/t510-s13.md) both CPUs. Production
t510s13b passed 47 gates after retry. Isolated B+C1 11264 lines.

## S12 Closure Record

[Production and research](../etc/evidence/t510-s12.md) closed separately.
Large t510s12c passed 93 units and 46 gates. C1 169/733, C2 2723/7173.


## S11 Closure Record

[P4](../etc/evidence/t510-s11.md).

## S10 Closure Record

[Review](../etc/evidence/t510-s10.md).

## S9 Closure Record

[Evidence](../etc/evidence/t510-s9.md).

## S8 Closure Record

[Evidence](../etc/evidence/t510-s8.md).

## S7 Closure Record

[Evidence](../etc/evidence/t510-s7.md).

## S6 Closure Record

[Evidence](../etc/evidence/t510-s6.md).

## S5 Closure Record

[Evidence](../etc/evidence/t510-s5.md).

## S4 Closure Record

[Native EDIT](../etc/evidence/t510-s4.md).

## S3 Closure Record

[Sound Blaster convergence](../etc/evidence/t510-s3.md).

## S2 Closure Record

[Physical WORD and x87](../etc/evidence/t510-s2.md).

## S1 Closure Record

[Audit](../etc/evidence/t510-s1.md).

## Historical plan


## Reopened target from S11

The owner reopened T510 after the [S10 review](../etc/evidence/t510-s10.md).
S11 targeted fewer than 20000 lines from 60482 at 08e1f317e.
The S12 target below supersedes this historical goal. Keep the original
S1 denominator for historical comparisons.

Use the [component baseline](../etc/operations/t510-reduction.md#s11-component-baseline).
Report gross increases for each component separately. Review every
increase against its call sites. Small necessary wiring counts against
savings. Reject moved implementations, generated substitutes, compressed
formatting, comment-only savings or shifting obligations into tests.
Keep the guest and C2 closure, behavior and existing regression scope.
Measure physical lines and earned reductions separately. Report any
shortfall explicitly. No change to the prior cleanup obligation.

## Reconstruction from S12

The owner reopened S11 P4 for native USER window identity and authorized separate S12 experiments without shared delivery. Start the
[empty implementation sequence](../etc/operations/t510-reduction.md#first-principles-reconstruction-after-s11-p4)
from actual consumers. The P4 implementation is reference material only
for this experiment. The last accepted package remains in service until
a replacement has met the same functional and delivery requirements.
S12 began at 55699 physical lines. Its final release e3da99b1f is the
sole reconstruction baseline at 55707 lines. The owner set a maximum of 5000
lines for B+C1. Through S16 other components must stay level or shrink
individually against that release. The [first isolated slice](../etc/evidence/t510-s12.md)
records both the demonstrated subset and the remaining requirements.

## S17 cross-component consolidation

For S17 only, the owner replaces the per-component growth restriction in
the [reconstruction plan](../etc/operations/t510-reduction.md#first-principles-reconstruction-after-s11-p4)
with a project-wide rule. Reduce total production code where reasonable
and never increase it. A component may grow when it takes over a shared
responsibility and the complete change fits that rule. Consolidation may
go into or out of B+C1. Keep the 5000-line B+C1 target and disclose the gap.
The owner reopened S16 for production adoption of the verified replacement.
Keep the previous production sources in build only. Do not begin S17
consolidation until separately admitted.

Record the S17 entry census after S16. Show each consolidation's additions,
deletions and net project change against entry, and cumulative totals against
S12 e3da99b1f. Report each component, B+C1, mirror points and lines, and
the whole project separately. Count supporting code and generated equivalents
once wherever located. Give no savings credit for relocation, formatting,
test removal or shifting implementation into tests. Keep the dependency
boundaries, guest, C2, wire contracts and existing delivery gates.

The [S15 candidate](../etc/evidence/t510-s15.md) had 12001 lines including
the loader. The twelve C files below cover 1459 lines before headers.
These are review surfaces, not savings. Recheck consumers against S16.
The preliminary estimate of 300–800 net lines saved is unverified.

1. **Native presentation and shared publication.** Review
   `native_publication.c` (122) and `native_text.c` (69) with
   `src/ntvwm-exe/presentation.c`. Keep native sampling, glyph and mouse
   composition, retained Unicode cells and private state together. Remove
   redundant wrappers and recursive locking. Only tests were found calling
   `ntvwm_presentation_call`. Exercise the same malformed reply and failure
   cases through production entries before deleting test-only interfaces.
   Review `publication.c` (121) with worker-base, `vga.c` and NTVWM.
   Unify offer and immediate commit. Transfer an owned NTVDM packet once
   instead of copying it again. Match allocators and preserve replacement,
   cancellation, final drain and failure handling. NTVWM must retain its
   comparison sample until safe to release. Keep shared primitives reachable
   from B without introducing a B-to-E dependency.
2. **Input and frame transport.** Compare `transport.c` (94) and
   `vm_input.c` (104) with `src/ntcon-exe/console_frontend.c`. Share
   key encoding across send, prepend and VM injection, and decoding across
   receive and return. Retain range checks, whole-batch validation before
   insertion, receipt tags and distinct mouse records. In `display.c` (174)
   keep one shared chunk receiver for NTCON and VM text. Separate physical
   Console resize from frame staging. Preserve serial checks, preview,
   commit and abort.
3. **Paths and environment.** Consolidate the short SYSTEMROOT projection
   in `roots.c` (97), `guest_environment.c` (40) and `src/run16-exe/main.c`
   into B. Preserve caller allocation rules, guest extra bytes and the
   NTDOS command-length check. Reuse product paths in
   `src/common/native-hook/context.c` only if both hook widths resolve the
   same module base and retain existing loading and error behavior.
4. **Worker and service ownership.** Trace `worker_control.c` (83) into
   `src/ntvdm-exe/win32/worker_lifecycle.c`. Collapse dispatch only where
   the mirror boundary permits it. Preserve NTSRV exit authority, service
   loss, WOW reporting and shutdown ordering. Compare `server_resources.c`
   (147) and `server_vdm.c` with NTSRV worker registration and reservations.
   Merge only identical process identities, handle lifetimes and receipt
   owners. Verify revocation, failed launch, reuse and disconnect.
5. **Conditional reuse.** Compare `vm_io.c` (162) and `vm_text.c` (246)
   with the NTVDM VM frontend and NTCON. Share proven common rectangle,
   clipping and transaction operations while preserving VM acknowledgement
   and physical Console semantics. Compare COMMAND capture and launch with
   run16 and lib-win32 process-image search. Preserve OEM conversion, guest
   PATH, drive mapping, extension selection and COMSPEC behavior. Do not
   count overlapping reviews twice.

Record the surviving production caller or concrete incompatibility for
each rejected merge. Retain XP-specific registry views, WOW object lifetime,
per-VM directories, RAP conversion and guest memory semantics unless an
equivalent provider is demonstrated. Apply the existing S17 layered Large,
dual publication, hash and repository checks to the final candidate.

## S18 compatibility state and code quality

Schedule S18 after S17 closes, including its XP subset review. Admit it
separately in [Current](../states/CURRENT.md). Use the final S17 production
commit and package for all comparisons. The [S17 delivery](../etc/evidence/t510-s17.md)
at b060c1b00 measured 13025 B+C1 lines after P9. Verify strict ordered
C1 subsets independently of edit alignment and retire both forwarding headers.
Keep the 5000-line stretch goal and report the remaining gap.

### Work sequence

1. **P1 ownership and baseline.** Trace each path from its production
   callers to the owner of each state change, lifetime and failure result.
   Include ordinal, assembly, generated, callback and forced-header users.
   Reuse S17 findings and measurements where the inputs still match.
2. **P2 shadow registry.** Test whether the shadow provider can issue the
   WSHELL DWORD handle directly and share key data across open views.
   Retire the second token table or repeated value copies only where
   close during use, stale handles, DLL unload and failure rollback remain
   correct. Keep host reads restricted and all writes in the shadow store.
   Preserve V1 data, quoted values, deletion markers, enumeration, concurrent
   commits and reopen. Count migration and translation costs in any native
   storage experiment.
3. **P3 WOW window records.** Compare page-domain records with temporary
   USER views. Read native HWND state directly where possible. Unify lookup
   and release only for matching lifetimes. Verify nested callbacks, window
   destruction, handle reuse, guest storage and saved procedure identity.
4. **P4 native EDIT.** Try updating only the changed text range for guest
   writes. Keep native editing and undo ownership. Verify movable Win16
   storage, selection, scrolling, modified state, undo and redo, parent
   reads during EN_UPDATE, reentry, destruction and allocation failure.
5. **P5 VM execution and frames.** Share completion and I/O publication
   checks. Examine reuse of text buffers and frame staging across calls.
   Preserve per-VM identity, request lifetime, interrupt acknowledgement,
   rollback, final frame receipt and cancellation on teardown. Check both
   DOS windows for independent directories, input and saved editor content.
6. **P6 interfaces and shared code.** Audit all B+C1 headers and callbacks
   against actual consumers. Prefer SDK declarations and direct native
   calls. Remove unused declarations, test-only production entries and
   redundant forwarding. Check remaining duplication with service dispatch,
   mapped paths, network conversions and presentation. Preserve required
   layer boundaries, VM path rules, wire layouts and XP ABI. Recheck P9
   dispositions before changing any retained subset.
7. **P7 reconciliation and delivery.** Implement verified reductions and
   document each rejected simplification with its caller, incompatible
   behavior or measured cost. Register missing focused cases in existing
   suites. Run the applicable [layered Large delivery](../rules/EXECUTION.md#mandatory-host-delivery-entry)
   for both CPUs, verify both publications and hashes, then verify the
   scoped commit and remote sync.

### Seven quality checks

Use the [seven component criteria](../history/m0-t505-closure.md#seven-criteria-for-each-component)
for each affected owner. Keep the [current coding review](../rules/CODING.md#six-areas-of-code-review)
in the same evidence record, with defensive checks and size reported
separately. Record findings, changes, recheck results and remaining risks.

| Area | Required evidence |
| --- | --- |
| Performance | Verify output first. Compare affected workloads with matched inputs, CPU time, elapsed time, memory and variation. |
| Cyclomatic complexity | Compare peaks, totals, nesting and repeated decisions including new helpers. |
| Components and files | Check ownership, cohesion, names, fragmentation, build lists and retired references. |
| Code simplicity | Remove duplicate state and guards. Verify failure recovery and cleanup. Report source, image and section deltas separately. |
| Dependencies | Trace actual calls, includes, providers and runtime bindings. Check changed edges, depth and dependency direction. |
| Source and test correspondence | Map retained contracts to registered tests with independent expectations, including error and lifetime cases. |
| Execution efficiency | Separate build and test timings from runtime results. Check unnecessary rebuilds, repeated setup, waits, isolation and cleanup. |

Report each batch by component, B+C1, project total and mirror points
and lines against S17 and S12. Keep C2, guest and wire unchanged. No
increase in combined B+C1 lines or scored strict C1 differences. Both
total src and B must decrease. C1 alone may grow. Do not extend the
S17-only relocation allowance.
Count generated and supporting code once. Give no credit for moves,
compressed formatting, hidden implementations or reduced test coverage.

## Original baseline and target

[T501](../history/m0-t501-closure.md) reduced the physical total from
107332 to 94309. Its [ledger](../etc/evidence/t501-s15-prestudy.md)
records rejected alternatives and behavior that a replacement must preserve.
Reopen those decisions when the proposed boundary or evidence differs.

At b48455a66 the same census on the Git archive and worktree agrees on
files and lines. Exclude README names, count physical text lines with
splitlines and count binary files as zero lines. Report bytes separately.

| Layer | Files | Lines | Git bytes | Working bytes |
| --- | ---: | ---: | ---: | ---: |
| B, src/compat | 411 | 39575 | 1722144 | 1722172 |
| C1, src/non-mvdm | 196 | 54224 | 1765132 | 1765132 |
| Combined | 607 | 93799 | 3487276 | 3487304 |

The original second attempt targeted at least 46900 net lines removed and at most
46899 remaining across both layers. Keep the denominator fixed. Charge
all new replacement code once, including adapters, out-of-layer additions
and generated equivalents. Give no credit for moves, reformatting, comment
removal, hidden build variants or deleting tests. Reconcile measured
physical change and credited savings separately. Track the C1 mirror
baseline of 201 points / 980 lines and C2 2709 / 7142 from
[T508](../etc/evidence/t508-dword.md). Preserve guest inputs. At S2 the
approved additional C2 differences were the bounded S2 x87 changes below
and one physical WORD read at XP ccpusas4.c line 615. The owner reopened
S2 for [variant D](../etc/evidence/t510-s2.md#reopened-s2-physical-word-experiment).
The owner then approved [S3 P6](../etc/evidence/t510-s3.md#s3-p6-physical-ram)
to extend that exception to same-page RAM WORD stores and share the
predicate across both widths. Keep cross-page and device dispatch.
Account for them separately from the Compat and non-MVDM reduction.

The owner approved S3 P15 for a one-line graphics cadence change subject
to local Win95 and Me evidence. Charge the C2 increase without reduction
credit. Preserve the CPU, timer, mode-change delay and input path.

The owner authorized S3 P16 to correct WinMM refill and completion in
the Sound Blaster host mirror, including startup continuity in Full.
This is a correctness exception with no reduction credit.

The owner reopened S3 for P17-P22, limited to the Sound Blaster
DSP, its WinMM output boundary and tests. Retain WinMM. Prioritize
correctness, then XP fidelity and then read-only SoftPC alignment.

## Owner-approved order

The [S1 audit](../etc/evidence/t510-s1.md) is closed. The x87 exception
occupies S2. The [remaining sequence](../etc/operations/t510-reduction.md)
starts with build and test efficiency at S3, then native EDIT at S4. Preserve the S1 baseline and record each
admission in [Current](../states/CURRENT.md).
After S16 production adoption, complete [S17](#s17-cross-component-consolidation)
before [S18](#s18-compatibility-state-and-code-quality).

## S1 architecture audit

Start with one end-to-end responsibility per entry. Record its production
callers, owner, data lifetime, mandatory XP result, equivalent modern API,
remaining translation, duplicate state and tests. Include dynamically
resolved exports, assembly and generated consumers. Identify which entire
interfaces can disappear when an intermediate owner is removed.

1. Trace the retained USER, Edit, dialog, WOW object and callback paths.
   Verify guest-writable storage, handle identity, undo, nested callbacks,
   focus and mnemonic behavior before crediting a native replacement.
2. Reconcile SDK and public declarations with actual x86 and x64 layouts.
   Review NT, network, VM and console services for repeated translation or
   redundant ownership. Keep VDM contracts without a system equivalent.
3. Rank direct Windows calls first, then minimal XP conversion in Compat.
   Apply existing owner decision thresholds per service. Account for
   tests and production symbols separately and avoid double counting.
4. Report the measured baseline, feasible range, rejected candidates
   with counterexamples, and an ordered plan for later S packets. Each
   proposed slice must name affected layers, CPU profiles, positive and
   negative tests and applicable delivery gates. No production slice is
   admitted by this plan.

The reduction is a stretch goal. Preserve working behavior, support
boundaries and regression coverage. Explain any shortfall with evidence.

## S2 x87 status reads

The owner approved a narrow XP mirror exception following the
[T502 experiment](../etc/evidence/t502-runtime.md#physical-ram-and-x87)
and the [T508 delivery model](../etc/evidence/t508-dword.md).
Use SoftPC c3adc79f81f698238ece7e774653bc595b4d905a as the comparison
revision under the [source policy](../etc/operations/policy/source-policy.md).

1. Match the two fpu.c changes in PostCheckOUP and CheckOUPForIntel
   byte for byte where possible. Sample the sticky flags once per result.
   Check the host flag mapping against the existing MSVC _statusfp path.
   Retain unrelated exception consumers and avoid cross-operation caching.
2. Verify overflow and underflow adjustment, precision, pending exceptions,
   masks, rounding and clearing on SPC386 and SPC486. Carry the T502
   semantic cases into permanent CPU coverage and exercise real guest
   floating-point operations. Keep timing out of correctness assertions.
3. Compare the final hunks with SoftPC, justify every divergence and
   register the XP point and line deltas. Report physical size, local
   timing and application measurements separately. Complete layered Large
   verification and dual publication before closure.
