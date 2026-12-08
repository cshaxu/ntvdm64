# T493 S1 Win1.01 launch evidence

The owner admitted this task on the independent branch based on 709b7389d.
Main retains T492 S3 and its own uncommitted work.

## Interactive DOS input

The isolated baseline used the original COMMAND.COM. In Windows 1.01's DOS
window a BIOS function 00h probe got the typed key, while DOS function 0Ah
did not return a line. Opening CON again did not change that result.
The existing DOS CONFIG.NT SWITCHES=/K option made the original COMMAND
prompt echo commands and start both PE formats in the host. Existing
launcher and installed-profile generation now emit that option. Retest
the generated profile and DOSONLY before delivery.

## Original double-click

An isolated DOS device recorded traditional EXEC and file-open requests.
For one double-click of the original PE32.EXE the guest opened the PE,
loaded WINOLDAP.MOD, looked for PE32.PIF, and opened the PE again after
accepting the defaults. The visible guest DOS stub reported that the
program cannot run in DOS mode. In the same trace the only observed EXEC
calls were 4B00 for WIN.COM and WIN100.BIN before the desktop. Reusing only
the initial INT 21h EXEC entry has no observed interception point for this
double-click call path. The file-open trace by itself is insufficient to
identify launches versus file inspection.

Evidence is retained outside the repository in the prior isolated research
directory ntvdm-launch-c5e91293, case-101-c4315 and case-101-ebf46, with raw
Q1TRC.LOG in the corresponding owned copies and the console snapshots in
the case directories. The original Win1.01 USER binary exports
SETWINDOWSHOOK, ENUMWINDOWS, GETCLASSNAME, SETWINDOWLONG and CALLWINDOWPROC.
A separate guest USER adapter remains a candidate until its actual file
view, launch context, exact path and NE/DOS pass-through are verified.
The controls below predate the independently built adapter.

## Original association control

In the case-101-84cd8 copy, the original WIN.INI [extensions] mechanism
with exe=calc.exe ^.exe made a direct double-click on the unchanged PE
open Calculator. It is therefore a real opt-in original launch surface.
It is not a format filter. In case-101-57ddc, exe=q1assoc.com ^.exe also
intercepted the original NE NOTEPAD.EXE and supplied the tail
` NOTEPAD.exe` to the diagnostic COM. Do not install that global association
without a proven normal guest path for NE and DOS executables.

The independent Win16 probes in case-101-57829, case-101-99856 and
case-101-cabb5 did not produce their entry/window receipts. No owned
host-side error dialog was present in the inspected cases. The exported USER
functions alone do not verify callback compatibility or an acceptable
integration. The original images and the main worktree have not been edited.

## Original SDK verification

The local Windows 1.03 development kit was isolated under the temporary
evidence directory. Original LINK4 built an independently authored NE
witness which ran under Windows 1.01 and wrote Q1SDK.OK. A second witness
called the original USER APIs and found the MS-DOS Executive top window
with class Session. A pass-through test attached to that exact window, yet
recorded no matching WM_COMMAND, WM_LBUTTONDOWN or WM_LBUTTONDBLCLK on the
observed PE file launch. Attachment and the real original PIF prompt were
independently observed. This rules out assuming that the root Session
window procedure sees the file view's launch gesture.

The diagnostic association yielded distinct ordinary command tails for
NOTEPAD.exe and PE32.exe. The usual COMMAND /C trial initially exceeded the
old 32 KiB allocation. With the original PIF allocation increased in the
isolated copy, it opened a COMMAND task and then the PE's original PIF prompt
again, with no host witness. A format-aware association with verified NE
fall-through and the existing native dispatch is still an experiment.

## Confirmed endpoints

- Original guest loader: in case-101-42906 the SDK-linked control called
  Win1.01 KERNEL's existing LoadModule with the original CALC.EXE path.
  It returned instance 434, and the guest frame shows the original
  Calculator window. This test did not rely on a shell association.
- Host path: in case-101-251b4 the isolated host-command profile used the
  original COMMAND native dispatch under the Win1.01 association. A direct
  file-list double-click of the unchanged PE32.EXE created PE32.OK! with
  HOST. This control changes the association for all EXEs and is not an
  acceptable installed profile. The guest DOSONLY gate and normal DOS EXE
  handling still need a combined implementation and acceptance.

## Independent implementation

