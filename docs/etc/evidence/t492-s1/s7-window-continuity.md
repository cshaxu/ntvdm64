# T492 S7 Win3.1 window continuity

## Cause and ownership

The S6 runtime retired the NTCON frame during temporary SoftPC graphics
buffer release. The old worker called ResetConsoleState before unbinding,
and the compatibility console adapter sent VIDEO_TEXT even though the
guest still selected graphics. NTCON dropped the committed frame and its
KVM window. The baseline also captured a second retirement during a
post-resume graphics resize. Five DOSONLY=0 enhanced-mode EDIT.COM runs
with NTVDM64.386 reproduced window loss at both launch and exit. Native
EDIT.EXE never retired the frame in the corresponding five runs.

The SoftPC call site now passes the existing screen mode to the adapter.
The adapter drains the publisher and deactivates the retiring DIB before
the original buffer and handle disposal. A real text selection still
sends VIDEO_TEXT. NTCON keeps its own committed frame through release and
acquisition, detaches the previous channel's data and freezes the
existing Window input source until the next authorized connection commits
a complete frame and installs its mouse geometry. Binding alone does not
resume input. The next complete frame replaces the retained frame. A replacement allocation
failure publishes retirement and preserves the allocation error.

NTSRV retains authorization and lifetime ownership. Its existing Park,
Return Console and Final Close decisions drive frontend restoration.
The patch adds no NTSRV code or protocol operation.

The window controller's input hold represents one presentation fact: its
retained image still belongs to the preceding binding. It does not admit or
schedule a task. Existing modal holds are composed with it at the single
native freeze operation. A successful replacement frame clears the hold;
Park, Console return and destruction retain their existing cleanup paths.
Old channel buffers and publication rights are dropped at unbind, so keeping
the copied image cannot keep a worker buffer or old writer alive.

## Mirror accounting

| XP SP1 mirror | Non-excluded points | Non-excluded lines | Exclusions |
| --- | ---: | ---: | ---: |
| `nt_graph.c` before | 17 | 159 | 59 |
| `nt_graph.c` candidate | 18 | 161 | 59 |

Only the selected call in closeGraphicsBuffer changes. The line
replacement counts as one additional point and two changed lines.
The fixed original blob is `c23e8c4069f3fce478dfa6cf0b77f9fc1061a6a9`.
The paired mirror receipts are in
`build/w31-black-frame-side/s7-mirror-{head,candidate}/files.json`.

## Isolated acceptance

The baseline and candidate used copies of O:/W31 with the same guest
components. The instrumented repeat uses the production worker and an
NTCON rebuilt with event probes. Original guest binaries are unchanged.
The probe tracks the window object's lifetime and frame commit, not
individual screen pixels. Build and runtime products for this repair
were staged outside the regular hand-test installation.

| Case | Observed result |
| --- | --- |
| EDIT.COM, DOSONLY=0, enhanced with drivers | Zero retirements and zero observed window removals during launch and exit in the candidate run. Four binding transitions kept the existing Window visible. Launch released and reacquired the same channel. Exit released that channel and acquired a different one. |
| EDIT.EXE, same settings | Zero observed window removals during launch and exit. Menu and save witnesses passed. |
| DOSONLY=1, enhanced with drivers | Both EDIT.COM sessions had menu and save witnesses. No window removals were observed during either launch or exit. |
| Genuine graphics-to-text and return to the borrowed Console | The traced candidate cleared the frame on genuine display transitions outside the editor markers. The terminal path reported Park success. |
| Replacement DIB rejection | `verify-console-graphics-publication.mjs --build-root build/w31-black-frame-side/s7-graphics-publication` passed. It verifies final drain, no retirement on temporary handle close, frame retirement on replacement rejection and on genuine text selection. |

Raw comparison evidence is under `build/w31-black-frame-side`. The five
baseline results are in `repeat-comparison.jsonl`. In the candidate's
`s7-candidate` directory, `editors-marked` and `editors-dosonly1`
hold marker times and guest witnesses. Binary NTCON traces can be
decoded with `binding-comparison.mjs`. The editor witnesses did not
establish normal guest shutdown. The uninstrumented isolated package
and Full evidence are under `s7-release` and `full-final`, respectively.

## Final-package delivery and closure

After explicitly authorizing both publication destinations, the owner admitted
publication of package `EB51321D-A58B-4675-B206-18B687A93519`. The cached full
build passed; all thirteen host-image hashes match in assets/release and
O:/WINNT/SYSTEM32 (26 checks). O:/W31 and original guest files are unchanged.
The publication receipt is `build/w31-black-frame-side/publication.json`.

The final native graphics-handoff case passed: it preserves the HWND across
same/different connection bindings, releases held keyboard and mouse input,
prevents capture before replacement-frame publication, and retires the
window for real text and Park. Its receipt is
`build/w31-black-frame-side/s7-final-graphics-handoff.txt.console.txt`.

Full passed all 36 gates in one run against a snapshot of the exact published
bytes, under `build/w31-black-frame-side/s7-final-full`. The durable
[final receipt](s7-final-verification.json) preserves all gate results and
the matching thirteen-file identity. Earlier candidate results above are
supplementary and do not substitute for final-package acceptance.
S7 closes with this delivery commit; the following S8 is not started here.

The final-code editor repeats in `s7-candidate-final` passed menu and save
witnesses for DOSONLY=0 and DOSONLY=1. All eight launch/exit observation
intervals reported zero window disappearance. These are instrumented frontend
observations, distinct from Full on the uninstrumented published images.
The final input-source suite passed all fourteen cases, and retirement with
full deadlines passed all four DOS/native worker/frontend failure cases with
natural broker exit and no remaining owned runtime users. The architecture
gate checked 348 A/B objects across eight production build graphs.

