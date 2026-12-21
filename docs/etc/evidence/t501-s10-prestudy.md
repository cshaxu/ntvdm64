# T501 S10 WOW bitmaps and drawing, pre-admission review

Review input for [T501](../../history/m0-t501-proposal-mvdm-native-host-services-001.md).
The bitmap item in [S5](t501-s5.md) predates the S7 insertion. S9 is
active. This record makes no admission, delivery or runtime claim.

## Baseline and reproducibility

Inspected HEAD 9b875a4736bed03a93fad178241386e227ec3ce3. No local diff
in the inspected ntuser, wow_bitmap_bindings.c, wow-bitmap or wow32 build
paths at inspection. At admission check the intervening changes to those
paths, the WOW control fixtures, registration, test runners and package.
Reuse unchanged findings. Refresh counts and maps for the accepted S9 build.

* S8 t501s8p6c package SYSTEM32/WOW32.DLL and assets/release/WOW32.DLL
  SHA-256 48301A3D1D819DECADAC116AA52536E04844799F0D59F4C021E2A88EDBFCA858.
  The cached msvc-x86-release/wow32/wow32.dll differs as a whole file.
  Its PE .text section and the published DLL's match at RVA 0x1000,
  virtual size 651905, SHA-256 of SizeOfRawData bytes at PointerToRawData
  670bfcee5c5482e63d5997bed9535680278dd1589c37b1578cba081b01bb9d89.
  This corroborates code layout only. Do not attribute cached imports,
  data or the alternate CPU build to the published file by hash.
* Examined wow32/wow32.dll.map under build/.ninja/msvc-x86-release,
  msvc-x86-spc386-release and msvc-x86-spc486-release-ccache. Search for
  WOWLoadBitmapA, BitmapFromDIB, ScaleDIB, SmartStretchDIBits, CopyBmp,
  DIBFromBitmap, DrawPushButton, wow_original_DrawEdge, wow_original_FillRect
  and USER32 imports. The first map places BitmapFromDIB at 100576d0,
  WOWLoadBitmapA at 100580b0, ScaleDIB at 10059090 and SmartStretchDIBits
  at 10059220. Private drawing and native imports coexist. Link retention
  does not prove execution. Search source, generated calls and exports too.
* Physical working-tree counts (ReadAllLines and file length) under
  src/non-mvdm/windows/core/ntuser follow. S8 C1 baseline from [S9](t501-s9.md)
  was 278 files, 158402 lines, 4936164 bytes and 184 points / 1084 diff
  lines. C2 was 2707 / 7123, guest 0 / 0. This review changes none of them.

| File | Lines | Bytes | Scope |
| --- | ---: | ---: | --- |
| client/clres.c | 2760 | 81971 | Shared with dialog, resource and image selection |
| client/cldib.c | 656 | 16366 | Scaling candidate, direct fixture dependency |
| rtl/draw.c | 874 | 23137 | Private primitives and retained button/frame logic |
| client/draw.c | 85 | 2437 | Separate PaintRect owner despite identical object basename |

## Deletion ledger and estimated physical impact

Ranges are inclusive at 9b875a473. Count bytes from the working-tree
files with line terminators, using splitlines(keepends=True). Sum each
range once, including its comments and spacing. These are candidate
deletions before edits, not a patch, test result or net saving. The 24
listed C ranges are not XP audit points. Recheck by symbol if lines move.

| File | Lines at baseline | Candidate and condition | Lines | Bytes |
| --- | --- | --- | ---: | ---: |
| client/clres.c | 78, 2671–2705 | CopyBmp declaration and body after final consumer check | 36 | 925 |
| client/clres.c | 1334, 1345, 1423, 1436–1444, 1457–1473, 1481, 1496–1497 | Stretch local, setup, branch and cleanup after CopyBmp removal. Keep SetDIBits | 32 | 1012 |
| client/clres.c | 1347–1410, 1448–1456, 1483–1490 | Fixed flags exclude DIB section and real DIB. Null hpal excludes explicit palette selection, not DIB color tables | 81 | 2296 |
| client/clres.c | 1599–1718, 1968–1974, 1977, 1979 | ChangeDibColors and fixed flag arms. Keep device format and source mono detection | 129 | 3813 |
| client/clres.c | 1956–1964, 1987–2053, 2073–2074 | Null file bits override and icon outputs. Keep unconditional header release | 78 | 2784 |
| rtl/draw.c | 16–51 | FlipUserTextOutW, no caller found. Exclude szRadio and szCheck at 13–14, present in all three maps | 36 | 1167 |
| rtl/draw.c | 52–86 | Private FillRect after native brush and pixel checks | 35 | 954 |
| rtl/draw.c | 108–616 | DrawDiagonalLine, FillTriangle, DrawDiagonal and DrawEdge after native edge and rectangle checks | 509 | 13347 |
| client/clres.c | 2569–2670 | DIBFromBitmap, test-dependent | 102 | 2499 |
| client/cldib.c | 1–656 | Entire scaling unit, test-dependent | 656 | 16366 |

