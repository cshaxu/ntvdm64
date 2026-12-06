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