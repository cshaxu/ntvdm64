# T490 S7 P1 NTVDM64 cursor traversal delivery

Owner explicitly requests source audit, build, publication, commit and push,
and no tests. This overrides targeted/Full testing for this addon-only batch.
Baseline: 7fe229cf9. No original guest, mirror or thirteen-host-component change.

## Source audit

The existing pending change adds 13 ASM lines in command_screen and
command_screen_apply. BIOS AH01/CX2000 hides the insertion cursor before
per-cell BIOS cursor movement. Capture restores the saved page/position first,
then the saved shape. Apply already restores the requested position and shape.
Validation, allocation and optional video-apply failure exits precede hiding;
the traversal has no ordinary failure branch bypassing restoration. Existing
nested-V86/client-state save/restore and output format remain unchanged.
No protocol, queue, state machine or per-cell algorithm is added. This does
not reduce the number of per-cell BIOS operations and is not evidence of an
overall performance improvement. Runtime behavior is not newly verified.

## Delivery

Canonical cached `tools/build-addon.cmd ntvdm64` and `tools/publish-addons.cmd`
returned zero. The matching cached input receipt includes the current ASM
hash and NASM/Watcom hashes. Output is published in assets/release/ntvdm64.386;
only this addon manifest entry and binary changed among 20 addon images.
No SYSTEM32 copy was installed: this guest VxD's existing distribution is the
addon release, not a host runtime DLL. Guest installation/configuration stays
unchanged. No tests were run, as expressly requested by the owner.

Build/publication logs: build/t490-s7/build.log and publish.log; delivery.exit=0.
Source and binary identities are in result.json. Mirror delta: 0 files,
0 non-error points, 0 lines. Unrelated Win31 performance plans remain untouched.
The containing commit records delivery; origin status is checked after push.