| Cumulative C source case | Gross lines | Gross bytes | Remaining of 4290 lines in these three files |
| --- | ---: | ---: | ---: |
| Consumer and fixed-argument checks pass, no USER32 substitution | 392 | 11997 | 3898 |
| Both USER32 leaves also pass, test-only code stays | 936 | 26298 | 3354 |
| Both independent test dependencies also resolved and source removed | 1694 | 45163 | 2596 |

The middle case is the planning estimate. It removes 356 lines from
clres.c and 580 from rtl/draw.c, zero whole files. The last case removes
one whole file. Never count a fixture-only move as physical deletion.
The two extra test decisions are independent (+102 and +656 lines).

Additional declaration candidates, excluded from the C table:

* C1 client/usercli.h:1147–1148 and 1673–1686, 16 lines / 460 bytes for
  DrawDiagonal, FillTriangle and SmartStretchDIBits after checking all
  consumers. Including those declarations gives a maximum inventoried
  C1 reduction of 1710 lines / 45623 bytes, about 1.08% of S8 C1 lines.
* Compat include/wow_bitmap_bindings.h:39–40, 43 and 49–50,
  5 lines / 271 bytes if the stretch and real-DIB definitions are unused.
  Exclude build aliases, projections, fixture changes and new test code
  from the C1 numbers. Count them separately at implementation.

Retain original signatures where practical. Check unused parameters
and the remaining fMonoGiven declaration at clres.c:1941 after pruning.
The ranges do not price reindentation, declarations needing edits or
any replacement code. Pure ordered-subset deletions should add no C1
mirror differences. Any removed existing differences or new edited
lines need a fresh audit. No C2 or guest delta is planned. File bytes
are not an estimate of DLL size or runtime speed.

## P2 candidate. Establish the tests before changing providers

S8 Full recorded WOW_BITMAP_CALL_ORDER errors=0 output=2 in
unit-tests/native-contracts/wow-resource-calls/bitmap-run.txt,
WOW_BITMAP_BINDING_FAILURE_OK locks=2 screen=10/10 in
unit-tests/native-contracts/wow-bitmap/binding_failure-run.txt and
original_edit_drawing_failures=0 in wow-controls/wow_button_drawing_fixture.stdout.log.
No successful bitmap thunk marker was found in the inspected Full logs.

The [runner, line 306](../../../test/support/unit/verify-native-contracts.mjs)
classifies binding-run as host-integration and binding_failure-run as unit.
The audited unit filter at 789 excludes the former. The optional
[selector, line 36](../../../test/integration/observation/verify-wow-selected-fixtures.mjs)
resolves the native script under test/integration/observation, where it
does not exist. The actual runner is under test/support/unit. This is a
static path finding, not a failed S8 gate. Verify selection at admission.
Use the real runner for the existing integration case, retain the failure
unit, and ensure the relevant delivery gate records the success case once.
Repair the stale selector if used. Do not reclassify integration as unit.

Focused runner arguments for an unused evidence directory after admission:

```text
node test/support/unit/verify-native-contracts.mjs --suite wow-bitmap --output-root build/t501-s10-bitmap-p2
```

Require WOW_BITMAP_BINDING_OK, WOW_BITMAP_THUNK_NATIVE_CHAIN_OK
bytes=98304 pixels=2 rejected=1 leaks=0 and WOW_BITMAP_BINDING_FAILURE_OK.
The runner also checks registration. No command above was executed here.

## P3 candidate. Retire unreachable resizing before replacing live DIB work

1. [WU32LoadBitmap, line 1614](../../../src/mvdm-host/wow32/wuser.c) calls
   the registered output slot. tools/build/wow32/templates/wow32-dll-entry-bridge.c:93
   binds WOWLoadBitmapA. [wow_bitmap_load, line 59](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_bitmap_bindings.c)
   bypasses DC creation without guest data. With data it enters a nested
   per-call DC context and restores it in finally. Preserve the slot,
   handle conversion, synchronization and cleanup.
2. [WOWLoadBitmapA, line 2533](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/non-mvdm/windows/core/ntuser/client/clres.c)
   already uses LoadBitmapW via wow_bitmap_bindings.h:46 on the no-data
   path. With guest bytes it passes (0, 0, LR_DEFAULTSIZE, NULL, NULL)
   to ConvertDIBBitmap. It explicitly ignores cbResData. CopyDibHdr
   normalizes the header. At 2054–2069 both desired dimensions become
   exactly the same fields passed as original dimensions. At 1345
   fStretch is therefore false. The live call uses SetDIBits at 1474,
   including the surrounding color, object restoration and failure handling.
   A guest pointer cannot replace a module handle in LoadBitmapW.
