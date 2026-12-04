# Windows 2.03 Setup delivery

Date: 2026-11-30. Owner-directed independent worktree: codex/win203-setup,
base 2cc8b03e4. Main mirror-audit packet and main worktree are unchanged.
Implementation is ready for owner testing, not yet owner-accepted.

## Delivered contract

`tools/win203-setup` uses CMD and released native utilities only. Original
Setup copies and assembles Windows with the selected independently authored
MOUSE203.DRV; original kernel, USER, GDI and Setup binaries are not patched or
rebuilt. All materials come from assets/release. winnt.zip is unchanged.
The installed entry is PATCH/WIN.CMD. Select IBM-compatible, IBM VGA and
Microsoft Mouse (Bus or Serial) in Setup. Use short DOS directory names.

The mouse runtime is shared with mouse101. Win2.03 receives its own NE
container: one code segment, no automatic data segment, CS-relative persistent
state and Pascal frames without the Win1 DS-switch entry prolog. No diagnostic
calls, arbitrary entry padding, second mouse algorithm or host changes remain.
Rebuilt MOUSE101.DRV is byte-identical to the baseline release.

## Findings

* The original Setup copies PATH into a 512-byte local buffer without a bound
  (load-image offsets 3BAD, 48D8..48E1, copy routine 69E4). The inherited PATH
  measured 3003 characters. A short guest AUTOEXEC alone is insufficient.
  Setup also failed with the large inherited environment after shortening PATH;
  the private minimal child environment passes. The exact additional CRT
  failure mechanism is not claimed proven. The invoking shell is unchanged.
* WIN200.BIN DOS-version selection at A238 selects the CON/SFT scan at A38C
  for DOS 3 minor versions above 21. That scan fails against the current guest
  layout and reaches Incorrect DOS version at A32C. Original SETVER sets only
  WIN200.BIN to 3.20, selecting the existing fixed-layout path. Actual application
  save and exit were verified; exhaustive DOS private-table compatibility was not.
* The original Win2 loader recognizes and rewrites standard DS entry prefixes
  (kernel AD1..B16). Reusing the Win1 automatic-DS/export shape was incompatible.
  The final single-CS, no-DS-switch shape starts and delivers real mouse input.
  The runtime needs no automatic DS; simply changing the header while retaining
  the old prolog did not pass mouse interaction.

## Identities

User media: Wang Windows 2.03 OEM, at the
[recorded proposal input](../../history/m0-td-retired-proposal-win203-setup-installation-001.md#source-input).
Original media was not changed.
SETUP.EXE SHA256: F7E033F85480172B747C99E4790242C04050D7797256D80F0F77DA9F4C2D42CE.
SETUP.INF SHA256: 74FA5A865873017C8219B5FDEC590CB0EDF0CD766453E33A621D12045A00158F.
MOUSE203.DRV SHA256: 67C8BFB25511C00575C15DC218466C9F81C4A5E3FCDED1B9056B25F0968208F8.
MOUSE101.DRV SHA256: DC01039B0FC2B7E9244F31A42A4AAA9ED10613291557B4B6E2695ECE1BA5666E.
Tested NTVDM.EXE SHA256: 37B1BBC96D0A1701C8A9299FC9E228FD5CA27F9A8AEE94F6498F88572CE86B63.
The isolated runtime and installed O:\WINNT host had this same NTVDM hash.

## Verification

| Check | Final result |
| --- | --- |
| CMD addon build and publication | PASS; six driver assets and manifest |
| Shared mock fixture, MOUSE203 variant | 36 assertions PASS, exit 0 |
| Shared real INT33 fixture, MOUSE203 variant | 11 assertions PASS, exit 0 |
| Original Setup, final released materials | PASS into O:\tmp\W203 |
| Mouse File menu and Run dialog | PASS |
| Notepad keyboard input, mouse Save and Exit | PASS; TEST.TXT contains win203 |
| Windows normal session exit | PASS, exit 0 |
| Final installed WIN.CMD launch/menu/exit | PASS, exit 0 |
| Restart through final installed WIN.CMD | PASS, desktop and exit 0 |
| APPLY twice | Both return 0 |
| UNAPPLY | Original mouse hash restored, unrelated PATCH file preserved |
| Missing installation media | Rejected, exit 2 |

Private-desktop probes used the existing production input sink, worker, IRQ,
INT33 and USER path. They do not establish physical/RDP input capture acceptance.
No Computer Use was used. No full host regression is claimed; host/mirror code
was not changed. Test binaries reuse the existing mouse101 mock/real fixtures.

Raw local reports: O:\tmp\w203-research-1130 (addon-publication.txt,
M203TEST.txt, M203REAL.txt, cs-live.txt, final-short-install.txt,
final-launcher.txt, restart.txt, package-checks.json). Durable reports and actual
screenshots are in [win203](win203/). Earlier diagnostic candidates are not
release evidence. Temporary diagnostic TSRs were not installed in the final copy.

## Owner handoff

Ready-to-run installation: O:\tmp\W203\PATCH\WIN.CMD.
Prepared installation-media copy: O:\tmp\W2MEDIA\PATCH\SETUP.CMD.
Tool source: O:\tmp\w203-worktree\tools\win203-setup.
Owner can test mouse movement/menu selection, application editing/save, and exit
from the normal desktop. Main worktree merge and owner acceptance remain pending.

## Main-worktree launch-option revalidation

The package is now present in the main worktree. Current WIN.CMD and released
PIF.EXE were placed into the earlier successful isolated W203 installation.
With the normal W30RT runtime, both DOSONLY0 and1 reached MS-DOS Executive
and End Session returned0. DOSONLY1 mouse motion and system-menu click also
passed. The initial retry correctly rejected that old installation's missing
PIF.EXE; current SETUP.CMD already copies it. No product repair was needed.
This reuses the original installation evidence above and verifies the later
launch menu change, rather than claiming a new Win203 installation run.
Reports and screenshots are retained in the [Win30 receipt](win30-setup-result.json).
