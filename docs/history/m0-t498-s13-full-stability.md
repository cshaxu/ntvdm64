# M0 T498 S13 Full regression stability

S13 closed 2026-12-16 on main. The owner subsequently [closed T498](m0-t498-closure.md). This records the admitted scope and the final review under the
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
   Sol (`ed8cc08592:test/integration/verify-wow-sol-options.mjs`) with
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

## S13 disposition

The [receipts](../etc/evidence/t498-s13-results.json) include gate start,
duration and cleanup in milliseconds, failed attempts, native controls,
worker audio metrics, MCI timing and retirement observations. The base was
c04b874ed. No product, original installation, public release or mirror changes.

| Full attempt | First pass | Wall seconds | Outcome |
| --- | ---: | ---: | --- |
| run1 | 28 | 567.320 | Modern EDIT failed, eight unreached |
| q1 | 37 | 627.829 | Superseded by q2 failure |
| q2 | 35 | 634.213 | FAT timeout, LFN unreached |
| qB1 | 37 | 614.965 | Superseded by qB2 failure |
| qB2 | 36 | 613.667 | Win95 MIDI failed |
| qC1 | 37 | 615.603 | First pass |
| qC2 | 37 | 603.631 | First pass |
| qC3 | 37 | 613.360 | First pass |

All three final runs used separate roots, the same 37 names, fresh guest
copies, default lanes and Full deadlines. Each used the original 13-image
package CE061DA4-0C5B-466E-A27A-9C0B893365A5 and the same audited 1076
SPC386/SPC486 unit results (269.567 s, 200 outside selection). Later edits
only affected integration paths. The runner omitted redundant unit execution.
Recomputed 6059 hashes covering tracked test, tools, src, release, accepted
runtime, unit receipt and five observers after the third run. The sorted
path-to-SHA256 map matched the pre-series digest. No automatic retries,
assertion waivers, endpoint configuration changes or extra deadlines.

### P1 and P2

A second physical copy with the source ID collided with a real listening
broker (PID 31676). A fresh ID coexisted with that same broker. The original
remained alive until the control owner shut it down. Sol, native Win16,
guest LFN, modern EDIT and DOS4GW now opt into independent identities.
Same-package handoff and byte equality controls retain their semantics.
An unreadable live broker identity still fails closed. No evidence attributes
every historical broker failure to an identity collision. EDIT exposed a
second dependency on PATH when refreshing the ID. Three CMD templates now
bind CMake at configuration. The reduced environment passed unchanged.

Concurrent ini, hash and w9xcore-sys-tests builds initially failed two
Ninja recompactions. All three passed with configure and build under the
existing graph lock. Addon configuration still recomputes source hashes.
Cold fixture and addon builds overlapped. A scratch run outside the permitted
Ninja root was rejected. Under the cache, wrong architecture rejected the
configuration and invalidated its stamp. Changed and restored options passed.
No extra lock around separate graphs or the Full runner.

### P3

Shared mix MIDI missed twice. A first process-loopback prototype passed
native playback but lost the Win16 output when targeting the Node ancestor
(audioCheck and direct control). Binding the unique staged worker passed
media, SB2 and both desktop cases. The observer uses the default device
mix format and Windows process loopback (Windows build 20348 or newer).
See the [Microsoft SDK example](https://learn.microsoft.com/en-us/samples/microsoft/windows-classic-samples/applicationloopbackaudio-sample/).
This proves rendering inside that worker tree. Physical speaker output and
routing across multiple devices remain unverified. Reversed and missing
notes were rejected. Correct notes played outside the selected tree yielded
zero audible windows.

qB2 completed all eight MCI operations. The square lead alternated strong
and weak 500 Hz windows. Native playback reproduced this without the guest.
The synth trial logs record program, bend where varied, process status and
per-window maximum of the two normalized powers. Exploratory runs stopped
capture after playback if incomplete. Calibrated GM ocarina at bend 8960
gave stable fundamentals with the Windows mapper. Both native and guest
messages changed together. Duration, note sequence, two consecutive 100 ms
windows, RMS, 40 percent energy and 4x discrimination are unchanged.
Each final Win31 and Win95 test retained both reopen cycles. Other MIDI
synthesizers were not tested.

### P4

The targeted follow-up to run1 saw DOS frontend loss return 5 during
startup. PID discovery alone did not prove an established shell. The fixture
now requires the observer's visible drive prompt within the original
participant budget before injecting loss. Four targeted gates then passed.
All 12 final fault cases returned 1067 and retired naturally. This test covers
an active shell. It makes no claim about failures before the prompt.

q2 left four real processes alive after both volume checks. A visible tray
control passed once without waiting. A responsive tray control still timed
out after writing the disk receipt. In an instrumented private copy,
frame 37 showed a Win95 Internat illegal-operation dialog over Welcome.
The pre-ExitWindows marker stayed FFFF. It can also remain FFFF on success.
The source registers INTERNAT.EXE at startup. A control synchronizing with
its Indicator window completed. The final probe uses WM_NULL only when
that window already exists and records the result. It never dismisses a
dialog, changes startup registration or retries shutdown. Require the actual
disk record and preserve it on failure. The three final sync flags were
0, 1, 0. Each guest exited under the existing known Win95 exit-one contract
with no survivors before cleanup. Neither the underlying guest crash cause
nor a causal cure for every timeout is proven.

## Six reviews

1. **Architecture.** Shared fixture graph ownership, worker selection at the
   private stage boundary and one activation per observer. The desktop runner
   adds one stage callback. Product call paths and ABI unchanged.
2. **Complexity.** Source counts across conditional blocks, no macro expansion,
   stripping comments and literals. Lines, peak brace depth and CC for audio
   wmain went from 146/6/70 to 161/6/72. Four COM functions add 51 lines,
   peak depth 3 and total CC 12. Retirement went from 67/4/51 to 78/4/57.
   Console main went from 1622/9/551 to 1631/9/557. Its existing size remains
   a maintenance risk. JS adds worker selection and termination checks.
   The disk probe adds one branch around a synchronous message.
3. **Defensive code.** Missing or ambiguous workers, inactive prompts,
   incomplete playback, mismatched records and surviving processes fail.
   Existing owner cancellation and stage cleanup remain mandatory.
4. **File organization.** Updated both observer callers, fixture link inputs,
   native templates and environment description. No duplicate runner.
5. **Size.** Tools +11/-9, tests +188/-47, no product code or image size
   delta attributable to S13. Test image section and resident-memory deltas
   were not measured. This work targets reliability.
6. **Measured performance.** Median 613.360 s, range 603.631–615.603 s.
   Gate time divided by wall time was 2.729, 2.726 and 2.705 compared with
   2.684 on the previous main first attempt (585.865 s plus a separate
   21.805 s retry). This is an overlap proxy. Runs were not alternating
   performance controls and establish no speedup.

Removed 31 verified scratch targets (18363 files, 583080578 bytes) after
extracting receipts. Retained main build caches and pre-existing work.
The owner requested removal of the merged T498 checkout. Verified zero
unique commits and no pending changes before Git worktree removal.
Only main remains registered. The branch was retained.
