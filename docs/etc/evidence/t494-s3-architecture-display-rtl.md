# T494 S3 architecture, display and RTL evidence

## Component ownership

`src/ntvdmd-dll/target.cmake` builds the six original debugger units under
`src/mvdm-host/dbgdll`. `src/vjoy-dll/target.cmake` builds the original
joystick VDD under `src/mvdm-host/vdd/vjoy`. Both F directories own build
composition. The C2 source directories own implementation and state. The
debugger imports `VdmMapFlat`, supplied by C2 `sim32.obj` through the
worker. The joystick imports `VDDInstallIOHook`, supplied by C2 `nt_vdd.obj`
through the same worker. VCDEX is assembled under the worker build with its
original C2 implementation. The dependency rules now name these owners.

On the S2 published baseline, the A/B library gate passed 348 object checks.
The broader compiler dependency review read 1,115 valid C/C++ object dependency
records across the 13 published targets. It found no disallowed outward or
sibling reads. This count covers the selected C/C++ units and their recorded
headers. Indirect runtime composition and link ownership are separate checks.

## Win16 display boundary

The condition is `WOWCFEX_DISPMODE256`. `wshimdb.c` fills the flags from
`ApphelpGetNTVDMInfo`. `wkman.c` calls `WK32ChangeDisplayMode(8)` for a flagged
task and calls `WK32RevertDisplayMode` on its exit. The P5 link map places
both ANSI wrappers in `csenda.c.obj` and leaves the host `*ExA` endpoint
at the operating-system boundary.

An x86 MSVC probe compiled the four named function bodies verbatim from
the current tracked sources with only symbol binding and endpoint doubles.
Query failure left the nesting count untouched. A first 32-to-8 transition
saved the old depth. A nested enter and its matching exit left 8 active, and
the last exit restored 32. The C1 assertions covered the pre-ICM `dmSize`,
zero `dmDriverExtra`, null-mode forwarding and host error propagation.

| Exact source body | SHA-256 |
| --- | --- |
| `ntcftxt.h`, `EnumDisplaySettings` | `b6fb29fe3cd521a4295c2b019700bb246ea30953f3a4225baf71d54e369a779e` |
| `ntcftxt.h`, `ChangeDisplaySettings` | `e47e5ac922987eaa9397626b65a78a3c23c37324465310779f0436398a8695cf` |
| `wkman.c`, `WK32ChangeDisplayMode` | `891dcbbc72d3a6cd64f50b80519b9b1a0216a48c92353be852cb002b6c5468f4` |
| `wkman.c`, `WK32RevertDisplayMode` | `39a9ea12e37e73ca15838b6f614f86876d90e823410cf09234f16f843ef79b80` |

The live host endpoint reported 1920×1080 at 32 bpp and accepted `CDS_TEST`
for the current mode. The original query returned the same mode afterwards.
None of the 21 enumerated modes offered 8 bpp or lower. `CDS_TEST` for
8 bpp returned `DISP_CHANGE_BADMODE` (-2). The real 8-bpp display transition
and restoration remain unverified on this host. The controlled source test
and native query do not alter the physical display or guest files.

The real WinMine, Solitaire and Write startup frontiers were replayed on
separate private runtime copies of published package
`75A39CBB-4C12-4588-B8CF-F10312CDBB4F`. The three live-window signatures,
observer results and process-presence witnesses matched the existing
frontier predicates. The observer stops after collecting its sample; these
observations do not establish guest application exit or the 8-bpp branch.

## Counted RTL conversion and free

The [S1 reference ledger](t494-s1-boundary-decisions.tsv) records 71 RTLTEXT
references. Of those, 30 are conversion references and 15 are matching free
references. The remaining 26 cover initialization and equality. The live
consumers include C2 COMMAND (`cmdconf.c`, `cmdenv.c`, `cmdexec.c`), DEM LFN
(`demlfn.c`), OEM file/process calls and C1 BASE and NetLib. DEM's counted
operation has both caller-owned buffers and allocated outputs.

Pinned XP SP1 `base/ntos/rtl/nls.c:817` computes the counted size before
writing, uses `RtlUnicodeToOemN`, checks whether the conversion worked and
uses the `RtlAllocateStringRoutine`/`RtlFreeStringRoutine` family. Its free
entrypoints at lines 1253, 1287 and 1321 share that allocator contract. The
original OEM free leaves the descriptor fields as they were, while the
original ANSI and Unicode frees clear them when they free a buffer. The
selected B implementation uses the host OEM code page explicitly, preserves
the counted/terminated distinction and matches the actual process-heap
ownership. Some OEM-to-Unicode callers also rely on the named guest thread's
scratch string reset in the existing B adapter. Moving only signatures or
one side of the conversion/free pair preserves neither contract.

The maintained `rtl-counted-oem` fixture passed on x86 and x64. An independent
x86 probe called the loaded system NTDLL via `GetProcAddress` using the SDK
counted-string layout. It used ACP 1252 and OEMCP 437, fixed Unicode inputs,
sentinel caller storage and the host's matching free for allocated output.
The real DOS and WOW LFN integration passed against the same published
package, including exact OEM name bytes, concurrent searches and normal exit.

| Witness | Expected guest OEM result | Actual native result |
| --- | --- | --- |
| Counted U+00E9 | `82` | `E9`, success |
| Counted U+00E7 | `87` | `E7`, success |
| Counted U+20AC | Substitution detected; current provider reports unmappable | `80`, success |
| NUL-terminated OEM U+00E9 | `82 00` | `E9 00`, success |
| OEM byte `82` to Unicode | U+00E9 | U+00E9, success on this input |
| ANSI byte `82` to Unicode | U+201A on ACP 1252 | U+201A, success on this input |
| Matched native OEM free | Compat clears the descriptor | Native descriptor retained its prior address and lengths |

Retain the family. Direct native substitution has a measured output mismatch
in both OEM encoding entrypoints. The pinned XP bodies require the paired
allocator and NLS machinery. Selective native decoding and ANSI conversion
left the shared adapter and free boundary necessary; one successful data
point does not establish parity across the callers, scratch handling, buffer
limits, error status and allocation. No positive source reduction was
demonstrated, and no new adapter or mirror edit was taken. This disposition
does not cover the unrelated native-handle or filesystem candidates.

## Disposition

This increment changes governance and evidence only. There are no production
source, ABI, guest or mirror changes, and both publication locations retain
the P5 package. The maintained unit checkpoint completed all 597 runs in
115.030 seconds. Its SHA-256 was
`0de62cd6aa38a0617c6d9f6df2ae55f502cc22857c721c61733b35a172dbb4bb`.
The first staged verification setup collided with a guest
archive member of the same name. A fresh stage verified the archive, overlaid
the published host set and ran the focused guest entrypoints separately
after the broad runner required unrelated control fixtures. Neither setup
attempt is counted as a passing gate.

Leave S3 active for an explicit disposition of the 8-bpp environment limit.
A complete live check needs an app that receives the compatibility flag and
a host offering that display mode. S2 Full remains the last unfiltered release
qualification. This record provides no S3 Full or final closure claim.
