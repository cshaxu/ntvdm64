# SFTCON DOS driver

Owner-requested independent DOS driver for testing Windows 3.1 with the
KRNL386 and WIN386 SFT-size patches removed. Published as a manual-acceptance candidate in assets/release; not a general
MS-DOS compatibility layer. Win30/Win31 Setup and launch profiles load it.

Load low through CONFIG.NT `device=...\SFTCON.SYS`, after HIMEM. The driver
requires DOS's INT 2Fh/1216h lookup to return a 33-byte stride for the first
two entries. It rejects a different layout and duplicate installation.
It marks existing live CON entries and hooks successful INT 21h opens
(3Dh, 3Ch, 5Bh, 6C00h). INT 2Fh/1220h and 1216h resolve the returned
handle through the actual JFT/SFT. A local character device whose header
contains the eight-byte name `CON     ` qualifies. Only a zero chain DWORD
at offset 17h is changed to `CON `; an existing identical value is retained,
and any other value is skipped and counted. Registers and DOS result flags
are preserved. No original executable instructions are changed by the driver.

The four bytes are a marker for Windows' stride measurement, not an 11-byte
DOS filename. All other SFT fields and the device chain retain their layout.
The marker may remain in a freed/reused entry until DOS initializes it;
the driver does not claim that every marker denotes a currently open CON.
Whole-entry clears can erase it, so a later handle open marks CON again.
FCB opens and direct host-created handles are not intercepted. Unknown DOS,
third-party redirectors/SHARE, secondary Windows VMs and unload are unverified.
Only the scoped NTDOS/Win3.1 test results below are acceptance evidence.

INT 2Fh AX=E7A1h, BX=5346h returns AX=5346h, ES:DI pointing to four WORDs:
ABI version (1), newly marked entries, conflicting chain values, and
successful intercepted opens. Other calls chain unchanged.

The 462-byte image retains 302 bytes before DOS paragraph rounding. Sources
are independently authored project code; no historical source bodies or
Microsoft binary content are embedded in it. ABI research uses the repository's
`dos/v86/inc/sf.inc`, `doskrnl/dos/{util,open,fcbio,mstable}.asm`, host
`doswow.h`/`demfile.c`, and the owner's existing retail Windows probe evidence.
No new external source or redistribution rights are introduced.

`test/integration/prepare-sftcon.ps1` assembles the driver/probe under
`build/.ninja/addon/sftcon` and prepares a fresh installation under
`O:\winnt\tests\SFT31` from `O:\W31`. Run it in an owned background process.
It checks exact input hashes, restores the two SFT probes and verifies retail
identity (KRNL386 retains the separately required classification byte).
It rebases installation paths and creates independent PIFs, with DOSONLY=0.
The original installation remains unchanged. The copied WIN.CMD launches:

- no argument: enhanced mode;
- `/S`: standard mode;
- `/TEST`: DOS driver probe.

The bounded private-desktop runner is `test/integration/run-sftcon.ps1`.
Cases are SFTTEST, NODRIVER, WINSTD and WIN386. It must run in a desktop-capable
background pwsh process; it uses the existing console observer and only
dismisses recognized unavailable-serial-port dialogs for the selected worker.
Win16 witnesses temporarily start through WIN.INI and restore that file and
AUTOEXEC.NT in `finally`. Existing result markers are rejected, not reused.

See [test evidence](../../../docs/etc/evidence/sftcon-win31-test.md) for exact
identities, actual passes and retained failed attempts. Owner requested publication on 2026-12-02. The normal addon build now includes
SFTCON; manual acceptance of the updated Setup packages remains pending.

Build with `build.cmd [output-sys]` in this directory, or
`tools/build-addon.cmd sftcon`. The optional argument copies the result; the
canonical output/receipt stays in `build/.ninja/addon/sftcon`. Publish through
`tools/publish-addons.cmd`, which includes the driver in addon-manifest.json.
