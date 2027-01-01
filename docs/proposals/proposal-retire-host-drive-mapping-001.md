# Retire ntvdm64.ini and host-side private drive mapping

S1 closed at 4c02159332. The owner approved [S2 through S4](../states/CURRENT.md)
including the coupled mirror reduction and test-first delivery.

[Delivery and measured differences](../etc/evidence/t520-drives.md).

## S1 starting point

At 1207ce34a1 the production literal in [worker startup](../../src/ntvdm-exe/softpc/mvdm_standalone_worker.c)
led from ntvdm_exe_connect_drives to compat_guest_fs_drives_open.
An error returns before the file provider and per-VM instances are initialized.
Audit those consumers separately from parsing the mapping. Removing the entire
startup function would also remove the execution service connection.

## Proposed outcome

An obsolete C drive mapping to a missing directory can abort worker startup
before COMMAND or Windows 1.01 Setup appears. Remove the worker's
`ntvdm64.ini` reader and private drive translation. Leave existing user
files untouched. Document that NTDOS will see ordinary host drives, including
the host C drive, even if an old configuration remains.

Trace consumers through compat, COMMAND, OEM, DEM and worker startup. Remove
mapping-only state, callbacks, bindings and disk overrides. Restore original
XP calls where equivalent to today's unconfigured behavior. Preserve per-VM
current directories, package lookup, OEM and long-name handling. Do not let
guest SUBST change host mappings or broaden raw disk access.

VDMBOOT and VDMFAT provide their own guest disks. Leave their implementation,
profiles, scripts and guest drive layout unchanged.

Retire only mapping-specific tests and fixtures. Preserve independent file,
NLS and launch coverage using isolated test directories. Verify startup with
an obsolete configuration, DOS and WOW launches, early Windows Setup and
multi-VM directory isolation. Report production size and C1 and C2 mirror
changes separately, targeting unchanged C1 and fewer C2 differences.

## S1 P1 audit at 1207ce34a1

Use the behavior of a worker without a configuration file as the reference.
Leave every user INI in place and ignore the file without opening it.
Retire both the parser and the configured path translation. A null map passed
through the old wrappers would leave an unnecessary second implementation.

### Failure and user impact

The only production filename literal is in ntvdm_exe_connect_drives.
After connecting to the execution service it resolves the product INI.
[The loader](../../src/compat/guest-fs/guest_fs.c) at lines 26–72 accepts a
missing file or empty section with no map. It checks every configured
directory before binding. A missing directory propagates an error to worker
startup before COMMAND can run. Malformed entries, duplicate letters and
an unsupported BOM also have early error paths. This is a static trace.
No reproduction on user data was attempted.

For example, if C used to point to D:\OldDos, deleting that directory can
prevent startup today. After retirement C:\DATA will refer to host C:\DATA
under the caller's permissions, even when D:\OldDos still exists. Do not
copy data or run an old installer against host C as a compatibility fallback.
Document the change before release. Use disposable test directories only.
Users requiring a guest disk can continue using VDMBOOT and VDMFAT.
Rollback uses the previous coherent package with the untouched user file.
It cannot undo writes made to ordinary host paths.

### Disposition by production owner

| Area | Remove | Preserve or verify |
| --- | --- | --- |
| [Worker](../../src/ntvdm-exe/softpc/mvdm_standalone_worker.c) | INI allocation, lookup, open, bind, close and matching map state | Execution service connection, startup error path, console and NIDDB lifetime |
| [VM instances](../../src/ntvdm-exe/softpc/guest_fs_instances.c) | Map selection, child clone, status and map release | The unconditional drive provider, CPU ownership, virtual swap, per-drive environment, child initialization and retirement |
| guest_fs.c | Mounts, private mask, path pairs, mount confinement, mapped volume, device overlay and map-only lock | The no-map path, directory environment, search order, host conversion, device refusal and invalid-drive errors |
| [COMMAND capture](../../src/compat/command/command_capture.c) and [VM launch](../../src/compat/command/command_vm_capture.c) | Rewritten image, mapped directory and resolved buffer | Capture before async launch, service commands, handles, encoding, child working directory and DOS classification |
| [OEM](../../src/compat/guest-fs/guest_oem.c) | Mapped-only path conversions and four active-map entry branches | Counted and terminated conversions, DBCS byte offsets, allocation and original unmapped OEM behavior |
| [Console](../../src/compat/console/console_file.c) | Filesystem open-provider indirection only after verifying all call sites | CON, CONIN$ and CONOUT$ duplicate the current endpoint. Ordinary files use CreateFileW. Verify the preprocessed A and W bindings. |
| Package and launch | No removal based on prefix alone | roots.c, package_load.c, guest_environment.c, media.c, guest_file_nt.c and guest_drive.c serve package lookup, system.ini shadowing, directory restart or ABI needs. RUN16, NTSRV, WOW and common use these independently. |

The worker always registers the VM directory provider, even without a map.
The separate selector requires a nonempty mask. The environment provider
owns =X: entries. Replacing it with process-wide SetCurrentDirectory would
lose isolation. In the ordinary no-map case the directory pair still reads
the selected drive environment before resolving a path. Keep the
distinction between the guest representation and loss-checked host ANSI.
The executable search is used outside mapping by native child classification.
Retain current-directory versus PATH precedence, COM/EXE/BAT/PIF order,
quoted names, extensionless input and DOS OEM environment conversion.

