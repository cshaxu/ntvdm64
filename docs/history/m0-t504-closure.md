# M0 T504 closure

[Results and decisions](../etc/evidence/t504-mirror.md), 5a4c5abc1, Large t504s1a.
Package 0D1B2A9C-B205-41FA-B650-7D063C9DB5A3. Eight charged changes removed. The two synchronized registers retain all remaining differences.

## Historical plan



Use SoftPC revision `5afc8de023b7d9103b0b879c6347c1ecfc435791`,
`docs/rules/CODING.md`, “XP production reachability”, as the review method.
The criteria below are self-contained. No sibling checkout is required.
Follow local [source policy](../etc/operations/policy/source-policy.md),
[protected-source approvals](../rules/CODING.md#explicit-approval-for-protected-source)
and [mirror accounting](../rules/CODING.md#original-mirrors).

### Reconstruct the complete inventory

Freeze admission revision, pinned upstream identities, supported builds and
test registrations. Recompute differences from actual sources and reconcile
the existing main register and pending list in both directions. Include
previously approved, reduced, unregistered and test-only sites, headers,
build-selected variants, adaptation templates and generated-source inputs.
Inspect adjacent adapters and build substitutions for displaced differences.
Cover immutable guest inputs by provenance and identity checks only.

Keep raw upstream, selected subset and local edits distinct. Apply the
MVDM-host rules to its physical sources and count C-VID template edits once.
For non-MVDM preserve the authorized ordered-subset treatment of pure
omissions. Never restore unused bodies merely to improve raw diff counts.
Trace both SPC386 and SPC486, width and configuration variants, dispatch
tables, callbacks, exports and actual downstream consumers. A registration,
linked symbol or direct test alone cannot prove production use.

### Test necessity before minimality

| Ground | Evidence required for a retained change or inseparable group |
| --- | --- |
| L1 Build and ABI | Identify the active toolchain or host constraint, affected targets, type, binding or calling convention and the failure with the original contract. |
| L2 Supported product contract | Name the production caller, supported feature and exact state or execution point required. |
| L3 Hardware correctness | Supply a reachable input, independent expected hardware result and original counterexample. A guest crash is unnecessary. |
| L4 Guest-visible defect | Trace a reproduced failure to its cause and show the original and corrected outcomes under matched conditions. |
| L5 Performance or stability | Supply repeatable, material improvements on real supported guest workloads with correctness checks, samples and variability. A microbenchmark alone is insufficient. |

For each site record the path, original owner, caller chain, applicable grounds,
evidence and decision. Investigate both producer and consumer when restoring
the original exposes a failure. Remove unreachable local changes, incidental
rewrites and obsolete workarounds. Record dormant defects and the prerequisite
for admitting a new caller. Preserve reachable behavior and independent tests.
Use existing host services or a minimal conversion at the true owner when
needed. Do not transfer equivalent edits to a wrapper to reduce a count.

### Completion

Recheck the smallest implementation for each justified change. Minimize
effective sites first and added plus deleted lines second. Fix in-scope
findings within the authorized boundary. Resolve outstanding decisions before
claiming complete coverage. Retain evidence of partial reductions and update
the existing ledgers only for actual changes. Report opening, removed, added
and closing sites, mirror line deltas, physical file and line totals by owner,
and adapter costs separately. Reconcile totals and document zero-change cases.
Run focused production-boundary regressions and the applicable final layered
Large delivery under [execution rules](../rules/EXECUTION.md).