3. The other source call at 2694 is CopyBmp. Search for CopyBmp,
   DIBFromBitmap, ConvertDIBBitmap, BitmapFromDIB and SmartStretchDIBits
   across src, tools and test. No external CopyBmp caller found. Its
   prototype at 78 and body at 2680 are candidates. DIBFromBitmap has a
   direct invalid-handle test at wow_bitmap_binding_fixture.c:230.
   Check both final maps, generated inputs, indirect users and exports
   before deleting the unused reverse conversion. ConvertDIBBitmap itself
   illustrates why a missing map symbol alone proves nothing.
4. Remove only dead arms in XP order. Check stretch setup, call and
   restoration together. Fixed flags also exclude LR_CREATEDIBSECTION,
   LR_CREATEREALDIB, LR_LOADTRANSPARENT and LR_LOADMAP3DCOLORS. The icon
   output arguments are null. Check references before pruning private
   helpers. Keep CORE/INFO and legacy header normalization, palette,
   monochrome conversion, stride, malformed format and DC restoration.
   Do not delete clres.c or truncate after CopyBmp. RtlGetIdFromDirectory
   follows at 2714. Preserve the projection anchors in bitmap-tests.cmake:11–19.
5. cldib.c supplies SmartStretchDIBits and ScaleDIB. Production removal
   touches tools/build/wow32/units.cmake:38 and link-order.cmake:35.
   bitmap-tests.cmake:39 links the same object independently. Prune
   orphan declarations and bitmap-client inputs with the owner.
   [xp_scaling, line 33](../../../test/integration/wow-bitmap/wow_bitmap_binding_fixture.c)
   checks 4x4 4bpp to 2x2 8bpp index 43 and unreadable pixels returning
   false with last error 0x1234 intact. Source-size copying cannot prove
   scaling. If this test remains required, keep the existing object
   fixture-only and count it physically. Retire it only with explicit
   disposition of that obsolete contract. Do not claim 656 lines saved
   on unlink alone. Apply the same rule to the reverse conversion test.

Prefer existing GDI calls for the live path. Test the retained thunk with
known pixels, palette and padding, unsupported format, missing ID/name,
nested contexts, four-thread isolation and GDI counts. A new parser,
provider callback or MVDM change is not justified by this audit.

## P4 candidate. Use USER32 for the two drawing leaves

[btnctl.c, line 1232](https://github.com/cshaxu/ntvdm64/blob/9b875a4736bed03a93fad178241386e227ec3ce3/src/non-mvdm/windows/core/ntuser/client/btnctl.c#L1232)
uses DrawFrame and DrawPushButton. At 1339 it already calls DrawEdge.
The push helper, line 636 (`../../../src/non-mvdm/windows/core/ntuser/rtl/draw.c`)
requests BF_ADJUST internally on a local RECT, chooses raised/sunken,
selects a checked dither brush based on color depth and highlight,
restores both colors and only then optionally updates the caller RECT.
Keep that owner. DrawFrame also serves editml.c:1976 and editsl.c:2305.

* Try native FillRect first, then DrawEdge. Remove corresponding XP
  definitions and production aliases, line 108 (`../../../tools/build/wow32/include/control-drawing/precomp.h`)
  together to avoid import collisions. Check every unit sharing the forced
  header. Recheck DrawDiagonalLine, DrawDiagonal and FillTriangle after
  retiring private DrawEdge. Preserve client/draw.c and DrawFrame.
  InvertRect and ClientFrame have distinct fixture calls. Keep their
  disposition separate. No blanket substitution of DrawFrameControl.
* tools/build/wow-controls/units.cmake:97–99 builds rtl/draw.c again with
  test/integration/wow-controls/edit-drawing/precomp.h:22–29.
  push_button_contract, line 48 (`../../../test/integration/wow-controls/wow_edit_drawing_fixture.c`)
  uses synthetic handles and exact PolyPatBlt captures. Do not pass those
  handles to USER32. Keep deterministic assertions on edge flags, caller
  rectangle, dither choice and color restoration with test-owned leaves.
  Use real memory DC, DIB and brushes for native pixels, clipping,
  origin and BF_ADJUST with actual host metrics. Retain independent
  DrawFrame/ClientFrame ROP, mapping and failure assertions. Avoid
  requiring USER32 to emit XP internal operation counts. Check pushed,
  checked, normal, disabled and low-color inputs and GDI ownership.

## P5 candidate. Acceptance and handoff

Use the governed layer selection and Large delivery after admission.
Check both profile maps for removal of the private providers and reachability
of the retained ones. Verify unchanged WOW registration and ordinals,
the bitmap integration markers above, wow-controls, real SOL Options
and existing WOW frontiers. Record each round's C1 mirror points/lines,
physical files/lines/bytes, Compat cost and C2/guest deltas separately.
Apply the proposal size thresholds to any adapter. If a host call changes
observable behavior, isolate that leaf and report the specific mismatch.
Do not replace the Win16 control procedures here. S11 owns that review.