W1LAUNCH.EXE is an independently authored Win16 NE guest add-on. The
Win1.01 shell association passes the selected file name. The adapter
uses original KERNEL LoadModule for NE, and original DOS EXEC for DOS.
An x86 PE32 executable uses the existing native COMMAND route only
when DOS reports that host launch is enabled. COMMAND is resolved from
the current task's DOS environment. Shell integration changes the
installed WIN.INI and profile. Original guest executables, mirror code
and shared O:/WINNT were not changed.

The project add-on builder and publisher completed successfully from the
physical path of the independent worktree. The published executable hash
is 8F3F83E1E38A3E501CBE03BC325BCDB36E05E2C1C2105E3D7F91BED4B7952F39.
The final binary is byte-identical to the adapter that produced HOST on
real Win1.01 double-click (case-101-74d0f) and opened original NE Calculator
(case-101-bd495). Existing original COMMAND typed-input evidence is in
101-classic-keyboard-results.png and the PE32.OK!/PE64.OK! files of q6f.
That evidence exercises SWITCHES=/K and existing host routing.

An isolated short-path run of the actual SETUP.CMD checked exact
WIN.INI association, 128 KiB COMMAND allocation, CONFIG.NT, AUTOEXEC.NT
and add-on identity. The setup configuration test uses a control process
for the original installer and is separate from guest launch testing.
The first repeated invocation exposed an INI output final-newline issue
in the CMD comparison. Adding the newline let it recognize its own
association and complete successfully.
## Published-image runtime checks

| Case | Observed result |
| --- | --- |
| Raw PE32 double-click, DOSONLY=0, image installed under PATCH | case-101-9272e created PE32.OK! containing HOST. |
| Original DOS prompt, DOSONLY=0 | q6f created PE32.OK! containing HOST after PE32 was typed using classic DOS keyboard input. |
| Original NE in guest | case-101-bd495 shows the original Calculator window from the format-aware adapter with the same binary SHA-256. |
| Ordinary DOS MZ image | case-101-25b1d created Q1DOS.OK using the original Win1.01 DOS path with its memory preset. Without the preset, case-101-baec7 shows the stock PIF confirmation. |
| Raw PE32 double-click, DOSONLY=1 | case-101-9b1ea entered the stock PE32.PIF confirmation; no HOST witness. |
| Installed profile | setup short-path sample verified exact association, repeated setup, 128 KiB COMMAND allocation and installed adapter hash. |

The PE32 host witness exists, but the private frontend no longer exposed
the guest desktop frame after the host process returned. The test
establishes dispatch. It does not establish an interactive return to
MS-DOS Executive. This remains open. The two architecture/scope
constraints are unchanged: no host image or original guest binary was
modified, and the published adapter is only under the independent
worktree's assets/release. Non-error mirror delta is zero hunks and zero
lines. The canonical publisher regenerated 23 add-on receipts and images,
including eleven changed native artifacts from rebuilding in this worktree
and the new NE adapter. All published image and source hashes match.

The documentation gate passed the active packet and evidence-index
checks, then stopped at a pre-existing missing PowerShell-test link in
m0-t422-s1-client-view-contract-audit.md. The target is absent from the
unmodified S1 base commit.
## Owner-directed DOSONLY=0 continuation

The association-based image is a prototype, pending replacement by a launch
boundary that is independent of file extension. Win2.03 and Win3.x are
compatibility design checks for S1. They are not delivery targets in S1.

The independent-worktree probe used host release images checked against
release-manifest.json and DOS files extracted from the original winnt.zip.
Each private runtime was restamped before use. The media copy has no EXE
association in the following control cases.

- **Ordinary double-click:** case-101-1069f opened PE32.EXE, accepted its
  original PIF confirmation, executed the program's DOS stub and saw the
  stock Press any key prompt. The DOS trace showed 4B00 only for WIN.COM
  and WIN100.BIN. WINOLDAP.MOD instead opened the image, called Set PSP
  from code offset 2501h, and reached DOS termination 4C01. Static
  disassembly independently shows the MZ header read, relocation and far
  transfer to the loaded program. A second case, 101-64f26, could not
  recover the image path from the new PSP's environment at that call.
  Set PSP is also used for normal task switching and alone is insufficient
  to classify a launch.
- **DOS prompt:** in case-101-6d033 the unchanged XP COMMAND typed PE32,
  got the host witness, executed a separate guest ECHO command that wrote
  DOS-RESUMED, then accepted guest EXIT. The same private frontend showed
  MS-DOS Executive with a changed palette and corrupted display regions.
