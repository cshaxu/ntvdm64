# T490 S9 FATADD session memory and unified drive access

## Admission status

Owner admitted implementation and delivery on 2026-12-04 after closed S8.
CURRENT is the sole active-packet authority. This plan is not an acceptance
record; the independent Win95 DOS-return investigation remains separate.

## Objective and owner decisions

Remove FATADD's independent configuration and persistent private disk state.
The owner explicitly confirms there is no required use case for preserving
FATADD MBR/boot-sector changes across sessions. Do not retain persistence or
block this work on a hypothetical cross-session boot-state requirement.

- Keep ntvdm64.ini and the existing filesystem owner responsible for drive
  identity, path resolution and real file operations.
- FATADD must not distinguish mapped from unmapped drives, parse ntvdm64.ini
  itself, or keep another drive/path mapping table. Consume the existing
  filesystem provider's admitted drive capabilities through a narrow interface.
- Keep synthesized geometry, MBR/VBR changes and other private FATADD state
  in session-owned memory, release it at session end, and reconstruct it on
  the next start. No private state directory, boot files or filesystem lock.
- Remove FATADD.INI, Storage/Volumes configuration and NTVDM_FAT_CONFIG from
  the active product, installation and test contract. Do not replace them
  with another configuration format or an automatic temporary state directory.
- Preserve real ordinary-file writes and the existing supported sector-write
  contract. Only private disk state becomes ephemeral; installed files do not.

## Implementation scope

1. Trace FATADD initialization, drive enumeration, file access and teardown.
   Reuse the existing drive/filesystem owner. If a capability export is missing,
   identify the smallest provider interface and its lifecycle before editing.
   No raw host-disk fallback and no direct access bypassing that owner.
2. Refactor src/addon/fatadd/fatadd.c and its necessary SYS/ABI consumers to
   remove config parsing, private-state file I/O, reload and file locking.
   Retain failure propagation, bounded buffers and per-session isolation;
   use no new queue or parallel state machine.
3. Update tools/win95-setup APPLY/SETUP/INSTALL/WIN and cleanup/package paths.
   Setup source and installation-directory resolution currently use Volumes:
   route those consumers through the same existing filesystem authority,
   rather than silently removing validation or inventing a tool-private map.
4. Update FATADD documentation, related fixtures, release manifests and package
   requirements. Retire obsolete persistence/config assertions and add tests
   for the new lifecycle. Preserve historical evidence as historical.

Expected surfaces are src/addon/fatadd, tools/win95-setup, their build/package
and targeted-test inputs, plus only the existing filesystem provider/export
boundary if required. No original guest modification or recompilation.
Mirror diff is not estimated as zero before that boundary is audited; report
exact non-error points and added/deleted lines for any proposed mirror change.

## Acceptance and delivery

- Initialization and supported disk/file operations require no FATADD.INI,
  storage environment setting or writable private-state directory.
- In-session boot-sector write/read is consistent; a new session regenerates
  the initial view, while real file writes survive. Concurrent sessions do
  not share private boot state or contend on a former fatadd.lock.
- Mapped and ordinary admitted drives use the same provider contract. Verify
  C/D mapping and unmapped-drive cases, unsupported operations and unavailable
  backend behavior without falling through to physical host disks.
- Original Win95 first-stage installation, second-stage initialization and
  ordinary relaunch work with the configuration-free FATADD path. Reuse valid
  unchanged evidence but do not substitute earlier persistence-mode results
  for these changed installation/lifecycle contracts.
- Build and dual-publish the affected addon/package, verify final hashes, run
  targeted tests on those binaries, then review, commit and push. Addon-only
  work does not require Full. If any of the thirteen host components changes,
  apply the host build/publication/Full rules in EXECUTION.md.
- Report removed configuration/state mechanisms, provider/lifetime ownership,
  actual test results and remaining limitations. No closure before delivery.

P1 implementation and acceptance are complete; see the
[delivery record](../evidence/t490-s9/README.md). The containing commit closes S9.
