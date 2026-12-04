# FATADD directory-backed FAT16 view

FATADD.SYS is an independently authored CONFIG.NT character device. FATADD.DLL
is its x86 VDD, loaded by the existing BOP58 interface into NTVDM. Neither is
linked into host production components or an original guest binary. The DLL
uses the worker's existing getDS/getSI/setCF/MGetVdmPointer exports.

Build with `tools\build-addon.cmd fatadd`; publish with the existing
`tools\publish-addons.cmd`. Both images and their source/tool identities are
recorded in `assets/release/addon-manifest.json`. Test sources are not release
inputs. `fatadd-tests` builds the native contract test in the x86 addon cache.
`test/build/Test-AddonBackdatedInputs.ps1` checks the actual NASM and x86 C
producer with comment-only backdated inputs, restores the source in `finally`,
and rebuilds it. Run it with exclusive addon-cache access before publication;
it deliberately never publishes its temporary candidates.

## Configuration

Copy the released FATADD.DLL beside the selected package's NTVDM.EXE. Make
FATADD.SYS accessible to that package's guest CONFIG.NT and add its DEVICE
entry. Set NTVDM_FAT_CONFIG to the absolute host path of this INI before
starting the session:

```ini
[Storage]
Directory=O:\guest-state
[Volumes]
C=O:\guest-c
F=O:\guest-f
```

Directories must already exist. Local absolute subdirectories are accepted;
drive roots, device names, UNC paths and reparse-point paths are rejected.
The storage directory must be outside all projected roots. No marker file or
fixed test directory is required. Configure the corresponding DOS letters
through the existing package drive mappings to the **same** host directories;
FATADD does not create DOS block devices or allocate letters.

Storage contains an exclusively held `fatadd.lock` and per-letter `C.boot`,
`F.boot`, etc. A second worker cannot mount the same state simultaneously.
Boot files contain MBR+VBR (1024 bytes); reload validates length and geometry.
Use separate storage for separate installations; do not reuse a storage
directory for a different volume configuration. NTVDM_FAT_LOG is optional
and specifies a Unicode diagnostic filename, independent of persistent state.
No files are added to winnt.zip and existing installed profiles are unchanged.

## Supported boundary

Configured DOS letters are enumerated alphabetically as BIOS disks 80h onward.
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
scope is unchanged. Correct the configuration or DLL deployment and restart
the guest session to retry; loading the SYS twice does not replace it.
