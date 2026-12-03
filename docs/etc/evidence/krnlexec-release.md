# KRNLEXEC guest launch addon

Owner-authorized side-conversation delivery, 2026-12-02. This record does
not replace the main active packet. Scope: KRNLEXEC, three guest launch
packages and retirement of patch30/patch31. Existing user installations
and NTDOS.SYS are unchanged.

## Implementation

The independent driver at `src/addon/krnlexec-sys` locates the existing
one-shot DOS classification flag from the unique EXEC instruction sequence,
following NTDOS's low-memory trampoline. It does not hardcode the address.
An unsupported or ambiguous layout rejects installation. Structural MZ/NE
bootstrap, module and export checks select KERNEL executables without hashes
or filenames. EXEC consumes the flag; failure and Ctrl+C paths clean it up.
DOSONLY is never changed. Load after HIMEM and before other INT 21h hooks.
This is a guest-profile driver, not a global CONFIG.NT addition: NT WOW
KERNEL builds also have the recognized structure.

Win30/31 packages now replace only the mouse driver in copied installation
media. They carry KRNLEXEC and SFTCON into Setup and installed profiles.
All kernel media bytes and unrelated adjacent kernel backups are preserved.
Win95 uses KRNLEXEC instead of prepare-kernel; its VMM32, RMM and SETVER
adaptations remain. Older patched installations are not silently migrated.

## Evidence and limits

Task logs are under `build/krnlexec`:

- `verify.exit` and `machine.json`: actual assembled instructions exercised
  with mocked DOS services. Six local Win3.0/3.1/Win95 kernel samples match;
  ordinary modules, malformed/short inputs, failed EXEC, Ctrl+C and ambiguous
  DOS code are rejected or cleaned up as appropriate.
- `KX04/result.json`: real NTDOS, three consecutive synthetic original-NE
  KERNEL executions reach the DOS stub, flag is consumed, DOSONLY remains
  zero and missing-file error propagates. `KX05/result.json` is the
  no-driver negative control.
- `windows/WINSTD-result.json` and `windows/WIN386-result.json`: isolated
  Win3.1 copy reaches Program Manager in each requested mode, reports
  DOSONLY=0 and exits normally. KRNL386 is retail SHA256
  `FBEAF672EE9E917318CE8FCD1D560DB805DBFADF4777039ABBAAFF1A9C75B980`.
- `hook3.out` and `windows/*-hook.bin`: a DOS wrapper around WIN.COM
  records the hook count increasing from zero to one in both standard and
  enhanced modes. Both retain DOSONLY=0 and exit normally. Thus the desktop
  observation is accompanied by an actual kernel-EXEC hook witness.
- `packages.out`, `packages2.out`, `round95.out`: copied-media/package
  APPLY/UNAPPLY preserve kernel bytes and unrelated kernel backups. Mouse
  and other Win95 replacements restore byte-for-byte.
- `profiles.out`: final CRLF scripts pass repeated mode/DOSONLY switches,
  driver load order, PIF fields, unrelated INI preservation and failure
  propagation. `packages3.out` covers Win95 rollback and command checks.
- `docs.out`: documentation governance and relative-link validation pass.
- `publication.log`: normal addon build and manifest publication passed.

The runtime input was NTDOS.SYS SHA256
`66CDD0AB42E21058926A946DED7F19E080404DD703F801B4003DEAFEAC93BE85`.
Driver image SHA256:
`0DCFBA07A15C24AE1D7185487036D52B6D84C8E4F497CEFAB8AD8C51B450B759`.
Hashes identify evidence, not driver recognition rules.

Win3.2 has no local sample and is not verified. Full fresh Win3.0/3.1 Setup
and Win95 interactive startup remain owner manual acceptance. Structural
recognition assumes no concurrent replacement of the inspected executable;
it is not a security boundary. Package command tests use copies and shims,
and do not substitute for that manual acceptance.

## Follow-up tool cleanup

The owner authorized all five reviewed cleanup items. Win1.01 APPLY now
copies SETVER from assets/release; the byte-identical tool-directory copy
was removed. The Win95 mode test checks the retained original's recorded
identity instead of depending on that duplicate. The old fixed-container
startup observer and unused composition-candidate inspector were retired
after checking current executable and documented references. Their sources
remain in Git history; the old adapter inventory now labels its observer
as retired.

The owned Win95 reapply helper now supplies KRNLEXEC before invoking the
current WIN.CMD removal path and cleans it before APPLY installs the release
image. The patch95 identity test no longer requests prepare-kernel or a
kernel input. No production binary changed in this follow-up.

`build/krnlexec/cleanup.out` records passing Win1.01 command orchestration,
patch95 identity/idempotence and Win95 reapply checks for both a profile
without KRNLEXEC and one containing an obsolete driver. Both reapply cases
preserve kernel bytes and install/configure the current release driver.

The later [RMMCOMP delivery](rmm-original-driver.md) supersedes the RMM file-patch portion described above.
