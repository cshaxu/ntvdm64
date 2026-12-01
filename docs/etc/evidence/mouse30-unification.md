# Shared protected-mode mouse driver

Owner-directed side task: rename the former mouse31 implementation to mouse30,
retain the tested Win3.0-compatible container, and publish only MOUSE30.DRV for
Win3.0/3.1/95 protected-mode use. This does not change the active mirror audit.

## Implementation

- `src/addon/mouse30/mouse30.asm` now owns the complete implementation.
  The former include wrapper and mouse31 source directory are removed.
- The NE header is unconditionally at 0x400 with expected Windows version 0x0300.
  Input handling, DPMI callbacks, exports and data layout are unchanged.
- The only protected-mode mouse release is `assets/release/MOUSE30.DRV`.
  MOUSE31.DRV and its manifest/build target are removed. Real-mode MOUSE101
  and MOUSE203 remain separate and unchanged.
- Win30 Setup, Win31 Setup and Win95 launch consume this same release image.
  Win31 installs its compressed form as MOUSE.DRV; Win95 preserves the active
  filename selected by SYSTEM.INI. Adjacent original backups remain unchanged.
- Test consumers use mouse30 build targets and paths. Win31-specific fixture
  names still describe the guest scenario, not a second driver implementation.

## Verification

The rebuilt and published SHA256 is
`B2F5DE7A5B88E6E2AC79441D9A888CE311EAE4A7E12018613DA1401581C866FC`.
It is byte-identical to the MOUSE30 candidate tested immediately before the
rename. The receipt records that identity and the checks below:
[results](mouse30-unification-result.json).

- `tools/build-addon.cmd all` and `mouse30-tests` passed.
- CMD publication passed with six drivers and eleven native utilities.
- The existing NE ABI audit now checks header offset 0x400 and version 0x0300;
  fixed/resident code/data and the five driver exports passed.
- The addon publication test passed, including rejection of an invalid build
  receipt, candidate qualification invalidation and destination-copy failures.
- Isolated Win101/203/30/31 media APPLY/UNAPPLY passed byte-exact restoration.
  Win30 PATCH and expanded Win31 MOUSE.DR_ matched the released MOUSE30 hash.
- A minimal Win95 installation-file copy passed APPLY, MOUSE30 hash verification,
  adjacent mouse backup and UNAPPLY restoration. O:\WINDOWS was not modified.
- Win3.1 standard and enhanced modes loaded the same driver and passed actual
  USER cursor movement, button down/up, application close and Windows exit0.
- Win95 passed the same mouse checks and natural process retirement. Its exit1
  is the previously accepted boundary, not a newly fixed shutdown behavior.

Runtime checks used the pinned `build/t485-s23/p55/runtime` package, NTVDM SHA256
`5AD7523AF6A78291E025861B8E37F405DAE36629B17D2606C513FDDA410CC737`.
They used the existing private-desktop native input sink, not Computer Use.
Physical/RDP capture, complete DOS VM lifecycle and Full regression were not
revalidated by this packaging-only change. Original guest binaries were not
rebuilt. User installations and source media were preserved.

Diagnostic scripts and detailed logs remain in `build/mouse30-compat-check`
and `build/mouse30-unify`. The owned O:\tmp installation/media copies were
removed. The side task did not commit. Main-thread P69 audits and submits this complete
change with the owner approval. [Main review](t485-s1/s23-p69-result.json)
checks source/asset identities and reuses the bounded evidence above; it does
not claim the P55 runtime observations were made on P68.
