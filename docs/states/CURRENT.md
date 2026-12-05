# Project Status

## Current Work

**No active M/T/S packet.** T490 S13 is closed by P1; T490 remains open.

S13 replaces the two stale EGA/VGA CPU40 mask bindings with the existing
SetWritePointers selector and also repairs rotation restoration to zero.
Cached full build, 26-hash host dual publication, native C-VID regression,
and three original-driver Win31 pixel/lifecycle variants passed (96 rectangles,
3072 pixels, normal exits). No original guest change and no Full rerun under
this S's owner-requested small-five scope. Package and mirror baseline below.
Mirror delta +4 non-error points/+8 lines; old ntstubs accounting corrected
separately by +1/+4 without source modification. Residual inventory retained.
[Review](../etc/evidence/t490-s13/README.md),
[receipt](../etc/evidence/t490-s13/result.json).
The containing commit delivers S13; unrelated Win31 performance work is preserved.

## Previous S Closures

M0 T490 S12 is closed by P1: SETUP.CMD now skips ScanDisk by default (/IS),
including O:/pwin95/PATCH/SETUP.CMD. Repository and manual-test scripts match;
the local setup ZIP is refreshed. Actual PIF inspection and the default/explicit
option test passed. The owner confirms the reported installation stall is fixed.
This accepts the requested skip behavior, not an internal ScanDisk root cause.
No host/guest/addon binary change, Full rerun or O:/WINNT tool publication.
[Review and manual acceptance](../etc/evidence/t490-s12/README.md),
[receipt](../etc/evidence/t490-s12/result.json). Mirror delta 0 points/0 lines.
T490 remains open; S13 above follows the closed S12.

M0 T490 S11 is closed by P1: removed the mistaken O:/WINNT/packages destination,
57 identified addon/tool files and DUMPBIN; restored original guest MOUSE.DRV.
The guest ZIP remains unchanged, with 73 original file identities verified.
Tools/addons may no longer be published into O:/WINNT or assets/winnt.zip.
Setup entrypoints remain under tools; addon outputs remain in assets/release.
Both addon publisher entries reject runtime destinations. Targeted checks passed;
no host/guest binary rebuild, runtime publication or Full was required.
[Cleanup and evidence](../etc/evidence/t490-s11/README.md).
Prior S closure retained below the S12 result.

M0 T490 S10 is closed by P1: Win95 Setup now uses one SETUP.CMD entry,
automatically locates its media, integrates installed-Windows preparation,
and uses direct host paths like the other setup packages. INSTALL.CMD is
removed; no DATA directory was added; generated profiles live in TEMP.
Seven targeted groups passed. The mistaken packages publication was removed by S11 above.
No host/guest code changed and mirror delta is 0 points/0 lines. No new Full
or interactive two-stage installation is claimed for this script-only change.
[Review and limits](../etc/evidence/t490-s10/README.md) and
[receipt](../etc/evidence/t490-s10/result.json).
S10 publication history is superseded by the S11 boundary above.

M0 T490 S9 is closed by P1: configuration-free session-memory FATADD, existing
filesystem-provider exports and Run16 guest-path query are delivered. Cached
full build, dual publication, 35/35 Full gates (retained attempts plus failed-only
retries), real Win95 stage1/stage2 and ordinary relaunch passed. Known Win95
exit1 remains explicit; bounded desktop observation is not normal shutdown.
[Review and acceptance](../etc/evidence/t490-s9/README.md),
[receipt](../etc/evidence/t490-s9/result.json), and
[admitted plan](../etc/operations/t490-s9-fatadd-session-memory-plan.md).
Unrelated Win31 performance records
are preserved outside this delivery. Mirror delta0 points/0 lines; no guest change.

## S8 Closure Record

Original two-stage installation and relaunch passed; see the
[S8 P2 acceptance](../etc/evidence/t490-s8/p2-installation.md).

## S5 Closure Record