### Protected surface and estimates

The last [mirror accounting](../etc/evidence/t519-s13.md) recorded C1 zero
and C2 1,326 points / 5,553 lines. Git diff from ca4bfd5501 to the S1
baseline is empty for src/mvdm-guest and src/mvdm-host. This carries forward
that measurement. It is not a fresh upstream comparison.

The host C-source search found 14 files with bindings or direct references.
Include counts are not divergence points. Review the whole coupled patch
before editing protected sources.

| C2 owner | Files | Treatment |
| --- | --- | --- |
| DOS COMMAND | cmdconf, cmdenv, cmdexec, cmdmisc, cmdredir | Remove mapped config, TEMP, redirection and image aliases only with matching default semantics. Keep package directory, current-directory and capture behavior. |
| DEM | demgset, demlfn, demsrch | Restore native device queries and NT conversion where equivalent. Keep required ProcessDeviceMap declarations and the SUBST write boundary. |
| OEM | file, process | Remove four active-map branches and keep the original bodies. Keep package, console, environment and character conversion bindings. |
| Disk | demdasd, demioctl, nt_fdisk, nt_rflop | Keep all eight guard sites pending direct error and handle tests. No new raw access. |

Two calls in demlfn.c at 1749 and 1802 use DefineDosDeviceW. Removing the
wide binding header blindly would modify the host namespace. With no map
the current adapter returns ERROR_NOT_SUPPORTED for valid mutation requests.
Keep that refusal for create and remove, preserve invalid-name behavior and
allow read-only host queries. Do not create a substitute map for this case.

The existing raw check rejects drive indices outside 0–25 and rejects mapped
letters before volume access. Without a configuration, valid letters already
use the ordinary XP permissions and locking path. An ignored INI can no longer
identify previously masked letters. Treat exposure of ordinary host files and
permission for direct disk operations separately. No additional raw grants,
unchecked device opens or write probes on real disks. Compare against the
unconfigured baseline. If retaining protection for formerly configured
letters requires a new policy, stop for an owner decision before changing it.

| Non-mirror production area | Estimated net lines removed |
| --- | ---: |
| guest_fs.c (610 physical lines) | 410–470 |
| guest_oem.c, declarations and six binding headers | 55–90 |
| Worker, instance management and two command capture paths | 45–70 |
| Total excluding tests, docs and mirrors | 510–630 |

The 26 slots alone contain three MAX_PATH WCHAR arrays per drive.
Removing the configured 40,568-byte map saves that allocation per populated
view on this ABI. Workers with no INI already allocate no such map.
No measured resident-memory or timing claim. C1 target zero change.
C2 planning estimate is 6–12 fewer points and 10–20 fewer difference
lines, principally the four OEM hooks and COMMAND/DEM adapters. Recount
against the XP baseline before accepting any delta. No direct map exports
were found in ntvdm-exe/export_ordinals.csv.

### Proposed execution after approval

1. S2. Record the stale-directory failure and the existing no-INI control in
   an isolated candidate. Cover missing, valid and malformed files. Assert
   no INI open, unchanged user bytes, inherited directory and successful
   startup after removal. A valid mapping must also cease redirecting.
   Use a disposable sentinel and no writes to the user's C drive.
2. S3. Remove loader, map state, selection, clones and command rewriting.
   Collapse path wrappers to proven default operations. Keep SUBST refusal
   and disk checks in place throughout. Review the C2 changes as one unit.
   Check last error, file API code page, relative names, short names,
   console identity, volume-root conversion and temporary-file cleanup.
3. S4. Reconcile fixtures, build graph, documents and delivery. Remove only
   superseded mapped assertions. Compare C1/C2, production lines, exports
   and caller bindings, then build, dual publish and run Large on that package.

The inventory in test/compat/CMakeLists.txt and command/path_tests.cmake
contains 15 map-facing registrations before filtering: two search, one
concurrency, four path contracts, two application and six launch-directory
variants. Rework them by assertion. Retire BOM and mount parsing, clone and
mask-only cases. Preserve lookup, failed directory changes, provider errors
where still observable and encoding with memory substitutes. Keep L0 paired
VM environment selection, invalid drive 26, mocked open counts and refusal of
host device mutation. Also review command_capture_test, OEM/PIF/DBCS and
raw_disk_boundary_test including already-open handles. Update ctest-plan,
ctest-batch, worker OEM bindings, setup_raw_guard and fixture registrations
together. A fixture target alone does not prove gate membership.

Review historical private-drives runners, NLS, lfncmp95 and prepared desktop
helpers separately from the active registry. Never remove the directory by
name. Keep independent diagnostics and convert surviving paths to isolated
inputs. L1 covers DOS, redirection, search and native handoff. L2 covers
WOW startup and file operations. L3 uses both real early installations and
WIN.CMD with a stale file. Add direct NTDOS multi-VM isolation evidence.
L4 and L5 protect the separate boot stack and cannot substitute for that
NTDOS evidence. Four slots, single-slot tasks, topology and isolated
integration desktops remain unchanged.
