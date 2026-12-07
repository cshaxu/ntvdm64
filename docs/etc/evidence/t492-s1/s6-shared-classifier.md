# T492 S6 shared executable classification and LFNCMP95 relocation

Run16 and NTVDM use the same `lib-win32/process-image` application search and
identification code. Each caller supplies its actual filesystem and PATH
context. Both production images import `KERNEL32!GetBinaryTypeW`; the Win32
subsystem check uses the existing image-section metadata. The VM ingress
reads the copied OEM COMMAND tail and environment, classifies against the
guest path context and returns DOS/PIF launches to ordinary COMMAND re-entry.
The shared helper owns no console, worker, or task policy.

The non-excluded XP SP1 mirror delta is zero points and zero lines. The
original guest and `assets/winnt.zip` are byte-identical to the batch input.

## Targeted evidence

- The host API and original classifier agreed for the tested DOS COM and MZ
  fixtures, Win16 NE, DOS PIF, suffix policy, DLL rejection and missing file.
- The x86/x64 PE image fixture passed 424 checks and had no handle growth.
  COMMAND capture, mapped guest launch, VM ingress and application search passed.
- On isolated Win3.1 enhanced mode with DOSONLY=0 and NTVDM64.386 enabled,
  bare, relative and absolute DOS names all re-entered the original worker.
  Run16 parent, worker identity, Windows scheduling and normal exit were observed.
- With NTVDM64.386 disabled, the eventual absolute and bare cases passed on the
  final package. An earlier bare run re-entered the same worker and exited
  normally but missed the concurrent heartbeat assertion. The pre-change
  package and the final-package control both passed the repeated bare witness.
- The thirteen host artifacts in each publication destination match package
  `DA8E38A8-A4D8-4349-A226-785DA5875E32`.
- All eight build graphs passed the A/B library boundary audit. After removing
  the unused C include roots and forced header from the A-layer compile
  command, all thirteen rebuilt, identically stamped host files matched the
  published package byte-for-byte with only COFF and debug timestamps masked.

## LFNCMP95 VDD

The directory moved under `src/addon/win95-drv`, next to its guest counterpart.
Both CMake graphs, the DLL contract fixture, source provenance and the
release manifest follow the new path. The Git blobs for the C translation
unit and the request ABI header are identical to their prior blobs.
Source digests use the LF checkout bytes.

The x86 DLL rebuilt successfully. Against the published DLL, it differed
only in the COFF and debug directory timestamps, so the published DLL
retains its existing bytes and SHA256. The real-DLL contract passed
registration, dispatch, Unicode paths, sharing, rollback and malformed
request checks. The missing-export test rejected and unloaded the module
on all 32 attempts.

## Full verification

All 36 gates passed across three runs, covering 7, 13 and 16 distinct gates.
Each run verified the same thirteen published file hashes. The shared runtime
manifest SHA256 was
`61D4F4CB57F4BFAEF3C32E915FC6077FC6991DC52157AB5AB367935135354097`.
Continuations corrected the shared addon build-file digest and selected the
right window observer for the WOW frontier gate. The host package and the
published addon executables were identical across the gate runs.