- **Prototype double-click:** case-101-eb140 still dispatched the host PE
  and logged COMMAND termination 4C00, the subsequent original WINOLDAP
  PSP restoration, and the Win16 task exits. Graphics capture remained
  unavailable. Sending ordinary console input to the owned instance did
  not restore the desktop. This proves the exit progressed beyond the
  host-process wait. It does not identify the last graphics transition.
- **Other original versions:** Win2.03 WINOLDAP.MOD contains the explicit
  AX=4B00h / INT 21h sequence. The embedded MS-DOS Executive images in
  Win1.01 and Win2.03 both import KERNEL ordinal 45. Win3.0 WINFILE imports
  KERNEL ordinal 166, and the examined Win3.1 WINFILE imports SHELL, whose
  own binary imports KERNEL ordinal 166. These are static compatibility
  observations. They do not establish the live hook coverage of either
  later version.

The existing DOS EXEC classifier and native COMMAND completion remain
the shared host path. For Win1.01, the missing entry is the manual
WINOLDAP load before the DOS entry point runs. The adapter must carry an
explicit verified executable and launch context across that boundary.
Filename extensions, generic file reads and a Set PSP notification with
no proven image identity are insufficient. The original DOS execution
and termination must remain in charge of guest return.

The isolated graphics candidate lets DoFullScreenResume finish after
graphicsResize when the guest still owns a graphics mode. The following
text-mode resize and console-to-VGA copy otherwise writes directly into
EGA_planes even though the guest is in graphics mode. The candidate
initially used a graphics-only early return. The final braced block keeps
the same original graphicsResize call and puts the return inside the block.
### Proven return and remaining re-entry contract

The loader probe read PE32.EXE from the original WinOldAp launch frame at
the observed Set PSP call. It confirmed the two entry coordinates that the
original loader subsequently passes to RETF. The proof changed those
coordinates to an independently authored trampoline after verifying the
original callsite and the PE header. The loaded image and WINOLDAP
instructions remained unchanged. The DOSONLY query occurred before
interception. The trampoline used the existing COMMAND native-execution
service and the original DOS process-exit ABI. It did not create a file
association or duplicate host execution policy.

The 13-component package 11442F92-78F4-41E9-955A-CB513EE5212A was built and
staged in this worktree with both destinations hash-checked. The Win1.01
cases used isolated identity-restamped copies of those images:

| Case | Result |
| --- | --- |
| 101-4fffc | Original double-click with no EXE association, original PIF confirmation, HOST witness, then the normal-colour MS-DOS Executive desktop. |
| 101-bb842 | Original COMMAND entered PE32, HOST witness, separate DOS-RESUMED receipt and EXIT back to the normal-colour MS-DOS Executive desktop. |
| 101-d533f | Native PE launched a DOS descendant through original COMMAND. The host witness recorded exit 0 and the guest accepted another command. |
| 101-ecde4 | Same nested test through the manual-loader proof. SVC_CMDEXEC returned CF set; the DOS descendant had no completion and the native caller recorded WAIT_TIMEOUT (258). |
| 101-3b6d8 and 101-cbd02 | Calling the original DOS EXEC from the late WinOldAp handoff returned DOS error 08h. Increasing the fixture's PIF memory value did not by itself remove this error. |

The graphics failure is attributable to applying the text-console resume
sequence after rebuilding the graphics buffer. The same executable and
DOS configuration restored an intact prompt and desktop once that copy was
skipped in graphics mode. Original text-mode handling is still selected
for text-mode resumes.

The direct native service proof is not a delivery adapter. Carry set is
the original re-entry indication and must continue into the original
COMMAND path. The current loader proof cannot safely finish that path.
The next experiment moves the original EXEC/COMMAND binding earlier,
before WinOldAp commits the child memory/task setup. The Win2.03 and
Win3.x callers must use the same native lifecycle and preserve their
own original loaders. S1 remains active.
### Isolated graphics repair checkpoint

Final host package 7A5DAD13-C985-4DBF-8099-26344C120970 passed staging
and all 26 image-hash comparisons at the independent worktree's
assets/release and build/t493-return/final-host. Win1.01 normal round
trips were repeated on private restamped copies of these final images.
Case 101-d05a7 produced HOST and a correct desktop without an EXE
association using the manual-loader diagnostic. Case 101-e81f8 produced
HOST and DOS-RESUMED in original COMMAND and restored the working desktop
after EXIT. Both full-frame captures are retained. A new Full run was
not claimed. The add-on proof is still diagnostic only.

