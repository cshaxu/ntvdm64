# Independently owned add-ons

These components are outside the OpenNT mirrors. Source and licenses live
here; installation and recovery scripts live under tools. Build outputs,
objects, listings and probe results belong under repository build/. Original
Microsoft guest sources, installed systems and media are not build targets.

Every guest assembly entry starts with `cpu 386`. Included modules inherit
this ceiling. Do not raise it or encode newer instructions as raw bytes.
This applies to all guest families, including mouse and shared drivers.
Host VDD DLLs and native installation utilities execute outside the guest.

| Component | Sources and output | tools/build-addon.cmd target |
| --- | --- | --- |
| [Directory boot](vdmboot/README.md) | VDMBOOT.COM and VDMFAT.DLL | vdmboot |
| krnlexec-sys | krnlexec.asm -> KRNLEXEC.SYS | krnlexec |
| [w9xcore](win9x-drv/w9xcore/README.md) | W9XCORE.SYS and W9XCORE.386 | w9xcore-sys, w9xcore |
| [w9xfat](win9x-drv/w9xfat/README.md) | W9XFAT.SYS and W9XFAT.DLL | w9xfat-sys, w9xfat-dll |
| [w9xlfn](win9x-drv/w9xlfn/README.md) | W9XLFN.386 and W9XLFN.DLL | w9xlfn, w9xlfn-vdd |
| [w9xtimer](win9x-drv/w9xtimer/README.md) | W9XTIMER.386 and W9XTIMER.DLL | w9xtimer, w9xtimer-vdd |
| sftcon-sys | sftcon.asm -> SFTCON.SYS | sftcon |
| insignia-386 | insignia.asm → insignia.386 | insignia |
| mltitask-386 | mltitask.asm → mltitask.386 | mltitask |
| pehook16-exe | pehook16.asm → pehook16.exe (Win1.01 and 2.03 PE launch adapter) | pehook16 |
| grp | grp.c → GRP.EXE | grp |
| cab | cab.c → CAB.EXE (generic Cabinet list/extract/pack/repack) | cab |
| hash | hash.c → HASH.EXE | hash |
| [locale](tools-exe/locale/) | locale.c -> LOCALE.EXE (explicit locale query) | locale |
| [nlsset](tools-com/nlsset-com/) | nlsset.asm -> NLSSET.COM (DOS country and active codepage) | nlsset |
| ini | ini.c → INI.EXE | ini |
| lnk | lnk.c → LNK.EXE | lnk |
| mouse-drv | mouse.asm -> MOUSE.DRV (all supported Windows modes) | mouse |
| winpath | winpath.c → WINPATH.EXE | winpath |
| reg | reg.c → REG.EXE (offline SHCC/CREG pagination and batch updates) | reg |
| pif | pif.c → PIF.EXE | pif |
| szdd | szdd.c → SZDD.EXE | szdd |
| [winlogo](tools-exe/winlogo/README.md) | WINLOGO.EXE | winlogo |

The native tools are AMD64 standalone programs. All supported Windows setup
packages use one independent NE mouse driver. W9XCORE.SYS, KRNLEXEC and SFTCON
are real-mode DOS drivers. The host components do not link these add-ons.
Driver source and output identity alone does not establish guest runtime
acceptance.

Host utilities use compat/runtime/storage_interface.h for Windows paths with shared Lib
storage and lib-win32/file/output_interface.h for exclusive writes with failure cleanup.

The canonical producer is `tools/build-addon.cmd [component]`; omit the
component to build all release outputs. It uses MSVC AMD64, NASM and Open Watcom
WLINK through native CMake/Ninja targets in `build/.ninja/addon`. WLINK is
resolved from PATH or `build/.tools/openwatcom/binnt64`; the linker DLL and
configuration beside it are tracked inputs. No tools are downloaded.
Windows 9x drivers live under src/addon/win9x-drv with matching fixtures under test/addon/win9x-drv. See [disk operations](win9x-drv/w9xfat/dll/README.md).

The native `BUILD.CMD output-exe` entries delegate to this producer and
copy the selected result; objects stay in the stable cache. Driver outputs
carry `build.sha256` and `build.inputs.json`, binding output identity to source
and tool hashes. The configure-time `source-inputs.json` is not a build receipt.
The `w9xcore-sys-control` target builds the no-logo control separately.

The mouse fixtures use the current driver and prebuilt DOS probes.
`mouse30-tests` also prepares the Windows NE probes. The test-only
sources in [test](test/) produce [DOS test assets](../../assets/test/)
outside the product graph. Follow the [refresh instructions](../../test/README.md#dos-test-payloads)
when changing them or the mouse source they include.

Publish through `tools/publish-addons.cmd`. The canonical
assets/release/addon-manifest.json owns source paths, output hashes and driver
acceptance. User tools consume these release files; they do not carry a
second project-produced binary copy. Offline patchers act only on explicitly
selected recoverable copies. Their presence is not a general Win95 support
claim or a default runtime dependency.

Use [win101-setup](../../tools/win101-setup/README.md) or [win203-setup](../../tools/win203-setup/README.md) for the matching NTDOS release.
PIF and HASH usage documentation lives with each component.
The W9XCORE.SYS third-party notices remain with its source.
Apply the [source policy](../../docs/etc/operations/policy/source-policy.md)
before importing or deriving any additional source or guest material.

## Composable format utilities

Owner direction: keep each format utility small and generic. It owns parsing,
field reads/writes, required offsets/checksums and encoding validation.
Installation, driver selection, directory discovery and path transformation
belong to scripts or the explicit WINPATH migration coordinator. Callers select
fields and compute values, then compose the corresponding utility operations.
Machine-readable stdout and nonzero failure status form the scripting contract.
Do not add install-specific commands or silently infer values from nearby files.
The [current audit](../../docs/etc/evidence/addon-format-tools-audit.md) records
remaining violations; this policy does not claim they are already removed.