The final binding audit found no invisible-window event in any of the eight
editor intervals. In the final DOSONLY=0 run, EDIT.COM changed channels at
both launch and return while retaining the window. Same-channel rebinding
is covered by the native final fixture and the earlier traced candidate.
No change to NTSRV, original guest, addons or the user's O:/W31 installation
was needed. The remaining mirror cost is one point / two diff lines, recorded
as X08367. No claim is made that a window-event trace is a recording of pixels.

## First painted frame follow-up

The original acceptance checked window lifetime. A later Win3.1 enhanced-mode
run captured a brief black screen inside the same Window during EDIT.COM
return. The unchanged worker also produced a black source frame during launch.
The compatibility publisher could capture a newly allocated DIB as soon as its
palette was installed, while its first paint had yet to occur.

The graphics adapter now waits for valid painted damage and the end of any
existing paint batch before it permits capture. Selection, palette install and
a paint split into multiple valid regions are covered by the existing graphics
publication fixture. It confirms that an actually painted black frame still
publishes. The original guest and the mirror baseline did not change
(0 non-excluded points, 0 lines).

Main-worktree cached full build passed. Package
888A5D82-727B-438F-AC61-394B932B04F3 was published to both release destinations
with all 26 host-image hashes verified. The graphics fixture and 253 audited
unit runs passed. In the released Win3.1 DOSONLY=0 enhanced-mode test with
MLTITASK enabled, the editor menu and save witnesses passed. Pixel capture
recorded 79 launch samples and 47 return samples. Both intervals held the
same KVM window and contained no sampled all-black source or displayed frame.
The unchanged-package return trace captured an intermittent black screen,
but did not capture its corresponding source frame.

Raw receipts are under build/t492-edit-return/main-delivery. This focused
delivery has one changed production file. It does not close S8 or claim a new
Full integration checkpoint.

## Capture-preserving handoff and full redraw

NTCON mutes content input at its existing Window input queue during a graphics
handoff. It retires the previous channel’s input, drops held keys and buttons
until released, and resumes after the successor frame and geometry are applied.
Native capture survives the handoff. Actual focus loss, Ctrl+Alt+M and modal
freezes retain their existing behavior. The NXVM sources and manifest are unchanged.

The graphics branch of DoFullScreenResume already returned after graphicsResize
to avoid copying text into the VGA planes (f49aab925). That also skipped the
original refresh request from copyConsoleToRegen. A new DIB has unpainted areas
until the software VGA repaints them. The existing graphics adapter can capture
after one valid local paint. The repaired branch requests a full VGA refresh
immediately before returning, reusing the existing palette and paint path.

Cached build and the graphics publication, native Window controller and
private Console handoff checks passed. Real Win3.1 enhanced mode, DOSONLY=0
and MLTITASK enabled, used the final staged package before publication.
One capture acquisition covered the entire EDIT.COM launch and return,
with 75 launch samples, 45 return samples and 279 samples across the full
interval. No sampled black frame, mouse release or window replacement.
The menu and save witnesses passed, and the installed Win3.1 input was unmodified.

Package 2027DE6D-B08A-4EF5-BB08-389A2362FF82 was then dual-published with 26 image hashes
checked. No Full integration run was required for this targeted delivery.
Raw evidence is under build/t492-edit-return/capture-final.

Against pinned XP SP1, nt_fulsc.c remains at 13 non-excluded points and
changes from 55 to 56 diff lines. Its 60 exclusions are unchanged.
The non-guest census is 1417 files, 878 byte-identical,
1180 identical after exclusions, 237 different after exclusions,
1761 points and 32662 lines. The file ledger also reconciles
the two previously unlisted footprints in this file, with only one newly added line.

## Win95 editor environment refresh

The owner’s O:/drivec/windows installation was copied and started on a
private desktop with an independent package identity. Both 749347e1f and
its preceding host package exited with 0xFF from the windowed DOS prompt
on O:/WINNT/EDIT.COM.

The worker stack identified RcErrorDialogBox(EG_ENVIRONMENT_ERR) after
cmdCreateVDMEnvironment returned FALSE. The absent-variable branch showed
ALLUSERSPROFILE with a zero-length value. The Win95 launch script emits
SET ALLUSERSPROFILE= when compacting the DOS environment. T490 S20 recorded
the same original XP failure chain for bare WIN after returning to DOS.

The original cmdSetEnvironmentVariable body and its return contract are
unchanged. AUTOEXEC environment replay accepts the requested deletion
when the name is already absent. Nonempty assignment failures still use
the original cleanup. The focused contract passed missing, repeated and
present deletions, empty existing entries, insertion and failed growth.

Cached build passed and the audited unit checkpoint passed 319 runs.
Win95 opened EDIT.COM and returned to the same DOS prompt. After exit, ECHO in the same window wrote the expected file. The fixture then requested Win95 shutdown and observed its known exit code 1.
Both published locations matched all 26 host image hashes for
package 3D0DF257-C1EB-446B-BB5E-93D4FBBD5741. Original installation hashes were verified.

Pinned XP SP1 cmdenv.c diff: 3 points / 17 lines to 4 points / 19 lines.
No #error or #line change. Non-guest census: 1417 files, 878 byte-identical,
1180 identical after exclusions, 237 different, 1762 points / 32664 lines.
Raw evidence is under build/t492-win95-editor-replay.
