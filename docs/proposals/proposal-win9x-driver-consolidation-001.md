# Proposal — Windows 9x driver consolidation and naming

## Scope and status

Queued on 2026-12-15 at the owner's request. Only [Current](../states/CURRENT.md)
admits implementation. This proposal covers the ten products currently built
from `src/addon/win95-drv/`. Keep the existing [Windows Setup package](../../tools/win95-setup/README.md)
and its other dependencies, including KRNLEXEC.SYS, INSIGNIA.386 and MLTITASK.386.

## Release contract

Use four component names across Windows 95, 98, 98 SE and Me. Each component
has one DOS 8.3 basename. SYS runs in real-mode DOS, 386 is a static Windows
VxD, and DLL is an x86 VDD loaded by the host worker.

| Component | Existing files | Target file | Ownership |
| --- | --- | --- | --- |
| W9XCORE | COMPAT95.SYS | W9XCORE.SYS | DOS startup, XMS, resident device and IOS state, JFT and LFN callbacks, keyboard and logo handoff |
| W9XCORE | RMMCMP95.386, IOSCMP95.386, PDBCMP95.386 | W9XCORE.386 | RMM disk structures, IOS TSR table and CurrentPDB compatibility |
| W9XFAT | FATCMP95.SYS | W9XFAT.SYS | DOS disk interrupts during Setup and installed launch |
| W9XFAT | FATCMP95.DLL | W9XFAT.DLL | Host virtual FAT view |
| W9XLFN | LFNCMP95.386 | W9XLFN.386 | Win16 and Win32 file services, classic DOS paths and JFT lifecycle |
| W9XLFN | LFNCMP95.DLL | W9XLFN.DLL | Host namespace, aliases, searches and volume queries |
| W9XTIMER | TMRCMP98.386 | W9XTIMER.386 | Virtual timer service and its lifecycle |
| W9XTIMER | TMRCMP98.DLL | W9XTIMER.DLL | Host elapsed time provider |

FAT must work before the protected-mode drivers load. LFN depends on the
resident core for DOS callbacks and handle ownership. The timer has its own
registration and shutdown rules. Keep these boundaries independently testable.
Retain original Windows and NTDOS binaries and instructions. Preserve real
disk isolation and the original guest media.

## Migration

1. Freeze the existing release identities and capture installation, startup,
   diagnostic and shutdown results. Inventory every consumer of file names,
   DOS device names, VxD descriptors, service IDs, callback versions and DLL
   registration strings. Check the new basenames against DOS device names.
   A file rename alone does not require a new internal identifier.
2. Organize `src/addon/win9x-drv/` by `w9xcore/{sys,386}`, `w9xfat/{sys,dll}`,
   `w9xlfn/{386,dll}` and `w9xtimer/{386,dll}`. Provide a README and a thin
   build.cmd per component using the shared producer. Keep independent source
   modules for each core responsibility. Separate LFN dispatch, classic path
   handling, memory access, encoding, searches and JFT handling. Check shared
   request sizes, offsets and operation numbers across C and assembly. Compare
   assembly-only rearrangements byte for byte before changing names or behavior.
3. Prove the core merge in isolation. Preserve PDB's pre-paging real-mode
   reservation, the critical initialization sequence, predecessor chains and
   the timing of IOS table publication. Exercise partial initialization and
   failure handling. Verify the existing diagnostic callers for IDs 7FE1h,
   7FE2h and 7FE3h or migrate them explicitly with equivalent observations.
   Equal DDB initialization order values alone do not establish equivalence.
   If any obligation fails, keep the separate release drivers and record the
   blocker for owner review before changing the eight-file target.
4. Update CMake inputs, provenance, build wrappers, release and retirement
   lists, addon manifest, fixtures, documentation and all Setup, launch and
   uninstall paths together. Cover generated CONFIG.NT and SYSTEM.INI, VDD
   lookup and existing PATCH directories. Preserve unrelated entries and
   user files. Test repeat application, replacement of the old set, rollback
   and uninstall. Prevent mixed versions and double loading.

## Acceptance

- Compare clean and cached builds. Verify the eight files and all source
  identities in `assets/release/addon-manifest.json`. Keep addon publication
  under `assets/release/` and out of host system32 packages.
- Exercise DOS-only Setup disk access, installed cold boot and shutdown,
  RMM and IOS initialization, CurrentPDB and DOS box exit, JFT cleanup,
  Win16 classic and 71xx paths, Win32 Unicode file operations and timer
  behavior. Check missing or mismatched pairs and interrupted deployment.
- Record a separate result for each target Windows version, including 98 SE.
  Use disposable copies and compare with the frozen baseline. Distinguish
  untested profiles and pre-existing failures from successful runs. Follow
  the [execution rules](../rules/EXECUTION.md) for regression, cleanup and
  publication. A directory rename alone cannot satisfy this proposal.
