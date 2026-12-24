# Shared Lib/KVM migration, new NTCON and one text publication path

Owner-directed T514 scope. [Current](../states/CURRENT.md) owns admission.
Import the four complete trees from SoftPC f83883e2175f86ff88cc3d6e4823af28884cab33 (S8 P26)
as layer A, preserving content, tests, licenses, manifests and LF. KVM depends
only on Lib and platform services. Never build or test against a sibling
checkout. No local patches in the imported trees. Report upstream defects
with a witness. Keep C1/C2 unchanged and product frontend policy outside
compat and non-mvdm. Preserve session, logon and instance isolation.

## S1 baseline

NTVDM64 cd23ef60a8 on main, one worktree. Unrelated planning files
remain outside this task. Reuse [S40](../etc/evidence/t513-s40.md),
[S41](../etc/evidence/t513-s41.md), [S42](../etc/evidence/t513-host-closures.md)
and [T512 timing definitions](../etc/evidence/t512-s4.md). Historical
performance samples are not current-package measurements.

Initial S1 pin b6a183ee6ac81c4e2ae9edccdc48310f3fe7d29a

| Tree | Object | Files | SHA256 entries | C/H/INC lines |
| --- | --- | ---: | ---: | ---: |
| src/lib | 971d36e2c88d610b3d3b6e5aa8dfa3259fb0d0b0 | 99 | 98 | 6248 |
| src/kvm | 984c2b00e217cb3912a25a0e74e41759ecab9330 | 65 | 64 | 5117 |
| test/lib | ab8943da202ded0af53fbb62d44342ef0ee11401 | 66 | 65 | 6170 |
| test/kvm | ff822eddcb8b7d3c9cda0c6e2756da212da0b72d | 45 | 44 | 7051 |

Parallel preflight confirmed the pin, tracking reference, four clean trees,
LF and 271 manifest entries. Public imports change 6292 to 11365 production
lines and 5968 to 13221 test lines. Record actual local deltas separately.
NTCON starts at 2557 including 793 Window lines. The challenge is 1000
lines, projected 1000–1400. Local production must shrink without displaced
complexity, loss of coverage, macro packing or performance regressions.

## S1 input blocker

Historical source proof at b6a183ee, no runtime or performance claim. Today
NTCON frontend_session.c:95–118 reads native records and window_keyboard.c:19–50
forwards the current or saved record when the chord is not consumed.
Consider two alternative KEY_EVENT inputs injected by WriteConsoleInputW.
Both are key-down VK_SPACE, scan 0x39, repeat 1, control state 0. One
contains U+0020 and the other U+3000. The target can distinguish them.

* src/lib/console-broker/win32/reader.c:13–38 forwards a combined key,
  merging left/right Ctrl and Alt and omitting lock flags.
* src/lib/base/input.c:38–60 zeroes the result. The platform mapping
  in src/lib/base/win32/input.c recognizes Space. This branch returns
  the physical transition without copying the UTF-16 unit.
* src/kvm/console/worker.c forwards it to kvm_keyboard_submit_input in
  src/kvm/base/input.c. Both inputs produce the same physical event.
  Layout translation cannot recover which character was supplied.

Feedback sent to SoftPC. Preserve original character, sided modifiers,
locks, repeats and release boundaries without generating duplicate text.
Require distinct records through Broker and KVM, unconsumed chord replay,
peek/prepend ordering and exactly-once delivery across a worker handoff.
Exercise dead keys, IME and surrogate pairs. The existing prepend test
alone cannot witness loss in the reader. No second reader or local fork.
Recheck the accepted replacement pin and all four trees before S2.

Separately, src/lib/console-broker/win32/console.c:80–180 changes buffers
and flushes input on activation and deactivation. Keep the lease across
worker changes. Test pending records on actual frontend transitions and
root restore before concluding that the flush is safe.

### Resolution and S2 import

SoftPC feb62a2c and b1e72c7b carry original control state, UTF-16 unit,
scan, virtual key, repeat and direction alongside the physical projection.
console_keyboard_lifetime_smoke.c verifies both Space records, sided
modifiers, locks, surrogate pairs and releases. The owner accepted input
isolation on real cooked/raw ownership changes. Preserve pending records
on worker changes within one Raw Console. This supersedes the original
blocker. Product integration remains a separate gate.

| Tree | Imported Git tree | Files | Verified hashes | C/H/INC lines |
| --- | --- | ---: | ---: | ---: |
| src/lib | 7ee08ac2e138f8a47d41aa3862127c085e190ba3 | 100 | 99 | 6284 |
| src/kvm | a0ce8b94ee972148d95fc514ab61b88f4887bd05 | 65 | 64 | 5025 |
| test/lib | d5b4013883865b9e7ffb71df26bc49338de93533 | 66 | 65 | 6227 |
| test/kvm | 334e8309707b0a5cae6b50de54b838001f481d4e | 44 | 43 | 7168 |

The four destination index trees match upstream. Imported production
is 11309 lines (+5017 vs legacy), tests 13395 (+7427).

## S1 downstream contracts

