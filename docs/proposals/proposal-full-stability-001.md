# Full regression stability

Scope for the [active packet](../states/CURRENT.md). Preserve the existing
[execution rules](../rules/EXECUTION.md) and [environment requirements](../../test/environment-requirements.json).

## Baseline

Seven of the last ten main-tree Full checkpoints needed gate retries.
The sample covers T497 S18 through S26 and [T498 main](../etc/evidence/t498-main-results.json).
The last five all needed retries. S22 also had a preparation failure before
gate execution. Keep [independent S12](../etc/evidence/t498-s12-costs.md)
separate. These observations support several hypotheses, not one proven cause.

## Investigation order

1. **Runtime isolation.** Reproduce the main Sol options collision with
   concurrent private packages. Trace requested and actual package IDs,
   broker lifetime and ownership from creation through cleanup. Compare
   [Sol](../../test/integration/verify-wow-sol-options.mjs) with
   [runtime staging](../../test/integration/observation/runtime-package.mjs)
   and the live VDD case. Distinguish equal identities from an unreadable
   identity during exit. Verify independent runs coexist while real conflicts
   remain rejected and foreign sessions survive. Test any change against
   the original failure before applying it to adjacent callers.
2. **Build preparation.** Check all Ninja and CMake writers, including addon,
   bootstrap and guest-copy callers. Exercise concurrent warm and cold starts,
   option changes and failed configuration. Reuse the existing per-graph
   lock where applicable. Require independent graphs to keep overlapping.
3. **Audio.** Separate setup, guest playback and capture. Compare isolated
   and parallel Win31 and Win95 WAV and MIDI observations, endpoint state,
   ordered tone windows and timestamps. Retain negative controls for missing
   or reversed tones. Isolate only demonstrated shared resources.
4. **Exit and retirement.** Trace the historical FAT desktop exit and
   no-I/O frontend peer retirement independently. Distinguish a missing
   observation from a process that actually remained alive. Preserve
   exit and cleanup assertions. Escalate confirmed product defects separately.

## Acceptance

Use the [audited units](../../test/support/unit/verify-audited-unit-checkpoint.mjs)
and [Full runner](../../tools/audit/Invoke-ProductVerification.mjs). Freeze the
host and addon hashes, test code, configuration, fixture inputs and gate set.
Reference one matching complete SPC386 and SPC486 unit receipt across the
three runs. Start each Full separately with its own evidence directory and
fresh private copies. Run the normal concurrent lanes without OnlyGates.

Require three consecutive complete first passes, each with 37 distinct
integration successes. Count preparation, environment and cleanup failures
even when no gate receipt was produced. Record blocked environments separately.
A failed start breaks the streak. Use targeted retries for diagnosis only.
After correction or input changes begin a new qualification series. Preserve
all attempts and compare wall time and parallel overlap with the baseline.
No automatic retry, longer wait, reduced workload or blanket serialization
can satisfy this criterion. Document unconfirmed causes and residual risk.
