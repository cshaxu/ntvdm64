# Independently owned add-ons

These components are outside the OpenNT mirrors. Source and licenses live
here; installation and recovery scripts live under tools. Build outputs,
objects, listings and probe results belong under repository build/. Original
Microsoft guest sources, installed systems and media are not build targets.

| Component | Sources and output | Build entry |
| --- | --- | --- |
| krnlexec-sys | krnlexec.asm -> KRNLEXEC.SYS | krnlexec-sys/BUILD.CMD [output-sys] |
| [fatcmp95-sys](win95-drv/fatcmp95-sys/) | fatcmp95.asm -> FATCMP95.SYS (guest DOS device) | tools/build-addon.cmd fatcmp95-sys |
| [fatcmp95-dll](win95-drv/fatcmp95-dll/) | fatcmp95.c -> x86 FATCMP95.DLL (host VDD) | tools/build-addon.cmd fatcmp95-dll |
| sftcon-sys | sftcon.asm -> SFTCON.SYS | sftcon-sys/build.cmd [output-sys] |
| compat95 | compat95.asm and functional ASM modules → compat95.sys (includes IOS real-mode layout) | tools/build-addon.cmd compat95 |
| rmmcmp95-386 | rmmcmp95.asm -> rmmcmp95.386 | win95-drv/rmmcmp95-386/build.cmd [output-386] |
| ioscmp95-386 | ioscmp95.asm -> ioscmp95.386 (protected-mode IOS adapter) | tools/build-addon.cmd ioscmp95 |
| pdbcmp95-386 | pdbcmp95.asm -> pdbcmp95.386 (DOS VM process bookkeeping adapter) | tools/build-addon.cmd pdbcmp95 |
| tmrcmp98-386 | tmrcmp98.asm -> tmrcmp98.386 (Win95/98 VTD clock bridge) | tools/build-addon.cmd tmrcmp98 |
| tmrcmp98-dll | tmrcmp98.c -> x86 TMRCMP98.DLL (host QPC provider) | tools/build-addon.cmd tmrcmp98-vdd |
| lfncmp95-386 | lfncmp95.asm -> lfncmp95.386 (Win95 Unicode request bridge) | tools/build-addon.cmd lfncmp95 |
| [lfncmp95-dll](win95-drv/lfncmp95-dll/) | lfncmp95.c -> x86 LFNCMP95.DLL (existing mapped filesystem and DOS ownership APIs) | tools/build-addon.cmd lfncmp95-vdd |
| insignia-386 | insignia.asm → insignia.386 | tools/build-addon.cmd insignia |
| mltitask-386 | mltitask.asm → mltitask.386 | tools/build-addon.cmd mltitask |
| pehook16-exe | pehook16.asm → pehook16.exe (Win1.01 and 2.03 PE launch adapter) | tools/build-addon.cmd pehook16 |
| grp | grp.c → GRP.EXE | tools-exe/grp/BUILD.CMD |
| cab | cab.c → CAB.EXE (generic Cabinet list/extract/pack/repack) | tools/build-addon.cmd cab |
| hash | hash.c → HASH.EXE | tools-exe/hash/BUILD.CMD |
| [locale](tools-exe/locale/) | locale.c -> LOCALE.EXE (explicit locale query) | tools/build-addon.cmd locale |
| [nlsset](tools-com/nlsset-com/) | nlsset.asm -> NLSSET.COM (DOS country and active codepage) | tools/build-addon.cmd nlsset |
| ini | ini.c → INI.EXE | tools/build-addon.cmd ini |
| lnk | lnk.c → LNK.EXE | tools-exe/lnk/BUILD.CMD |
| mouse-drv | mouse.asm -> MOUSE.DRV (all supported Windows modes) | tools/build-addon.cmd mouse |
| winpath | winpath.c → WINPATH.EXE | winpath-exe/build.cmd [output-exe] |
| reg | reg.c → REG.EXE (offline SHCC/CREG pagination and batch updates) | tools/build-addon.cmd reg |
| pif | pif.c → PIF.EXE | tools-exe/pif/BUILD.CMD |
| szdd | szdd.c → SZDD.EXE | tools-exe/szdd/BUILD.CMD |

The native tools are AMD64 standalone programs. All supported Windows setup
packages use one independent NE mouse driver. Compat95, KRNLEXEC and SFTCON
are real-mode DOS drivers. The host components do not link these add-ons.
Driver source and output identity alone does not establish guest runtime
acceptance.

common/file-helpers.h supplies file helpers for registry handling; it is not another
executable or runtime library.

The canonical producer is `tools/build-addon.cmd [component]`; omit the
component to build all release outputs. It uses MSVC AMD64, NASM and Open Watcom
WLINK through native CMake/Ninja targets in `build/.ninja/addon`. WLINK is
resolved from PATH or `build/.tools/openwatcom/binnt64`; the linker DLL and
configuration beside it are tracked inputs. No tools are downloaded.
The Win95 driver sources and their host DLLs live under `win95-drv`;
matching native fixtures live under `test/addon/win95-drv`. The existing
`fatcmp95-sys` and `fatcmp95-dll` targets build independently; `fatcmp95`
builds both. LFNCMP95 retains its `lfncmp95-vdd` target ID. Installation
scripts consume the paired FATCMP95.SYS/FATCMP95.DLL from `assets/release`.

FATCMP95's x86 VDD uses `build/.ninja/addon-fatcmp95-x86` through the same producer;
the native utilities remain AMD64. Its [configuration and supported disk
operations](win95-drv/fatcmp95-dll/README.md) are separate from ordinary DOS drive mapping.

The native `BUILD.CMD output-exe` entries delegate to this producer and
copy the selected result; objects stay in the stable cache. Driver outputs
carry `build.sha256` and `build.inputs.json`, binding output identity to source
and tool hashes. The configure-time `source-inputs.json` is not a build receipt.
The `compat95-control` target builds the no-logo control separately.

`mouse101-tests` and `mouse30-tests` build independently authored probe
programs, separately from release targets. Existing observation runners invoke
these targets and check NE structure; their assertion languages are not build
dependencies. No original Microsoft guest is rebuilt.

Publish through `tools/publish-addons.cmd`. The canonical
assets/release/addon-manifest.json owns source paths, output hashes and driver
acceptance. User tools consume these release files; they do not carry a
second project-produced binary copy. Offline patchers act only on explicitly
selected recoverable copies. Their presence is not a general Win95 support
claim or a default runtime dependency.

The former win101-setup script directory is consolidated into
tools/win101-setup. PIF and HASH usage documentation lives with each component.
The compat95 third-party notices remain with its source.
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