The actual XP-relative change is X08378, one non-error point and six
lines at nt_fulsc.c original 2395 (two removed and four added). The raw
lexical inventory also emitted an apparent four-line deletion at
original 2764. Those lines are inside the existing X86GFX exclusion and
are absent in both files; its guard and body are byte-identical before
and after. This alignment artefact is excluded from the current delta.
The paired host counts are 1417 files, 878 byte-identical, 1181
non-error-identical, 236 with non-error differences, 1758 points and
32638 lines after the repair. All 1746 guest mirror files remain
byte-identical.

The build produced all 13 components locally. WOW32 required regenerating
its worktree-local CMake graph with a shorter object-file path after
the first link reported missing long-path objects. The checked-in build
configuration remains unchanged.
### Return while a native process is still running

DOSONLY=0 tests used private restamped copies of the final 13-image host
package 7A5DAD13-C985-4DBF-8099-26344C120970. These tests used a visible
Win32 GUI with a real message loop and an explicit release marker. The
earlier short-lived PE32 marker did not establish this timing.

| Case | Live action before the native target exited |
| --- | --- |
| 101-0d2e0, original COMMAND | The visible T493GuiHold window stayed open while the original DOS prompt executed ECHO and wrote DOS-LIVE. The test released and closed the host window only after reading that marker. |
| 101-c0461, original double-click plus loader probe | With no EXE association and after the original PIF confirmation, Alt+F opened the original MS-DOS Executive File menu while the visible host GUI process was still alive. The same guest remained visible after the host window closed. |
| 101-fcee4, original COMMAND and native text | The existing Console received T493 NATIVE TEXT ACTIVE while the native text target was held open. The KVM frame was unavailable in that interval. After console-process exit, original COMMAND accepted ECHO and wrote TEXT-RETURNED. |

Run16 already distinguishes startup and completion. COMMAND waits for
the inner Run16 process. For a direct GUI image, no --wait means Run16
waits for the NTVWM startup acknowledgement, which follows creation,
target binding and ResumeThread. NTSRV independently keeps the exit
watch. For a direct text image, Run16 waits for the task completion and
Console return. Preserve these existing policies in the S1 adapter.
The Win1.01 low-level probe is still diagnostic. The nested DOS re-entry
gap recorded above remains open and is separate from this GUI timing.
No production code, release images or guest files changed in this run.

Raw frames, the probe source and compiled fixture identities remain
under build/t493-return. The GUI witness SHA-256 is
7702A4A10CB593EB3E1E2126C0F571D872E51D7FB2977F4A9F2A3E150FCC1034.
The console witness SHA-256 is
3C6852F1023350D1E9E3F225B7193F74A838642D1DB2466610DE7880EE664F17.
### Single-file EXEC adapter checkpoint

One test-only Win16 executable combined resident EXEC interception and the
transient COMMAND handoff. An empty startup invocation installs the relay.
A separate parameter-bearing instance launches the selected PE through a
byte-identical original COMMAND alias and its CloseOnExit PIF. The tested
isolated installations start the resident through run= and have no EXE
association. Neither original Windows nor any host image was modified.

| Guest | Held PE32 GUI | PE32+ | Original NE | Ordinary DOS | DOSONLY=1 |
| --- | --- | --- | --- | --- | --- |
| Win1.01 | Visible host window, guest File menu usable before host exit, host exit observed | HOST witness and Executive return | Original Calculator opens | Q1DOS marker in case-101-f04bf | Original PIF and DOS exit 1 after confirmation, no host witness |
| Win2.03 | Visible host window, guest File menu usable before host exit, host exit observed | HOST witness and Executive return | Original Calculator opens | Q1DOS marker in case-203-d62b3 | Original PIF and DOS exit 1 after confirmation, no host witness |

Candidate SHA-256 is 0C8E5FCDB829D0CB745E657C7F6CC0095B5873E00A930393A589000BC70346F2.
The source, exact image, receipt and screenshots remain under
build/t493-return. This validates the two-instance mechanism with an empty
application command tail. The binary is still an isolated candidate and
was not wired into production Setup or published. Native text UI and
host-to-DOS nested completion remain outside this checkpoint.


