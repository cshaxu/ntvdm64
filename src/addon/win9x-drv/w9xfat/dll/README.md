# FATCMP95 directory-backed FAT16 view

W9XFAT.SYS is an independently authored CONFIG.NT character device. W9XFAT.DLL
is its x86 VDD, loaded by the existing BOP58 interface into NTVDM. Neither is
linked into host production components or an original guest binary. The DLL
uses the worker's CPU/request exports, DEM drive table and XP CreateFileOem.

The [guest bridge](../sys/README.md) is a separate component.
Build this DLL with `tools\build-addon.cmd w9xfat-dll`, or build both with
`tools\build-addon.cmd w9xfat`; publish with the existing
`tools\publish-addons.cmd`. Both images and their source/tool identities are
recorded in `assets/release/addon-manifest.json`. Test sources are not release
inputs. `w9xfat-tests` builds the native contract test in the x86 addon cache.
`test/integration/tools/build/Test-AddonBackdatedInputs.mjs` checks the actual NASM and x86 C
producer with comment-only backdated inputs, restores the source in `finally`,
and rebuilds it. Run it with exclusive addon-cache access before publication;
it deliberately never publishes its temporary candidates.

## Configuration

Make W9XFAT.SYS accessible to guest CONFIG.NT and add its DEVICE entry.
Place W9XFAT.DLL beside NTVDM.EXE or on its DLL search path.
There is no FATCMP95 configuration. The DLL reads the existing XP DEM physical drive table, then uses mapped
drive roots. Each transfer that needs files opens its drive root through
CreateFileOem, enumerates Unicode names and short aliases by handle, then
opens existing files relative to that root with NtOpenFile. No host drive
fallback or cross-request handle cache is used. A drive added after DOS initialization does
not create another BIOS disk.

Synthetic MBR/VBR contents live only in this worker session. Writes can be read
back during the session; unloading or restarting discards them. Ordinary file
data writes under the mapped root remain persistent.
No .boot, lock or temporary state files are created. NTVDM_FAT_LOG remains an
optional diagnostic output, unrelated to disk state.

## Supported boundary

Available fixed/removable DOS letters C through Z are enumerated alphabetically as BIOS disks 80h onward.
Each has a generated FAT16 partition and live ordinary-file read view, including
representable OEM 8.3 names. INT13 CHS reads/writes, INT25/26 and the existing
DPMI real-mode simulation path share that view. Unknown disks and unsupported
operations return failure; there is no INT13 fallback to host devices.

Writes support complete sectors within an existing file and private MBR/VBR
updates that preserve partition geometry. Allocation, file creation/deletion
through FAT metadata, arbitrary directory edits, EDD and BIOS boot are not
implemented. Ordinary DOS file operations still use the existing directory
mapping provider. A directory view is not a general writable disk image.

The SYS keeps the existing INT2F presence/version response and bounded request
trace ring; obsolete COM/metadata-only variants are not built. DLL initialization
failure leaves the SYS resident rejecting INT13/25/26; a second device load
fails without registering another VDD. DLL unload releases owned state.

The INT2F AX=D7A1h/BX=134Dh query returns AX=4D13h when resident and BX=FFFFh
when the backend is unavailable; a valid backend handle is not FFFFh.
Presence alone does not establish disk readiness. In the unavailable state,
INT13 returns AX=AA00h/CF=1 and INT25/26 return AX=8002h/CF=1 without calling
the VDD or a previous disk handler. The existing whole-disk interception
scope is unchanged. Correct the provider or DLL deployment and restart
the guest session to retry; loading the SYS twice does not replace it.
