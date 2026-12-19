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

Remove control consumers before evaluating their private infrastructure.
RAP has no dependency on the USER chain. Keep it after that chain so
the USER observations and field audit stay together. Do not add estimates
for full replacements to the incremental alternatives they supersede.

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
