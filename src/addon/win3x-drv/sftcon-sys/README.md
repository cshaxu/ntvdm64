# SFTCON DOS driver

Legacy Windows 3.x NTDOS launch fixtures load this independent driver to let
the original Windows kernels measure the NTDOS system file table stride.

Load low through CONFIG.NT `device=...\SFTCON.SYS`, after HIMEM. The driver
requires DOS's INT 2Fh/1216h lookup to return a 33-byte stride for the first
two entries. It rejects a different layout and duplicate installation.
It marks existing live CON entries and hooks successful INT 21h opens
(3Dh, 3Ch, 5Bh, 6C00h). INT 2Fh/1220h and 1216h resolve the returned
handle through the actual JFT/SFT. A local character device whose header
contains the eight-byte name `CON     ` qualifies. Only a zero chain DWORD
at offset 17h is changed to `CON `; an existing identical value is retained,
and any other value is skipped. Registers and DOS result flags
are preserved. No original executable instructions are changed by the driver.

The four bytes are a marker for Windows' stride measurement, not an 11-byte
DOS filename. All other SFT fields and the device chain retain their layout.
The marker may remain in a freed/reused entry until DOS initializes it;
the driver does not claim that every marker denotes a currently open CON.
Whole-entry clears can erase it, so a later handle open marks CON again.
FCB opens and direct host-created handles are not intercepted. Unknown DOS,
third-party redirectors/SHARE, secondary Windows VMs and unload are unverified.
During INIT, INT 21h/AH=52h locates the NTDOS device chain at SYSINITVAR
+22h. A prior SFTCON$ character device prevents installation. The new
header is linked only after successful INIT. Only INT 21h is hooked.
The old E7A1h diagnostic query and counters were retired in S37.

The 372-byte image retains 222 bytes before DOS paragraph rounding. Sources
are independently authored project code; no historical source bodies or
Microsoft binary content are embedded in it. ABI research uses the repository's
`dos/v86/inc/sf.inc`, `doskrnl/dos/{util,open,fcbio,mstable}.asm`, host
`doswow.h`/`demfile.c`, and the owner's existing retail Windows probe evidence.
No new external source or redistribution rights are introduced.

Run the [SFTCON verifier](../../../../test/integration/verify-sftcon.mjs) with
Node.js and an available private desktop. Supply `--package-root`,
`--observer` and a fresh `--output-root` under repository `build`.

- `--case SFTTEST` and `--case NODRIVER` run the same authored DOS probe in
  separate package stages. They require `SFT.OK` phase 6 and `SFT.BAD` phase 1
  respectively, plus a normal launcher exit. The release manifest identifies
  the drivers and the probe build uses the `guest-api` CMD target.
- `--case WINSTD` and `--case WIN386` also take `--install-source` and optional
  `--probe-install-root`. They run the common Win31 startup gate with the current
  profile, which loads KRNLEXEC before SFTCON and preserves the source Windows
  kernel bytes.

[Historical test evidence](../../../../docs/etc/evidence/sftcon-win31-test.md)
describes the earlier patched-input experiment. The current runner uses the
published drivers and unmodified guest Windows files.

Build with `build.cmd [output-sys]` in this directory, or
`tools/build-addon.cmd sftcon`. The optional argument copies the result; the
canonical output/receipt stays in `build/.ninja/addon/sftcon`. Publish through
`tools/publish-addons.cmd`, which includes the driver in addon-manifest.json.
