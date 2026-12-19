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
| S15 | [Compat necessity audit](#s15-compat-necessity-audit) | Function and header ledger, consumers, replacement and net costs |
| S16 | WOW objects and lifetime | Trace registration, aliases, task ownership, borrows, reentry and destruction. Remove duplicate state only with equivalent lifetime and callback evidence. |
| S17 | MVDM host adapters | Verify memory mapping, registry, console and VM isolation against XP callers and native providers. Remove redundant translation and ownership. |
| S18 | Remaining XP USER implementation | Revisit Edit and dialogs with Win16 movable memory, undo, DBCS, layout, focus and notification order preserved. Retain counterexamples from S11. |
| S19 | Historical services and private headers | Trace RAP, NetAPI, VDM and NT declarations to their remaining consumers. Reuse supported SDK contracts, retire orphaned inputs and reconcile final physical and mirror counts. |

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
changes to S16 through S19 without double counting.

Across S15 through S19, explore reaching 25000 Compat and 40000 C1
physical lines. These are research targets only. Preserve behavior,
the minimum host, mirror constraints and the provider decision rule.
Moving code, stripping comments or compacting formatting earns no credit.
Measure both layers and any new consumer code at each stage. Use the
applicable delivery gates and record why each retained service is needed.
