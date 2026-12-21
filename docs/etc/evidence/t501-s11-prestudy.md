# T501 S11 WOW text and controls, pre-admission review

Input for the [S11 exit criteria](../../history/m0-t501-proposal-mvdm-native-host-services-001.md#s11-exit-criteria-for-wow-controls).
The older [S5](t501-s5.md) text item predates the S7 insertion. No
admission, product edit, build, publication or new runtime pass here.
Recheck the delta from c4d8695733b0a2498e7f0716d6fa73de766cb63c to
accepted S10, especially shared forced headers, projections, button
fixtures, maps and registration. Do not count [S10](t501-s10-prestudy.md)
rtl/draw.c or bitmap work again.

## Baseline and link evidence

[S9](t501-s9.md) P5/P6 C1 was 271 files, 152793 lines, 4784202 bytes
and 184 points / 1084 lines. C2 was 2707 / 7123, guest 0 / 0.
The S9 t501s9p6a package SYSTEM32/WOW32.DLL and inspected release asset
SHA-256 were 0b1797dd03f29e8bbae51aabdb0c16681c7bd169dcc1fe3561083cfd256a5603.
The cached msvc-x86-release DLL has identical raw .text to the asset.
The other two caches are separate observations. No runtime frequency
or whole-file identity inferred from a code match.

Inspect build/.ninja/<profile>/wow32/wow32.dll.map and its adjacent
DLL. Match the preferred image addresses to x86 direct call targets
(address after the five-byte call plus signed displacement). Each pair
below is call site to destination, in hex. These distinguish two
drawtext.c.obj files with identical basenames.

| Profile | WU32DrawTextEx to DrawTextExA | DrawTextExA to DrawTextExWorker |
| --- | --- | --- |
| msvc-x86-release | 10003461 to 1005c4f0 | 1005c5b3 to 1005d9c0 |
| msvc-x86-spc386-release | 10003491 to 1005c3f0 | 1005c4b3 to 1005d8c0 |
| msvc-x86-spc486-release-ccache | 100034b1 to 1005cc20 | 1005cce3 to 1005e0f0 |

The primary map already imports USER32 DrawTextA, DrawTextExW,
TabbedTextOutA and GetTabbedTextExtentA. All three maps show a local
DrawTextExA and an imported DrawTextExW. The [Win16 thunk, lines 172–213](../../../src/mvdm-host/wow32/win95.c)
copies a RECT into a local, marshals the margins and tab length, calls
DrawTextEx, writes uiLengthDrawn back as WORD and returns the result.
It does not put the local RECT back into guest memory. Keep the thunk.
Check the host RECT at the host boundary and guest writes separately.
The ordinary paths in wuser.c:425 and wutext.c:21–57 are distinct.

## Physical deletion ledger

Paths below are relative to src/non-mvdm/windows/core/ntuser. Ranges
are inclusive. The inspected C files matched the S9 commit line for
line ignoring line endings. Count working-tree bytes with terminators
and include comments and spacing. Each of the 16 C ranges is counted
once. A deletion range is not a mirror audit point.

| Stage | File | Range | Lines | Bytes | Condition |
| --- | --- | --- | ---: | ---: | --- |
| A | client/drawtext.c | 145–181 | 37 | 1058 | Private DrawTextA wrapper, public import already present |
| A | client/drawtext.c | 441–485 | 45 | 1074 | Private TabbedTextOutA wrapper, public import already present |
| A | client/lboxctl3.c | 635–664 | 30 | 786 | DlgDirListW, A calls its helper directly |
| A | client/lboxctl3.c | 801–809 | 9 | 321 | DlgDirSelectExW, A calls its helper directly |
| A | client/combodir.c | 179–205 | 27 | 720 | DlgDirListComboBoxW, A calls its helper directly |
| B | client/drawtext.c | 109–144 | 36 | 1069 | DrawTextW, direct fixture alias |
| B | client/drawtext.c | 412–440 | 29 | 851 | TabbedTextOutW, direct fixture alias |
| B | client/drawtext.c | 486–530 | 45 | 1040 | GetTabbedTextExtentW/A, both exercised by fixture |
| C | client/drawtext.c | 15–108 | 94 | 2976 | ANSI conversion and shared null string, after A and B |
| C | rtl/drawtext.c | 13–417 | 405 | 18004 | Layout flags, line-break tables and FE break predicate |
| C | rtl/drawtext.c | 471–653 | 183 | 7021 | Output, prefix width and next-word helpers |
| C | rtl/drawtext.c | 787–1822 | 1036 | 37852 | DT layout, ellipses, local W entry and common worker |
| C | client/clglobal.c | 101–101 | 1 | 63 | Null DrawTextEx hook after projection update |
| D | client/drawtext.c | 182–411 | 230 | 7470 | ListBox TabTextOut and UserLpkTabbedTextOut after host equivalence |
| D | rtl/drawtext.c | 1823–1839 | 17 | 598 | Font predicate after both layout and tab consumers leave |
| D | client/clglobal.c | 99–99 | 1 | 62 | Tab default after projection update |

| Cumulative scenario | Gross C lines | Gross C bytes |
| --- | ---: | ---: |
| A, after consumer checks | 148 | 3959 |
| A+B, fixture contracts transferred | 258 | 6919 |
| A+B+C, direct USER32 layout accepted | 1977 | 72835 |
| A+B+C+D, ListBox tab drawing also accepted | 2225 | 80965 |

Use 1977 as a conditional planning case. Keep the 248-line tab option
separate. No whole file disappears in A–D alone. Neither sum deducts
new code or fixture edits. With A through D, client/drawtext.c retains
149 of 665 lines and rtl/drawtext.c retains 198 of 1839. Do not delete
rtl/text.c (65 lines). The maximum identified C1 header candidates add
16 lines / 951 bytes, for 2241 lines / 81916 bytes total, about 1.47%
of S9 C1 lines. Check generated inputs and supported profiles first.

* C: inc/user.h:3467–3468,3472,3478–3479 plus rtl/userrtl.h:101
  (6 lines / 365 bytes). Keep shared types such as LPDRAWTEXTDATA
  while kernel/userk.h:4630 consumes them.
* D: inc/user.h:3461–3462,3470 and client/usercli.h:912–918
  (10 lines / 586 bytes). Keep the declarations if a retained adapter
  still uses them.
* Outside C1, src/compat/include/wow_dialog_api_bindings.h:6,8,10
  (3 lines / 208 bytes) and, conditionally, wow_edit_drawing_bindings.h:7
  and wow_user_globals_binding.h:29–30 (3 lines / 198 bytes).
  Reconcile tools/build/wow32/include/control-client/precomp.h:283,285,287
  and control-drawing/precomp.h:68,87–91 with removed definitions.
  Do not charge build-only aliases as product reductions.

## Recommended order and dependency checks

1. **A.** Check exact names and renamed aliases across src, tools,
   test, generated objects, exports and both current maps. No consumer
   was found for these five private wrappers. Keep the A directory
   providers registered in tools/build/wow32/templates/wow32-dll-entry-bridge.c:58.
   combodir.c:86 calls DlgDirSelectComboBoxExW from A. Its missing map
   symbol illustrates inlining. Keep lines 96–124 and xxxCBDir at 28,
   used by combo.c:876. wow_dialog_finalization_binding.c:165–191
   distinguishes recovered dialogs from native windows.
2. **B.** Before unlinking, preserve the independent expected results
   in [wow_control_draw_state_fixture.c, lines 82–131](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/test/integration/wow-controls/wow_control_draw_state_fixture.c).
   Three /alternatename entries could silently resolve to USER32 after
   deletion. wow_original_GetTabbedTextExtentA is a direct reference.
   Do not compare a USER32 function with itself. Assert fixed bounds,
   independent font metrics, pixel positions and expected results on
   the surviving path. Preserve the empty-run height, -1 and explicit
   counts, invalid -2, expanded tabs, DT_INTERNAL and charset mutation
   checks. If a fixture still needs an XP-only behavior, keep and count
   that subset until its disposition is explicit.
3. **C.** First try direct USER32 DrawTextExA through the existing
   import library. Confirm the new binding in maps and the thunk call,
   with no local DrawTextExWorker. Check tools/build/wow32/units.cmake:57–59,78–83
   for WINUSERAPI suppression on the client object. Keep the units
   supplying the remaining helpers. The [ANSI client, lines 32–107](https://github.com/cshaxu/ntvdm64/blob/c4d8695733b0a2498e7f0716d6fa73de766cb63c/src/non-mvdm/windows/core/ntuser/client/drawtext.c#L32)
   uses the DC code page, explicit byte counts, a temporary wide buffer
   and bounded DT_MODIFYSTRING copy-back. The worker, lines 1811–1821 (`../../../src/non-mvdm/windows/core/ntuser/rtl/drawtext.c`)
   counts WCHARs, not source bytes. Verify a DBCS string whose byte
   and character counts differ, font versus system code page, null and
   present params, truncation, wrapping, ampersands, margins, tab length,
   ellipses, changed buffer with guards, height and WORD length. If A
   semantics differ, try retaining only the original conversion envelope
   around USER32 DrawTextExW with the smallest necessary binding. Recount
   the 94 lines and any adapter. If layout itself diverges, retain the
   required owner and record the failing case. Never ship both engines
   as speculative fallback.
4. **D.** lboxctl2.c:317 is the production TabTextOut caller with
   explicit tab positions, right-aligned origin, TRUE draw and charset.
   Try USER32 TabbedTextOutW for this call only. Check default, repeated
   and nonuniform stops, empty text, alignment, opaque background,
   nonzero origin, selected font, mapping sign, packed extent and pixels.
   The XP default ignores iCharset but handles font metrics and direction.
   Do not drop the last two arguments by a blanket macro. Preserve
   argument evaluation and any remaining measure-only caller. If needed,
   prefer the existing build/Compat boundary over editing lboxctl2.c.
5. **Projection dependencies.** tools/build/wow-controls/units.cmake:110–111,225
   compiles both text files again. In projections.cmake:76–90, change
   the text defaults start anchor before removing clglobal.c:99 and
   the mnemonic end anchor before removing line 101. Keep line 100,
   fpLpkPSMTextOut. Preserve the prefix slice terminator after
   GetPrefixCount even if the next comment is deleted, especially if
   IsSysFontAndDefaultMode also disappears. Check wow_page_domain_fixture.c
   and generated includes for tab aliases.

## Control audit and replacement decisions to test

These 18 client files contain 27654 lines / 828036 bytes including the
66 directory lines already counted in A. This is exposure, not savings.
The procedures are live in the inspected map. No whole family is priced
as removable. The [entry bridge, lines 52–53,72,89–90](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/tools/build/wow32/templates/wow32-dll-entry-bridge.c)
registers A/W pairs, ComboLBox, conversion and cleanup. Class words,
standard classes and creation call [wow_control_client_procedure, line 288](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_edit_entry_bindings.c).
The common entry at 144 owns the task context, borrowed state and unwind.
wow_window_words_binding.c:1098–1113 reaches the shared finalizer in
editec.c:4192–4222 for **all four**. Do not pass its private 0x0070
cleanup message to a native procedure or attach a system procedure to
an HWND lacking native class state.

For each family use a real native class instance as the direct-reuse
candidate in an existing fixture, then check the actual Win16 caller.
Compare externally observable state, notification order and destruction.
Where the native class cannot supply guest state, qualify individual
host operations and keep the original owner. These are static reasons
to test, not observed native failures.

| Family | S9 client files and lines | Bytes | Initial deletion budget |
| --- | --- | ---: | ---: |
| Button | btnctl 1992 | 55480 | 0 |
| Edit | editec 4222, edecrare 1747, editsl 2877, editml 4312, edmlonce 103, edmlrare 577, edslrare 179 | 434375 | 0 |
| ListBox | lb1 886, lboxctl1 1236, lboxctl2 3803, lboxctl3 1120, lboxmult 137, lboxrare 844, lboxvar 233 | 236332 | 39 in A |
| ComboBox | combo 2540, combodir 205, comboini 641 | 101849 | 27 in A |

* **Button.** btnctl.c:1386,1950,1972 dispatch. Lines 555 and 623
  already call DrawTextExW. Retain PSMGetTextExtent at 427–508,871
  pending mnemonic and geometry proof. Check BM_SETCHECK, radio group,
  focus, capture, disabled and owner draw, WM_COMMAND / BN_CLICKED
  reentry, destruction in callback and final release at 1875. Avoid
  duplicating S10 edge work.
* **Edit.** editec.c:2781–2898 routes by creation encoding and the
  thunk table. Check ANSI/Unicode reentry, Win16 Local memory callbacks,
  EM_GETHANDLE/EM_SETHANDLE (editml.c:3729,3821), word-break callback
  (editec.c:3357), selection, caret, undo, multiline wrap and destruction.
  Keep rtl/drawtext.c:418–470. UserIsFullWidth is used at editec.c:1837–1933
  and editml.c:1783–1785 independently of DrawTextEx.
* **ListBox.** lb1.c:45,765–850 also routes ComboLBox. Lines 16–28
  expose caret readiness and borrowed LBIV counts. Check multi-select,
  LB_GETITEMDATA, tab stops, LB_DIR, owner draw, caret timer cancellation,
  parent notification and destruction. Do not substitute native private
  list data for the guest state.
* **ComboBox.** combo.c:190,1310,1334 dispatch, 1199–1202 owner draw,
  1529–1543 selection forwarding and 1782,1829 close/drop notifications.
  Verify child Edit/List identities, focus return, selection cancel,
  dropdown geometry and destruction. Compare GetComboBoxInfo with
  src/wow32-dll/source/wow_control_extent_bindings.c:45, which reads
  the borrowed children. Retain the shared graph until equivalent.

Keep client/drawtext.c:531–665 and rtl/drawtext.c:654–786 for prefix
handling and rtl/text.c:29–65 for measurement. GetPrefixCount returns
packed position and removed count, handles escaped, English and Kanji
prefixes and bounded copies. Native text measurement alone cannot
produce this interface. Check wow_control_string_fixture.c:182–192.

## Verification handoff

Existing t501s9p6a/Full/wow-controls stdout logs included
control_draw_state_failures=0, mnemonic_drawing_failures=0,
WOW_CONTROL_STRING_OK, text_measure_failure_failures=0,
button_lifetime_failures=0, conversion_transport_failures=0 and
WOW_EDIT_ORIGINAL_MEMORY_MACROS failures=0 calls=16. These establish
the baseline only. The native-controls fixture exercises native service
bindings. SOL Options checks modal open, close and parent recovery.
Neither demonstrates all four control contracts or DBCS equivalence.

At admission refresh affected inputs only. Use the existing wow-controls
fixtures and normal layered delivery. Cover each actual guest interaction
above or identify it as unverified. Use the earliest modified layer
(B if Compat changes, otherwise C1 for mirror changes). Check both
profile maps, registration, ordinals, WOW frontiers, SOL Options and
the full selected Large gates. Report physical C1 file/line/byte changes,
C1 mirror points/lines, C2, guest, Compat and tests separately per round.
Pure ordered deletions should add no points. No C2 or guest edit is
planned. Apply T501 thresholds per service to net new adapter work,
not the entire family size. No product or fixture was executed for this review.

## Extended reuse review against S10

This extends A–D and supersedes the provisional retention of client
PSMTextOut only if E and F pass. At f8fcd0f95 with the S10 working
tree, [S10](t501-s10.md) t501s10p6b reported C1 270 files, 150057 lines,
4707708 bytes and 187 points / 1087 lines. The inspected C ranges still
match c4d869573 line for line. Rebase usercli.h:912–918 to 904–910.
The release WOW32.DLL SHA-256 was
fd8ffd3997856b2addfdc65a1e845ce74387fa9c6cc6f9bca1d47dd2b6902bcc.
Raw .text matched both msvc-x86-release and msvc-x86-spc386-release.
Exclude the stale spc486 ccache map. Both matching maps and their DLLs
give these direct call sites and targets using the method above.

| Caller | Site | Target | Destination |
| --- | --- | --- | --- |
| WU32DrawTextEx | 10003461 | 1005a8d0 | DrawTextExA |
| DrawTextExA | 1005a993 | 1005bda0 | DrawTextExWorker |
| WU32DrawState | 1000339e | 1005cd30 | DrawStateA |
| DrawStateA | 1005cda5 | 1005cdd0 | DrawStateW |
| wow_control_draw_state | 1005d6ff | 1005cdd0 | DrawStateW |

These are linked local implementations. Removing just one caller will
leave the other route alive. Static calls establish no runtime parity.

### Additional non-overlapping C1 ranges

All files below are in the same ntuser/client directory. Counts use
inclusive slices of splitlines(keepends=True) on working-tree bytes.

| Trial | File | Lines inclusive | Count | Bytes | What must leave |
| --- | --- | --- | ---: | ---: | --- |
| E | mngrayc.c | 15–22 | 8 | 284 | Private macros and BltColor declaration |
| E | mngrayc.c | 37–639 | 603 | 15775 | DrawStateA/W, BltColor and control wrapper |
| F | drawtext.c | 531–665 | 135 | 3874 | Last PSMTextOut implementation |
| F | drawtext.c | 1–14 | 14 | 397 | File prologue only when empty |
| F | clglobal.c | 100 | 1 | 59 | Unused hook entry after projection check |
| G1 | lboxctl3.c | 667–800 | 134 | 3284 | Selection helper and ANSI entry |
| G1 | combodir.c | 59–126 | 68 | 1804 | Combo selection entries |
| G2 | lboxctl3.c | 30–634 | 605 | 18760 | Directory population and helpers |
| G2 | combodir.c | 127–178 | 52 | 1420 | Combo directory population |

E adds 611 / 16059, F 150 / 4330, G1 202 / 5088 and G2 657 / 20180.
Increment 1620 / 45657. A–G give 3845 / 126622 C, or 3861 / 127573
with the original 16 header candidates (2.57% of S10 C1 lines).
This is conditional gross removal. Only A's 148 lines have no identified
consumer. B depends on transferring fixture contracts. C–G need proof.
Subtract retained implementation, new adapters and any relocated source
before reporting savings. Account for test changes separately. No
deletions or new native equivalence passes are claimed here.

**E.** Bind both guest DrawStateA and internal DrawStateW to USER32.
Keep src/mvdm-host/wow32/win95.c:467–539 marshaling callbacks, text,
icons and bitmaps. Check tools/build/wow32/include/control-client/precomp.h:72
for the redirect covering btnctl.c:986 and lboxctl2.c:412. Keep
mngrayc.c:1–14,23–36 for BitBltSysBmp. tools/build/wow32/units.cmake
builds the file twice and wow_button_lifetime_fixture.c:110 uses the
blit-only variant. Preserve rejection of private glyph types above
DST_BITMAP, nested callback returns, viewport restoration on exceptions,
borrowed bitmap ownership and partial GDI cleanup. Exercise disabled,
union and prefix output. See wow_control_draw_state_fixture.c:88–89,
140–148,276–322. Remove test aliasing that would compare USER32 with
itself. See [prior ownership evidence](m0-t447-s3-control-source-audit.md)
lines 8299–8304. Only if both paths work without a wrapper can Compat
wow_control_draw_state.c (88 / 3884) and include/wow_control_draw_state.h
(27 / 1134) also leave. Exclude those 115 lines from C1.

**F.** After C, D and E, confirm no calls remain at rtl/drawtext.c:1069
and mngrayc.c:388. Transfer mnemonic assertions to visible output before
dropping client/drawtext.c completely. Keep rtl/text.c PSMGetTextExtent
and rtl/drawtext.c GetPrefixCount while Button consumes prefix geometry.

**G1 then G2.** src/compat/wow_dialog_finalization_binding.c:161–196
already selects native APIs for native dialogs. Trial DlgDirSelectExA
and DlgDirSelectComboBoxExA for recovered dialogs first, then DlgDirListA
and DlgDirListComboBoxA. Preserve the task scope and reentry around the
provider at tools/build/wow32/templates/wow32-dll-entry-bridge.c:58.
Use test/integration/wow-class/wow_page_domain_fixture.c:213–230,
2379–2393. Selection of alpha returns false and alpha. with a trailing
dot, [folder] returns true and folder with a trailing backslash.
Check path buffer mutation, current directory, invalid IDs and
DDL_POSTMSGS delivery order and data lifetime. Check private accesses
at lboxctl3.c:250–262. In G retain lboxctl3.c:812–1120 (309 / 9373)
and combodir.c:28 xxxCBDir called by combo.c:876. LB_DIR and LB_ADDFILE
still matter. LB_CreateLBLine:1077–1108 uses TIF_16BIT, alternate names,
spaces, fallback and lowercasing. See queue.c:428,462. Native controls
must demonstrate the same guest-visible results before retiring this code.

### Largest ownership experiment

[Architecture rules](../../rules/ARCHITECTURE.md) lines 243–271 retain
selected original control procedures. A change of owner needs a separate
decision after proof. Start with ListBox, ComboLBox and ComboBox together.
At src/compat/wow_window_creation_binding.c:104–147 the implicit COMMDLG
route already enrolls native controls in WOW identity and task handling.
Try native ownership from creation while preserving guest subclassing,
previous-procedure A/W calls and final release. Do not create shadow
LBIV or PCBOX state. Audit wow_class_words_binding.c:185–204,251–265,
wow_edit_entry_bindings.c:288 and wow_window_words_binding.c:1098–1113,
1328 for overrides of the saved native procedure. Dispatch by actual
owner. Keep wmsglb.c:105,136, wmsgcb.c:109,123 and wcntl32.c:501–511,
684–696 for guest strings and item data.

* combo.c:724 and combodir.c:40 read LBIV. lboxrare.c:191 and
  lboxctl2.c:1406,2212–2218 read PCBOX. Moving only one breaks the pair.
  Let the native parent own its implicit children. Keep standalone WOW Edit.
* edecrare.c:502–506 directly calls ComboBoxWndProcWorker on destruction.
  Resolve that link and wow_edit_call_bindings.h:51 only after the last
  original Combo leaves. Require exactly one notification. Check the
  GetComboBoxInfo fallback in wow_edit_state_bindings.c:11–49, extent
  bindings:45, lb1.c:16–28, ntstubs.c:191 and shared finalization.
* Before removing the private fixture provider at
  test/support/wow_control_entry_fixture_provider.h:27–36, port
  wow_page_domain_fixture.c:2336–2441 to observable child identity,
  invalid state, drop state, reset and disposal. Require directory rules,
  selection, owner draw, focus, timer and reentry checks above.

The ten ListBox and ComboBox files total 11645 / 338181. Deduct A
66 / 1827 and G 859 / 25268 already counted. This leaves 10720 / 311086
additional lines/bytes under investigation. The union with A–G C is
14565 / 437708 before retaining DOS behavior, headers excluded. This
is the inspected surface, never a deletion forecast.

**Button (1992 lines).** [T447](m0-t447-s3-control-source-audit.md)
lines 7934–7950,8021–8032 recorded seven notifications instead of six
and an extra click with the native focus path despite BM_SETDONTCLICK.
This is historical evidence. Check private PBUTN access in dlgmgr2.c:587–595,
dmmnem.c:330–339 and getsetc.c:50. Do not mask the extra click by filtering
parent messages. No whole Button credit.

**Edit (14017 lines).** wmsgem.c:125,224 carries a 16-bit handle and
module. wcall32.c:49–172 supplies Local16 callbacks. Even single-line
edecrare.c:359–364,454 uses that heap. edmlrare.c:222 uses the same
handle. Copying on EM_GET/SETHANDLE creates another store. Require
identity, direct guest mutations, lock, resize and release to agree
before replacing storage. editec.c:4192–4222 (31 / 1208) is shared.
No whole Edit credit.

## USER32 ownership first, XP semantics at the boundary

The requested direction for S11 is native control ownership, including
painting, by default. Put demonstrated XP contract differences in Compat.
Do not port an XP control body there. Preserve application owner drawing
through the WOW message thunks. This is a design and isolated service
probe, not a change to the selected product procedures.

### Isolated host results

Local Windows build 26300, 64-bit Python ctypes, synchronous USER32
calls on owned hidden controls. No product, guest, installed driver,
interactive desktop input or foreground focus involved. The target
WOW32 process is x86. These results do not establish x86 WOW integration.

* Create a STATIC parent under HWND_MESSAGE. Create WS_CHILD ListBox
  (0x40), ComboBox (0x202, 0x203), using distinct child IDs. Add alpha,
  [folder] and Chinese text. Select, set item data 12345, read data and
  text, reset to zero items. All three passed. SETITEMDATA returned 1
  on the initial ListBox call. Check for the error sentinel and readback,
  not a mandatory zero. GetComboBoxInfo identified Edit and ComboLBox
  for dropdown. Dropdown-list hwndItem was the combo itself. Both lists
  were gone after parent control destruction. Do not assume a separate
  Edit child for dropdown-list.
* After reset, LB_DIR / CB_DIR with absolute specs for AGENTS.md and
  CONTRIBUTING.md returned indices 0 and 1 with original case in all
  three controls. The legal 8.3 AGENTS.md case alone proves the mismatch.
  DlgDirSelectExA returned false with "alpha." and true with folder
  followed by one backslash.
  DlgDirSelectComboBoxExA raised a ctypes access violation in this
  message-only setup. Cause unresolved. Do not infer a product fault
  or rely on that API as verified. The next probe used public selection
  and text messages instead.
* Add LBS_SORT 0x2 or CBS_SORT 0x100 to each style, also test without.
  CharLowerBuffW on README.MD then AGENTS.md before LB_ADDSTRING or
  CB_ADDSTRING produced readme.md then agents.md without sorting and
  the reverse with sorting. Six of six passed. Last insert index was
  0 for all sorted controls while count minus one was 1. Select and
  read back alpha, [folder], [-o-] and 原样Mixed via LB_GETCURSEL /
  LB_GETTEXT or CB_GETCURSEL / CB_GETLBTEXT. All six preserved those
  strings. This verifies the insertion strategy, not enumeration flags,
  short-name resolution, drive order or posted message lifetime.
* Memory DC, 180 by 160 monochrome bitmap, white fill and WM_PRINTCLIENT
  with PRF_CLIENT | PRF_ERASEBKGND, before and after setting Win16 plus
  two Chinese characters. Under HWND_MESSAGE the changed bit counts
  were 2247 ListBox, 313 push, 313 auto-radio and 313 multiline Edit.
  Single-line Edit and both outer combos returned identical pixels.
  With WS_VISIBLE children under a still hidden parent, WM_PRINT with
  children produced 2215 changed bits on both ComboLBox children.
  Under a hidden popup STATIC parent the dropdown Edit yielded 274
  changed bits via WM_PRINTCLIENT. Zero change is inconclusive. These
  observations do not certify visible rendering, keyboard or focus.

### Implementation cut for the main review

1. Move all three list/combo procedures together. In
   src/compat/wow_edit_entry_bindings.c:278–295 remove the six wrappers
   and three recovered choices. Keep class identity. The existing
   wow_class_words_binding.c:185–204,262–263 fallback already selects
   the native A/W procedures. Use the existing restore value as for
   Static in wow_standard_class_bindings.c:58–59,64. Do not leave NULL
   cleanup entries. Preserve wow_window_creation_binding.c:569 captured
   module version independent of the recovered choice. Keep enrollment
   and select native cleanup at wow_window_words_binding.c:1328.
   Native Combo owns its implicit Edit too. Remove the original
   edecrare.c:502–506 coupling when no recovered Combo remains.
2. Use one directory conversion at dispatch to the underlying native
   control for WOW directory operations only. Include direct LB_DIR,
   CB_DIR and LB_ADDFILE as well as DlgDirList-generated calls. Keep
   wudlg.c:309 onward DOS current-directory sync and flag adjustments.
   Verify native dialog APIs actually dispatch through that boundary.
   If they bypass it, route the existing dialog provider to the same
   conversion. Do not normalize general LB_ADDSTRING / CB_ADDSTRING.
   Pass through guest subclasses once. Avoid extra observable guest
   insert messages when calling the underlying native procedure.
3. Use FindFirstFileW / FindNextFileW and FindClose, XP attribute masks
   and dot exclusion (lboxctl3.c:875–958), RtlIsNameLegalDOS8Dot3
   with space check, nonempty alternate name or principal fallback,
   then CharLowerBuffW. Keep brackets and drive syntax. Let USER32 sort
   string items on addition. Insert drives at the end as in lines
   970–985. Preserve error-space and return count minus one on normal
   completion (1005–1014). For selection prefer proven native calls,
   otherwise use the public selected-index, length and text messages
   with XP tab, dot, folder and drive formatting (672–766). Avoid
   PCBOX reads. Never pass non-string item data as text.
4. Keep DDL_POSTMSGS deferred. lboxctl3.c:462–547 separates reset,
   file and directory/drive work. Observe dispatch order and retained
   specification in the existing queue. Do not enqueue a borrowed
   stack pointer. For owner-draw without HASSTRINGS, lboxctl1.c:596–604
   explicitly marks directory WM_MEASUREITEM as MIFLAG_FLAT. Verify
   conversion in the WOW callback scope and item lifetime before
   counting this route. A transient ADDSTRING buffer is insufficient.
5. Remove the ten units at tools/build/wow32/units.cmake:17–26 only
   after checking the provider, list timer, original extent, cleanup
   and fixture dependencies above. No second renderer or private
   native layout. Gross A–G plus this group is still 14565 C lines,
   not 14565 plus directory code. Deduct all adapter lines.
6. For Button, test native dialog keyboard handling together with
   native Button for a complete mnemonic gesture before implementing
   any workaround. dmmnem.c:316–351 suppresses a focus click ahead of
   a unique mnemonic click, while dlgmgr2.c:580–606 treats push and
   radio navigation differently. Compare actual notification order
   for both, duplicates, guest subclass and reentrant destruction.
   Existing wow_dialog_keyboard_binding.c owns the call scope. Do not
   invoke both keyboard managers for a consumed message.
7. For Edit, separate implicit native combo children, global dialog
   Edit, DS_LOCALEDIT and standalone creation. wuwind.c:428–436 limits
   legal handle use for global dialog controls. dlgbegin.c:818–819,
   1174–1199 still allocates shared GetEditDS storage for WOW global
   edits. Audit its remaining users and paired release before removal.
   Try global dialog Edit next. Never switch a live native Edit to a
   different storage owner on its first handle request. Local and
   standalone controls still need proof of direct Local16 mutations.

## x86 native ownership experiments and deletion decision

Reviewed at 6f1dd3d37. Local evidence under build/t501-s11-prestudy
contains user32-x86.cs and native-observations.txt. The first output
line is the source SHA-256
515FE1D4C55AB5511304D9D46E09DA1CD808CBD085F95E32C43537183007328E.
Reproduce from the repository root in PowerShell. Only run the inspected
source. It creates a hidden, test-owned dialog and children in the x86
PowerShell process. No injection of desktop input or product launches.

```powershell
$path='build/t501-s11-prestudy/user32-x86.cs'; Get-FileHash $path | Select-Object -ExpandProperty Hash; Get-Content -Raw $path | & "$env:windir\SysWOW64\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command '$ErrorActionPreference="Stop"; Add-Type -TypeDefinition ([Console]::In.ReadToEnd()); [Probe]::Run()'
```

The recorded invocation exited 0. Its pass label checks the measured
host behavior, including known differences. This is not a WOW pass.

### Native ListBox and both combo styles

In an actual hidden CreateDialogIndirectParamW dialog, all six
style/sort combinations passed the normalized-string test from the
previous section under x86 too. The fixture checks public selection,
text, item data, sorted insertion, reset, combo identity and child
destruction. It does not call DlgDirSelectComboBoxExA or validate
posted enumeration, owner draw or guest thunking. Use the selected
text conversion for both families if needed. Do not rely on that
unresolved API call. No evidence requires an XP renderer for names.

### Button

The x86 test uses a real dialog with a starting push button and two
radio buttons. It passes WM_SYSCHAR for a to IsDialogMessageW. For
the second path it models the XP decision with a known unique or
duplicate mnemonic and executes SetFocus then BM_CLICK only for a
unique mnemonic. It does not implement the XP mnemonic search.

| Case | XP click target | Native dialog clicks | Scoped conversion clicks |
| --- | ---: | ---: | ---: |
| Radio or auto-radio, unique | 1 | 2 | 1 |
| Radio or auto-radio, duplicate | 0 | 1 | 0 |

The eight pairs cover BS_NOTIFY on and off. Initial focus was verified,
target focus and the auto-radio checked state were checked. BN_SETFOCUS
preceded the clicks when requested. The target derives from
dmmnem.c:316–353 and btnctl.c:1467–1489. A direct BM_CLICK alone also
focused and clicked once in a separate hidden STATIC parent trial.
It cannot replace the duplicate gesture or preserve the pre-focus
state seen by an arbitrary guest subclass without more proof.

The negative test is important. During BN_SETFOCUS the application
requests BM_CLICK on the same target. Matching parent, child and
BN_CLICKED throughout SetFocus swallowed TWO clicks, losing the
application click. Suspending that scope during the callback preserved
one real click and dropped one extra click. This refines the earlier
rejection of blanket filtering. Use the existing XP mnemonic decision,
a stack-scoped focus conversion and the existing dispatch boundary
before guest callbacks. Only translate a synchronous focus-generated
notification. Outside that call keep raw behavior. Never consume a
second click on a timer or by count. The probe models just one callback
path. Guest subclass, prechecked, disabled, ordinary arrow navigation,
reentrant destruction and multiple dialog nesting remain acceptance
conditions. Keep normal radio navigation distinct from dlgmgr2.c:580–606.

### Edit storage decision

The x86 fixture creates ANSI and Unicode Edit controls with abc and
uses SendMessageA for EM_GETHANDLE. Both single-line cases returned
zero. Multiline returned native allocations of 32 and 64 bytes in this
run. The second byte was respectively 98 and 0. In both cases changing
the first byte to X under LocalLock made WM_GETTEXT return Xbc without
another set operation. EM_GETHANDLE returned the same handle. A new
movable LocalAlloc buffer containing Y passed to EM_SETHANDLE became
the returned handle, and the previous buffer was still allocated.
Sizes are observations, not an ABI. No foreign handle was passed.

The decisive mismatch is the memory owner. wmsgem.c:125–128 packs
the guest handle with the module and :224–225 extracts its low word.
globals.h:96–107 selects the allocator callbacks. wcall32.c:31–105
chooses host or guest based on the instance, including relocation of
mapped parameters. wcall16.c:40–89 calls back into the 16-bit heap
with a 65535-byte bound. Its WOWFASTEDIT LocalLock16 at :127 onward
reads the guest handle entry, updates the lock count and resolves the
guest address. Guest code can therefore observe the storage without
passing another control message through Compat. The guest entry at
wow16/user/wclass.asm:106–131 itself calls CALLWINDOWPROC.

An integer alias or a copy at EM_GET/SETHANDLE cannot supply shared
mutable storage. A snapshot can miss a guest write, and a host edit
can leave the existing guest handle stale. EM_SETHANDLE on every
sync is also wrong because edmlrare.c:215–253 recomputes length,
reallocates and resets editing state. The inspected public native
path supplies no guest allocator callback. This rejects that proposed
adapter, not every conceivable compatibility design. Require a single
authoritative store with live mutation, reallocation, lock count,
failure, notification and undo semantics before deleting this path.

Single-line controls need no public EM_GETHANDLE bridge in these
tests. Trial them separately with the pre-3.1 ES_READONLY conversion
at edecrare.c:341–352. Local heap pressure and allocation failure at
:359–364, word-break callbacks, DBCS, IME and guest visibility of
allocation still need checks. Removing editsl.c and edslrare.c alone
would leave references at editec.c:718,3480,3609 and edecrare.c:1261,
1315,1420,1486,1572,1575,1577. Remove only unreachable single-line
branches and verify both links. Native dialog edits without DS_LOCALEDIT
do not by themselves retire the shared multiline code.

### Non-overlapping decision ledger

| Source slice | C lines | Bytes | Disposition |
| --- | ---: | ---: | --- |
| A–G plus list/combo, each range once | 14565 | 437708 | Native-first trials with the directory boundary above |
| btnctl.c | 1992 | 55480 | Trial scoped conversion, direct native gesture rejected |
| editsl.c and edslrare.c | 3056 | 90041 | Single-line trial with shared callers removed in lockstep |
| editec.c and edecrare.c | 5969 | 190947 | Shared, including finalization. No full-file credit |
| editml.c, edmlonce.c and edmlrare.c | 4992 | 153387 | Keep until storage proof |

Total 30574 / 927563 C. The first three rows are 19613 / 583229
conditional gross lines/bytes, not an expected net saving. The last
two are 10961 / 344334, not proof that every line must remain.
Headers and Compat excluded. No deletion has passed a product gate
in this pre-study. Do not approve a 30574-line deletion on this evidence.

## Multiline Edit experiment at 6f1dd3d37

Question: can a Win16 memory adapter replace the remaining 5969 shared
and 4992 multiline C lines while USER32 owns all drawing and interaction?
The observable read path works in an isolated x86 model. A handle-only
adapter fails. No full-file deletion is established for these 10961
lines (344334 bytes). This qualifies the earlier direct-write discussion.

### Reproduction and scope

Local build/t501-s11-prestudy/edit-memory-x86.cs SHA-256
7E9ED4D432CE109E59FDBE2C13E320C1327F12016F4D0D4A4C8A12C4713AE89C.
Raw stdout including that hash is in edit-memory-observations.txt beside
the source. Run from the repository root after checking the source.

```powershell
$path='build/t501-s11-prestudy/edit-memory-x86.cs'; Get-FileHash $path | Select-Object -ExpandProperty Hash; Get-Content -Raw $path | & "$env:windir\SysWOW64\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command '$ErrorActionPreference="Stop"; Add-Type -TypeDefinition ([Console]::In.ReadToEnd()); [Probe]::Run()'
```

Exit 0, including assertions for negative cases. This exercises real
x86 USER32, a hidden dialog, CreateWindowExA and W multiline controls,
SendMessageW, synchronous WM_COMMAND callbacks, host HLOCAL replacement
and a memory DC. The CP936 byte array models guest bytes only. It does
not allocate a Local16 handle, run the WOW thunk, inject guest allocation
failures or establish actual Win16 application parity. The eight-byte
limit is a deliberate model constraint. No production files changed.

### Contract and observations

Microsoft documents [EM_GETHANDLE](https://learn.microsoft.com/en-us/windows/win32/controls/em-gethandle)
as read-only with unlock before the next message. Do not write through
its returned pointer. The earlier direct-mutation observation describes
implementation behavior, not a modern API guarantee or evidence that
all Win16 clients require that behavior. The modern contract does not
retroactively settle the Win16 compatibility requirement.
[EM_SETHANDLE](https://learn.microsoft.com/en-us/windows/win32/controls/em-sethandle)
is an explicit replacement which clears undo and modification state.

| Test | Observed x86 result | Consequence |
| --- | --- | --- |
| Read with WM_GETTEXT ten times after an edit | Selection 0..2, undo and modification bits retained, zero notifications, undo restored abc | Export a read view without resetting the control |
| Adopt a different native handle with identical aXc | Selection 0..0, undo and modified both clear, zero change notifications | Use only on explicit SET, matching edmlrare.c:215–253 and editec.c:2559–2599 |
| Change model bytes to ZXc without a control call | Native still read aXc. WM_SETTEXT synchronized but lost selection and undo | Reject silent bidirectional copying as a general solution |
| Replace b in abc with X and append ! on the first EN_CHANGE | Both controls reported ac, ac!, ac!X, each as EN_UPDATE then EN_CHANGE | Returning from the outer call is too late |
| Publish before each callback | All six views matched live text. Return-only left abc visible in all six | Publish before guest reentry, including nested calls |
| WM_SETTEXT on multiline | Changed to silent with no notifications. View still aXc until explicitly refreshed | Notification-only fails too |
| WM_CHAR and WM_CLEAR | abcD then aD, matching update/change pairs. EM_REPLACESEL with zero wParam cleared undo | Preserve the version rule in editml.c:3810–3818 |
| WM_PRINTCLIENT into 128 by 64 monochrome bitmaps | Both changed 106 bytes from empty to two lines, repeated output identical | Native drawing works in isolation, no visible parity claim |

The XP source for the two-phase replacement is editml.c:1309–1355.
It deletes, then inserts and handles failure. See the notification sites
at 1243,1283,1425,1469. A host probe verifies its own event sequence,
not equality for every guest callback. In particular the x86 test uses
modern undo behavior. For pre-4.0 callers XP also empties undo after
EM_REPLACESEL even with nonzero wParam.

### Capacity and encoding counterexamples

* With eight bytes available including NUL, both oversized explicit
  requests were rejected by the model before native dispatch. Text,
  selection and undo survived. This tests a guard, not XP error policy.
* A replace of b in abc with 12345 initially fit in eight bytes.
  Nested insertion of ! made the final ac!12345 require nine. The
  model measured this with an unconstrained array. EM_SETLIMITTEXT(7)
  produced ac!1234 instead, dropping a digit. WM_SETTEXT still accepted
  ten characters under that limit. Late publication failure exposed
  silent-more in native callbacks while the guest model still held silent.
* User limits and allocator failure differ. XP editml.c:1077–1110
  clips at the user limit. editec.c:2094–2110 requests growth including
  CCHALLOCEXTRA (32), before storing bytes. editml.c:1141–1153 reports
  EN_ERRSPACE on allocation failure and MLReplaceSel attempts undo.
  Truncation by a host character limit cannot stand in for that failure.
* A, Chinese U+4E2D, CRLF, B occupied seven CP936 bytes including NUL
  (41 D6 D0 0D 0A 42 00). The UTF-16 selection end 2 maps to byte end 3.
  The guard rejected six bytes and accepted seven. WM_SETTEXT accepted
  33000 Chinese characters, 66001 encoded bytes including NUL, exceeding
  wcall16.c:40–89. This is a host boundary probe, not a valid large
  Win16 message. Check representability and byte offsets separately.

### Disposition for the main implementation

1. Use a native Edit from creation for the first integration trial with
   ordinary dialog controls without DS_LOCALEDIT. wuwind.c:428–436
   excludes application handle use there. Keep the existing shared
   dialog segment and lifetime until dlgbegin.c:1174–1199 and
   dlgmgr.c:706–709,1469–1492 are accounted for. No lazy switch of owner.
2. Where the guest receives a handle, test a real, stable Local16 view
   in the existing task scope. Keep native storage private. Publish
   before guest callbacks and after otherwise silent mutations. Never
   hold mapped guest pointers across dispatch or allocation. Reacquire
   after relocation or reentry. Resolve guest free followed by SET,
   control destruction during a callback, explicit replacement and
   resizes with the actual heap before crediting any deletion.
3. Memory conversion alone cannot suffice. wmsgem.c:172–182 marks a
   Win16 word-break procedure. usercli.h:453–456 routes that marker to
   W32EditNextWord (wcall32.c:229–259). Do not pass a marked guest
   address to native USER32. Use the existing WOW invocation from a
   real host callback with matching text and offsets, preserve original
   procedure identity on GET and test nested edits. Also retain the
   EM_SETSEL scroll behavior at wmsgem.c:201–224.
4. Keep existing multiline ownership where guest Local16 is observable
   until allocation failure, byte limits, callback conversion and any
   required legacy direct writes are resolved. Do not add a second
   renderer, polling or a shadow undo engine. The smallest unresolved
   product test uses one real WOW dialog and one locally allocated
   multiline control with retained handle, nested edit, failed growth
   and disposal. Check the resulting guest bytes and notification
   sequence, not just final text. No new savings beyond the prior
   conditional ledger are claimed.

## Real Win16 Local16 and undo witness

**Decision.** Reject a wholesale swap to stock USER32 Edit with only
current-buffer/handle translation if preserving the observed XP behavior.
The restriction is on this replacement design. The experiment does not
establish that every line is indispensable or that a separate undo
implementation would be impossible. This supersedes the prior byte-array
model as evidence for the guest behavior only.

### Inputs and isolation

Six independent Win16 NE executions used the verified t501s10p6b
package (input WOW32.DLL SHA-256
FD8FFD3997856B2ADDFDC65A1E845CE74387FA9C6CC6F9BCA1D47DD2B6902BCC).
Each had a fresh package identity, short isolated physical stage and
private desktop through the project's runtime-package.mjs. Only stage
users were retired. No change to installed media or production code.
The NE header, calls, relocation and report idiom derive from
test/integration/observation/tabstop-guest-snapshot.asm. Each guest
calls InitTask/InitApp, creates an owner and multiline EDIT, executes
USER16 messages and KERNEL local heap operations and destroys both.
This measures the existing implementation. No replacement WOW32.DLL
has passed this test.

Local build/t501-s11-prestudy contains observe.mjs and r1 through r6.
Each run retains edit16.asm, EDIT16.EXE, inputs.json, environment.txt,
report.txt and raw EDIT16.BIN. Review with the following commands.

```powershell
python -B build/t501-s11-prestudy/check-edit16.py
$path='build/t501-s11-prestudy/compare-undo-x86.cs'; Get-FileHash $path | Select-Object -ExpandProperty Hash; Get-Content -Raw $path | & "$env:windir\SysWOW64\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -NonInteractive -Command '$ErrorActionPreference="Stop"; Add-Type -TypeDefinition ([Console]::In.ReadToEnd()); [Probe]::Run()'
```

For a fresh run assemble the selected rN/edit16.asm with NASM -f bin
to build/t501-s11-prestudy/EDIT16.EXE and copy the same source to
build/t501-s11-prestudy/edit16.asm before invoking observe.mjs with
a new r-number. Do not overwrite the archived runs. Update the runner's
package input explicitly for a later candidate. The offline checker
uses the original six runs. All six observer reports recorded normal
exit 0 and each file contained seven 80-byte checkpoints, phases 0–6,
zero guest errors, two creates and two destroys. The checker verified
those fields and guest image hashes. The ninth copied byte is the last
sampled byte of the ten-byte retained field. Do not interpret padding
or stale bytes as current text.

### Actual guest observations

* r1: EM_GETHANDLE returned a lockable Local16 allocation. A one-byte
  guest write through KERNEL LocalLock/LocalUnlock changed Alpha to
  Zlpha as observed by GetWindowText without any edit write message.
  Selection stayed 1..3 and modified stayed clear. After appending New,
  the retained handle already contained ZlphaNew before another GET.
  LocalAlloc, LocalFree of the previous buffer and EM_SETHANDLE adopted
  the guest's Hi buffer. Appending 256 Q characters grew LocalSize from
  38 to 294, retaining the handle and the expected trailing bytes.
* r2: Type X after Alpha with WM_CHAR, select 1..3, change A to Z
  through the retained handle. GetWindowText reads ZlphaX with undo
  available. EM_UNDO gives Zlpha and a second EM_UNDO gives ZlphaX.
  The byte edit survives both. The guest does not send a control write
  for that byte and never writes to a host USER32 HLOCAL.
* r3/r4: Delete the final X or Y using Backspace. The text was Alpha
  but the old sampled allocation still contained X or Y past the
  logical end. These two runs alone do not prove equal memory views.
* r5/r6: Repeat with EM_GETHANDLE after Backspace to force termination
  (editml.c:3729–3751). Source differs in the final X versus Y only.
  After the byte write the nine sampled guest bytes, displayed string,
  selection 1..3, modified=1 and can-undo=1 agree. On undo the results
  differ. A second undo restores the shorter text in both.

| Run | Initial | After Backspace | Guest byte write | Undo | Undo again |
| --- | --- | --- | --- | --- | --- |
| r5 | AlphaX | Alpha | Zlpha | ZlphaX | Zlpha |
| r6 | AlphaY | Alpha | Zlpha | ZlphaY | Zlpha |

This is consistent with kernel31/linterf.asm:814–836 resolving a guest
local handle directly, wcall16.c:127–163 resolving the same entry and
edmlrare.c:524–577 using the deleted-text undo record independently
of the current text. Once that record is lost, the specified current
observations do not identify the deleted character. This is a property
of the observed project behavior, not a claim that Microsoft's modern
API allows writing the returned buffer or that a shipping app requires it.

### Same edit sequence on native x86

compare-undo-x86.cs and compare-undo-observations.txt are beside the
runner. The host test models the guest write on a separate byte array,
then applies the listed strategy to a real ANSI or Unicode control.
All cases restore public selection and modified state. Both styles
produced the following results for the r2 sequence.

| Strategy | Synced text | First undo | Update/change notifications during sync |
| --- | --- | --- | ---: |
| No synchronization | AlphaX | Alpha | 0 |
| WM_SETTEXT | ZlphaX | Unavailable | 0 |
| EM_SETHANDLE | ZlphaX | Unavailable | 0 |
| EM_REPLACESEL without undo | ZlphaX | Unavailable | 4 |
| EM_REPLACESEL with undo | ZlphaX | AlphaX | 4 |
| Rebuild known base Zlpha then insert X | ZlphaX | Zlpha | 2 |

The last case deliberately knows the prior edit. It recovers the r2
text and undo result but requires history and creates callbacks. The
guest witness did not count parent notifications. The zero-notification
criterion in the host test is a design requirement for a silent memory
write, not a measured guest count. All first five cases fail on text
or undo alone. The public [EM_GETHANDLE contract](https://learn.microsoft.com/en-us/windows/win32/controls/em-gethandle)
disallows direct writes to the host buffer. Replaying or virtualizing
undo, or modifying unsupported native storage, is outside the requested
memory-only adapter. Do not mistake a pass on read-only snapshots for
this stronger contract.

### Updated scope

At 3782d89d2 the inspected working tree had 4218 lines in editec.c,
1738 in edecrare.c and the same 4992 multiline lines. Total 10948
lines / 343626 bytes, down 13 / 708 from the prior ledger due to
other work. These tests used the identified S10 package, not a build
of that working tree. Credit zero new deletions. Keep the observable
Local16 path while separately qualifying native controls that do not
expose this handle. A retained guest-storage path does not in itself
justify retaining every drawing helper.

## Shared EDIT review, all 72 functions

This supersedes the pending shared-body audit above. No production
source change. Anchor 3782d89d2 plus concurrent working-tree edits.
Source under src/non-mvdm/windows/core/ntuser/client, SHA-256

- E editec.c, 4218 lines / 135642 bytes, d810bde0933a2f4d62a906670044394efc1fd10fa7817f1dc6c0332336f3f1a9
- R edecrare.c, 1738 / 54597, 91353600eb0063953c4055fc9fdc79a1ab3101ac6154d351f1c7c9bb040af6f4

### Disjoint changes with object evidence

| Candidate | E net lines / bytes | R net lines / bytes | Total reduction | Decision |
|---|---:|---:|---:|---|
| Inactive LPK branches | 141 / 5430 | 8 / 284 | 149 / 5714 | Pure deletion in the audited build |
| Tab search | 42 / 719 | 0 / 0 | 42 / 719 | Optional CRT substitution, introduces mirror edits |
| Single-line branches | 55 / 1776 | 133 / 4072 | 188 / 5848 | Only with native single-line ownership |
| Combined | 238 / 7925 | 141 / 4356 | 379 / 12281 | Leaves 5577 / 177958 |

All ranges inclusive in the original files. The 188 are additional to
the 3056 in the two single-line files. Do not count any of these
branches twice or claim the 379 as implemented. The residual 5577 plus
4992 multiline lines equals 10569. This is a residual under the stated
design, not a proven lower bound.

1. **LPK.** clglobal.c L100 initializes fpLpkEditControl to NULL.
   inc/user.h L3350 declares it. R426 is its only consumer and the
   only assignment to pLpkEditCallout. No installer was found in this
   tree. Leave R426 and the field for other translation units. Retain
   non-LPK key dispatch, guest lpfnNextWord and IMM calls. Recheck
   assignments on rebase. Do not apply if a provider has been added.
   - E 630-632, 651, 695-697, 1521-1544, 1607-1610, 1789-1792,
     2124-2136, 2272-2278, 2413-2419, 2471-2475, 2480, 2926-2960,
     2964-2997.
   - R 482-484, 936-939, 941.
2. **CRT.** Drop E19-20 and E1374-1415. Replace E1069 and E1072 with
   bounded memchr and wmemchr plus pointer difference or nCount for
   no match. The length is in elements. Preserve E866 and E899 and
   the nonnegative length invariant. Embedded NUL must not stop the
   scan. No strchr. The isolated x86 test edit_common_tabs.py compiled
   the original bodies and projected call sites and checked both against
   an independent expected index. All 1179648 checks passed across
   65536 eight-element vectors, lengths 0 through 8 and both widths.
   The alphabet included NUL, tab, A and byte 0x81 or WCHAR 0x0109
   (low byte equal to tab). See edit-common-tabs.txt. Leaving both helpers in
   place avoids introducing two new mirror substitution sites.
3. **Single-line.** First guarantee native dispatch for every single-line
   entry including dialogs and combo children. Keep the common
   multiline worker and guest state. In the object trial R1404 and
   R1418 surround an empty body. On integration use a standalone
   ECDeleteText call there to preserve the side effect. Do not remove
   password handling by inference from typical styles. E3325-3335
   handles those messages in the shared dispatcher.
   - E 717-719, 1305, 1318-1320, 1348-1354, 1359, 2571-2574, 2576,
     2581-2583, 2598-2600, 3288-3294, 3464, 3473-3488, 3490,
     3608-3610, 3612.
   - R 120-163, 664-666, 1097-1106, 1114, 1251-1253, 1305-1307,
     1309, 1328-1329, 1405-1417, 1450-1454, 1456, 1475-1490,
     1493, 1547-1576.

Seven isolated x86 translation-unit checks with /Zs and seven real
object compilations with /O2 /c passed. Each of LPK, SL and combined
used both files. CRT alone used E. MSVC 14.43.34808, SDK 10.0.22621.0,
flags and includes from msvc-x86-release/wow32/build.ninja, private
temporary directory. Compiler warnings remain. No link or guest
runtime equivalence inferred. DUMPBIN /symbols shows SLDrawText,
SLEditWndProc, SLReplaceSel, SLSetCaretPosition, SLScrollText and
SLInsertText in the LPK-only pair. Neither SL-only nor combined
pair has any undefined SL entry. The latter still references
MLEditWndProc, MLBuildchLines and MLDeleteText. The CRT object
defines wmemchr and references memchr. This verifies the dependency
cut within these two objects only.

Local reproducibility under build/t501-s11-prestudy uses
edit_common_check.py, edit_common_obj.py, edit_common_ledger.py,
edit-common-check.txt, edit-common-obj.txt, common-*.symbols and
edit-common.csv. Run the three scripts from the repository root with
python -B. Recheck hashes before using absolute ranges.

### Retention boundaries

The 72 signature-through-closing-brace spans occupy 5141 lines /
162590 bytes. The other 815 / 27649 include documentation, declarations,
types and whitespace. They are not 815 lines of dead functions.
References below are source tokens after filtering comments, literals
and forward declarations, supplemented by the provider table. M, MR,
MO mean editml, edmlrare, edmlonce. S, SR mean editsl, edslrare.
B means tools/build/wow32/templates/wow32-dll-entry-bridge.c.
Existing release and SPC386 maps both lack standalone names for
ECCutText, ECFindTabA/W, ECMergeUndoInsertInfo, ECCopy,
ECFindXORblks, GetMaxOverlapChars, UserGetCharDimensionsEx,
GetNegABCwidthInfo and ECResultStrHandler. All ten have callers.
Map absence is insufficient to delete them.

| Group | Functions | Span lines | Treatment while guest storage remains exposed |
|---|---:|---:|---|
| G guest and undo | 14 | 761 | Preserve ownership, reentry and undo |
| D drawing and layout | 19 | 1538 | Keep multiline geometry coupled to hit testing |
| W window and dispatch | 11 | 1207 | Keep provider, lifecycle and active dispatcher |
| I IME | 12 | 904 | Keep composition state until native control owns edits |
| T input and text | 13 | 684 | Keep application callbacks and locale semantics |
| C CRT | 2 | 32 | Replace together with the call sites above |
| X inactive | 1 | 15 | Delete with the other LPK branches |

Groups indicate primary purpose before cuts. Do not add branch totals
to these spans. Modern GDI already supplies measurement and drawing.
Replacing E792 with TabbedTextOut alone would lose the calculation
mode, overlap-strip information and common tab positioning used by
E1293 and multiline layout. A second EDIT used only as a renderer
would also need synchronized text, selection, scroll and IME state.
A native-only migration therefore needs to pass the direct Local16
mutation plus undo test above. This finding does not preclude other
architectures. The current bridge maps IS_IME_ENABLED to a host metric
and supplies real IMM calls in tools/build/wow32/include/control-client/precomp.h
L382-417. A non-IME test desktop does not establish dead IME code.

| Span | Function | Lines | Reference sample | Group | Reason |
|---|---|---:|---|---|---|
| E52-78 | ECLock | 27 | R272, R1231 | G | Local16 lock depth and first-lock decode belong together. |
| E86-106 | ECUnlock | 21 | R274, R1238 | G | Last unlock must re-encode password text and release the guest allocation. |
| E117-228 | GetActualNegA | 112 | E1171 | D | Actual negative A overhang determines adjacent glyph redraw. |
| E242-269 | ECIsAncestorActive | 28 | E3216, E3400 | W | Ancestor activation gates focus behavior beyond the child HWND. |
| E278-400 | ECSetIMEMenu | 123 | E655 | I | Builds live IME menu from input context and layout. |
| E402-414 | ECInOutReconversionMode | 13 | R1336, R1728 | I | Reconversion transitions hide or show the focused caret once. |
| E423-557 | ECDoIMEMenuCommand | 135 | E698 | I | Executes context conversion commands against the current selection. |
| E568-703 | ECMenu | 136 | E3217 | W | Selection, undo and clipboard enablement drive the popup. Remove LPK hooks only. |
| E714-723 | ECClearText | 10 | E743, E3050 | T | Backspace dispatch must still reach MLEditWndProc. |
| E734-745 | ECCutText | 12 | E3042 | G | Cut combines successful copy and selection removal. |
| E755-769 | ECGetModKeys | 15 | M2066, M2553 | T | Physical modifier state drives both key handlers. |
| E792-1274 | ECTabTheTextOut | 483 | E1355, M50 | D | Tab origin, overlap strips, clipping and extent mode share one layout pass. |
| E1293-1372 | ECCchInWidth | 80 | M797, M828 | D | Multiline width search uses tab-aware measurements in either direction. |
| E1383-1398 | ECFindTabA | 16 | E1069 | C | Bounded byte search can use memchr, including embedded nulls. |
| E1400-1415 | ECFindTabW | 16 | E1072 | C | Bounded WCHAR search can use wmemchr with element count. |
| E1424-1446 | ECGetBrush | 23 | M3164, M4002 | D | Disabled state and control color depend on version and style. |
| E1458-1519 | NextWordCallBack | 62 | E1603, E1785 | G | Preserve the application word-break callback and index conventions. |
| E1530-1544 | NextWordLpkCallBack | 15 | E1608, E1790 | X | Both calls require an uninstalled LPK table. |
| E1564-1956 | ECWord | 393 | M1796, M2150 | T | Directional selection, DBCS and application word breaks survive LPK removal. |
| E1967-1979 | ECSaveUndo | 13 | M1126, M1148 | G | Undo ownership transfer includes optional source reset. |
| E1989-1996 | ECEmptyUndo | 8 | E2339, E2569 | G | Releases deleted text before clearing undo state. |
| E2008-2056 | ECMergeUndoInsertInfo | 49 | E2268 | G | Coalesces adjacent insertions in the same undo transaction. |
| E2071-2290 | ECInsertText | 220 | E2643, M1144 | G | Local16 allocation, length limits, conversion and undo survive LPK removal. |
| E2305-2431 | ECDeleteText | 127 | R1404, R1451 | G | Selection deletion updates offsets and saved text independently of LPK. |
| E2441-2454 | ECNotifyParent | 14 | R1409, R1416 | W | Parent notifications can re-enter the control. |
| E2464-2491 | ECSetEditClip | 28 | E2514, M1979 | D | Keep margin and wrap clipping after removing LPK expansion. |
| E2504-2524 | ECGetEditDC | 21 | R418, R518 | D | Acquires the edit DC with control-specific font and clipping. |
| E2536-2549 | ECReleaseEditDC | 14 | R420, R526 | D | Paired DC release restores drawing state. |
| E2559-2603 | ECResetTextInfo | 45 | E2658, MR252 | G | Multiline reset rebuilds line starts and preserves redraw policy. |
| E2616-2661 | ECSetText | 46 | E3161, MO99 | G | Text replacement must update guest storage and reset selection and undo. |
| E2673-2685 | ECInvalidateClient | 13 | R99, E2588 | D | Invalidation scope belongs to the active control. |
| E2697-2768 | ECCopy | 72 | E3033 | G | Preserve clipboard transfer, selection and password restrictions. |
| E2781-2800 | EditWndProcA | 20 | B51, B52 | W | ANSI provider entry used by conversion and control dispatch. |
| E2802-2822 | EditWndProcW | 21 | B51, B52 | W | Unicode provider entry also used for final cleanup. |
| E2825-2868 | EditWndProcWorker | 44 | E2799, E2821 | W | Routes ANSI and Unicode calls through the edit procedure. |
| E2898-3617 | EditWndProc | 720 | E2862 | W | Main dispatcher still owns multiline messages, focus and teardown. |
| E3636-3657 | ECFindXORblks | 22 | E3739 | D | Computes two changed selection intervals, not whole text. |
| E3676-3748 | ECCalcChangeSelection | 73 | M979, S469 | D | Handles empty and overlapping selections before incremental repaint. |
| E3760-3791 | ECGetControlBrush | 32 | E1433, E1435 | D | Parent color and fallback brush depend on task and thread. |
| E3804-3901 | ECGetDBCSVector | 98 | R798 | T | Font charset fallback determines the control-specific DBCS vector. |
| E3910-3913 | ECAnsiNext | 4 | E1706, E4121 | T | Forward byte step uses that vector rather than a fixed ACP. |
| E3922-3944 | ECAnsiPrev | 23 | E1648, M1776 | T | Reverse step must locate a character boundary from the start. |
| E3953-3976 | ECNextIch | 24 | M205, M1395 | T | Character index navigation distinguishes ANSI DBCS and wide text. |
| E3985-4026 | ECPrevIch | 42 | M163, S1377 | T | Reverse index navigation must respect guest byte boundaries. |
| E4035-4048 | ECIsDBCSLeadByte | 14 | E1003, E1658 | T | Lead-byte test uses per-control font-derived state. |
| E4061-4073 | DbcsCombine | 13 | M2685, S1421 | T | Combines queued trail bytes of WM_CHAR, not just a string conversion. |
| E4085-4105 | ECAdjustIch | 21 | E1319, E1370 | T | Snap a requested index off a DBCS trail byte. |
| E4114-4124 | ECAdjustIchNext | 11 | M4102, S1026 | T | Forward adjustment has a different boundary rule. |
| E4137-4190 | ECUpdateFormat | 54 | M3466, M3472 | D | Reading order changes can trigger rewrap, scrolling and repaint. |
| E4192-4218 | wow_original_finalize_control | 27 | B52 | W | Provider requires cleanup flag confirmation for FNID_EDIT. |
| R39-42 | GetMaxOverlapChars | 4 | R884 | D | Overlap count is used in font metric setup. |
| R49-101 | ECSetMargin | 53 | R117, R162 | D | Margin changes alter the formatting rectangle and repaint. |
| R109-167 | ECCalcMarginForDBCSFont | 59 | R964 | D | Retain multiline negative-bearing rule. Drop single-line ABC scan after migration. |
| R185-233 | UserGetCharDimensionsEx | 49 | R734 | D | Character metrics account for vertical @ fonts. |
| R247-278 | ECGetText | 32 | E3153, S2790 | G | Bounded copy reads current guest text in the control encoding. |
| R286-380 | ECNcCreate | 95 | E3389 | W | Allocates and initializes edit state including style and instance. |
| R388-430 | ECCreate | 43 | MO39, SR37 | W | Multiline create still needs initialization. Preserve null callout assignment. |
| R440-498 | ECNcDestroyHandler | 59 | E3179 | W | Releases edit and guest resources. Only LPK bitmap cleanup is unreachable. |
| R508-534 | ECSetPasswordChar | 27 | R951, E3331 | G | Shared EM_SETPASSWORDCHAR handling prevents deletion on style alone. |
| R547-577 | GetNegABCwidthInfo | 31 | R856 | D | Calculates ABC overlap limits used during painting. |
| R589-689 | ECSize | 101 | R980, M3710 | D | Multiline size changes require MLSize and caret handling. |
| R700-985 | ECSetFont | 286 | R751, E3144 | D | Font selection updates metrics, charset, wrapping and caret. |
| R997-1012 | ECIsCharNumeric | 16 | M2602, S1345 | T | Digit test uses keyboard locale and ANSI or wide GetStringType. |
| R1024-1061 | ECEnableDisableIME | 38 | R533, E3350 | I | Input context enablement follows edit mode. |
| R1072-1127 | ECImmSetCompositionWindow | 56 | R687, R1056 | I | Multiline composition uses CFS_RECT and cached screen bounds. |
| R1137-1156 | ECImmSetCompositionFont | 20 | R983, R1053 | I | Updates the IME composition font independently of text. |
| R1170-1201 | ECInitInsert | 32 | R424, R1060 | I | Keyboard layout transition sets Korean insertion and replacement flags. |
| R1212-1258 | ECSetCaretHandler | 47 | R1199, R1319 | I | Restore multiline caret after composition. |
| R1274-1322 | ECResultStrHandler | 49 | R1340 | I | Commit result through MLReplaceSel and release temporary storage. |
| R1324-1581 | ECImeComposition | 258 | E3516 | I | Composition updates, cancellation and result insertion remain live for multiline. |
| R1594-1633 | HanjaKeyHandler | 40 | M2340, S1868 | I | Hanja-key conversion is reachable from the multiline key handler. |
| R1646-1738 | EcImeRequestHandler | 93 | E3592 | I | IME requests use selection and composition offsets. |
