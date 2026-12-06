# Main scalar performance resumption

## Scope and cause

After joint merge51fabe030, resume A-03 from its archived compact candidate.
Production sources and published package remain unchanged. The shared adapter
fixture still filled the retired add/remove callbacks; current canonical EMS
calls allocate/free. Its null callback failure occurred before scalar comparison.
Align the stub signatures and validate its fixed reserved32KiB test range.
This does not replace or change the original production allocator.

## Verification

Four existing adapter tests pass: two-owner EMS alias/release,131000 mapping
queries,32 commit/decommit cycles with524288 zero bytes, and allocation-failure,
full-cleanup-registry, repeated-release and handle-balance checks.
The lifecycle fixture requires its existing calloc/free injection definitions;
an initial ad hoc command omitted those defines and is retained as a harness
failure, not a product failure.

The current source projection compares2640 reads and88 writes with21025
assertions. It covers current high-address remapping/restoration, native EMS,
widths1/2/4, A20 and page/type boundaries. Queries2964 to2636 for this artificial
mixture are not a guest work estimate. Controlled providers and synchronous
execution do not prove arbitrary concurrent mapping lifetime equivalence.

[Results and all90 timing samples](main-scalar-resume.json) record five
alternating pairs for each of three address scopes and six modes. Each mode
executes ten million iterations. All checksums and frozen input hashes match.
Compiled x86/O2/MT projections do not use final product LTO or execute a guest.
Separate medians and paired percentage medians are both recorded.

Low-address word-read medians52.853 to70.814ms worsen; high ordinary word-read
147.636 to136.941ms and remapped word-read145.249 to115.972ms improve.
High ordinary word-write129.758 to84.066ms improves. Byte and cross-page costs
remain. Do not infer uniform guest acceleration or reject the candidate solely
from a cross-page result. Current whole-guest comparison remains open.

## Disposition and delivery

No W1/W2 production admission. No new cache, state machine or mirror change.
Time remains O(width), temporary space O(1), persistent allocations delta0.
Eligible word resolution calls2 to1; cross-page calls remain2.
Only the shared test header changes; relevant tests replace Full and product
publication for this test-only checkpoint. The joint P1 package is unchanged.
Next evaluate a bounded current guest comparison before proposing any mirror
increment, retaining original byte ordering and fallback semantics.

Raw inputs, commands, logs and CSVs remain in build/t491-scalar-main and the
[reproduction archive](main-scalar-resume.zip). Failed initial attempts remain
in that archive. No pending job remains from this checkpoint.
