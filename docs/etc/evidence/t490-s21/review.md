# T490 S21 mouse callback delivery ordering

Owner2026-12-05 reopened T490 after S20 closure and approved the main-tree
six-line repair and full five-step delivery. Implementation baseline is
89ad4fec8cd679e999f3ec954ef74be9050b9a53. Delivery verification is complete; P1 commit/push closes this packet.

## Cause and original contract

Win95 physically acknowledges IRQ9 before reflecting the original mouse BOP.
MouseEoiHook sees suspension clear and schedules another delayed IRQ. Once
the first BOP prepares its callback and enables IF, virtualized EOI executes
guest code. The already scheduled IRQ reenters the mouse consumer. Without a
consumer-side pause check, RELEASE completes before the original PRESS.
SuspendMouseInterrupts prevents new scheduling, but does not cancel in-flight
IRQs. This is an integration reentrancy assumption, not evidence of RDP loss
or a demonstrated stock XP defect. CPU/PIC dispatch is not bypassed.

## Repair and scope

host_os_mouse_pointer checks the existing pause state under the existing ICA
lock before either event input route. While paused it returns the current
button state and no condition event. It leaves position, counters and queued
events unchanged. Original EOI and ResumeMouseInterrupts retain ownership of
acknowledgment and subsequent delivery. No new queue, state machine, synthetic
release, ABI, guest change or library modification.

X05926 grows from4 to10 added lines; one existing non-error point remains one.
The six-line insertion is before the existing adaptation and its original
#line570 restoration. Excluded #error arms and subsequent original logical
line restoration remain unchanged. Full-population census:1417 non-guest files;878 byte-identical;1181 identical after evidenced exclusions;236 differing;1752 points/32672 lines, delta0/+6. Original guest1746/1746 unchanged. See [census](mirror.json).

## Evidence and verification

Research raw evidence: build/rdp-mouse-release-20261205/win95-calc.
Run20 wraps the existing IRQ/EOI providers without changing their behavior;
EOI-INFLIGHT-SAMPLE.txt records early scheduling and the nested release.
Run21's six-line isolated candidate preserves AX2 then AX4 order. All six
rapid pairs end released, held-down/up work, and the actual calculator shows
7777777 for seven clicks. Diagnostics affect timing; input replay is at the
normalized frontend boundary and does not claim raw RDP transport coverage.
The isolated fixture also showed existing startup-folder/DLL prompts; these
are not full guest-startup or natural-exit acceptance. Both runs cleaned up.

The existing callback fixture now projects actual production consume, suspend
and resume functions. It asserts no consumption/publication while suspended,
unchanged cursor/counters, left/right button preservation, original resume
scheduling exactly once, and both bridge/legacy input routes. Its PIC and input
providers are mocks. This fixture is included in Full as mouse-callback-reentry.
Published-source isolated mouse acceptance and Full passed; see final receipts below. The existing
private-mouse-probe now supports --click to deliver down/up in the same UI
message. It does not validate raw RDP capture. The independently authored
win95_mouse_click_probe observes real CALC, keeps the test target foreground,
and reports button state and numeric display. It is built by the existing
win95-probes target; verify-mouse-click-order.ps1 reuses the owned stage2 runner.
The fixture assumes the admitted Win95 standard calculator geometry, checks
its actual seven-digit output, and does not claim arbitrary application focus
or normal guest shutdown coverage.

Build test inputs with tools/build-fixtures.cmd x64 private-mouse-tools and
x86 win95-probes. Run test/integration/private-drives/verify-mouse-click-order.ps1
with InstalledRoot pointing to the retained drive-C installation, PackageRoot
to the delivered runtime, and a fresh repository-build OutputRoot. The current
fixture is build/t490-s19/p3-install/stage2/retained-drivec. It is copied to an
owned O:/tmp runtime; source installation and original guest remain untouched.

The no-guard negative control fails the new native fixture as expected
(build/t490-s21/negative). Full first stopped before the new gate because its
environment classification was omitted; this test wiring was corrected to
an empty capability requirement. One temporary retry script had a replacement
expansion error; its owned copy was explicitly cleaned. Subsequent desktop gates
were environment-blocked by wave-devices=0; after the owner returned to the
local desktop, preflight reported2 compatible devices and audio gates resumed.
The first real CALC test clicked4 after moving the window but retaining old
coordinates; the second was occluded by Welcome. These are failed harness
attempts, not passes. The final witness uses relative target coordinates and
checks/maintains CALC foreground rather than weakening numeric assertions.

Cached full build and dual publication passed. Final-package tests, census,
and governance evidence are under build/t490-s21.
Full now has36/36 actual gate passes; full.json lists every receipt. The audio
continuation requested two obsolete names from the capability registry and
therefore failed its final selection check after all nine real requested gates
passed. This transient runner error is retained; no gate assertion was relaxed.
All13 isolated component InputSha256 values match the published runtime;
package identities are intentionally distinct for isolation.

Mouse attempts3/4 did not reach CALC acceptance. Attempt4's native frame shows
a Win95 loader missing-DLL prompt when WIN.INI run= launches the witness.
The test now follows the earlier successful manual-shell sequence through
the existing native keyboard probe, after a bounded startup allowance.
No mouse-pair pacing or numeric/button assertion was weakened. Attempts5/6 passed in DOSONLY1/0.

## Final acceptance

[Full receipt](full.json):36/36 actual gates, preserving every prior failure.
[Mouse receipt](mouse.json):DOSONLY1 and0 each deliver six rapid pairs and
one held pair; real CALC shows7777777 and the released state is verified after
each pair. Both owned stages and processes were cleaned. This uses normalized
frontend input, not captured RDP packets. No normal guest-exit claim is made
from this mouse harness; Full separately checks guest exit boundaries.
The retained Win95 installation emits an unrelated INTRNAT startup DLL prompt
behind CALC; the screenshot preserves it. This fixture tests CALC interaction,
not successful execution of every startup application. Full's separate clean
installation desktop acceptance passed.

[Publication receipt](publication.json):all26 hashes match the13-image package
10EEA8C1-7F6C-4226-9F8F-8CBF4E3E9817. Only ntvdm.exe's source-input hash changes;
isolated test identities are restamped, not claimed byte-identical releases.
The native no-guard control fails; the final projected production fixture passes.
Guest1746/1746 remains byte-identical; no lib-nxvm or guest/archive modification.
Mirror delta is0 points/+6 lines, total1752 points/32672 lines across236 differing
files of1417;878 byte-identical and1181 identical after#error exclusions.

The last changes after Full are to the new standalone calculator harness startup
sequence and these records. No existing Full gate inputs or product code changed;
its targeted DOSONLY1/0 executions validate that final harness.