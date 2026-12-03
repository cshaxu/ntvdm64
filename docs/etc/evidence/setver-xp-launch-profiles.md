# XP SETVER and per-installation launch profiles

Date: 2026-12-03. Owner-directed main-worktree side task. Question: can all
three launch packages use an unchanged XP release mother and configure only
their installation copies with SETVER's own command line?

## Input and implementation

The release SETVER.EXE is the 11753-byte original extracted from the already
admitted assets/winnt.zip entry WINNT/SYSTEM32/SETVER.EXE (XP SP3 Professional
GRTMPVOL_EN:I386/SETVER.EX_). SHA256:
`3F31A33A1D3C77906E6FC509D7A1152F122892C02BBF060E541F34DD85258EAB`.
The archive, source mirrors, user installations and Win30/Win31 packages are
unchanged. The previous 11689-byte release was a configured OpenNT copy.

Each package copies the release mother before invoking the private copy
through run16, with the private PATCH directory as SETVER's first argument:

| Package | Remaining SETVER arguments |
| --- | --- |
| win101-setup, after Setup | WIN100.BIN 3.30 |
| win203-setup, after Setup | WIN200.BIN 3.20 |
| win95-launch, APPLY | WIN.COM 7.0, then VMM32.VXD 7.0 |

CONFIG.NT loads that configured copy in the next DOS session. Win203's
existing configuration command is unchanged. Win101 now explicitly sets its
entry instead of inheriting a preconfigured mother. Win95 checks both command
results before replacing VMM/mouse files. patch95's prepare-setver operation
is removed from source and the republished utility.

## Procedure and observations

Detailed identities and results are in the [receipt](setver-xp-launch-profiles.json).
Local logs/scripts are under build/setver-xp. The frozen host package was
EA8C8B20-78AC-40F8-9F8B-13919A8D513A; concurrent host changes were not published
or consumed by this task. Tests used owned copies O:\tmp\x101, x203 and s95,
with hidden native observers and private desktops.

- Both setup CMD orchestration fixtures passed APPLY, UNAPPLY, postinstall
  configuration, conflict refusal and cleanup. Production SETUP.CMD then
  configured real installed copies with the actual XP SETVER executable.
  Original interactive GUI Setup was skipped in this postinstall test;
  existing installed Windows files were copied, not freshly assembled.
- Win95's production APPLY executed both real SETVER commands successfully.
- The read-only test test/integration/setver_xp_identity_test.py checked archive
  equality and each private version table. Only bytes within the declared
  2048-byte table at file offset 587 differ; every byte outside it remains
  original. Each table equals the XP defaults plus exactly the listed entries.
- Production PATCH/WIN.CMD with DOSONLY=0 started Win1.01 at 640x350 and
  Win2.03 at 640x480 into MS-DOS Executive. Test input entered the Special /
  End Session flow and confirmed its dialog. Both returned exit 0.
- Win95 DOSONLY=0 with NTVDM64 enabled passed the existing startup/desktop/mode
  probe. Original RMM stayed byte-identical; its AX=0803 and AH=52 adapter
  counters both read 1. The existing known exit-1 boundary remains accepted;
  this is not a claim of normal Win95 exit. No broker survived natural
  retirement before explicit scope cleanup.
- Repeated Win95 APPLY refused with exit 5. UNAPPLY returned 0, restored the
  original VMM and active mouse from this apply's backups, consumed those
  backups and removed PATCH (including its private SETVER).
- patch95 identity/idempotence checks passed; prepare-setver now returns 64
  without creating output. Addon build/publication succeeded.

## Test limits and failed attempts

The first command attempt used a long runtime system root and exited 1067;
using an owned short physical root made the same real SETVER command pass.
An initial CMD wrapper quoting attempt failed before invoking the guest.
Initial Windows launch wrappers redirected their DOSONLY input file across
run16 and hit the host environment-setup dialog, also with a minimal child
environment. The final tests supplied the choice through the native console
input observer, without inherited file redirection. Those launches passed.
An intermediate Win1.01 run reached the End Session confirmation but timed
out before a second Enter; its timeout is not counted as success. Final runs
used the observed menu/dialog sequence and completed naturally.

These checks establish the changed SETVER configuration and launch paths for
the recorded installations and DOSONLY=0. They do not repeat original GUI
Setup installation or claim exhaustive Windows/DOSONLY compatibility.

## Follow-up: VMM-only patch95 (2026-12-03)

The owner subsequently requested removal of all SETVER, KRNL NE-header and
RMM processing from patch95. SETVER and KRNL processing were already absent.
The remaining RMM prepare/restore handlers, identities and patch ranges have
now been deleted. The only accepted operation is VMM32 `prepare`.
The compat95 historical ABI provider is unchanged; this cleanup concerns
patch95, not the compatibility driver's implementation.

The rebuilt assets/release/patch95.exe and addon manifest are published.
[Follow-up receipt](patch95-vmm-only.json) records the new executable/source
hashes and VMM output comparison. Original VMM preparation, idempotence and
unknown-input rejection pass. All four retired commands return 64 without
creating output. RMM prepare/restore also reject in-place output and preserve
the original file. The formerly positive RMM-binding regression now verifies
that retired commands cannot mutate the original. Current component docs
no longer advertise that binding operation.

VMM output is byte-identical to the previous release's tested output, so
Windows runtime acceptance above is not repeated or presented as a new run.
No guest file, launcher behavior, VMM patch range or host component changes.
