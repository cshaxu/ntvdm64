# T489 S1 admission — retained runtime issue reconciliation

Owner2026-12-03 closes T488 and requests admission of the next queued task.
T489 owns the five issues in the retained-runtime-bug proposal. Ordinary Mode.
Baseline main e2dcaa71e and unchanged accepted T487 product package.

## Finite first packet

S1 establishes current status in the proposal's existing order:

1. Native Shell nested catch/resume diagnostic versus direct native control.
2. sevid019 odd-target full-copy result, previously28/56 failing oracle cases.
3. DOS DIR malformed timestamps and parameter-error report.
4. DOS4GW1.97 long-PATH overflow, historically attributed to original guest.
5. COMMAND environment allocation/released-INIT data, historically attributed
   to original guest; recheck attribution against current XP guest identity.

Historical findings are leads, not five newly confirmed current product bugs.
For each: recover negative/control evidence, locate the current source and
package owner, check subsequent fixes and select the narrow valid reproducer.
Then classify current project defect, superseded issue, original-guest boundary
or unresolved evidence. Non-reproduction alone does not disprove attributed
historical defects. Do not repeat obsolete runners or use historic PIDs.

Repair only demonstrated project defects in their existing owner. No guest
patch/rebuild, silent environment truncation, injected /E:, forced DOS=HIGH,
CPU/allocator special case or fabricated success. A guest-boundary remedy
outside existing approval requires an explicit design decision.

## Progress, verification and closure

Admission:0/5 current dispositions complete,0 product files changed. Existing
source/evidence is not newly executed acceptance. Start with the Shell row,
then proceed in the listed order; record each item's owner, control, actual
result and next action without creating a parallel backlog.

Targeted tests follow changed owners. Production deliveries use cached full
build, dual publication, related checks, commit and push, with Full at applicable
production-file checkpoints and S closure. No Full for admission or unchanged
source. The final five-row table must distinguish verified repair from explicit
remaining boundary. Scope does not include unrelated TODO or accepted gaps.
