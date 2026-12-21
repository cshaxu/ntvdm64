# T494 S1 capability and production footprint inventory

P1 establishes the external-provider baseline for the
[original host closure objective](../operations/t494-xp-mvdm-capability-and-footprint.md#decision-order).
The next evidence pass starts from original `mvdm-host` entrypoints.
The 799-file ledger measures the two external components. It does not
measure completeness of the original host core.

## Inputs and measurement

- Product source at main `f647c27fa`. The XP comparison reads
  `Source/XPSP1/NT/base/mvdm` from the registered source object
  `a2f6d7c93aa4f11efc51147566d5961c59a8ef89`.
- All 13 released images and the manifest match at `assets/release` and
  `O:/WINNT/SYSTEM32`. Package `072A06B4-91F0-4023-954E-D83A35BBD23D`
  is the same package qualified by [the unfiltered S13 Full](t492-s13-final-verification.json).
  Twelve cached binaries match their published input digests directly. The
  NTVDM raw digest matches the exact exception already qualified by the
  [S12 package stamp and timestamp comparison](t492-s12-final-verification.json).
  This inventory reuses that runtime evidence and did not rerun Full.
- The [file ledger](t494-s1-footprint.tsv) lists all 799 tracked paths in
  `compat` and `non-mvdm`. The [image receipt](t494-s1-footprint.json) pins
  each inspected map and binary. For each release link target, follow its
  object inputs and the members of its static library inputs. Ignore
  order-only Ninja edges and keep imported DLL link inputs separate from
  linked implementation ownership. Use the selected objects' Ninja
  dependency-log entries for observed source headers. Join selected
  object names to the release linker map. For the three duplicate WOW
  object names, match actual COFF definitions to named map symbols.

Source lines are physical lines of the complete tracked file, including
comments and excluded branches. They describe source footprint. The map
count proves that an object contributed a symbol to the image. It does
not measure the surviving machine-code bytes of that file or execution
frequency. A dash in the file ledger means the measurement did not establish
that relationship. It does not establish disuse.

## Production footprint

| Component | Tracked files | Text lines | Direct source inputs | Lines in those files | Headers observed | Map-confirmed source owners |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| compat | 454 | 45,864 | 185 | 33,650 | 267 | 184 |
| non-mvdm | 345 | 196,557 | 90 | 81,470 | 146 | 86 |

The non-mvdm total includes 83 files with binary content. The mirror census
measured 344 non-mvdm files against the registered baseline, with 236
byte-identical and 281 identical after existing `#error` exclusions.
**63 files differ after exclusions, across 427 points and 26,320 changed
lines.** The remaining tracked file is the project divergence README.
`compat` is project-owned and has no corresponding component-wide XP mirror
diff. The census has no unresolved baseline path and records 1,335
non-excluded points / 6,344 lines in `mvdm-host` as comparison context.

| Published image | Direct source inputs from these two components | Observed headers | Map-confirmed source owners |
| --- | ---: | ---: | ---: |
| ntvdm.exe | 98 | 167 | 97 |
| ntvdmd.dll | 3 | 37 | 0 |
| vdmredir.dll | 36 | 94 | 27 |
| nthook32.dll | 10 | 46 | 4 |
| vcdex.dll | 5 | 38 | 0 |
| vjoy.dll | 3 | 37 | 0 |
| wow32.dll | 137 | 223 | 136 |
| ntvwm.exe | 14 | 46 | 9 |
| ntcon.exe | 8 | 40 | 4 |
| run16.exe | 13 | 48 | 11 |
| ntmon.exe | 0 | 0 | 0 |
| ntsrv.exe | 19 | 59 | 14 |
| nthook64.dll | 4 | 27 | 4 |

An input can be shared by several images. Zero map owners for a DLL
means those two components supplied no uniquely attributable map symbol
for that DLL. For instance, the real debugger service is in the selected
`mvdm-host/dbgdll` sources and is independently covered by `ntvdmd-live`.

- The sole compat input with no named-object map row is the 3-line
  [SoftPC storage unit](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/softpc_xt_storage.c). It provides
  `int verbose`, and the NTVDM map records `_verbose` in common storage.
  Treat it as reached data ownership, separately from named map owners.
- Four non-mvdm objects supply defined symbols to their compiled COFF
  files but have no matching definition in the corresponding release map.
  Their release input lists and known alternate consumers are distinct:

| Source | Actual relationship | Still needed before a removal decision |
| --- | --- | --- |
| `base/ntos/ex/probe.c` | Direct WOW32 input. COFF defines `ProbeForRead` and `ProbeForWrite`; neither appears in the release map. `userk.h` still defines original probe macros. | Check the selected and fixture USER branches. Keep the original kernel-facing declarations. |
| `ds/netapi/netlib/allocstr.c` | VDMREDIR archive input. COFF defines `NetpAlloc*Str*`. The source consumer `copystr.c` is linked, but none of those allocation definitions is present. | Verify the exact selected conversion functions and archive reuse in the focused redirector variants. |
| `ds/netapi/netlib/midluser.c` | VDMREDIR archive input. The MIDL allocation definitions are absent from the release map. `packstr.c` retains source calls, and the `netlib-packstr` fixture explicitly links this object. | Preserve the fixture's allocation path. Verify whether a production-only input can be dropped without changing the fixture graph. |
| `ds/netapi/rap/auxdata.c` | VDMREDIR archive input. Its two `RapAuxDataCount*` definitions are absent. The source call sites sit in `XsFillAuxEnumBuffer`, which is also absent, although other `xssubs.c` functions are reached. | Verify separately selected auxiliary enumeration paths before concluding that the archive member is dispensable. |

- XP listmung and four metadata inputs (`../../../tools/build/wow32/message-table.cmake`)
  generate headers for production WOW32. The generator does not contribute
  its own code to WOW32. Keep it in the build-time category.
- `largeint.asm` and `movemem.asm` still enter the RTL x86 fixture but were
  removed from the release archive in [T492 S10](t492-s1/s10-c1-host-api-delivery.md).
  The compat header `environapi.h` is included by the
  [RTL x86 fixture](../../../test/non-mvdm/base/ntos/rtl/rtl_x86_fixture.c).
  The production RTL algorithm remains the selected original
  `environ.c` ([retired in T501 S4](t501-s4.md)) with its current
  declaration and environment ownership. A fixture-only declaration is
  not evidence that the production algorithm can be removed.

## XP capability matrix

The stock SP1 top-level `base/mvdm/dirs` has 21 entries. Each is assigned
below to the reached product, a bounded portion, or an unshipped boundary.
`bin86`, `inc`, and `setup` are asset, declaration, and installation
boundaries. Preserve those distinctions when estimating user-facing value.

| XP directories | Status and observed production chain | Evidence or limit |
| --- | --- | --- |
| dos, oemuni | Supported DOS execution and host file/device translation through original COMMAND and DEM, with current host path and environment bindings. | `Console-17`, `Window-17`, `strict-dir`, `guest-lfn`, `modern-edit-return` in [Full](t492-s13-final-verification.json). These are representative DOS paths, including host-child return. |
| softpc.new | Supported selected SoftPC/CCPU backend with native frontend and device services. | Real DOS4GW graphics, desktop modes, input handoff and endpoint WAV/MIDI in [Full](t492-s13-final-verification.json). Physical hardware and unselected emulator branches require separate evidence. |
| dpmi, dpmi32, xms.486, suballoc | Supported selected guest DOSX plus host DPMI, XMS and range allocator. | `dos4gw-nesticle`, Win3.1 standard and enhanced, and Win95 fullscreen roundtrip; [DPMI dispatch review](t485-s1/s23-dpmi-dispatch-review.md) separates existing emulator handling from original native-monitor state. Full is representative, not an exhaustive DPMI API census. |
| v86 | Native XP V86 monitor is outside the current host execution path. The product executes x86 guest instructions on CCPU. | [DPMI dispatch and native-monitor boundaries](t485-s1/s23-dpmi-dispatch-review.md). Guest DOS operation is independently covered by Full. |
| dbg, dbgdll | Selected debugger/trace services and shipped NTVDMD. | `ntvdmd-live` observes the loaded image, event, register writeback and completion. Diagnostic trace controls have their own proof and are not implied by the release DLL name. [Coverage matrix](t492-s13-integration-coverage.md) |
| vdmdbg, vdmexts | XP client debugger library and debugger extension are not shipped in the 13-image host package. | SP1 has independent source targets for both. NTVDMD is present. A debug event through that DLL does not establish client task enumeration or debugger-extension compatibility. |
| wow16, wow32 | Supported representative Win16 launch and USER/GDI/message paths, with selected original USER/OLE sources and current host bindings. | `wow-frontiers`, `wow-native-launch` and `wow-sol-options`. Independent Clipboard and selected output fixtures cover additional paths. Private USER contracts cannot be inferred from these app cases. [Coverage matrix](t492-s13-integration-coverage.md) |
| fax | Partial. WOW32 retains selected fax spooler coordination. The package lacks XP's standalone WOWFAX and WOWFAXUI products and has no end-to-end fax claim. | [Printer-provider boundary](t485-s1/s23-wow-header-hooks-review.md) uses the real coordination thread and controlled providers. Legacy FAX16 has no production source consumer. [Guest sample audit](t485-s1/g041-g043.md) |
| vdd | Partial. Shipped VCDEX and VJOY verify module loading and live guest device requests. The selected host audio is covered via the SoftPC path. | `dos-vdd-devices` sees gameport and no-drive MSCDEX. Physical media and joystick controls are focused. XP scanner/sample source presence does not supply a shipped scanner service. [Addon and host outcomes](t492-s13-integration-coverage.md) |
| vdmredir | Partial. The shipped DLL covers representative local NetAPI and named-provider bindings. Unsupported legacy wire/provider paths remain distinct. | `dos-redirector-netapi` verifies a local lookup. [XACTSRV original-provider recovery](t485-s26/xactsrv-server.md) records the restored server enumeration and the separate private Browser transport limit. Remote and pipe cases retain their focused scopes. |
| vdmutils | Partial. Product owns PIF parsing, preparation and launch. Stock XP utility names do not imply they are shipped as host products. | Actual launch, relocation and metadata consumption appear in `patch-relocation` and the desktop gates. [Coverage matrix](t492-s13-integration-coverage.md) |
| inc, bin86, setup | Declaration, firmware/assets and installation boundary. XP `setup/sources` is NOTARGET and lists `setup16.inf`, `_default.pif` and `win.ini`. | Launch and setup tooling use the registered guest/archive and generated launch contracts. An XP setup file is not a missing execution engine. [XP baseline closure](../../history/m0-t485-closure.md) |

The pinned tree also contains `meinc`, `sim16`, `sim32`, `thunk`,
`tools` and `tools.os2` outside that top-level default list. Inspect them
as support or alternate build inputs, not as six automatically missing
features. In particular the retained guest SIM16 slice and present WOW
thunks have their own runtime callers.

## Next evidence to collect

Trace original host entrypoints for DOS/DEM, CPU/DPMI and WOW32 through
the build-selected bodies and actual providers. For each original path
that stops at an external component, identify the missing contract or
host facility and determine whether the original body can be reused.
Record the four external link inputs lacking map evidence as a separate
follow-up. Keep the RTL fixture and listmung outside shipped image-byte
accounting. This inventory grants no authority to import source or change
a production path.
