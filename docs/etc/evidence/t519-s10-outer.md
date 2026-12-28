# T519 S10 | Cross-tier assertion audit

[Plan](../operations/t519-integration-suites.md). Baseline 4e9e910946.
The former inventory had 19 L1, 19 L2, two L3, six L4 and four Windows
9x gates, plus 17 Host entries. Count the actual entry, process boundary,
guest state and observable failure together. A shared executable or a
common helper alone does not establish duplicate coverage.

## Consolidations

* `Console-native` and `Window-native` both ran `direct-seven` in
  `Verify-CommandExitStatus.mjs`. D7.CMD emits S10_DIRECT_SEVEN and
  cmd.exe returns 7. Neither supplies scripted text or EDIT. Thus neither
  invokes the Window input path in `observation/console_startup_observer.c`
  or checks a Window route. Keep the PID, observer, console lifetime,
  marker, normal exit and cleanup checks once beside the L1 command
  comparison. COMMAND.COM /c launching the native command must return
  0, while the independent G7.COM guest returns 7. Keep real scripted
  Window input and route assertions in dos-command-window. Two dedicated
  Node invocations become zero, two direct observer runs become one.
  Historical s9p21g leases were 1.429 and 1.710 seconds respectively.
  Only one workload disappears, so their sum cannot be claimed as savings.
* In `verify-mixed-batch.mjs`, stage only selected BAT files and referenced
  probes. L2 WOW needs P64.EXE and mixed_batch_wow.bat. Remove the unused
  G7.COM, P32.EXE and PICK.EXE copies. Preserve the real private-desktop
  Minesweeper window, journal and final P64 exit checks for three shells
  and both presentation modes. Native retains both CUI and GUI widths.
  L1 Mixed/Search retain G7.COM and both CUI widths. Only Search needs
  PICK.EXE. This removes preparation without deleting guest executions.
* `verify-win16-ddeml-probe.mjs` shares one medium-token and assembler
  check, environment snapshot and fixture selection across DDINIT, DDREG,
  DDREG-self, DDWORD and DDWORD-self. Node, whoami and where each go from
  five starts to one. Fixture requests go from ten to two, including
  cache hits. These counts do not imply eight fewer compiles. All five
  cases retain separate runtime stages, original DLL identity checks,
  worker lifetimes, binary receipts, callback or window-word assertions
  and observer exit checks. Classic DDE and client loss are separate.

## Repeated inputs with different failure witnesses

| Boundary | Reason to keep the distinct path |
|---|---|
| L1 routing and L2 WOW | `verify-native-hook-chain.mjs` uses the DOS shell and MEM for DOS search and return, while WOW requires the actual Win16 window and launch marker. `verify-forcedos.mjs` distinguishes forced and nested returns 53/55, normal PE 90 and subsequent Win16 dispatch. Direct native traces differ from DOS and nested DOS callers. |
| L1 state and L2 LFN | `verify-guest-lfn.mjs` exercises concurrent DOS and WOW workers and two live search handles per guest. Single-worker mapped drive tests cannot catch shared enumeration state. |
| L1 sound and L2 media | `verify-guest-audio-output.mjs` measures DOS DSP reset/version and PCM from SBAUDIO.COM separately from MEDPROBE.EXE and WOW multimedia timing. |
| L1 and L2 recovery | Frontend retirement, nested failure and monitor observations depend on which process owns the live task. An ordinary command exit cannot establish recovery after loss of an active peer. |
| L3 and earlier tiers | `verify-early-desktop.mjs` installs each of Windows 1.01 and 2.03 once on NTDOS and checks the installed shell and PE launch path. WOW and bare COMMAND do not load those shells. Synthetic installer error contracts do not install a second guest. |
| L4 and L1/L2 | `vdmboot/verify-directory-boot.mjs` exercises native EXEC, status and redirection under six actual DOS kernels. EXIT37 after VDMBOOT assesses return to the original environment. The isolation case holds real DOS and WOW live together with a third worker. No standalone rerun of the L2 GUI case is needed. |
| L4 modes | Three installations feed five mode cases (30-r, 30-s, 31-s, 31-s-vga, 32-s), enhanced-mode editor pairs and relocation. The latter exercise distinct display drivers, concurrent VMs and relocated files. |
| L4 and L5 editors | `ntvdm64-386/verify-win95-editors.mjs` shares the harness. Win3.x starts R?.BAT and Win9x starts A.COM with VM-local long filename checks. W9XLFN, W9XTIMER, startup audio and shutdown are guest-specific. MCI runs on 3.1 and 95. |
| L4 and L5 tools | Windows 3.x SETUP.INF and SYSTEM.SRC differ from Win9x cabinet SETUPC.INF and backups. REG.DAT and MAIN.GRP differ from SYSTEM.DAT and USER.DAT. WINPATH synthetic relocation and real CP936/PIDL links exercise distinct cases. Read-only SHA256 inventory of the Windows 95/98/Me fixture links found 16/48/61 files with 125 distinct hashes. |

Process deltas above describe the selected successful paths. The combined
gate receipt is authoritative for elapsed time, slot use and completion.
