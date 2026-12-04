# External FAT installation experiment

This is an isolated research fixture, not a published disk driver. The original
single-volume Win95 installer experiment completed file copying, then second-stage setup and desktop
startup using the preceding backend and the existing launch addons. Exact package/input
identities and limits are in the [research record](../../../docs/etc/evidence/private-drives/win95-setup-disk-observation-zh.md).

From the repository root, build FATADD.SYS, the x86 FATADD.DLL and the independent test probes:

```cmd
test\integration\private-drives\build-fat-addon.cmd
```

Outputs are in `build/private-drives/setup-addon`. The build needs Visual Studio
2022 Build Tools at the registered path and NASM on PATH. It does not publish or
modify an installation. Run the native checks with a new directory name:

```cmd
build\private-drives\setup-addon\fat-addon-contract.exe build\private-drives\fat-check-example
```

The directory must not exist. The test retains its small files for inspection;
it never opens volumes. Its named-byte assertions explicitly require OEM437.
It checks Unicode native paths, OEM directory names, real file write/readback,
private boot-sector persistence, geometry rejection, file-growth/FAT rejection,
invalid CHS and wrapped absolute-sector requests. These are native contracts,
not a substitute for guest execution or installer acceptance.

FATADD.SYS is a DOS character-device driver loaded by CONFIG.NT:

```ini
device=C:\FATADD.SYS
```

The path is a guest path and must exist under the selected mapping. The test
harness explicitly copies the driver there. FATADD.DLL is placed beside the
isolated ntvdm.exe so the existing BOP58 loader can find it. The SYS device
INIT registers the DLL and installs interrupt handlers, then returns the
resident end address. It neither creates DOS block devices nor assigns new
letters. A failed DLL registration returns a failed INIT with no resident
memory or installed hooks; a second device load is rejected before registration.
Unsupported character-device requests return an explicit command error.
The COM launcher is no longer part of the current build or test workflow.
The shared int13-addon.asm retains historical COM/metadata experiment variants;
fat-addon.asm selects only the SYS/VDD variant, so handlers are not duplicated.

The SYS uses the existing BOP58 VDD ABI. The runtime harness must map every
guest drive to an owned directory and use the diagnostic package that denies
native raw-volume opens. `FatInit` requires `NTVDM_TEST_FAT_VOLUMES` pointing to an INI with a
`[Volumes]` section, e.g. `C=O:\tmp\nXYZ\drivec` and
`D=O:\tmp\nXYZ\drived`. Every listed root must be isolated and contain
MARKER.TXT. Letters are enumerated A-Z; listed volumes receive contiguous BIOS
IDs starting at 80h, independently of the letter's numeric value. Each owns
one FAT16 partition, its file index and allocation table. INT25/26 select by
letter; INT13 selects by BIOS ID. Unknown hard-disk and absolute DOS requests
fail, never chain to a host disk. Unconfigured floppies still use the prior
INT13 chain; the required diagnostic package denies their native raw access.
`NTVDM_TEST_FAT_LOG` names the trace; private boot files are `<log>.C.boot`,
`<log>.D.boot`, etc., outside the guest volume roots. Do not load this fixture into a shared or
unisolated package. The actual DOS/Windows runs use `run-dos.ps1` and preserve
their additional launch scripts and identities with the research evidence.

Native directory names remain Unicode. FAT short names use explicit OEM
conversion and reject substitution. The backend synthesizes FAT16 allocation
from real files; it admits existing-file sector writes within EOF and bounded
MBR/VBR changes while preserving partition/geometry fields. Unsupported writes
fail. It is not a complete FAT editor: allocation/deletion/reclaim and arbitrary
directory-sector changes are unsupported. Boot writes persist, but remount does
not reload them; direct WIN.COM relaunch is not BIOS boot acceptance.

The temporary version provider used to let original WININIT finish installation
is a separate diagnostic experiment. It is not part of FATADD, a replacement
DOS kernel, or evidence of general DOS7 compatibility. All original Windows
binary changes in that successful run were made by original installation tools.

The multi-volume prototype is tested with:

```powershell
powershell -NoProfile -File test/integration/private-drives/run-multivol.ps1
powershell -NoProfile -File test/integration/private-drives/run-multivol.ps1 -Windows95
powershell -NoProfile -File test/integration/private-drives/run-multivol.ps1 -MissingDll
```

The Win95 case uses the retained installed-copy fixture and runtime6 named in
the research record; it does not run Setup anew. Both cases compare distinct
C/D file bytes with directory-derived FAT data and cross-check DOS/BIOS volume
identity. The protected-mode witness uses DPMI 0300 to reflect INT13, not a
native IOS/VxD disk API. Native contracts also select noncontiguous C/F letters.
The result distinguishes closed guest witness records from normal worker exit;
owned scopes are explicitly stopped after evidence, not shutdown acceptance.
The harness reads the known COM1/COM2/COM4 dialog text and selects Ignore only
for its exact isolated worker. No shared installation or original image changes.

This is an explicit-volume prototype, not automatic enumeration of all guest
letters or a shipped general-purpose driver. Unmapped native-volume roots,
A/B hard-disk semantics, EDD, independent protected-mode disk paths and fresh
Setup targeting D or another letter remain unverified. The backend still
rejects native root paths for this isolated research scope. Configuration may
represent any letter; that is not 26-letter Win95 installation acceptance.

Run these cases sequentially with the retained package identity. The missing-DLL
control requires the DOS witness to confirm that no driver was installed and
checks that no private boot files were created. The Setup observer also checks
for CONFIG-installed hooks instead of executing an addon COM. The build emits
its /IS variant as build/private-drives/DRVSETUP.COM; this is not a new full
Setup acceptance run. Single-C and multi-volume COM receipts remain historical;
the SYS-specific receipt records current artifact identities and tests.