### Installed pehkw101 GUI acceptance

T493 was rebased onto main 45720ba5f. The eleven previously rebuilt
unrelated release images are byte-identical to main. The addon manifest
retains all main entries and adds only pehkw101. The addon source is
src/addon/pehkw101-exe/pehkw101.asm and the targeted build is
tools/build-addon.cmd pehkw101. The published addon SHA-256 is
C9B248405EC4E301D89B531392EE43CEAF8FC4A8144DC17DB7B447364DE67336.

Both real-mode Windows packages use the same PEHKW101.CMD profile helper.
It stages a byte-identical copy of the selected runtime COMMAND.COM
under the PEHKCMD.COM basename and installs a CloseOnExit PIF. It
preserves existing startup entries and file associations. Two repeated
installs per version with a preexisting startup entry and custom EXE
association kept both values and produced exactly one addon startup token.

Acceptance ran product APPLY.CMD and the installed-profile portion of
product SETUP.CMD on fresh owned media and Windows copies, then booted the
actual PIF emitted by Setup in an independent runtime. The test supplied an
already installed Windows tree with a configured SETVER table. It did not
repeat original interactive Windows installation or SETVER configuration.

| Version | Case | Result |
| --- | --- | --- |
| Win1.01 | case-101-b7dc2 | Setup exit 0, visible native PE32 window, Executive File menu while the native PID was still live, native exit 0, PE32+ HOST witness and Executive restored. |
| Win2.03 | case-203-71717 | Setup exit 0, visible native PE32 window, Executive File menu while the native PID was still live, native exit 0, PE32+ HOST witness and Executive restored. |

Tested guest WIN.COM, WIN100/200.BIN, WIN100/200.OVL and CALC.EXE matched
their source copy hashes after launch. No installed test profile contained
an EXE association. Raw logs, result JSON and captures are retained under
build/t493-return. The current acceptance covers association-free launch
of GUI images with empty application arguments. Native text and nested
DOS re-entry retain their previously recorded limitations. This delivery
leaves S1 active.

### Main integration and manual handoff

The owner narrowed acceptance to double-clicking GUI PE programs in Executive.
The GUI add-on, build and release entries, and the two direct setup tools were
integrated from d6f637de3 on the main T492 baseline. No host or guest mirror
change was required. The earlier text-session investigation is historical.

The main add-on target was rebuilt and matched the released executable
(C9B248405EC4E301D89B531392EE43CEAF8FC4A8144DC17DB7B447364DE67336).
Product APPLY and post-install SETUP ran on both fresh media copies. Each
test used an existing installed Windows copy and its existing SETVER table.
The private runtime was restamped from current O:/WINNT release
7C322028-C5A3-4D51-9481-FA202742FCE5. In cases 101-4986e and 203-9fdb8,
double-clicking PE32.EXE opened a visible native GUI. Executive File was
usable with the host GUI live. Both fixtures recorded destruction and
Executive remained visible after exit. Win2.03 returned exit code 0.
The Win1.01 numeric process exit code was unavailable in the observer.
The earlier PE32+ result remains specific to the independent package.

The handoff leaves the separate O:/tmp/qf9 and O:/tmp/q99 installations ready
via MANUAL.CMD. They contain the PE32.EXE GUI fixture and have no test process
left running. The automated smoke used the Setup-generated PIF. Manual
acceptance uses the normal installed WIN.CMD with DOSONLY=0.

### Cross-directory double-click repair

A test-only COM witness temporarily took the place of the COMMAND alias in
two independent copies and recorded its actual PSP command tail and current
directory. Double-clicks in the Executive O:/WINNT directory produced
` /z MADSHOW.EXE` with cwd `O:\TMP\Q05` on Win1.01 and ` /z CALC.EXE`
with cwd `O:\TMP\Q52` on Win2.03. The PIF switches to the installed Windows
directory. Forwarding the basename made COMMAND resolve the name there.

Both addon entry paths now call DOS Name Translate (INT 21h AX=6000h)
before handing off to the PIF. Unresolvable paths or paths too long for the
command tail decline the handoff. The fixed Win2.03 MadShow witness recorded
` /z O:\WINNT\MADSHOW.EXE` with cwd `O:\TMP\QDA`. All acceptance pairs
below used the unmodified XP COMMAND alias, with the witness absent.

