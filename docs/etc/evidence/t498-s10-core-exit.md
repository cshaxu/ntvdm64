# T498 S10 — Core exit gate

## Scope and base

At the clean 115f136233 checkpoint, kept codex/win9x-drivers on the
remote and replayed its ten commits on main 5624e1b5ba in
codex/win9x-drivers-s10. Head before this packet was 27c80f6358.
Only Current and the evidence index overlapped. Kept one local packet,
both sets of links, and main's T497 records. Earlier hashes still identify
the published pre-rebase series. No change under src/addon, test/addon,
tools/build/addon or to the addon manifest during rebase.

Rebuilt the S2 private package with the 13 hash-checked release files
for BDFA58F9-2104-498A-9ECA-651D86730A07. Repeated the addon unit runner
with build/t498-rebase/units. 34 groups passed in 105950 ms.
The ten-driver comparison found only the two allowed PE timestamp
locations in each VDD. All seven other files matched exactly. No writes
to main, shared hosts or user installations.

## DOS exits

Rebuilt [S4](t498-s4-core.md) to the identical D068AAC2 image.
Used the S2 installed runner with the S4 merged selection in private
copies only. Keep old device names and their three separate DDBs on
the control. For the merged run use only w9xcore.386 in their place
in WIN.CMD and SYSTEM.INI, including the option list. Verify all three
original driver inputs against the release. Replace the SYS and all
three VDD pairs before startup. No new registry or kernel changes.

Build tools/build-fixtures.cmd x86 win95-probes. Copy BOXTEST.EXE
from win95-pdb and PDBA.COM and PDBB.COM from guest-probes/win95-pdb
to the root of an isolated drive C. Require no previous BOX.BIN, RUN,
PRG or END markers. Select BOXTEST.EXE via the copied WIN.INI run field.
Use the two S2 frame-qualified responses on Win95. Require a fresh
24-byte BOX.BIN with DWORDs 3,0,0,0,0,0, both 14-byte END files, status
one, distinct VM IDs, DTA segment PSP plus one and the expected parent
or current PSP after eight scheduling yields. The host waits up to
180 seconds and retires the test scope after observing the receipt.
This measures DOS process exit, not normal Windows shutdown.

The comparison launcher A0DAE07A7072C1744B941313C077EAB589F4B2CFDA7EFA79D0244DB19136DA4C
uses two minimized CreateProcess calls and waits up to 65000 ms for both.
The checked-in fixture also checks GetExitCodeProcess and sets a failure
exit code. Its EXE SHA-256 is 16A66CDA4D919AC9C02E35A93978B26B37A4AD28739A835E23F01A98D457E4C9.
The linker warned LNK4241. The final subsystem version read back as 4.0.
The cached build had no work. Both COM images matched the compared
bytes exactly. NASM controls using both roles with and without both
callback and DOSKEY options reproduced the four legacy images exactly.

## Preliminary controls

On the S2 host with the withdrawn S9 timer experiment, Win98 ran
500 yields with no PRG marker. The control wrote A.RUN and B.RUN, the
prototype only A.RUN. Both timed out with wait 258 and exits 259/259.
Eight yields plus PRG produced only A.RUN on the control and full
success on the prototype. For sequential launches omit the peer wait,
retain 500 yields and wait 45000 ms for each process separately.
Both sets returned zero twice, VM ID 2 reused, PSP 3606 restored,
DTA segment 3607. These six trials are diagnostic only.

## Current host

Use the retained S9 release timer. In each paired pass, VM IDs were
2 and 3, both PSPs 3606 and both DTA segments 3607.
The first four runs used the comparison launcher.

| Profile | Separate drivers | Merged core |
| --- | --- | --- |
| Win95 | Pass, parent 3355 | Pass, parent 3356 |
| Win98 | Pass, parent 3360 | Pass, parent 3361 |
| Me | 0E after both RUN files | 0E after both PRG files |
| Win98 with checked-in probe | Pass, parent 3361 | Pass, parent 3361 |

Me stayed in phase 2 in both trials. Neither produced an END file.
Both reached the outer deadline and the same screen as [S3](t498-s3-p2.md),
0E at 0028 C003C2C2, bitmap SHA-256
7D5FCCEEEA70767737A1E92EBA981C4AB2403FE44B377D9CF1E3B696CEC95E37.
The two Win95 tests used the S2 frame-qualified responses.

A separate Me pair ran the S4 Win16 diagnostics with both witness
digests reproduced. The control returned RMMC 1/1, TSRA one publication,
PDBP ready 63, fault zero and 8070 PSP calls. The merged run displayed
the same 0E without a receipt. S4 had the opposite result. Also see
the earlier [LFN repeat boot](../../../src/addon/win95-drv/lfncmp95-386/README.md).
The failure can occur without the pair launcher. No causal attribution
to the merger, LFN or timer. All sixteen isolated stages removed.
The protected SYSTEM.DAT, USER.DAT, SYSTEM.INI and WIN.INI hashes matched
the input profiles after each run.

## Disposition

Retain all ten production drivers. No release or Setup changes in this
packet. The owner directed us to resolve Me inside T498 before cutover.
S10 P2 first investigates the fault under the original three-driver set.
The eight-file producer and consumer change, replacement, rollback,
uninstall, fresh Setup and S11 are pending. The installed SETUP.CMD copy
loop can overwrite same-name files and requires an ownership check for
upgrades. APPLY.CMD rejects an existing PATCH directory. DOS device
names W95COMP$ and FATCMP95 differ from all four proposed basenames.
Preserve the diagnostic opt-in until the package migration can proceed.
