# T500 host dependencies on addons and guest payloads

The [admitted proposal](../../history/m0-t500-proposal-host-addon-guest-coupling-001.md)
sets scope and acceptance. Only [Current](../../states/CURRENT.md) activates
a stage. Main owns integration. Reuse matching evidence from
[T499](../../history/m0-t499-closure.md). Supply the final dependency map to
the [whole-system review](../../proposals/proposal-whole-system-architecture-performance-001.md).

[S14 B2 delivery](../../history/m0-t500-s14-closure.md) supersedes the S13 transport.
[S15](../../history/m0-t500-s15-closure.md) removes the parallel payload registry
and its RPC field. Protocol 68 retains B2 and the existing guest drivers.

[S13 MLTITASK delivery](../../history/m0-t500-s13-closure.md) updates the B1 contract.

[S7–S12 disposition](../../history/m0-t500-s12-closure.md) supersedes earlier interface counts.

[S1–S6 decisions](../evidence/t500-audit.md) and [delivery](../../history/m0-t500-closure.md).

## Admission at a02193d2e

The [input snapshot](../evidence/t500-s1-admission.json) records Git and
XP identities, manifests, the two cached worker graphs and addon hashes.
The starting population is 2295 tracked paths from git ls-files src after
excluding src/addon/ and src/mvdm-guest/. This includes non-code files.
Trace excluded producers separately. Add selectors, exports and generated
inputs outside that list. The actual Ninja command for c_main.c on the
ntvdm.exe target selects SPC386 alone or SPC386 plus SPC486. Both
graphs also contain other fixture definitions. A global flag search
cannot establish the product selection.

Matched 13 host members at each release location, both manifests, 14
addon driver entries, 12 utilities, the ZIP digest and 72 guest file
records. Those checks establish identity only. The initial leads below
were rechecked in source. At admission, dependency classification and runtime
proof were open.

## Sequence and decision gates

| S | Investigation | Evidence required to advance |
| --- | --- | --- |
| 1 | Reconcile tracked sources with selected compilation, generation, linking and published symbols. Inspect indirect dispatch and data dependencies. | File totals, gaps, exclusions and a row per dependency with both endpoints, XP anchor, baseline behavior, risk and proposed control. No production changes. |
| 2 | COMMAND services 08h and 0Ah. Follow nt_bop.c through mvdm_vm_command_enter, callback registration, DOS child fallback and native completion. | Compare XP dispatch with and without callback registration. Check DOS and native children, failure, cancellation, stack and return ownership. |
| 3 | BOP B1. Separate original NIDDB dispatch from extension signature 0x4e544d56. Map operations 0 through 19 to actual MLTITASK and INSIGNIA callers, including missing callers. | Check non-extension fallback, privilege and unsupported operations, directory state, input, notification, wait, wake and concurrent VM teardown. |
| 4 | W9XLFN. Track worker ordinals 317 through 322 and dynamic lookups back to DEM and all other consumers. | Test Win16 and Win32 paths, encoding, 8.3 aliases, enumeration and PSP cleanup, preserving export names and ordinals. |
| 5 | Redirector and other findings. Compare non-NEC NETWORK_LINE 3 to XP 2, verify SP3 REDIR.EXE identity, registration, IRQ and asynchronous completion. | Verify reads and writes including error and teardown. Classify remaining payload assumptions. Use original NIDDB and environment projection as negative controls. |
| 6 | Reconcile all dispositions and validate the combined change set against the opening baseline. | Report affected Windows 3.x, 95, 98 and Me configurations, intact interfaces, residuals, XP point and line costs, test limits and handoff. Follow current Full reuse rules. |

## Review protocol

For each lead trace the producer, trigger, data or control transfer,
consumer, lifetime and cleanup before editing. Separate original XP,
general host adaptation, addon-private protocol, payload assumption
and unresolved provenance. Distinguish selected code, tests, comments
and inactive arms. A match on a filename or constant is only a lead.

Prefer restoring XP. If behavior depends on host state, preserve the
smallest proven host responsibility. Consider moving policy to its owner
only after checking compatibility, without duplicating the path or
editing guest binaries. Compare enabled, absent and incompatible cases on
disposable copies where applicable. Attribute failures to the producer,
consumer, binding, environment or fixture before making a decision.
Record limitations and unresolved cases. A failed reversal alone does
not justify retention. Track architecture, complexity, defensive code,
file organization, size and measured performance. No mandatory cut quota.