The installation predecessor is retained as inherited evidence by the
[S8 review](../etc/evidence/t490-s8/review.md). S8 P2 supplies the subsequent
actual final-package installation acceptance; no new S5 verification is claimed.

[P2 installation acceptance](../etc/evidence/t490-s8/p2-installation.md) and
[receipt](../etc/evidence/t490-s8/p2-result.json). P1 addon build/publication
and native tests remain valid for the unchanged package. No host or original
guest change; mirror delta 0 points / 0 lines. No Full under addon-only rules.
Unrelated Win31 performance work remains preserved and excluded.

## S8 P1 Delivery (superseded by P2 acceptance)

Unified win95-setup now owns media APPLY/UNAPPLY/SETUP and installed
INSTALL/REMOVE/WIN; standalone win95-launch is retired and callers updated.
CAB replace changes only MINI1.CAB, WIN95_10.CAB and PRECOPY2.CAB in qualified
media. Other26 CABs and all original compressed streams remain byte-identical;
only the three changed CABs receive backups. Existing compressed bytes for
replaced members remain unreferenced; flat-media CAB sizes may grow. Unsafe
continued replacements are refused, never silently repacked.

Canonical cached addon build, dual CAB/package publication, final published
CAB/member preservation and recovery tests, generic local/identity/spanning
cases and24-member package identity checks passed. Unchanged profile and
completion evidence is retained. Real S5 installation evidence remains
explicitly inherited, not a fresh S8 guest installation. No Full under the
addon-only rule; mirror delta0 points/0 lines, original guest and13 host images
unchanged. Only CAB.EXE changes among20 addon binaries.

[Review](../etc/evidence/t490-s8/review.md) and
[receipt](../etc/evidence/t490-s8/result.json) record the containing delivery.
Published: assets/release/CAB.EXE and O:/WINNT/SYSTEM32/CAB.EXE;
assets/release/win95-setup.zip and O:/WINNT/packages/win95-setup.zip.
Unrelated Win31 performance documents remain owned by their session.
## S7 Closure Record

Cursor-neutral V86 text transfer implemented in the addon: no per-cell BIOS
cursor motion or temporary hide; apply retains requested final cursor state.
One bounded capture/apply routine reuses instanced scratch memory. Original
guest, mirrors and13 host components unchanged. Addon build/publication passed.
Final isolated Win31 windowed editors passed read/write/save/close and ordinary
mouse movement; finite samples show visible caret after movement. The previous
persistent loss was not stably reproduced by automation; the owner now confirms
the original manual case is fixed and explicitly authorizes S7 closure. Same-binary frontend-input follow-up also passed; timestamped
post-movement frames prove caret visibility through the frontend sink. No Full.
Published release and all four authorized PATCH
locations share SHA256 AD1112BCBDB0C0D8AA38277DA432432E29978EF2EE473766F1CAE94E172023D2.
[Repair](../etc/evidence/t490-s7/cursor-repair.md) and
[receipt](../etc/evidence/t490-s7/cursor-result.json). P2 was temporary fallback,
not final repair; P1's hide/restore approach is superseded. Mirror delta0.
Historical S7 P1/P2 are superseded by the accepted cursor-neutral repair above.
[Original receipt](../etc/evidence/t490-s7/result.json) and
[temporary rollback](../etc/evidence/t490-s7/rollback.md) retain their evidence.

## S6 Closure Record

Owner-directed generic CAB import from the neighboring uncommitted S5 inputs.
Only CAB source/README, canonical build/publication and related tests are
selected; no Setup/Launcher/DOSROOT/FATADD/COMPAT95 or original guest change.
The source C body matches its recorded neighboring input exactly.

