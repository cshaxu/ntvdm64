# T494 S3 follow-on candidate research

Reference package: `75A39CBB-4C12-4588-B8CF-F10312CDBB4F`. The experiments
used the current x86 release build graph and independent link outputs.
Production source, published PE images and the guest were unchanged.

## ABI exports

The 24 released PE executables and DLLs contain 3,766 import bindings,
270 from NTVDM and none from WOW32. The normal and delay-import census
found no references by name or ordinal to the 22 candidates. There were
no delay imports. The two NTVDM names have no tracked `src`, `tools` or
`test` consumer beyond their definitions and private DEF entries.
External clients and runtime resolvers are outside this census.

| Candidate | Minimal implementation | Isolated verification |
| --- | --- | --- |
| NTVDM research exports | Remove `mvdm_research_read_keyed_window_view` and `mvdm_research_read_window_keys` from `tools/build/worker/private-exports.def`. Freeze all surviving implicit ordinals in the existing ordinal CSV first. On ABI approval, delete the two bodies in `mvdm_softpc_wow_page_domain.c` while retaining the active observation paths. | 316 to 314 names, all surviving ordinals unchanged. 142 and 146 no longer resolve. EXE smaller by 512 bytes. |
| WOW32 accidental exports | Scope the declaration correction to C1 `csenda.c`, `clres.c`, client `drawtext.c`, the emitting `mngrayc.c` compile instance and `winmgrc.c`. The two display symbols are now emitted by `csenda.c` after S2. Distinguish same-basename objects by their COFF directives. Pin surviving ordinals in the existing generated DEF, with single COMM entries bound to `_GetCommHandle@4` and `_GetCommShadowMSR@4`. | Recompiled the five objects with their production options plus `/DWINUSERAPI=`. 49 to 29 names, all surviving ordinals unchanged and all 20 removed ordinals absent. The two display functions still link internally from `csenda.c`. DLL size 983,040 to 980,992 bytes. |

Review and approve the two ABI changes separately. Compare import sets,
named exports, ordinal holes and surviving targets, including aliases.
Verify debugger, VDD and WOW page-domain behavior for NTVDM. Verify
Win16 startup, USER resource/drawing/dialog and COM behavior for WOW32.
The isolated images have not run as product packages.

## WOW32 build input

Remove the single `probe.c.obj` production declaration and link-order
entry in `tools/build/wow32/{units,link-order}.cmake`. Retain the original
C1 source and the independent `original_user_probe` in the WOW controls
fixture build. Matched links with and without the object gave identical
49 name/ordinal pairs and no live `ProbeForRead` or `ProbeForWrite`.
All 3,648 mapped code symbols retained their offsets and owners. Both
DLLs were 983,040 bytes and their 658,944-byte code sections differed
at 1,711 byte positions. This is a viable build-input reduction with
no measured image size reduction. Verify the original probe fixture
and real WOW routes before delivery.

## WOW window identities

Five sites repeat the x86 short HWND predicate in `wow_user_object_bindings.c`,
`wow_user_discovery.c` and `wow_user_borrow_scope.c`. One B predicate could
recognize either the signed or unsigned extension of the low word.
A numeric comparison matched for 393,216 combinations (all low words
against six high words). It does not verify window lookup or lifetime.

Keep each caller's policy. General mapping passes full native HWNDs
through and retains the original fallback for a departed DDE peer.
Owned mapping validates the live generation. Public conversion may
consume an external window whose exact identity has been published.
Shell registration has a narrower signed-carrier contract.
`GetWindowThreadProcessId` already calls native USER for full HWNDs,
while `WU32GetWindowTask` actually passes short HWND32 carriers.
Retain discovery publication, callback/reentry scope and destruction
cleanup. A shared predicate has a small structural benefit; a net source
reduction has not been established.

## Filesystem provider

The strongest source-footprint candidate is the 153-line
`src/compat/ntioapi_facade.c`. Its ten x86 entrypoints each look up the
corresponding system NTDLL export and forward the same argument list
and caller-owned completion record. An absent export currently yields
`STATUS_NOT_IMPLEMENTED`. Drive mapping, OEM conversion and open policy
reside separately in `guest_fs.c` and its collaborators.

Removed `ntioapi_facade.obj` from a scratch copy of `softpc-win32-bindings.lib`
and used ten linker aliases to the native entrypoints. The rebuilt worker
imported all ten names from `ntdll.dll` and preserved all 316 NTVDM
export names and ordinals. File size stayed at 2,407,936 bytes. For the
production candidate, prefer native declarations and imports at the
existing B ABI header; remove the forwarding source, matching remaps
and build member only when the real callers compile. Retain ABI layout
and calling-convention checks. The scratch aliases prove link feasibility.

Verify export availability across supported hosts before replacing the
dynamic fallback. Test caller-owned `IO_STATUS_BLOCK` through pending
I/O and event/APC completion, failed opens, directory and volume queries,
exact DOS/WOW LFN OEM bytes and the retained device paths. The original
disk alignment callers and guest mapping stay in place.

## Next implementation order

Separate the low-risk probe build cleanup from ABI changes. For real
source reduction, prioritize the filesystem family over the small WOW
predicate consolidation. Consider each export change only after the owner
accepts its external compatibility boundary. Use measured authored source
reduction and non-excluded mirror deltas to judge the source candidates.

Reproduction uses `ninja -t compdb -x` and `ninja -t commands` against the
cached x86 graph, the existing MSVC driver, and redirected image, map,
import library and response files. This research ran no product
publication or Full gate.
