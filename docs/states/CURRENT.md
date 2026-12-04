# Project Status

## Current Work

**Active: M0 T486 S3** (Ordinary Mode), mapped-drive raw disk boundary and
Win95 installation feasibility. S2 remains closed with its own evidence.

## Rebased Source Baseline

Rebased from 6f96de996 onto main c5969a1c2; one combined feature commit.
Backup: backup/private-drives-before-rebase-6f96de996. Only documentation
conflicted; indexes and this packet are retained. Test callers follow tools/test. Main's
uncommitted files and remote refs are untouched. Assets match the new main
baseline. No build/runtime rerun for this rebase: the [quality receipt](../etc/evidence/private-drives/quality-repair.json)
retains its original source/package scope. Main's T486/T487 histories remain
separate from this independent mapping packet.

## Active Packet

| Field | Record |
| --- | --- |
| Identifier Mode | M0 T486 S3, Ordinary Mode. |
| Admission And Approval | Owner requests unified mapped-drive raw-access protection and Win95 installation support; no executable-name special cases and no real-host-disk write tests. |
| Objective | Owner authorizes external-driver FAT disk emulation sufficient for genuine Win95 Setup file-copy completion: actual files, consistent sector views and retained successful writes; isolated directories only, no host-core changes. |
| Non-goals | Full FAT implementation at this stage; main integration, shared publication, physical-disk access tests, guest binary patches, executable-name filters or silently discarded sector writes. |
| Candidate Proposal | [Directory mapping](../proposals/proposal-private-drive-directories-001.md). |
| Reference Baseline | 983ac993a, runtime37 Full33/33; raw disk operations were outside S1/S2 acceptance. |
| Files And ABI Surface | Owned mapped-launch conversion, FAT addon and native contracts; retain existing ABI and raw boundaries. |
| Applicable Rules | Execution, architecture, coding, documentation and source policy; original media immutable. |
| Verification | Fail-before-native-I/O tests using trap providers/isolated images; mapped boot and regression; actual Setup evidence only after all disk writes are isolated; cached build, independent dual publication and Full for closure. |
| Expected Markers | No host raw open for mapped drive or alias, including cached paths and invalid VM selection; readback consistency for any admitted virtual-sector support. |
| Asset Needs | Owned test directories/images and copies of existing user-supplied Win95 installation media. |
| Reporting Requirements | Distinguish host-volume protection from successful installation, preserve failures and exact source/package/input identities. |
| Stop Conditions | Any path can write a real host disk; conflicting file/sector views; do not claim installation success from ignored writes. |
| Exit Criteria | Actual Setup trace with reached operations, attempted changes, blocked frontiers and unexecuted stages distinguished; minimum plan justified by those observations. |
| Original Owner Request | Protect mapped raw disk access and format centrally, and allow Win95 installation including SYS-style boot-sector operations on mapped storage. |
| Similar-Issue Sweep | DOS INT25/26, disk IOCTL, BIOS paths, fixed/removable disks, aliases, volume open/query, cached handles and asynchronous context. |

## S3 Multi-volume Addon Prototype

Owner authorizes one independent virtual BIOS disk and one partition per
configured guest volume. Scope is test addon/fixture code only: explicit
DOS-letter/BIOS identity, separate FAT state and private boot files, isolated
DOS and Win95 checks. No host-core edits or real-host raw-disk tests. Local
branch only; no remote publication. The native C/F routing and isolated C/D DOS + Win95 protected-mode witnesses
pass with separate private MBR/VBR files. Win95 automatically queries both
BIOS disks; the Win16 task compares real-file bytes to virtual FAT data and
writes/reads both VBRs through DPMI-reflected INT13. Normal exit, native IOS
paths and fresh Setup to non-C remain unverified; see the actual-media report
and its multi-volume receipt. No production files or published host assets
changed; prior single-C Setup evidence does not validate multi-volume Setup.

Owner now requests FATADD.SYS + FATADD.DLL packaging. The guest character-device
INIT uses existing BOP58 and reports its resident boundary; tests no longer
EXEC a COM installer. DOS/Win95 verification and DLL-missing negative control
are recorded separately in the actual-media report. No host-core changes.

## S3 P1 Progress

Runtime38 C088D4A5-9701-4B37-9972-C1D67AD36DF7 contains the unified raw-volume
policy and original fixed/floppy/geometry hooks. Cached build, counted-trap
backend tests and an all26-letter isolated DOS boot pass; eight library graphs
and26 published component hashes pass. The [checkpoint receipt](../etc/evidence/private-drives/raw-boundary-checkpoint.json)
records source identities and the complete mirror census. This ordinary P
checkpoint does not close S3 or claim Full/Win95 installation acceptance.

Owner chose live folder mapping, not an import/export disk image. The
[ongoing investigation](../etc/evidence/private-drives/central-filesystem-review-zh.md)
identifies file-handle writes, FAT/namespace consistency, persistence and
cross-worker/external-edit conflicts as required remaining work.

