# T495 S6 tools CMD dependency repair

The owner reported that tools/win95-setup/APPLY.CMD closed after entering
O:/pwin98. The normal login environment had no Node.js; the Codex environment
had supplied a private Node executable. PREPARE-CABS.CMD invoked Node after
creating PATCH, so the failed invocation left an empty directory. That exact
empty directory was inspected and removed without recursion; media stayed intact.

The owner requires patch packages to use CMD and existing native tools, with
neither Node nor CMake. Build and generated runtime-staging CMDs may use CMake.
Independent test/audit runners are outside the CMD invocation-chain boundary.

## Implementation

- PREPARE-CABS.CMD coordinates CAB.EXE and INI.EXE using CMD. Cabinet continuation
  validation, every mouse/COMMAND replacement, duplicate catalogue occurrences,
  cabinet/size/checksum metadata and APPLY/UNAPPLY backup ownership are retained.
- cvidc.cmake replaces the build-time JavaScript projection, preserving all four
  generated files byte-for-byte and unchanged-output timestamps.
- verify-vdm-tib.cmake retains COFF bounds, symbol storage, linked ownership,
  overlap and startup-binding verification after production/diagnostic links.
- package-manifest.cmake replaces Node in three generated staging CMD templates.
  It validates lexical keys before JSON normalization, preserving duplicate-key,
  numeric spelling, component-set, path, hash, UUID and size rejection.
- Removed obsolete production JavaScript implementations. The independent
  test-side manifest reader remains under test/support as a validation oracle.
  No new native helper, original-source modification or product ABI was introduced.

## Targeted five-step delivery

1. Cached bootstrap, x64 and x86 SPC486 builds passed with Node absent from the
   child PATH. No source in src or addon changed. Four CVID outputs retain their
   pinned hashes. The only relinked image is ntvdm.exe: comparison with the
   retained pre-build input proves only COFF/export/debug timestamps differ.
2. Tools are delivered directly under tools; native prerequisites remain the
   existing assets/release products. The execution policy excludes tools from
   host dual publication, so no O:/WINNT runtime or release UUID was replaced.
3. Final targeted tests passed: 37 CMDs and nine templates plus build CMake
   dependency checks; generated-output positive/negative checks; package identity,
   manifest malformed-input and physical-stage/refresh controls; Win95 launch
   profiles; Win95 and Win98 complete media preparation/recovery tests.
4. The task-specific commit carries scripts, maintained tests and this receipt.
5. Push to main completes delivery; the actual commit is reported to the owner.

Win95 verified 1,968 members and four changed CABs. Win98 verified 5,584 members
and five changed CABs. Both use a PATH containing only Windows/System32 and
Windows, and media directories containing spaces. Both verify original compressed
streams, replacement file hashes, catalogue values, modified-backup/current-CAB
refusals, unrelated PATCH preservation and exact original hashes after UNAPPLY.
A separate O:/tmp copy also passed APPLY/UNAPPLY without Node/CMake. All 75
prepared Win98 cabinets matched the prior implementation exactly.

Machine-readable receipts: [build](t495-s6-cmd-dependencies/build-result.json),
[worker equivalence](t495-s6-cmd-dependencies/worker-equivalence.json),
[media regressions](t495-s6-cmd-dependencies/media-regressions.json),
[isolated copy](t495-s6-cmd-dependencies/media-result.json).
Detailed local logs are under build/t495-s6. Initial sandbox denials while
creating O:/tmp fixtures were environmental failures; authorized isolated reruns
passed. No such attempt is counted as a product failure or passing test.

Mirror delta: zero points, zero lines, including non-#error differences. No
original guest was changed or rebuilt. This validates patch preparation and
launch configuration, not completion of a new Win98 installation.
