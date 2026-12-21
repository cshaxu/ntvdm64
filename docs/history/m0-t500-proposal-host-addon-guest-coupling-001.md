# Host dependencies on addons and guest payloads

Closed as T500 on main. See [Current](../states/CURRENT.md) and
the [six-stage sequence](../etc/operations/t500-host-coupling.md).
This review precedes the [whole-system review](../history/m0-t507-closure.md#historical-plan).
Pass its findings to that review for reuse where the inputs still match.

## Objective

Identify host behavior that depends on a particular addon, guest program,
binary layout or release. Restore original XP behavior where possible.
Keep guest policy with its owner and expose only the host operations that
require host state. Preserve working configurations and published interfaces.

The initial static review at 3d6f57d57 was incomplete during concurrent file
moves. The sites below were located again at c04b874ed after the Windows 9x
rename. Rebuild the inventory at admission. These leads establish neither
runtime coverage nor permission to remove a working interface.

## Proposed order

1. **Inventory and attribution.** Follow the [source policy](../etc/operations/policy/source-policy.md).
   Freeze the revision, build selections, addon hashes and guest manifest.
   Reconcile every tracked non-addon production source, generated input,
   export and build selector against the active build graph. List excluded,
   missing and unexamined inputs. Trace both sides of each call, including
   signatures, opcodes, magic offsets, version checks, environment settings
   and file names. Separate test fixtures, comments and inactive code.
   Compare with XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 and record
   the original file, symbol and behavior or the gap in available evidence.
2. **COMMAND and VM services.** Start with MVDM-HOST-DIV-871 in
   [nt_bop.c](../../src/mvdm-host/softpc.new/host/src/nt_bop.c) and the
   [service selector](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/mvdm_vm_command_entry.c). Evaluate
   restoring original dispatch for services 08h and 0Ah. Trace the original
   BOP B1 handler separately from the [binding](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/mvdm_vm_binding.c)
   and [private operations](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/mvdm_vm_bridge.c) selected by
   0x4e544d56. Map each operation to MLTITASK.386 or INSIGNIA.386 callers,
   including directory instancing, notifications, input, waits and completion.
   Identify which side must own each resource and its cleanup.
3. **LFN interface.** Trace the six [original worker exports](../etc/evidence/t500-s23.md)
   used by [W9XLFN.DLL](../../src/addon/win9x-drv/w9xlfn/dll/w9xlfn.c),
   formerly LFNCMP95.DLL. Distinguish new bindings from original DEM algorithms.
   Check all consumers, ordinals, encoding, PSP ownership and search lifetime
   before consolidating or retiring any interface.
4. **Guest-specific constants and other findings.** Reconcile the non-NEC
   [NETWORK_LINE](../../src/mvdm-host/inc/vdmredir.h) value 3 with XP SP1
   value 2 and the shipped SP3 REDIR.EXE. Preserve the
   [callback evidence](../etc/evidence/t485-s1/s23-redirector-header-review.md).
   Verify the actual guest hash and registration before testing alternatives.
   Use original NIDDB dispatch and [environment projection](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/guest_environment.c)
   as controls against false positives. Apply the same review to new findings.

## Decisions and acceptance

For each site distinguish original XP behavior, a generic host adaptation,
an addon-private interface, a payload-specific assumption and unresolved
provenance. Record caller, trigger, owner, evidence, failure without the
change and disposition. Prefer original dispatch, direct reuse or moving
policy to the owning addon. Retain a necessary exception with its narrow
contract and regression test. Avoid moving the same branch to a wrapper.
No guest binary changes or new dependency on a reference checkout.

Compare baseline and candidate on disposable copies with the addon enabled,
absent and incompatible where applicable. Exercise original dispatch, DOS
and native child execution, concurrent VM completion, cancellation, input
and teardown, Win16 and Win32 LFN operations, and asynchronous redirector
read and write completion. Report Windows 3.x, 95, 98 and Me coverage by
affected path. Keep failures and untested combinations explicit. Withdraw
a failing change and retain the baseline pending review.

Deliver a reconciled inventory and before/after results under the
[six review areas](../rules/CODING.md#six-areas-of-code-review). Account for
remaining mirror differences and ABI dependencies. Follow the
[execution rules](../rules/EXECUTION.md) for verification and publication.