## S3 Actual Setup Investigation

The [actual-media observation](../etc/evidence/private-drives/win95-setup-disk-observation-zh.md)
records ForceDOS startup, default ScanDisk read failures, /IS GUI startup and
SU-0013 after an MBR-sector read was rejected in the guest INT13 handler before
host disk_io. Installer exit64 and parent resumption are proven; outer launcher
still timed out. Runtime5 rejects all native raw volumes. System transfer and
boot writes remain unobserved; this is not installation acceptance or S3 closure.
Owner requires add-on driver support without host-core changes unless a specific
host bug is proven. At that initial stage no host bug was established. The independent DOS TSR prototype now catches AH08 and AH02/CHS0/0/1 after
protected-mode Setup startup; the handler itself runs in real mode. It returns
explicit failure, so SU-0013 remains; installer exit64 and parent log export
are verified. All13 host components and45 media members match prior identities.
Outer observation was explicitly stopped after evidence collection and the
isolated stage cleaned. Virtual metadata, native protected-mode disk paths and
full installation remain unimplemented/unverified.
Read-only addon MBR/VBR plus C-volume INT25 support now reaches an attempted
BIOS read of disk LBA316 (volume LBA253), the declared root-directory start.
That sector is unimplemented; SU-0013 persists. Two metadata cases retain
installer exit64 and parent log export, no observed sector writes, exact13
component/45 media identities and explicit outer-observer cleanup. No FAT,
root-directory contents or host-core changes were added. See the linked
actual-media report and its boot-metadata receipt.
Existing runtime39 production changes remain pending separately.

Subsequent owner-authorized external FAT VDD work now passes SU-0013 and
upgrade qualification using real isolated directory/FAT/file views. A private
VBR write/readback/restore and rejected geometry-write control pass. At that stage runtime5 Setup
failed before file-copy completion: SDSOpen returns 0x80000034, identified
in original code/resources as detection-log open/close/attribute failure.
Return-time observation establishes the path C:/DETLOG.TXT. A separate
ordinary-DOS read/write control proves that mapped volume metadata queries
erase earlier file-open errors. The common query now preserves incoming
LastError on success (+2/-1, one non-mirror source); runtime6 restores missing
leaf/parent errors2/3 for write opens. Actual Setup with runtime6 now creates
DETLOG.TXT and passes SU995029. The default /IS installation, with SMC
retained and exact COM4/COM1/COM2 dialogs recorded then ignored, now reaches
the restart page with FileCopy=Passed and RootFilesRenamed=OK. It retains
854 Windows-directory files (735 added,48 changed,71 unchanged), eight
original-CAB sample matches and unchanged45 media files. All57 installer
disk-interface requests succeeded; eight MBR/VBR writes persisted privately.
The first write pairs were read back; the final pair has persisted-byte
validation but no observed subsequent guest read. Both successful runs have
identical private boot data. Complete directories and logs remain archived;
the exact observers were explicitly stopped and isolated stages cleaned.
See the [default-copy receipt](../etc/evidence/private-drives/setup-file-copy-default-pass.json)
and actual-media report. This completes the bounded external-driver file-copy
experiment, not S3 delivery or full Win95 installation: /IS, general FAT
mutation/reclaim, boot-state reload on remount and post-reboot setup/boot
remain limitations. Runtime6 is independent; shared installation/publication
and original guest/media binaries were not changed. The separately proven
host mapping fix remains one non-mirror file,+2/-1.
The owner's follow-up restart investigation has now tested unmodified WIN.COM
from a fresh isolated installation copy: it reports DOS6-or-earlier unsupported
and returns to DOS (parent record00-FF-00), without reaching second-stage Setup.
This is direct WIN.COM startup, not BIOS boot. See the actual-media report's
restart frontier; no guest binary or further host changes were made.

A bounded test-parent AH30 version7 control passes that gate but reaches
registry/XMS warnings and an inherited missing INSIGNIA driver path; hive
files exist. Startup environment/configuration controls remain pending,
without host or original guest-file changes. See the actual-media report.

The subsequent isolated configuration control with existing compat95 root
provider reaches an IOS.VXD load failure. IOS and VMM32 exist and retain
their original copied hashes; the captured text no longer shows registry/XMS
warnings. BOOTLOG is unchanged phase1 material, not second-stage evidence.
No second-stage success is claimed; IOS failure attribution remains open.

The complete installed addon-set control now advances beyond the prior IOS
failure and reaches a graphical COMCTL32.DLL program-start error after the
known COM1/COM2/COM4 dialogs were explicitly ignored. It uses existing SETVER,
not the temporary AH30 override. Exact VxD order still needs alignment;
BOOTLOG remains stale phase1 evidence. The bounded run was cleaned; no host
or original guest binary was changed. See the actual-media report.

