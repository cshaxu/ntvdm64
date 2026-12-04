# T490 S7 P3 cursor-neutral text transfer

## Problem and evidence

The owner reports the insertion caret disappearing after guest mouse movement
in a Windows desktop windowed DOS prompt after P1. P2 removed the optimization;
the owner explicitly rejected rollback as the completed repair. S7 is reopened.

Source evidence: old command_screen and command_screen_apply used INT10/AH02
for every cell, then AH08/AH09. The BIOS implementation in video.c updates both
VID_CURPOS and hardware cursor position. P1 added AH01/CX2000; video.c and
 ega_vide.c show this changes BIOS VID_CURMOD as well as hardware shape. Restoring
on normal return does not make the intervening state invisible to a windowed
VM display consumer. The original jumping-caret observation remains valid.
Do not claim a proved specific guest mouse hook, race or persistent-hidden
state: current finite samples do not stably reproduce the reported persistent
loss. The old candidate still displays the caret in some movement samples.

## Repair

Replace both per-cell BIOS cursor loops with one command_text_cells transfer.
Its small V86 helper reads the target VM's BDA mode, active page and page offset,
then copies text words through that VM's B000/B800 mapping. VMM/VDD remains the
memory and display owner. This is not a host global B800 pointer and does not
modify original guest binaries. It reuses the existing instanced scratch area
also used by font transfer; each caller installs its own helper before use.

Validate mode/page, full-screen aperture bound and chunk size before the copy;
move at most8192 bytes per invocation. Compile-time size check keeps the helper
within the existing allocation. Failed capture frees its already-owned heap.
The transfer never changes cursor coordinates or shape. Capture retains the
original BIOS cursor header. Apply sets the requested final position and shape
using the existing BIOS calls, preserving intentional hidden state. No forced
visibility, new cursor cache, timer, queue or additional state machine.

Only addon ntvdm64.asm and its README change; mirrors, host components and
original guest remain unchanged. Mirror delta0. This removes the original
cursor-traversal mechanism rather than merely abandoning its flicker fix.

## Focused investigation

build/t490-s7/cursor-investigation contains owned scripts and logs. Reuse the
existing Win31 two-editor runner with fresh install copies and independent
runtime identities. A build-owned controller adds ordinary guest USER
button-free mouse movement and observation pauses; no product hook is added.
All source installation hashes are checked unchanged by the runner.

- bad: saved P1 binary; standard menu/read/write/save/close passed. This did
  not assert caret visibility and was not accepted as reproduction success.
- movement-bad: same binary with movement pauses;121+ finite screenshots.
  Both visible and invisible caret samples occur; no persistent-loss claim.
- movement-transfer: initial transfer implementation passed read/write/save/
  editor close, with visible insertion-caret samples after mouse movement.
- movement-final: final source also includes rejected-capture heap cleanup;
  its actual result and publication identities are recorded in cursor-result.json.

These are focused diagnosis/repair checks, not Full or physical Raw Input /
normal Windows shutdown acceptance. P1's owner no-test delivery was historical;
the subsequent correctness investigation does not retroactively change it.
Final manual verification of the owner's exact interaction passed on 2026-12-04; see closure below.

## Published-binary frontend-input follow-up

No source or binary changed. The same final driver additionally passed the
existing editor flow with the private frontend input sink, instead of guest
USER.mouse_event. First movement receipt: sink-accepted=1 dx=16 dy=0 buttons=0.
Timestamp-aligned frames66,68,69 show the insertion caret at0.33,1.26,1.73seconds
AFTER that input. Intervening off samples are retained, not discarded; the
sequence is consistent with blinking rather than persistent disappearance.
Both editors read/write/save/close passed; original installation unchanged.
Logs and all samples: build/t490-s7/cursor-investigation/movement-frontend,
frontend-after-movement.json and frontend.stdout. No Full rerun. This proves
the production frontend sink path for this movement; physical Raw Input and
all possible owner interactions are not claimed. Manual acceptance subsequently passed; see closure below.

## Owner acceptance and S7 closure — 2026-12-04

Owner confirms: 手测修复了，请你收口本S。 The reported original interaction
is manually accepted. S7 closes on product44aac9c33 and evidence a4bd2b203,
with the unchanged published driver identity recorded in cursor-result.json.
No new source, build, publication or test run is required for this documentation-only
closure. T490 remains open; the independent S5 is not included. Historical
limits of the automated diagnosis remain accurate; manual acceptance is separate evidence.