* The v33 console_io.h input record is 16 bytes. Keep worker batch and
  keyboard read ownership separate from mouse delivery. Preserve DOS
  two-button and native five-button/wheel semantics. Never transmit KVM
  process pointers. Verify console_channel_lifetime_test.c,
  console_channel_observed.c and native_input_geometry_test.c.
* Session selection in src/kvm/session/session.c does not perform the
  product lease change. Where acknowledgements identify only source and
  status, allow one outstanding presentation per source and drain or
  cancel it before replacement. Reject stale results on retirement.
  Cover rejected Console requests and Window acceptance separately in
  console_frontend_test.c.
* Keep native wide deltas until the commit boundary in
  src/ntvwm-exe/presentation.c:276 can bind PRESENT_BARRIER to the same
  completed revision. Exercise ntvwm_presentation_test.c. Preserve
  embedded VM OEM tiles, font and final snapshot in vm_text_test.c.
  This path and NTVDM VGA register changes have independent consumers.

## Sequence and acceptance

1. Freeze actual producers, consumers, input ordering, terminal ownership,
   negative results and benchmark scope. Separate historical defects from
   new regressions. Resolve upstream contract gaps before retiring a path.
2. Verify all trees and manifests in the destination. Replace lib-nxvm,
   old provenance, CMake lists and test ownership together. Keep unique
   right Ctrl, x86 synchronization, console, window, source retirement
   and ownership assertions outside public trees. Use upstream CMake
   targets once per architecture. Full test graphs need storage/audio and
   manifest checks, so avoid LIB_CONSOLE_ONLY in a shared test graph.
   Exclude unused targets from production. Resolve custom family_image
   and worker_link prerequisites and MSVC runtime flags. Exercise the
   GNU-only standalone frontend equivalent on MSVC with assertions,
   isolated desktop and real link ownership checks.
3. Start NTCON in an empty directory. Keep service control, root console
   lease, worker channel and product transactions. KVM owns all physical
   presentation, cursor, capture, hotkeys, rendering, source and thread
   lifetimes. CAI selects the frontend, CAF toggles fullscreen and CAM
   releases capture. Session hotkey selection still needs a product
   transition and failure recovery. No legacy fallback frontend.
4. Broker is the sole native reader. Preserve cell coordinates, viewport
   offsets, relative movement, button edges including extra buttons,
   double clicks and both wheels. Test synthetic releases, input reset,
   modifiers, locks, repeat, dead keys, layout changes, IME, VK_PACKET,
   Unicode and missed hotkeys. Preserve Peek, Prepend, typeahead, receipt
   identity and balanced releases across ownership changes. Prove that
   mapped physical keys do not discard authoritative character input.
5. Maintain one logical screen for Win32 reads, writes, fills, scroll,
   viewport, resize, snapshots, attributes, palette and cursor. Commit
   or abort atomically. Publish immutable four-byte Unicode or VGA cells
   to independent consumers. Preserve 256/512 custom glyphs, split and
   register-only cursors, graphic transitions, fonts, software mouse and
   palette. Test OEM, Chinese, Japanese, >512 characters, surrogate pairs,
   width, clipping and font fallback on both native frontends.
6. Remove redundant NTVWM CP437/VIDEO and W tile publication. A completed
   native transaction needs a specific committed revision for final
   presentation. Keep pointer overlays separate from CHAR_INFO. Do not
   collapse the embedded VM snapshot mode into the outer native path.
   Preserve OEM A tiles, font handoff, nested native execution, rollback
   and real final frame confirmation. Version changed internal contracts.
7. One session and publisher survive worker changes. Bind the broker to
   host ownership only. Activation and release can flush native input.
   Verify last screen and input on return to CMD. NTSRV alone governs
   bindings, detachment and retirement. At most one active worker I/O
   pipe. Scope ACK to source and outstanding publication, reject stale
   results and release waits on failure, cancellation and retirement.
   Consumer acknowledgement does not prove physical painting.
8. Audit for duplicate pipelines, readers, states and test-only product
   seams. Update design, rules, provenance, builds and tests. Report
   local, imported, total, worker and test sizes, tree identities,
   C1/C2 deltas, build times and runtime effects. Deliver using
   tools/build.cmd, tools/test.cmd and tools/delivery.cmd, full gates,
   independent atomic release destinations, reviewed commit, push and
   remote verification.

## Runtime gates

Cover COMMAND, EDIT.COM, CMD, both nested directions and Win32 EDIT.EXE.
Exercise ConHost and Windows Terminal, controls, close and restore,
title, cursor blink while moving, resize of a static frame, 80x25,
80x50, wide text, viewport offsets, uncovered cells and console loss.
Keep DOS, WOW, native CUI/GUI and installed Windows 1.x through Me
coverage, excluding Me on SPC386. No new scrollback guarantee.
Compare matched startup, exit, switching, keyboard, mouse, first window,
idle CPU, high-frequency updates, copies, IPC, threads, handles, memory
and handoff. Investigate confirmed regressions. Retain timeouts and all
assertions. Use owned short paths and isolated desktops, no subst or
default-instance interference. Maintain 275 GiB free on O and reclaim
only task-owned outputs.
