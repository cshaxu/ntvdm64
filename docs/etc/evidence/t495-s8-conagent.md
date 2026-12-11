# T495 S8: original console-agent DOS version

## Question and inputs

The owner reported Win98 first-login Personal Settings stuck at Microsoft
Internet Explorer4.0. Baseline621c9fe3a uses formal host package FC337648 and
COMPAT95 SHA25647F32796F095BE5335DAD85DBF9CDAA085E5EBF456FA2D5BE7EB7DEB777D8649.
The stopped owner installation was copied to O:/tmp/w98s8c. Controls and final
runs used separate copies w98s8d/w98s8e and fresh runtime packages. All26 guest
letters in these runs resolve inside isolation. O:/drivec98 and O:/pwin98 were
not modified. Original guest and NTDOS binaries were not patched or rebuilt.

The earlier inability to launch was separately traced to Defender quarantine;
[host restoration](t495-s8-conagent/host-restoration.json) records the already
committed timestamp-only recompilation and component identity checks. No
Defender configuration was changed. It does not explain the IE4 wait.

## Diagnosis and minimal repair

The baseline read-only snapshot has IE4UINIT and its IESETREG console child
waiting. Original Win98 CONAGENT contains AH30 followed by an exact DOS7.10
check; supplied original Win95 CONAGENT requires7.00. The existing COMPAT95
SETVER table covered WIN.COM, VMM32.VXD and WININIT.EXE, but omitted CONAGENT.
A retained freed CONAGENT PSP contained0005; this is corroboration, not a
claim to have observed a live PSP query. Static original instructions and the
runtime old/new control provide the stronger causal evidence.

COMPAT95 adds CONAGENT to the same original DOS-owned table. Its initial
version is7.00; the existing INT2F1605 notification selects minor10 for
DI>=040A, otherwise0. INT2F1606 resets it. Each later startup selects anew.
The existing AX3306 hook now mirrors selected7.00 as well as7.10. Original DOS
still owns executable matching and PSP version assignment; COMMAND and other
unlisted programs retain native behavior. Bootstrap entries remain7.10 because
they can execute before the Windows startup notification. No filename wrapper,
script version prompt, separate Win98 driver or host hook was added.

The release SYS grows53 bytes to11555 bytes. Its SHA256 is
622DA300A1CB7549B1FB6334A9A1BB832CD182D577F71BD4784EDCDA28A7E5CC.
The sole product-source change is startup.asm; non-error mirror delta is
zero points/zero lines. win95-setup already consumes assets/release, so its
scripts require no change. This proves the supplied Win95 and first-release
Win98 media, not every OEM/OSR/ME variant.

## Verification and limitations

Cached addon build and transactional addon publication passed. The complete
[32-group addon suite](t495-s8-conagent/addon-units.json) passed: preparation2ms,
build21192ms, execution21383ms, total42577ms. Actual-instruction tests cover
1605 version changes,1606 reset, repeated starts, unrelated notifications,
predecessor chaining, registers/FLAGS and stack preservation. The historical
1605 observer's predecessor FLAGS convention is retained, not changed here.

[Published DOS integration](t495-s8-conagent/dos-version.json) passed15 cases
in three sessions: native, COMPAT95 and duplicate-provider rejection. Both
AH30 and AX3306 and unaffected registers/FLAGS are checked. The first expanded
fixture exceeded FORCEDOS's original command-line limit; it executed no test.
Using a relative tests directory shortened that fixture without product change.
The first unelevated unit attempt could not set a short name (error5); the
final complete suite used the required filesystem permission.

The first build-only fixed7.10 candidate advanced past IE4 but displayed a
VERSION.DLL error later. Its cause is not established. The final published
version-selection driver, starting from the untouched isolated baseline,
completed all visible Personal Settings steps without that error. No Active
Setup entry was removed and no failure dialog was bypassed.

The [resident table](t495-s8-conagent/resident-version.json) measured7.10 after
original Win98 startup. The [first desktop](t495-s8-conagent/win98-desktop.png)
responded to Ctrl+Esc by opening Explorer's Start menu. Guest Restart then
returned the existing exit255 boundary. A fresh worker and runtime package
started the same completed isolated installation, again reached an
[interactive desktop](t495-s8-conagent/win98-reboot-desktop.png), and again
returned255 via guest Restart. This is stronger than process survival or an
unresponsive desktop screenshot. It is not a claim of hardware reboot
emulation or a fresh first-stage installation in this batch.

The final [Win95 regression](t495-s8-conagent/win95-result.json) passes the
real desktop, virtual C/D read/write witness and accepted exit1 boundary.
[Runtime inputs](t495-s8-conagent/win95-inputs.json) identify the independent
package; [natural retirement](t495-s8-conagent/win95-retirement.json) and
[unchanged source hashes](t495-s8-conagent/win95-source-unchanged.txt) pass.
Win95 console-agent lifecycle itself was not independently exercised by this
Win95 desktop gate; version selection is covered by the instruction and DOS
query controls above. [Combined receipt](t495-s8-conagent/result.json) and
[payload identities](t495-s8-conagent/win98-payloads.json) identify the tested
release. Raw snapshots, runners and intermediate screenshots remain under
build/t495-s8; no user installation was updated as part of these tests.
