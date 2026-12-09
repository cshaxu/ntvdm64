# T494 S2 source-boundary delivery

## P1 independent native image error conversion

`src/lib-win32/process-image/native_image.c` now resolves the historical
API name against the loaded system NTDLL on metadata query failure. This
keeps A independent of the same-named C1 conversion in NTVDM. It preserves
the system loader/error contract and leaves C1 conversion available to its
original callers. The static import collision and isolated provider proof
are recorded in the [source audit](t494-s1-source-closure.md).

Non-excluded mirror delta: 0 points and 0 lines. Guest source and media
were unchanged. The cached full build completed for x64 and x86, followed
by dual publication of package `3A6EFE42-C317-4447-90B7-728685872A39`.
The two manifests and all 26 installed/repository image digests matched.
Changed build inputs: run16, NTSRV, NTCON, NTVDM, NTVWM, Hook32 and Hook64.

The targeted product verification reused an exact host snapshot from the
published package in a build-owned source tree with private runtime copies.
The maintained audited unit checkpoint passed 597 runs in 121.996 s.
Native GUI routing passed in 19.898 s and NTVDM export ordinals passed.
Two setup attempts failed before starting gates: one used the raw worker
cache as the stamped comparison input, and one passed an installed root
where the native fixture requires a build-owned staging source. Both were
corrected in the evidence inputs, with the same product package retained.

## P2 original ANSI USER display owner

Restored the original XP ANSI client entry `csenda.c`, with one bounded
include substitution for this build. It compiles the unchanged C1
`ntcftxt.h`; the extracted F class entry calls the original
`RegisterClassExWOWA` body across that boundary. Both display symbols
now resolve to `csenda.c.obj`, including the same DEVMODE preparation.
The C2 caller and all 49 named WOW32 export ordinals are unchanged.
Mirror delta: C2 0 points and 0 lines; C1 +1 point and +8 lines.
The six removed private include lines and the two replacement lines
are recorded as X08379 with the pinned source hash and `#line 23`.

Cached full build and 26-hash dual publication passed for
`33C63679-B939-4C7C-9F2A-524335308A0C`. WOW32 was the only changed
unstamped host image. Complete units passed 597 runs. The actual
WINMINE, SOL and WRITE frontier gate passed. The native launch and
SOL Options gates passed through their standalone entrypoints using
the same approved guest archive and matching published host files.

The first runtime attempt used the wrong window observer. The second
inherited the installed root's custom drive map and WRITE showed
`Cannot find WINSPOOL.EXE`. Fresh staging from the approved
`winnt.zip` resolved the observation. The Product suite recorded
passing unit and frontier gates, then rejected the two Full-only
gate names. Their standalone runs completed successfully. This
record counts the actual passing gates, not that command's exit as
an overall pass.

## P3 C1 USER shared-data namespace

The original `help.c` object referenced WOW32's `_gpsi` in the
`FIsParentDude` and `EnumPwndDlgChildProc` sections. Neither section
survived in the retail map. A compile-unit binding now resolves those
preserved definitions through C1's already selected `_wow_user_gpsi`
declaration. The live `GetContextHelpId` continues to use the existing
window client state service. No new global, guest pointer conversion or
runtime initialization was introduced. Mirror delta: 0 points and
0 lines.

The cached full build passed. Package `74E5F2CF-5990-4C3B-9DDC-0DB325DB350E`
was published with 26 matching image digests and matching manifests.
Only the unstamped WOW32 input changed. The complete unit checkpoint
passed 597 runs, and the real SOL Options modal and launcher completion
gate passed on private desktop. The whole targeted command exited 0.

## P4 C-only declaration assembly

Moved 13 private compilation headers into the existing WOW build include
directory. They cover all nine header files that emitted the 13 original
physical B-to-C1 include pairs, plus four neighboring precompiled-header
wrappers in the same profiles. The selected source graphs no longer read
any of the old paths. The WOW32 graph supplies the new search root to
original, generated and product units. Only the original event unit in
the NTVDM worker and the dedicated fixtures need additional explicit
configuration. The A/B compiler boundary check passed 348 object checks
across the eight native build graphs.

The one original file edited in P4 is C1 `cleanup.c`. Its existing
adaptation include resolves to the same relocated declaration assembly.
The raw and non-excluded counts remain 13 points and 98 lines against
XP SP1. Its identity is refreshed in the mirror register. P4 adds zero
mirror points and lines, and the cumulative S2 delta is +1 point and
+8 lines, all in `csenda.c`. The retained OLE connections and the
316 NTVDM and 49 WOW32 export ordinals were checked.

The cached full build passed. Package `47BE2143-5532-4FD2-A936-594C48204C64`
was published to both destinations with 26 matching image digests.
Only the unstamped NTVDM and WOW32 inputs changed. Complete units
passed 597 runs and the real WINMINE, SOL and WRITE frontier gate
passed. The targeted command exited 0.

## P5 unfiltered Full and closure

The cached x64/x86 build and dual publication produced
`75A39CBB-4C12-4588-B8CF-F10312CDBB4F`. The 13 unstamped host image
inputs match P4. The published manifests and all 26 image digests
match, and the same 13 image digests identify the acceptance source.

The [Full receipt](t494-s2-full-verification.json) records 37 passing
gates in 559.737 s, including 597 maintained unit executions. Desktop
and disk gates used `O:/W30`, `O:/W31` and `O:/drivec/WINDOWS` through
isolated copies. Original installation fingerprints match the gate
inventories, including both Win95 desktop/audio and FATADD. The Win95
exit-1 boundary remains accepted. The staged runtime uses the audited
guest archive.

P5 establishes the [installed Windows source policy](../../rules/EXECUTION.md#installed-windows-sources-for-integration-tests)
and shares the [documented default roots](../../../test/README.md#installed-windows-sources)
across the Full and Win95 private-drive entrypoints. The completed Full
run explicitly selected the same Win95 root. These test and documentation
edits add no mirror points or lines. S2 closes with T494 open.
