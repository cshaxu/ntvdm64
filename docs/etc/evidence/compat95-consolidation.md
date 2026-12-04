# COMPAT95 consolidation

Owner-approved addon side work, 2026-12-03. Implementation and targeted
verification complete; joint P27 submission remains with the main session. No host
component is built or published by this side work.

Current driver: B40BFBE00E5C2D6A135A3D7D328D3453AA279BF668381894C2E47262F865A8A1.
Eleven-source build receipt: build/.ninja/addon/compat95/build.inputs.json.
Regular and no-logo builds pass; 12 real-instruction fixture cases pass on
each, including refusal with unchanged IVT/device data, vector exchange,
callback, reboot and deferred RMD. Four-profile launcher generation passes.
Unchanged protected-mode IOS adapter fixture passes using TSR_TEST (a first
invocation incorrectly supplied the linked VxD instead of its flat fixture).
Runtime uses an owned copy of O:/WINDOWS and the existing private-desktop
runner. All four DOSONLY 0/1 and NTVDM64 payload enabled/disabled profiles
passed desktop/mode readiness and six file-operation checks (mask 63).
Each ran the exact released driver hash above. All retain the previously
accepted exit=1 boundary, not a normal-shutdown claim. The owned guest copy
O:/tmp/c95 was removed; each runtime has no survivors before scope cleanup.
No full host matrix is requested; the main session owns joint P27 delivery.
The original installation's 1179 files retain their pre-test hashes.
Machine-readable results and source identities: [receipt](compat95-consolidation.json).
Candidate addon copies and generated profile fixtures were removed through
Clear-BuildOutput after ownership/hash review and joining all jobs. The small
build/compat95-merge logs remain for the ongoing joint P27 review, not as a
source, build or runtime dependency. All driver outputs remain in the normal
Ninja cache and assets/release. The documentation gate and scoped diff check pass.

## Changes and review

- One SYS device header and init; eleven ASM files assembled as one image.
- Removed E7A4 provider API, duplicate disk-vector storage, separate INT 2F
  and INT 19 installations and inter-SYS synchronization. The small register-
  preserving indirect FAR transfer remains necessary to call the live slot;
  it neither owns another vector nor connects two drivers.
- Device layout/name/attribute/strategy, bounded SFT and bounded chain checks
  remain. All failing checks precede external mutation. Interrupts are
  disabled only for the non-failing hook/header publication.
- IOS preflight is discarded after init. All hook targets, copied headers,
  callbacks and state remain resident. RMD collection stays deferred.
- Existing logo source is byte-identical under its new filename. Root,
  startup, VKD and RMD behavior is retained; original guest bytes are untouched.
- Regular file sizes: old COMPAT95 5275 + IOSCMP95 897 = 6172 bytes;
  unified 5741 bytes. Declared resident spans: 4986 + 291 = 5277 bytes;
  unified 5105 bytes (before DOS paragraph rounding).
- Build dependencies/receipts and release sources cover all eleven files.
  Nine drivers remain published. Launch and APPLY no longer require/load
  IOSCMP95.SYS. UNAPPLY retains its name solely to clean legacy installations.
- Retired the obsolete fixed-prefix test for the removed private-offset
  consumer; replaced by actual assembled-instruction contracts, including
  VKD/driver residency, chain forwarding, failure atomicity and RMD ordering.

## Verification commands and boundaries

All executions used owned hidden background processes with captured outputs.
Final build PID 35608, real-instruction fixture PID 13276, IOS fixture PID 7216
and four-profile runtime PID 30104 all returned zero. Initial detached launch
attempts produced no result and are not counted as completed builds.

1. tools/build-addon.cmd compat95 and compat95-control: both pass.
2. python test/integration/compat95_dos_machine_test.py with the SYS and
   matching NASM listing: 12 cases per profile pass.
3. Existing IOS VxD fixture with a flat -DTSR_TEST=1 assembly: pass; no
   protected-mode implementation change.
4. win95_launch_profile_generation_test.ps1 -BuildRoot build/c95p:
   four profiles, repeated toggles, failure/no-launch and uninstall pass.
5. win31_runtime_matrix_test.ps1 -Windows95 -Win95ExitBoundary
   -PreparedProfile, existing frozen package build/pdb-external-study/current-package,
   four configurations: all pass. Witness win95_ios_file_io.inc tests create,
   512-byte write, seek/overwrite, exact readback, EOF and missing-file failure.

Retained unsuccessful harness attempts: sandbox denied the first owned guest
copy; the first copied old installation lacked DRVCFG.CMD; the first long
fixture path exceeded the PIF field limit. Reruns used authorized owned copy
access, current package tools, and a shorter physical build path, respectively.
No product workaround, substituted guest binary or weakened assertion was used.
The first governance run encountered another session's not-yet-indexed
reg-winpath-generic record; the indexed final governance run passes.

Not re-proved here: arbitrary DOS layouts, hardware disk boot, unrestricted
TSR histories, normal Win95 shutdown, physical user input or exact animated
logo pixels. Existing limitations remain; successful Windows startup is not
a claim to those behaviors.

Protected-mode IOSCMP95.386 and RMMCMP95.386 remain independent. This reuses
the existing authored mechanisms, not replacement original Microsoft code.

## Owner installation update

Following owner approval, O:/WINDOWS/PATCH was refreshed from the published
eight applicable addon drivers, INI/PIF tools and current WIN/DRVCFG scripts.
The inspected retired IOSCMP95.SYS was deleted; CONFIG.NT now contains one
COMPAT95 entry and no old IOS SYS. Default DOSONLY=0/multitask-enabled profile,
AUTOEXEC.NT and WIN.PIF were regenerated without launching Windows.
All eight installed driver hashes match release; the five VxDs each have one
active SYSTEM.INI entry. PIF points only to O:/WINDOWS and its own PATCH.
Original WIN/VMM/KRNL/RMM/mouse files, LOGO, configured SETVER and MOUSE.REF
are unchanged. A tree scan found no additional listed retired addon versions.
The pre-update files and installation receipt are retained in
build/compat95-install for manual-acceptance recovery. The first invocation
used a CMD-incompatible slash path and made no installation changes; the
corrected owned background deployment and verification returned zero.