| Guest | Double-clicked file in Executive | Observed exact native process |
| --- | --- | --- |
| Win1.01 | O:/WINNT/CALC.EXE | O:/WINNT/calc.exe, PID 7480 |
| Win1.01 | O:/WINNT/MADSHOW.EXE | O:/WINNT/madshow.exe, PID 16636 |
| Win2.03 | O:/WINNT/CALC.EXE | O:/WINNT/calc.exe, PID 616 |
| Win2.03 | O:/WINNT/MADSHOW.EXE | O:/WINNT/madshow.exe, PID 15024 |

The Win2.03 MadShow observation used a fresh session after earlier click
attempts in the Calc session did not yield a captured PID. Program images
were queried from new native processes. The targeted main rebuild matches
the tested add-on SHA-256
2FBBA39FC84B563CB671567C869C80054319A1304E676F1ED9DDECCF605830D1.
No host binaries or original guest files changed.

### Reuse of the runtime COMMAND.COM

An isolated direct EXEC of the runtime's original COMMAND.COM launched
O:/WINNT/calc.exe on both versions. Win1.01 returned to Executive, but
Win2.03 left an Inactive COMMAND window despite a matching CloseOnExit PIF.
An explicit EXEC of a dedicated PIF targeting the same original COMMAND.COM
returned Win2.03 to Executive with no residual window. This supersedes the
earlier executable-alias deployment.

Setup now installs PEHOST.PIF and the profile helper. WIN.CMD refreshes its
program path from the selected run16.exe directory. Setup removes the
previously generated PEHKCMD files. It does not copy or modify COMMAND.COM.

Final APPLY and post-install SETUP completed on both isolated copies, and
the launched WIN.CMD generated PEHOST.PIF with CloseOnExit and the correct
runtime COMMAND.COM. Graphical input verification used WIN.CMD's resulting
WIN.PIF through the private observer. Executive double-clicked the real
O:/WINNT/CALC.EXE in both copies. Identical native image paths were observed
for Win1.01 PID 18996 and Win2.03 PID 33688. Both Executive File menus
responded after launch. The add-on rebuilt and matched the verified binary
D2FD2F7E1EE892B14F9D7FD3C910EBA180D7F13CDECD8AE943066550F9CA403A.
Host and guest mirrors are unchanged.

### Win1.01 with guest drive mapping

With C mapped to O:/drivec, WinOldAp passed the stock COMMAND tail
` /z O:\WINNT\CALC.EXE`. COMMAND starts the executable tail at PSP offset
0084h, which pointed to a space in this case. The host's mapped application
parser counted an empty executable name and returned ERROR_INVALID_NAME.
It now skips the leading spaces and tabs before parsing the executable,
preserving the existing executable quoting and argument tail.

The cached full build and mapped application contract passed. An isolated
copy of O:/W101 with the same drive mapping and the released worker input
launched O:/WINNT/calc.exe (PID 36248) and O:/WINNT/madshow.exe (PID 13460)
from Executive double-clicks. The Executive File menu responded afterward.
The host package FF479025-738A-4E6F-9765-02F1B6876226 was verified at both
publication destinations (26 component hashes). The mapping configuration,
guest archive, and installed COMMAND.COM retained their hashes. No mirror
files changed. The local publication and Windows observations are under
build/t493-mapped-command.

### Archived Win1.01 and Win2.03 text frontend observations

The removed worktree archive at source HEAD `d6f637de3` contained an
uncommitted evidence-only appendix (patch SHA-256
`e477b80de909b33aa7bb94a15f339ef349f67b5e5bd9b6bafd0274412e0d0d41`).
The default frontend showed native PE32 stdout and stderr in the host Console
in cases `101-4eca6` and `203-ddc8f`. After Ctrl+Alt+F selected Window,
cases `101-ef732` and `203-c7860` showed native text on the KVM surface.
Window input delivered `g`, the process exited 42, Executive accepted menu
input, and a second launch reused the same HWND without another shortcut.
The appendix did not qualify automatic Window selection on first launch.

The separate WinOldAp DOS-window check used the original COMMAND.COM.
The DOS banner appeared over the upper-left desktop in both guest versions;
Win2.03 case `f3298` also recorded DOS echo and native output in the outer
Console. In-guest window I/O acceptance remained open. These observations
did not change product or guest code. The archived raw captures and staged
runtime copies were removed during build cleanup.