Cached addon build, dual CAB publication,9-cabinet generic roundtrip and
replacement tests, malformed/oversize/output refusal checks and publication
positive/negative controls passed. No host rebuild or Full under the owner's
addon-only override. The13 host images and prior19 addon binaries are unchanged;
CAB.EXE is the20th addon image (9 utilities plus11 drivers). Mirror delta0.
[Review](../etc/evidence/t490-s6/review.md) and
[receipt](../etc/evidence/t490-s6/result.json). Its containing delivery was committed and pushed.

## S4 Closure Record

Owner-directed import of FATADD backend-failure behavior from fe3d46897.
Only the independent addon ASM changes: failed VDD initialization leaves a
resident not-ready provider for INT13/25/26, with FFFF backend status on INT2F.
Normal operation and interception scope are unchanged; retry requires a fresh
guest session. The original guest and all thirteen host components are unchanged.

Canonical cached addon build and dual FATADD SYS/DLL byte verification passed.
Native contracts, six real DOS normal/failure/duplicate combinations, real
Win95 DPMI two-volume access, and addon publication verification passed.
Win95 retains the accepted exit1 boundary. Owner explicitly waives Full and
host rebuild for this addon-only S. Initial fixture-path and status-format
verification failures are retained with their targeted corrections.
[Review](../etc/evidence/t490-s4/review.md) and
[receipt](../etc/evidence/t490-s4/result.json). The containing delivery records
commit/push; mirror delta0, original guest/archive unchanged.

## S3 Closure Record

T490 S3 P1 imports the neighboring COMPAT95 DOS7 version-table service and
removes Win95 Patch's private SETVER dependency. A real DOS comparison caught
and corrected loss of the caller's IF flag in the imported AX3306 wrapper.
Original DOS EXEC still owns per-process version selection. The optional
FATADD launcher path validates SYS/DLL/INI and supplies the child environment.

Cached full build, dual32 hash verification,12 DOS version contracts, four
launcher configurations, repeated APPLY/UNAPPLY, addon publication checks and
Full35/35 passed. Full retains five initial passes and adds30 failed/unexecuted
gate results from the same final product inputs; the manifest-field test error
is retained, not erased. Commit/push are represented by the containing delivery.
[Review](../etc/evidence/t490-s3/review.md) and
[receipt](../etc/evidence/t490-s3/result.json). Original guest, winnt.zip and
released original SETVER are unchanged; mirror delta0. No full DOS7 API or
Setup completion claim; known Win95 natural exit1 remains explicit.

## S2 Closure Record

S2 P1 productizes FATADD.SYS and its x86 VDD with the neighboring functional
and short-name corrections, explicit Storage/Volumes configuration, validated
boot-state reload and exclusive lifetime. Cached full build, dual30 publication,
native/DOS/missing-DLL/Win95 contracts, addon publication checks and Full34/34
passed; final Full combines33 unchanged gates with the revalidated FATADD gate after correcting stale-timestamp producer dependencies. [Review](../etc/evidence/t490-s2/review.md) and
[receipt](../etc/evidence/t490-s2/result.json). The containing commit records
this closure. No host mirror/original guest/archive change; mirror delta0.
Optional Win95 launcher wiring is explicitly carried into S3, not silently
claimed as part of S2's explicit CONFIG.NT/environment-interface acceptance.
## S1 Closure Record

Owner-directed feature a4d536fe2 is integrated with main98918d263; both histories
are preserved. Cached full build, dual26 publication, native11 contracts,
DOS7 cases, Win31 mapping/two VM return orders and Win95 mapping passed.
Full33/33 passed on package3B670739-DC57-4011-B061-615EE65517EF: retain five initial
passes and continue only28 failed/unexecuted gates under PowerShell7. Product
source stayed unchanged after publication. [Receipt](../etc/evidence/t490-s1/result.json)
and [review](../etc/evidence/t490-s1/integration.md). The containing merge commit records this delivery; subsequent Setup installation
work is not claimed by this S1.
Current non-guest census1417 files/878 byte equal/1183 post-error equal/234
unequal;1747points32654lines (26376 removed+6278 added). Delta+25points/+61lines
across13 mirrors; all current points remain in the remaining-diff register.

