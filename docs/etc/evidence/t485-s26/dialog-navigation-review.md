# Files58-60: dialog navigation and mnemonic lifetime

Pinned XP SP1 objects, original byte identities and final measurements are in
[P25 receipt](p25-result.json). Files follow the frozen DIR order:
dlgmgr2.c, dlgmgrc.c, dmmnem.c. No algorithm, ABI, provider, guest or build
binding is changed in this batch.

## dlgmgr2.c

XP blob4da9947dcfba77bf869f8cde8b9c35d69b125b91. X07715-X07720 remove
six diagnostic-only markers around the original DBG, FE_SB and FE_IME
guards. The original excluded-body heights3/52/2 are maintained, with the
existing #error and otherwise blank lines. No new conditional exclusion.
613 retained nonblank original lines have their exact original logical lines.

X07721 and X07724 remain pending: WM_GETDLGCODE is a synchronous application
call. The next group item can be destroyed during it, before the caller
reads button state or sets focus. The retained WND borrow is not an intact
native control. Check FNID_STATUS_BITS, unlock that exact borrow and use the
existing processed-message return. The original keyboard lifetime fixture
links the actual dlgmgr2 object; TARGET_QUERY destroys its real hidden HWND
and marks the retained view, and verifies no focus/style/click follows. Its
graph and native message services are explicit doubles, not proof of real
handle reuse. The jump target does not introduce another return policy.

X07722-X07723 remain pending: original code holds PBUTN across DlgSetFocus
and then clears BST_DONTCLICK. Modern focus callbacks can run WM_NCDESTROY
while this outer dialog invocation is still using that allocation. The
button procedure's inner scope ends before the outer dialog clears the bit;
retaining only WND does not retain its separate BUTN allocation. In the
actual selected btnctl.c, FreeLookasideEntry is bound by control-client/
precomp.h to wow_button_free_state. That B mechanism defers physical release
to the oldest same-control scope, using C's data/release providers. The
outer scope and __finally are needed both for this held PBUTN and exception
unwind; moving a scope solely inside SetFocus ends it too early. No copied
algorithm or new lifetime state is introduced. wow_button_lifetime_fixture
tests exactly the outer-dialog/inner-destroy sequence, normal and exceptional
unwind, immediate free without a scope, and the subsequent independent call.

Nonerror10points/25lines ->4/19. Six whole verified restorations, four residual
decisions. Three original error arms retained; LF/EOF unchanged.

## dlgmgrc.c

XP blobe3d10f0f07f5533857524819aed3326c4d6e9c46. X07725-X07730 are
the six line markers around three original DBG branches. Preserve their
body heights1/1/8 and existing #error. All selected original code remains
unchanged;364 nonblank original lines have exact logical positions.
Nonerror6points/6lines ->0/0. The file is now only-error different, not
byte-identical. No residual decision and no runtime behavior change.

## dmmnem.c

XP blob96342c274a7edbce5d9c391b3c8719c61be7c3d9. X07731-X07734 are
four removable markers around original disabled-NT4 and LATER branches.
Preserve original guards and body heights15/4, with existing #error. All310
retained nonblank original lines keep their exact logical locations.

X07735-X07737 retain the same PBUTN outer-scope obligation described above,
plus the post-focus terminal check before searching/clicking the mnemonic
target. The source-linked mnemonic fixture calls xxxGotoNextMnem and
defers button free from its focus callback, verifies exactly one eventual
free with no click after destruction, checks exception cleanup with and
without destruction, then runs another call to detect a stale scope. Its
other cases preserve original return conventions for text/query/click
callbacks and ordinary successful mnemonic selection. These explicit
state doubles are not a claim that every native HWND reuse is covered.
The three residual blocks remain pending owner disposition.

Nonerror7points/22lines ->3/18. Four whole verified restorations; two original
error arms retained and LF/EOF unchanged.

## Delivery

The complete three-file batch removes16points/16lines. Final P25 cached build0, dual26 hashes,42 native control cases and real SOL
Options modal/launcher completion passed. No Full repetition. All16 whole
restorations are verified; seven residual rows remain pending owner decision.

## Raw-byte comparison

| File | Raw points/lines before | Raw points/lines after | Nonerror before/after |
| --- | --- | --- | --- |
| dlgmgr2.c |10/85|13/121|10/25 ->4/19|
| dlgmgrc.c |6/19|3/20|6/6 ->0/0|
| dmmnem.c |7/43|6/54|7/22 ->3/18|

Raw differences include the blank lines restoring original excluded-body
heights. Those increases are confined to existing error arms; the selected
mirror code loses16 marker points/lines. No new exclusion masks code. This
is not a claim that raw byte differences shrink by the same amount.