# T501 S12 WOW clipboard descriptor pre-study

Side study for the [native services proposal](../../history/m0-t501-proposal-mvdm-native-host-services-001.md).
S11 remains active. No product changes, delivery, RPC endpoint use, clipboard
writes or guest launches. Anchor 8738981f5 with concurrent S11 work.
Recheck current inputs before taking the change.

## Decision

Remove the entire C1 com subtree **after guest qualification**. It contains
just the two files below. Use the installed SDK for OBJECTDESCRIPTOR,
LDT_ENTRY and WowNT32 declarations. Keep the single private
wow_ole_convert_descriptor entry with its current calling convention.
The actual Win16 heap service still belongs to the project's WOW32.
Windows supplies the host heap and code-page conversion. Do not revive
the system OLETHK32 call which failed at the first guest lock in the
[earlier investigation](m0-t478-s38-clipboard-caret-investigation.md).
The XP method for scanning DBCS text needs an explicit decision below.

| Location | Lines | Bytes | Proposed action |
|---|---:|---:|---|
| src/non-mvdm/com/ole32/olethunk/olethk32/thoputil.cxx | 716 | 17921 | Delete entire file |
| src/non-mvdm/com/ole32/olethunk/h/wow32fn.h | 77 | 1690 | Delete sole-consumer macros with it |
| src/compat/include/wow_ole_descriptor_private.h | 76 | 2671 | Delete private THUNKINFO and duplicate declarations |
| New standalone Compat translation unit | 120 | 4558 | Isolated candidate descriptor.c |
| Net reduction across these production files | 749 | 17724 | Excludes build scripts, test and documentation |

C1 reduction 2 files, 793 lines, 19611 bytes. C1 XP difference reduction
7 points / 20 lines from thoputil, zero from wow32fn. Both source hashes
match build/t501s10p11final/files.json and build/t501s11p2audit/files.json.
On S10 alone this projects 247 to 245 files, 128943 to 128150 lines,
4087665 to 4068054 bytes, 170/989 to 163/969. Rebase the delta, do not
apply these totals to a moving S11. Compat net +44 lines / +1887 bytes.
C2 zero. Candidate 120/438 or 27.4% of the substantive denominator
recorded in [S5](t501-s5.md), even counting new comments and blank lines.
Keeping the old scanner instead adds three lines to this estimate.

## Exact dependency cut

- src/mvdm-host/wow32/wuclip.c L18-25 already initializes the private
  entry. L1240-1241 registers Object Descriptor and Link Source Descriptor.
  L1261 calls the provider. No new exports or C2 source edits.
- Get L256-261 borrows the host HGLOBAL, converts direction 0 to a guest
  handle and calls WU32ICBStoreHandle. Set L846-854 borrows guest memory,
  converts direction 1 and submits the host copy. On rejection L947-952
  releases the host copy. Preserve delayed rendering for null input and
  never submit a failed non-null conversion as delayed rendering.
- Replace thoputil L14-221 and L241-260 using the existing wcall16.c
  L310-329 lock with size and the returned length at L894-900. L275-293,
  L333-354 allocate, unlock and release guest output. WOWGetVDMPointer
  at wow32.c L1929 and wow32.h L582 does not enforce Count. Keep a bound
  on the actual LDT segment as well as the allocation. ExpLdt is already
  imported by WOW32. No raw host selector lookup can replace this table.
- Replace L281-347 and L704-716 with a bounded two-field scan. Replace
  L368-501, L521-637 and L661-700 with one directional conversion using
  GlobalSize, GlobalLock, GlobalAlloc, MultiByteToWideChar and
  WideCharToMultiByte. Preserve AreFileApisANSI selection, both optional
  fields, header bytes 4-43, direction values and 4096-unit limit.
  Source offsets may be reversed. Always emit name then source. Reserve
  twice each input count including NUL, not the converted character count.
- Replace tools/build/wow32/units.cmake L2 and link-order.cmake L2 with
  one SDK-only C object, without the private olethunk include path or
  legacy C++ flags. Keep src/non-mvdm/public/sdk/inc/wownt32.h for now.
  src/mvdm-host/inc/wow.h L27 still includes it. Remove only the retired
  declaration sample at test/support/xp-declaration-lines.test.mjs L9-10.
  Update the two related notices in src/non-mvdm/README.md near L57 and
  L2656. Do not edit historical evidence.