## Latest Delivery

T490 S7 P3: cursor-neutral transfer built/published; focused diagnosis and owner manual acceptance passed; S7 closed. See current P3 receipt above.

Historical T490 S7 P1: NTVDM64 addon cursor preservation; built and published, tests
explicitly waived by owner. [Receipt](../etc/evidence/t490-s7/result.json).


T490 S6 P1 publishes CAB.EXE only, with targeted addon acceptance. Host runtime
identity remains unchanged. [Receipt](../etc/evidence/t490-s6/result.json).

T490 S4 P1 adds the FATADD unavailable-backend protection with targeted
acceptance under the owner addon-only override; no new Full is claimed.
The thirteen host images retain the S3 package below.

T490 S3 P1: COMPAT95 version service, Win95 SETVER retirement and optional
FATADD launcher integration. Full35/35 and all targeted checks passed.
Package7F1E1F63-06B8-47E6-8D48-4183CB4C9917 matches both publication locations.
[Receipt](../etc/evidence/t490-s3/result.json). The containing commit delivers S3.

## Current Technical Baseline

APP_VERSION0.0.483, protocol67; CCPU and13 host images including NTVDMD.DLL,
VCDEX.DLL and VJOY.DLL. Published S13 package:
EEE7E5B0-D870-4DDD-8227-04EA185A2964. All 13 host images match
assets/release and O:/WINNT/SYSTEM32. S9 Full35/35 remains historical evidence,
not a Full acceptance of S13. The 73-member guest archive is unchanged.
Under S11, addons and setup tools are excluded from O:/WINNT and winnt.zip;
their release artifacts remain in assets/release and entrypoints under tools.

Source baseline: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Non-guest mirrors:1417 files,878 byte-identical,1181 identical after evidenced
#error exclusions,236 different,1752 points/32666 changed lines.
Raw newline, EOF and #line differences count. S13 measured delta +4 points/+8
lines; separately corrected stale ntstubs.c accounting by +1 point/+4 lines.
T490 S1 mirror delta0 total files/+25 points/+61 lines (13 changed mirrors). The
[main register](../etc/evidence/t485-s1/s22-points.csv) and
[remaining inventory](../etc/evidence/t485-s1/s22-pending-decisions.csv) retain
all actual remaining differences, including approved ones.

Original guest1746/1746 files retain the prior byte-exact result; none were
changed or rebuilt in T490 S1-S3. Approved SP3 binaries are not claimed to be
reproducible builds of SP1 source. Known Win95 exit1 and owner-approved
unsupported journal recording/playback remain explicit. No whole-application
performance improvement is claimed from local microbenchmarks.

## Preservation

Main build/t487/source-evidence preserves1523 raw files/80122867 bytes with
matching hashes; build/t487/admission/a15-source.bundle preserves the fixed
Git range. The source worktree/branch and unrelated symbol research remain.
[Preservation receipt](../etc/evidence/t487-s1/preservation.json).

## Recent M0 Closures

- [T489](../history/m0-t489-closure.md): five issues dispositioned; no production repair; Shell test runner corrected.
- [T488](../history/m0-t488-closure.md):10/10 preserved guest I/O reconciliation; no missing changes.

- [T487](../history/m0-t487-closure.md): complete A15 takeover and acceptance.
- [T486](../history/m0-t486-closure.md): A01–A14 integration and acceptance.
- [T485](../history/m0-t485-closure.md): XP migration and final reconciliation.
- [T484](../history/m0-t484-closure.md): CMD/BAT build migration.
- [T483](../history/m0-t483-closure.md): preceding baseline/audit work.

## Recent Governance

The product is committed/pushed. This test/documentation-only closure records its
verified package and evidence; no additional product change or repeated Full.
WOW performance is owner-closed under T487. T488 and T489 are owner-closed; T490 now owns Windows95 Setup installation.