A subsequent original-WININIT control measured INT21/AX3306 returning DOS5.50.
Providing version7 only during that child call lets original WININIT consume
its rename/combine list; the old interrupt vector is restored before WIN.COM.
The same run completes second-stage hardware/component setup, logs
DMFirstTimeSetup COMPLETE and reaches the Windows95 desktop/welcome window.
Subsequent restart and BIOS boot remain unverified; controller-start failures
remain in the Setup log. The bounded
provider is diagnostic; no further host or original instruction changes.
See the actual-media report for the invalid-fixture exclusion and exact evidence.

The retained stage2 installation now reaches the desktop on a fresh launch
without the temporary version provider. A FAT-addon ANSI-path enumeration
failure on generated menu names was reproduced and fixed with wide host paths
and explicit OEM FAT names. This changes only the test addon. Normal guest
exit and BIOS boot remain unverified; see the actual-media report.

The addon now has an in-tree CMD build and native contract checks. Unicode/OEM
file access, private boot persistence and unsupported-write rejection pass;
invalid CHS and wrapped absolute-sector inputs are rejected. The old decoder
negative control fails as expected. Final DLL guest relaunch now reaches the desktop with exact input hashes and
private MBR write/readback. S3 delivery remains pending; earlier full installer
evidence retains its original DLL identity.

## S3 P2 Checkpoint

The [checkpoint receipt](../etc/evidence/private-drives/setup-checkpoint.json)
records runtime40/F6A10DDF-A53F-4A2C-93A3-853BEAB029AB cached build, independent
dual publication/26 hashes, mapped DOS boot, raw-I/O traps and volume-error
regressions. Restricted-token QueryDosDevice failures are retained; identical
binaries pass with query permission. Census is1355 files,815 byte-identical,
1110 nonerror-identical,245 different,2043 points/35064 lines (+3/+8);1746
guest files unchanged. Repository history carries checkpoint delivery. S3 is not closed and runtime40
does not inherit diagnostic runtime6's installer acceptance.

## S1 Closure Record

[Original mapping evidence](../etc/evidence/private-drives/central-filesystem-review-zh.md)
retains S1 closure and its owner-approved publication order deviation.

## S2 Closure Record

[Cleanup evidence](../etc/evidence/private-drives/central-filesystem-review-zh.md)
records runtime37 Full33/33 and delivered commit983ac993a.

## Current Technical Baseline

The original mapping delivery was squashed at owner request to9ca44de80,
parent67ff9c46f, preserving its tree. Historical evidence retains original
commit/package labels. This S2 delivery simplifies that implementation:
no-map startup creates no drive context; cwd strings use actual lengths;
file opening and ANSI/OEM conversion each have one shared implementation;
redundant OEM binding/open wrappers are removed.

Production delta from9ca44de80 is9 files,+100/-115, net-15 lines, with zero
mirror changes. One test file adds absent/empty mapping controls. The
[review and disposition](../etc/evidence/private-drives/central-filesystem-review-zh.md)
separates removed duplication, necessary semantics and deferred optimizations.

Runtime37 UUID0FCB930A-3BE4-4A93-9A9C-D36D6C27A13E passed cached product build,
core/OEM/concurrency controls, eight library boundary graphs,15 mapping runtime
controls and Full33/33. The13 components match at assets/release and
build/private-drives/runtime37/system32; both locations were published before
Full. All9 changed production source hashes remain unchanged after build.
The [structured receipt](../etc/evidence/private-drives/runtime37-cleanup-result.json)
retains actual results, identities and the corrected test-fixture failure.
Main checkout and shared installation were not changed.

## Feature Contract And Limits

Configuration is captured from compat_system_root_w()/ntvdm64.ini at worker
startup. Configured letters mask the corresponding host letters for guest
filesystem operations. Missing files do not fall back; startup files are not
provided automatically. Native host programs retain their host namespace.
See the [configuration contract](../proposals/proposal-private-drive-directories-001.md).

Explicit UNC/device paths are rejected with mapping active; raw disks and
native shell argument translation are outside this contract. Win95 retains
knownExitOne, not normal-exit acceptance. Win31 standard mode is outside the
feature scope despite its generic Full pass. Older nested-input, reuse and
runtime-owning-drive controls retain their original package scope.

DOS device dispatch, console endpoints, OEM attribute retry, consistent
snapshots and pair locks remain intentional semantics. No application-name
bypass or startup compensation was added. Full snapshots and fixed-capacity
transient buffers are potential optimizations, not proof of global minimality.

The unchanged S1 non-guest mirror census is1355 files,815 byte-identical,
1113 identical after supported exclusions,242 different,2030 points/35031
lines. Mapping delta from67ff9c46f remains+12 points/+28 lines;1746 guest
files remain unchanged. S2 changes no mirror source.

## Recent M0 Closures

- [T486 S1/S2 independent drive mapping](../history/m0-t486-private-drives-closure.md).
- [T484](../history/m0-t484-closure.md).
- [T483](../history/m0-t483-closure.md).
- [T482](../history/m0-t482-closure.md).

## Recent Governance

S2 closure runs documentation governance, relative-link validation and diff
whitespace checks before commit. Runtime evidence is specific to runtime37.
