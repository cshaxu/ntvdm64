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