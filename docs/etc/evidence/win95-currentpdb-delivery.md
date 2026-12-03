# Win95 original VMM32 external-driver delivery

Owner scope: finish the CurrentPDB replacement, publish the addon and launcher,
and update O:/WINDOWS for manual testing without backups. This is separate
from the main S27 host audit. No host or original NTDOS source is changed.

## Original identity and responsibilities

The registered expanded VMM32 SHA256 is
BAE0A8C385DA1E1E5F0DF920E54ED0FCB72EF1255234763B7AA8A0A643AF1C0C.
The restored W4 representation is
920E45CA83EB42D91B79155A371BDEFBA903C0159A5306C449E980B4051EDC2B.
This establishes exact original decompressed contents, not identity with a
particular media compression. All seven original 330h operands remain.

PDBCMP95 corrects three data caches before their consumers run, substitutes
two qualified registered callbacks, and intercepts the qualified DOSMGR debug
menu input for its PDB display. It uses the real per-VM NTDOS CurrentPDB at
332h and Exit_Code at 336h, preserving DTA at 32Eh. It writes no original
instruction and invents no DOS-base alias. Full readiness is 63, faults zero;
incomplete initialization invokes VMM Fatal_Error_Handler.

The production image excludes PDB_TEST_API. Registered callback behavior is
validated separately from the intrusive diagnostic fixture. The earlier
forced-callback DOSONLY=1 shutdown timeout remains historical failed evidence;
that arbitrary call is not a supported production lifecycle. The final
release uses normal task execution and original callback ownership.

patch95 is now restoration-only. Exact prior IOS and CurrentPDB modifications
can be reversed; unknown revisions are rejected. KRNLEXEC handles original
KRNL execution, RMMCMP95 handles original RMM, IOSCMP95 handles the IOS data
view. The launcher loads the custom mouse from PATCH and retains the original
SYSTEM mouse file. SETVER uses its own original CLI. No backups are created
or restored, and UNAPPLY preserves unrelated PATCH files.

## Verification and failed attempts

Inputs and raw logs are under build/pdb-external-study. Machine fixtures use
Unicorn only for bounded service/flag/instruction checks; actual acceptance
uses the selected CCPU40 runtime from build/setver-xp/package. They are not
interchangeable evidence. Original input identities and earlier failures are
retained in the [prototype research](win95-currentpdb-external-study.md).

- The original service read/write, three qualified caches, rejection paths,
  application/termination notification, and debug option are machine-tested.
  The debug chain output is fixture-tested; no interactive debugger UI claim.
- runtime-doskey-final passes on actual CCPU/VMM with readiness63/fault0.
  A test-only bounded API temporarily installs request data, invokes the
  production DOSKey handler and restores borrowed data. First-command,
  repeated-command and owner-rejection paths pass. Earlier stage2002 failure
  was an incorrect expectation: original object6+F5 contains `04 exit CR`,
  not an empty string. The fixture now uses those actual original bytes.
- package-roundtrip passes actual SETVER CLI, APPLY, repeated APPLY, UNAPPLY,
  and final APPLY. Original kernel/RMM/system mouse/WIN.COM stay unchanged;
  VMM stays original after restoration. No BAK files are generated.
- The first profile-generation fixture exceeded the historical PIF path
  limit. A short owned fixture is used; its negative test's expected exit5
  is now normalized to test-runner success after assertions.

- The first current-host attempt was rejected by the staging helper before
  any runtime launch because O:/WINNT is outside its allowed build source
  root. The retry stages the current 13 published host images in an owned
  build package. NTDOS/NTIO hashes match the installed original XP files.

## Delivered result

All four DOSONLY/multitask combinations passed with production PDBCMP95,
readiness63/fault0 and 4,000 total PSP/DTA scheduling checks. The current
published host (package9C6DE7C9-4603-46E0-A582-05E244C3F593) also passed
the default profile and another 1,000 checks. Exact runtime identities,
publication hashes and user-tree hashes are in the
[receipt](win95-currentpdb-delivery.json).

Shared addon publication and the final released-package roundtrip passed.
O:/WINDOWS now contains original expanded VMM32 contents, original KRNL386,
RMM and system mouse; compatibility loads from PATCH. Its default generated
profile is DOSONLY0 with multitask enabled. LOGO.SYS is unchanged. SETVER's
configured copy matches the tested installation; its release mother remains
original XP. No backup was created. The initial user-update guard stopped
before mutation on two pre-existing unrelated BAK files (WININIT and an old
DOS-Prompt PIF); the corrected guard verifies they remain unchanged instead
of requiring an unrelated system-wide absence of BAK files.
The known Win95 exit-code-1 boundary remains; this work does not claim normal
shutdown or an MS-DOS restart repair. Manual interaction acceptance belongs
to the owner.

## Installer successor

The owner subsequently retired the offline restoration utility and forbids
installer kernel validation. See [retirement](win95-patcher-retirement.md)
for the current package and PROMPT fix.
