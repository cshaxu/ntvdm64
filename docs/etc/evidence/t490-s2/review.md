# T490 S2 — FATADD productization

## Scope and integration

The owner requests the neighboring worktree's FATADD functions and fixes,
not merely a copy of its earlier committed experiment. The exact reviewed
uncommitted inputs are recorded in [neighbor-review.json](neighbor-review.json).
The production implementation moves to src/addon/fatadd; the former test-owned
implementation and metadata-only variants are removed. Tests include this one
production implementation rather than maintaining another disk algorithm.

Imported behavior includes Unicode file access, configurable volume roots,
valid OEM short names and host-generated aliases, skipping names without a
representable alias, and explicit failure for unconfigured INT13 disks. The
bounded diagnostic ring and INT2F presence interface remain. The canonical
CMD/CMake addon producer replaces the research worktree's standalone build.

Productization additionally separates optional logging from persistent boot
state, reloads and validates the 1024-byte MBR/VBR state, holds one exclusive
storage lock for the VDD lifetime, and rolls back partial initialization.
The configured storage directory may not be inside a projected volume.
No original guest, host mirror or winnt.zip member is modified.

## Deliberate limits

This is a directory-backed FAT16 view, not a complete writable block device.
Existing-file sector updates and geometry-preserving private MBR/VBR writes
are supported. FAT allocation and arbitrary directory metadata edits, BIOS
boot and EDD are not claimed. DOS drive-letter allocation remains the S1
mapping provider's responsibility. Separate installations require separate
storage directories; changing volume roots does not migrate boot state.

## Verification and test preparation

Cached full product build and addon build/publication returned zero. The
published package passes native two-volume, resize, OEM, state reload,
exclusive-lifetime and failure-rollback checks. Real DOS positive and missing
DLL negative cases pass, including return from the actual DOS request.

The first Win95 attempt failed before desktop: the current installed source
had no PATCH/SETVER.EXE, while this checkout's launcher still requires it.
The isolated runner now applies the complete current released Win95 patch to
its owned copy before selecting a profile. Applying through a physical short
runtime stage is required; the failed long-path attempt remains in evidence.
No real installation was changed. The succeeding run is
build/private-drives/win95-1ce218ee5f1144d0b6febdf1e3c0d4df: desktop witness,
two protected-mode volume operations and lifecycle pass. Its Win95 exit 1 is
the existing explicit boundary, not normal exit zero.

The addon publication regression also passes, including rejection before
publication on receipt mismatch. Its metadata comparison now compares SHA256
hexadecimal values case-insensitively; all other metadata remains exact.

Final Full coverage is34/34:33 unchanged gates from the initial run plus the complete final FATADD gate after the producer correction below. Cached full build, dual30 publication and gate identities are recorded in [the receipt](result.json). The containing P1 commit delivers S2; its push is checked separately. Targeted evidence was not substituted for Full.
The separately requested COMPAT95 DOS7 version service and removal of SETVER
belong to S3 after S2 closure; no neighboring Setup/CAB changes are included.
The neighboring WIN.CMD optional FATADD file checks, DEVICE entry and launch
environment are coupled to that launcher work and will be carried into S3.
S2 verifies the explicit CONFIG.NT/environment interface documented by the
addon; it does not claim that optional launcher wiring is already imported.

## Precommit producer correction

The initial Full34/34 is retained but is not proof of the imported SYS request
ring. Precommit binary inspection found the released SYS was388 bytes although
the reviewed source included the ring. Copying the neighbor's source retained
an old timestamp: the producer skipped assembly, while its independent receipt
recorded the new source hash. The old SYS/DLL and initial receipt are preserved
in build/t490-s2/stale-fatadd.sys, initial-fatadd.dll and initial-result.json.

The canonical driver image now depends on the generated source/tool identity,
not just source mtimes. The child x86 object's dependency carries that identity
through to compilation. The actual-producer regression backdates both ASM and
C to2000, confirms reassembly/recompilation, restores original bytes/timestamps,
and rebuilds. It passes. The DOS witness now validates actual bounded request
records; a presence-only old SYS cannot pass it. The rebuilt SYS is1851 bytes.

Only FATADD.SYS/DLL binary hashes changed. The13 host images and all other
addons remain unchanged, so the33 Full gates that never load FATADD are retained;
the complete FATADD gate passed after final dual publication (build/t490-s2/full-fatadd-final). Its Win95 witness is build/private-drives/win95-ee98b9ed38a1490fb9a7e26dbd2e84d3. No unaffected Full gate was rerun.

## Mirror accounting (unchanged)

No mirror edits: 1417 non-guest files, 878 byte-identical, 1183 identical after
evidenced #error exclusions, 234 different; 1747 points and 32654 changed lines
(26376 removed, 6278 added). All S2 deltas are zero. This reuses the unchanged
S1 census rather than calling addon source migration a mirror reduction.
