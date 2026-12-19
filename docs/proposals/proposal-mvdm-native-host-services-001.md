# Restore MVDM behavior through modern Windows services

Admitted as M0 T501 for audit and design. See [Current](../states/CURRENT.md).
The [audio investigation](../history/m0-t500-s18-closure.md) supplies
initial controls. Recheck the actual product graph at admission.

## Decision rule

Apply the [minimum Windows host](../rules/ARCHITECTURE.md#minimum-windows-host)
to all provider and SDK replacements, including generated bindings.

Preserve original MVDM ownership of guest behavior. Prefer calling the
host OS directly through the original ABI. If direct use fails, evaluate
the smallest Compat adapter that preserves the required behavior.
Compare its production source lines per service with the corresponding
locally compiled non-MVDM implementation. For adapters of up to 500 lines,
the limit is 100% of that implementation. For larger adapters it is 50%.
At or below the applicable limit, switch once equivalence is proven.
Above the limit, report both options and await the owner's decision.
Document any unresolved equivalence or size question for review before
retaining a local implementation.
Require separate source-policy review before any import. Justify each
remaining custom service by a concrete consumer and failed alternative.
Avoid duplicate backends, shadow state and generic forwarding layers.

## Proposed sequence

1. Audit all non-MVDM packages against source, actual release commands,
   objects, maps, exports, indirect dispatch and consumers. Resolve
   duplicate basenames, renamed objects, generated inputs, tools, resources
   and optional configurations. Include dependent Compat code and tests.
2. Use Sound Blaster as the first end-to-end experiment. Try the MVDM
   WaveOut chain with the installed WinMM and real headers. Preserve
   dynamic load order, guest physical DMA, decrement and wrap, CCPU
   ownership, P5 polling cost, mixer, reset, IRQ and EOI semantics.
   Compare DOS and Win95 MCI, audible tail, continuous auto-init playback,
   repeated device teardown and failure on both CPU profiles. Decide the
   single playback path only after comparing to the working package.
3. Reduce non-MVDM to the connected XP subset.
   Remove dead units and inactive branches with their obsolete guards,
   placeholders and line compensation. Restore displaced implementations
   to original C1 owners and remove layering-only bindings. See the
   [scope and baseline](../etc/evidence/t501-s3.md). Keep the MVDM-host
   accounting, source and conditional rules unchanged.
4. Compare whole RTL environment lifetimes and error conversion including
   per-thread status. Test explicit and inherited blocks, drive entries,
   ordering, resizing, deletion, Unicode and rollback. Never mix allocators
   or mutate the host process environment as a guest substitute.
5. [Remaining service audit](../etc/evidence/t501-s5.md). First qualify
   direct NTDLL scalar, heap and string calls and remove test-only XP
   dependencies where their contracts survive. P1 is design only.

### Candidate sequence after S5

These are review boundaries, not admissions. Apply the decision rule per
service. Skip a change where a required historical owner has no equivalent.

| S | Boundary | Evidence required before removal |
| --- | --- | --- |
| S6 | Unused source, headers, publishing templates and font inputs | Consumers including tests, generators, packaging and alternate CPU profiles |
| S7 | Layer-aware build and test governance | Reuse unchanged inner build inputs and exclude their own tests before building fixtures |
| S8 | Base client classifier and capture helpers | Matched launcher outcomes and private RPC payload ownership |
| S9 | Redirector, NetAPI and RAP | Packed DOS offsets, sizes, translation and error results |
| S10 | WOW bitmap and drawing primitives | DIB formats, pixels, palette, resources and DC lifetime |
| S11 | WOW text and controls | DBCS, geometry, redraw, message order, guest state and a decision for each control below |
| S12 | P2 headers, Windows SDK substitution, generators and retained core. P3 WOW clipboard OLE descriptors | Separate unused and SDK savings, ABI, consumers, guest round trip and failure ownership. One combined Large. |
| S13 | Final C1 and Compat symbol cleanup | Retained consumers, exclusions, both CPU maps and Large |
| S14 | [Build performance after cleanup](#s14-build-performance-after-cleanup) | Measured build costs, correct invalidation, equivalent products and Large |
| S15 | [Compat necessity audit](#s15-compat-necessity-audit) | Joint baseline, SDK substitutions and removal of redundant adapters |
| S16 | [WOW objects and lifetime](#s16-wow-objects-and-lifetime) | Establish one owner per state and retire duplicate USER machinery |
| S17 | [MVDM host adapters](#s17-mvdm-host-adapters) | Consolidate VM, registry, memory and console services |
| S18 | [Win16 Edit](#s18-win16-edit) | Test native editing against direct memory writes, undo and callback order |
| S19 | [Win16 dialogs](#s19-win16-dialogs) | Test native dialog management separately from Edit |
| S20 | [Historical services and final accounting](#s20-historical-services-and-final-accounting) | RAP, NetAPI, VDM, remaining headers and joint reduction report |

Prune newly orphaned declarations with each producer. Do not
move code solely to empty a directory. For each product
change, verify results, side effects, lifetime and failure behavior and
record both mirror and physical costs. Use normal delivery gates.

Do not infer removability from a matching export or from absence in one
map. No guest binary change, cross-repository build dependency or blanket
authorization to replace private historical semantics.

### S11 exit criteria for WOW controls

Audit Button, Edit, ListBox and ComboBox separately, including their
window procedures. For each family, identify the actual WOW callers and
test direct USER32 reuse first. If it fails, evaluate the smallest Compat
adapter under the decision rule above. Record the chosen path, the
observed incompatibility for each rejected alternative and the specific
Win16 behavior requiring any retained XP code. A DrawTextEx replacement
alone does not complete this review.

Verify representative Win16 interactions for each family. Check message
and callback order, focus, destruction and guest state, plus selection,
owner-draw, DBCS, layout and repaint where applicable. Remove superseded
implementations and their unused declarations together.

### S12 P2 exit criteria for headers and generators

Review every remaining C1 header down to individual declarations. Use
Windows SDK declarations wherever the required ABI and semantics match.
Check widths, packing, offsets and calling conventions. Keep only the
ordered XP subset needed by verified consumers. Remove unused types,
structures, macros, prototypes and inactive branches even in headers
that remain included. Preserve required guards and configuration choices.

Complete two disjoint passes against the accepted S11 tree. First
remove unused definitions and their orphaned dependencies. Then replace
every remaining compatible declaration with its Windows SDK provider.
Delete fully replaced headers and trim partially replaced headers to the
required private subset. Check SDK declarations under different header
names too. Repeat the dependency sweep after substitutions. A same-name
match, a successful include or a syntax check alone cannot qualify a cut.

For each group record the XP ranges, SDK version and provider, actual
include resolution, affected profiles and consumers, and the reason for
any retained declarations. Check macro values and side effects, version
guards, type layout and calling convention, resource and assembler inputs,
and the behavior of generated outputs. Use the decision rule above for
any necessary Compat code. Do not duplicate SDK declarations in Compat.

Report the baseline, post-pruning and post-SDK file, line and byte counts
for C1 headers and all C1 sources. Account for new adapter costs and
mirror changes separately. Count each source range once. Separate verified
removals from conditional estimates and unresolved candidates. Recheck
both CPU profiles and all affected x86 and x64 consumers before closure.

Trace direct and indirect uses across supported profiles, tests, tools,
resources and generated inputs. Remove obsolete generators, inputs and
build rules. For each retained private declaration group or generator,
name its consumer and explain why the SDK cannot supply its contract.
Verify the dependency graph and release maps in Large. Report C1 header
file and line counts before and after separately from mirror differences.

### S14 build performance after cleanup

After S13 is accepted, admit S14 before closing T501. Use the accepted
S13 revision as the baseline. Reduce host build time without changing
product behavior, mirror sources, dependency correctness or test coverage.
Keep the existing build, test and delivery entry points.

Use the S13 investigation as leads. The local
`build/delivery-t501s13a/times.txt` recorded 411 seconds for product
build before the addon step failed. That run was not a successful delivery.
The x86 worker graph recorded 422 compilations and 422 object copies.
Its dependency data linked 420 of those compilations to ntkeapi.h.
The six-file S11/S12 sample showed less preprocessed text but no clear
compile-time gain. Recheck on the accepted tree. Do not treat summed
parallel durations, duplicate Ninja output paths or lifetime cache
statistics as wall time, compiler invocations or per-run hit rates.

1. Establish a reproducible baseline with CMake and CTest 4.4.1. Fix the
   machine, toolchain, profiles, job count and workload. Measure no-op,
   single-source and shared-header edits, then equivalent cold and warm
   builds in isolated benchmark trees with private caches. Preserve the
   shared build and cache. Separate configuration, compilation, object
   copies, archives and linking from staging and test time.
2. Trace repeated CMake generation through ConfigureProduct.cmake, outer
   and nested Ninja graphs and manifest dependencies. Remove redundant
   work while retaining regeneration for real changes to sources, tools,
   flags, generated inputs and manifests.
3. Audit worker/targets.cmake under tools/build. Prefer consuming native
   object outputs directly where possible. Preserve archive membership,
   input order, names required by consumers, maps and provenance. Check
   other graphs for the same per-object copy pattern.
4. Measure cache hits, misses and launcher overhead per run. Trace missed
   reuse to concrete inputs. Check header changes and restoration against
   fresh output. Never weaken invalidation or reuse stale SDK objects.
5. Assess narrower forced includes by profile and evaluate precompiled
   headers only where measured savings justify the complexity. A blanket
   removal of forced nt.h failed in nt_com.c during pre-study. Preserve
   ABI, macros, packing, include order and both CPU profiles.

Repeat matched measurements and report medians, variation, actual
compiler launches, unique outputs and critical-path costs. Verify that a
no-op rebuild does no unnecessary work, edits rebuild the correct
consumers and restored inputs produce equivalent outputs. Explain any
binary differences. Keep only demonstrated improvements. Document rejected
changes and residual costs. Apply [layer selection](../rules/EXECUTION.md#layer-selection)
and complete Large through `tools/delivery.cmd` before closure.

### Joint reduction target for S15 through S20

Aim to halve the combined production text of B (Compat) and C1
(non-MVDM). The [accepted S13 census](../etc/evidence/t501-s13.md)
at 0611139e2 measured 41468 and 65864 physical lines respectively.
The combined baseline is 107332. Target at least 53666 net lines removed
and at most 53666 remaining after charging replacement costs. The planning
split is 24666 B and 29000 C1. Only the combined result determines whether
the target was reached. Reconcile any S14 changes separately at S15 entry.

The following disjoint research budgets total 54000 potential net lines.
They test feasibility. No row authorizes removal or establishes savings.

| Baseline family | Lines | Net reduction sought | Lead review |
|---|---:|---:|---|
| C1 public tree, including private declarations | 16837 | 13000 | S15, reconcile S20 |
| C1 ntuser headers outside Edit and dialogs | 9286 | 7000 | S16 through S19 |
| C1 Edit and B WOW Edit | 13971 | 10000 | S18 |
| C1 dialog manager and B WOW dialogs | 5884 | 4500 | S19 |
| B WOW window, class, menu and object graph | 11536 | 6500 | S16 |
| Remaining C1 ntuser | 8741 | 5000 | S16 through S19 |
| C1 ds including XactSrv and Netlib | 5108 | 3000 | S20 |
| All other B including WOW task services | 27741 | 5000 | S15 through S20 |
| C1 Base, VDM and remaining inputs | 8228 | 0 | S20 |
| Total | 107332 | 54000 | S20 |

Freeze a file ledger before implementation. Use S13 text exclusions.
Within C1 ntuser assign stems starting with ed, then dlg or dmmnem,
then remaining headers, then other files. Within B assign WOW stems
containing edit, then dialog, then window, class, borrow, menu, object
or page_domain. Assign all other files to the remainder. These buckets
only reproduce the estimate. Use actual consumers to decide ownership.

For every S report B and C1 physical files, lines and bytes before and
after, plus XP mirror point and line deltas for C1 and C2 separately.
Count shared cuts once when their last consumer disappears. Charge new
production code in other layers, generators and bindings to the service
that needs it. B and C1 additions already appear in the census. Give no
credit for moving code, hiding it in generated output, dropping comments
or compressing formatting. Report measured savings separately from
projections and blocked candidates. Reforecast the remaining gap after
each S. Do not trade guest semantics, minimum host support, mirror rules,
the per-service decision rule or test coverage for a line target.

### S15 Compat necessity audit

After S14, rebase the [independent inventory](../etc/evidence/t501-s15-prestudy.md)
on the accepted source and maps. Review each Compat implementation,
declaration and generator with its consumer. Identify who owns state,
which XP behavior is missing, and why the real provider cannot be called
directly. Check indirect, generated, assembly and test consumers.
Separate unused code, redundant forwarding, representation translation
and state that has no equivalent host owner. Record exact deletion ranges,
replacement sites, net line costs across layers, mirror impact and
behavioral gates. Resolve simple removals here and assign architectural
changes to S16 through S20 without double counting.

Prioritize complete provider substitutions across both layers. For each
state identify its creator, writers, readers, aliases and teardown path.
Test SDK replacements for public-tree declarations against the S12
criteria above. Begin with ntrtl.h, userenvp.h, shimdb.h and SMB headers.
Verify types, packing, calling convention, include order and both CPU
profiles. Preserve the nt_vdd.h counterexample. Review generated GDP
offsets and SAS branches under the external carrier policy. Keep their
conditional savings separate until provenance and all consumers pass.

### S16 WOW objects and lifetime

Trace WOW32 callers through C1 USER, B bindings and guest page reads.
Test USER32 as the authority for current window, class and menu facts.
Remove redundant caches and graph traversals where native queries suffice.
Preserve guest-readable WND and CLS layouts, pinned historical identities,
short handles, task scheduling and ownership through nested callbacks.
Verify handle reuse, reentry, destruction, task exit and observation cost.
Review thread-pool clock publication with drain before guest unmap.
Delete orphaned USER declarations alongside the final consumer.

### S17 MVDM host adapters

Trace mapping, drive and directory isolation, native and WOW registry
access, console transport and VM text ownership. Test the S15 enumeration
and token projections against real callers. Preserve overlay ordering,
buffer sizes, recursive provider operations and independent token leases.
Check two VMs, raw memory access, console handoff, final output and
disconnect. Keep only translations that the selected host cannot provide.

### S18 Win16 Edit

Reproduce the [S11 counterexamples](../etc/evidence/t501-s11-prestudy.md)
before replacing XP behavior. Try USER32 first, then isolate the minimum
Win16 movable-memory and undo adapter. Test whether native layout,
painting, selection, scrolling and input can be reused independently.
Require the X and Y direct-write cases to preserve distinct undo results
without extra notifications. Check single and multiline controls, DBCS,
word breaks, reentry, focus and teardown. Reject duplicate editing engines.
If full substitution fails, record the smallest retained dependency chain
and still remove independently proven helpers and bindings.

### S19 Win16 dialogs

Evaluate USER32 creation, modal loops, message navigation, focus,
default buttons and teardown independently of the Edit outcome. Translate
Win16 templates, handles, resources and callback arguments only where
needed. Verify modal and modeless dialogs, nested callbacks, tab order,
mnemonics, owner enablement, cancellation, failed creation and destruction
with the accepted controls. Retire the corresponding C1 functions, B
adapters and private declarations together.

### S20 Historical services and final accounting

Trace DOS RAP requests through XactSrv and Netlib to modern NetAPI.
Replace native-service work where equivalent. Verify segmented pointers,
descriptor packing, DBCS, partial buffers, enumeration and legacy errors.
Recheck remaining VDM, NT and network headers, including the S15
relative-path ABI case. Preserve BaseSrv and guest VDM responsibilities
that have no modern provider. Repeat the orphan scan across both layers.

Reconcile the ledger to the final tree and report the actual reduction
percentage, remaining distance to 53666, retained services and concrete
counterexamples. If the target is missed, present the gap and alternatives
for owner review before closure. Apply the repository layer selection
rules and run the applicable Large gates through `tools/delivery.cmd`.