## Isolated experiments

Local artifacts under build/t501-s12-prestudy. Run python -B on check.py
and scan.py from repository root. check.txt records hashes, compiler and
link results. probe.c uses real host memory and conversion APIs with
instrumented Win16 heap and selector fixtures. No real guest or system
clipboard was exercised.

- SDK 10.0.22621.0 and MSVC x86 14.43.34808 /O2 /MT /W4 /WX /Gz.
  Private link of the msvc-x86-release graph replaced exactly one of
  217 inputs. All 32 public names and ordinals matched. Map shows
  _wow_ole_convert_descriptor@8 from descriptor.obj and no thoputil.
  DLL sizes 890368 and 889856 bytes. This is a link check, not a
  release-size claim. The current working cache hash differs from
  assets/release/WOW32.DLL. The latter matches the S10 P11c package
  (966c31944a3524f44fa104aefb3e3ad815d1127a819f57780e3f602aaf73ee24).
- The separate msvc-x86-spc386-release cache did not link. Its old
  editec/edecrare and dialog objects still requested wow_button_invoke,
  ComboBoxWndProcWorker and wow_button_scope_enter/leave. No mixing of
  caches. Rerun via normal layered delivery with coherent inputs.
- ACP 1252 / OEM 437. Both candidate and existing thoputil object passed
  24 round trips (each file API mode, each optional-field combination,
  normal/reversed input placement or empty name) plus three invalid
  input/direction cases. ASCII T478/source becomes offsets 52/62,
  size 76 in both directions. Candidate passed 11 further negatives
  for guest allocation/selector bounds, segment type, offsets, missing
  terminator, length cap, output allocation, output limit/write access
  and host offset. Two failed output mappings each freed exactly once.
- Forced CP936 and UTF-8 via test-only cp-test.h with real Windows
  conversion APIs, not a system locale change. 26 valid / 15 negative
  per check.txt. The UTF-8 output that exceeds XP's reserved slot
  fails and frees guest output once. Do not enlarge the slot silently.

## DBCS decision before adoption

scan.py compiles the exact L318-333 loop from thoputil with a CP936
lead-byte table. scan.txt shows both D6 and D0 classify as possible
lead bytes. With D6 D0 00 00 (Chinese U+4E2D, terminator and padding)
the old scan reports 4 bytes instead of 3. It treats the trail as a
fresh lead and skips the first NUL. With the seven-byte source field
the former reservation yields offset 60 and size 74 by arithmetic.
The candidate uses bounded memchr, giving measured offset 58 and size
72 on the host, then offset 56 and size 70 in the guest. Both input
orders passed. These layouts preserve XP's reservation formula but
change the observable result of the old scan. Recommend accepting this
narrow correction explicitly. If exact parity is mandatory, keep the
old single-byte lead-state loop in field_count instead. Do not ship
both choices. The candidate also rejects non-data/expand-down selectors
and crossing a 64 KiB offset boundary. The original general-purpose
reader allowed more selector types. Verify actual global blocks and
document this input restriction before approval.

## Admission and exit checks still needed

1. Rebuild the actual WOW32 graph with the single candidate and refresh
   matching map and fixture RVA. Recheck the XP census and the other
   CPU profile through the official entry. Do not rely on cached DLLs.
2. Run test/integration/verify-win16-shell-hook-probe.mjs clipreject
   with each format selector 49153 and 49154, with and without
   OleRoundtrip. The ASM registers the real names. The test peer calls
   the map-bound provider with real guest memory, checks both directions
   and expects flags 15, original block intact and caller cleanup.
   The direct provider probe does not prove clipboard publication.
   Confirm registration in Large. tools/build/fixtures/win16-shell.cmake
   builds fixtures but is not evidence that the gate actually runs them.
3. Retain test/mvdm-host/wow32/wow_clipboard_format_fixture.c strict
   ownership cases. It substitutes conversion and cannot qualify the
   new implementation alone. Add the CP936 and selector/failure cases
   to the normal test inventory. Require checked actual guest
   GlobalLockSize16 lengths, balanced locks and a genuine two-way
   clipboard transfer in an isolated desktop if claiming end-to-end
   clipboard operation. Do not write to the user's clipboard.
