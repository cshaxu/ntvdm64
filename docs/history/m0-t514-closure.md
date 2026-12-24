# M0 T514 closure

Owner authorized S8 P76 through P78 and T514 closure at 1d6c7b30c8.
See the [delivery evidence](../etc/evidence/t514-s1.md#s8-p69-p75-shared-services-and-binding-ownership).
The earlier records below describe intermediate designs. P75 is the final package.

## P76 ownership

KVM Session owns physical surface selection, freeze and delivery.
NTCON registers product hotkeys, bridges the single worker lease and
preserves the caller's cooked root. Switching interfaces can drop input.
Worker handoff alone keeps the reader. DOS uses BIOS character output
and VGA without a hidden Console. Native release transfers the full buffer.
The committed page and pending rows provide handoff and failure rollback.
They cannot be replaced by just a visible texture. No second physical
renderer or private NTCON Console is needed. See [contracts](../../src/ntcon-exe/README.md).

| NTCON files grouped by responsibility | Physical lines |
| --- | ---: |
| frontend_session, session_service, session_arguments and main | 552 |
| grid and page, including handoff geometry and decoding | 324 |
| input and its header, including raw records and releases | 315 |
| channel and console_channel header | 130 |
| Total | 1321 |

The 1000-line challenge was missed by 321. Keep the separation between
delivery acknowledgement and physical paint. Do not infer exhaustive
interactive Windows Terminal, layout or performance parity from Large.

## P77 census

Physical C/H/INC lines, including blank lines and comments, from cd23ef60a8
through 1d6c7b30c8. Compare legacy lib-nxvm with Lib plus KVM in each root.
No build scripts, documentation, ASM or generated binaries in this census.

| Area | Before | After | Change |
| --- | ---: | ---: | ---: |
| NTCON | 2557 | 1321 | -1236 |
| frontend-base | 188 | 191 | +3 |
| worker-base | 159 | 159 | 0 |
| NTVDM | 1693 | 1689 | -4 |
| NTVWM | 1560 | 1574 | +14 |
| NTSRV | 4011 | 3988 | -23 |
| common | 1862 | 1864 | +2 |
| compat | 11426 | 11381 | -45 |
| lib-win32 | 3277 | 3311 | +34 |
| addon | 9498 | 9345 | -153 |
| Local production including unchanged areas | 686782 | 685374 | -1408 |
| Shared production | 6292 | 11608 | +5316 |
| Production total | 693074 | 696982 | +3908 |
| Local tests | 108089 | 106844 | -1245 |
| Shared tests | 5968 | 14405 | +8437 |
| Test total | 114057 | 121249 | +7192 |

C1 and C2 trees unchanged, both delta 0 sites and 0 lines. SoftPC
2aba1cd4cf815701db61c9da64a62774350c25e5 matched origin HEAD at review.
All four Git trees, filesystem SHA256 comparisons and frozen manifests passed.

| Tree | Files | Git object |
| --- | ---: | --- |
| src/lib | 118 | 17da2d4e5f7f1e13f5fed05d6379c6d45128bc02 |
| src/kvm | 55 | cf91c363a4887a3e1fbf709e71563eb1b8cbfe59 |
| test/lib | 91 | 43a4510c1097241424bc734c14179757f476d84b |
| test/kvm | 43 | 66e19a90541b857ede825c15789d862a35c28078 |

[P58 to P65](../etc/evidence/t514-s1.md#s8-p59-p65-input-and-native-handoff)
paired EDIT and MEM medians moved from 1860 to 1734 ms in Console
and from 1906 to 1907 ms in Window. Interface switching stayed at
63/16 ms and the 17-cycle witness stayed at 111 handles. These are
intermediate paired cases. Final gate durations do not establish speedup.

## P78 acceptance

No production, build, release or test delta after t514p75a. Reuse its
from-A Large 47/47, both verified host destinations and addon publication.
Version 0.0.489, protocol 83, I/O v41. Build, addons, stage, publish
and test took 75, 10, 4, 5 and 471 seconds. No runtime changes at closure.
Cleanup removed 380 reviewed task outputs. Global --check-residual still
reports unrelated current and historical task outputs. Retain the following
T514 items pending provenance or backup disposition, outside all build inputs.
Do not clear unrelated sessions to force a clean residual report.

- build/t514-index.patch, t514p40vt, t514p55baseline, t514p58baseline
- build/t514s2-import.tar, t514s8p11-original, t514s8p19 and t514s8p19.tar
- build/current/t514draft, t514host1, t514unit1, t514vt3 and t514vt6

## S8 Delivery Record

[P69–P75](../etc/evidence/t514-s1.md#s8-p69-p75-shared-services-and-binding-ownership)
Large t514p75a passed 47/47. Both destinations verified. Production -7,
integration -49 and build +17. No mirror or frozen import change.

[P66–P68](../etc/evidence/t514-s1.md#s8-p66-p68-shared-lib-adoption)
Large t514p68a passed 47/47 after scoped retry. Both destinations verified.
Local production -69, frozen Lib +131, combined production +62.

[P59–P65](../etc/evidence/t514-s1.md#s8-p59-p65-input-and-native-handoff) passed Large t514p65d, 47/47, with both destinations verified.
Protocol 83 and I/O v41. Against P58, production shrank by 56 lines,
including NTCON 1368 to 1325. The 1000-line target remains unmet.
No C1/C2 changes.

[P56](../etc/evidence/t514-s1.md#s8-p56-ntcon-and-kvm-overlap) informs
[P57](../etc/evidence/t514-s1.md#s8-p57-shared-refresh). The O volume recovered above
275 GiB. [P58](../etc/evidence/t514-s1.md#s8-p58-interface-cutover) follows
Session surface ownership under the approved interface input semantics.

[P50-P55](../etc/evidence/t514-s1.md#s8-p50-p55-kvm-authority-and-handoff)
delivered protocol 82 and v40. KVM owns leaf delivery and freeze state.
DOS acquires one page per handoff. t514p55b from-B Large passed 47/47
and 707 selected unit runs. Both sites verified. NTCON 1369, production
-61, tests +18. The 1000-line challenge remains open.

[P46-P49](../etc/evidence/t514-s1.md#s8-p46-p49-input-ownership) delivered
protocol 81 and v39 with consuming reads and ordered key returns. t514p49c
from-B Large passed 47/47 and 707 selected unit runs. Both sites verified.
NTCON 1412 lines, production -143, tests -201. S8 remains open.

[P37–P45](../etc/evidence/t514-s1.md#s8-p37-p45-frame-and-snapshot-split) delivered protocol 80 and v38 without NTCON private Console buffers. t514p45a from-B Large passed 47/47 with both sites verified. NTCON measures 1522 lines, above the 1000-line challenge.

[P32–P36](../etc/evidence/t514-s1.md#s8-p36-delivery) unified KVM frame ownership and Console handoff. t514p36a from-B Large passed 47/47. Both sites verified. NTCON remains above the 1000-line target.

[P28–P31](../etc/evidence/t514-s1.md#s8-p31-delivery) delivered v37 and RPC 79. t514p31f from-B Large passed 47/47 plus eight frontend cases. Both sites verified.

[P27](../etc/evidence/t514-s1.md#s8-p27-kvm-reuse-audit) audited route selection, lease lifetime, delivery and screen ownership against P26. P27 retained t514p26a.

[P26](../etc/evidence/t514-s1.md#s8-p26-frozen-refresh) imported SoftPC f83883e2 unchanged. t514p26a from-A Large passed 47/47 with both sites verified.

[P20–P25](../etc/evidence/t514-s1.md#s8-p20p25-vga-output-and-console-handoff)
selected BIOS text at startup and deferred VGA copies. t514p25b Large
passed 47/47 at both destinations. NTCON retains private pages for XP
Console access and native transactions. No hidden DOS Console.

[P19](../etc/evidence/t514-s1.md#s8-p19-shared-component-refresh-and-frame-only-audit) imported SoftPC 347f13be unchanged. t514s8p19c from-A Large passed 47/47, both sites verified.

[P11–P18 reconstruction](../etc/evidence/t514-s1.md#s8-p11p18-ntcon-reconstruction) reached 1550 NTCON lines, production -136. Supplementary checks rejected t514s8p18a before commit. After verified rollback and correction, all eight selected transport cases passed and t514s8p18b passed 47/47 from-B Large with both destinations verified.

Owner approved an empty-directory NTCON reconstruction at bf291f3bda.
P11–P12 freeze v35 behavior and the 1684-line baseline. P13–P16 rebuild
the entry, KVM owner, input, grid and pipe transactions and examine
handoff costs. P17 reconciles size, performance and eight quality checks.
P18 verifies the final layered Large package and publishes both targets.
Keep source trees frozen, preserve C1/C2 and count all affected components.

P3 refreshed all four trees at SoftPC f24801f84d6bd267dc2217c992a90682b9de4a90. [Import evidence](../etc/evidence/t514-s1.md#s8-p3-frozen-import) records 47/47 from-A Large and dual publication for t514s8p3a. Owner approved P4–P10 against 6817bdeb63. [P4–P10 evidence](../etc/evidence/t514-s1.md#s8-p4p10-compact-publication) records v35 compact publication, private page reuse and VGA copy removal. t514s8p10a from-B Large passed 47/47 after a scoped retry for stage cleanup and four pending gates. Both destinations matched. Net production -62 lines, NTCON 1684 against the 1000-line challenge.

[Previous combined verification](../etc/evidence/t514-s1.md) passed 47/47 in
t514s8e, from-B Large with both destinations verified. The 1688-line
frontend exceeds the challenge. Retain the recorded performance and
interactive Terminal qualifications for owner review.

## S7 Closure Record

[Scoped ACK and lease](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S6 Closure Record

[Native W transactions](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S5 Closure Record

[Logical grid capture](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S4 Closure Record

[Broker input](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S3 Closure Record

[KVM frontend](../etc/evidence/t514-s1.md) integrated for combined S8 verification.

## S2 Closure Record

[Exact import and build](../etc/evidence/t514-s1.md) verified at the
approved pin. Large from-A t514s2e passed 47/47 with both destinations
verified. S3 P1 isolated a viewport mismatch before production cutover.

## S1 Closure Record

Owner accepted the [keyboard fidelity resolution](../etc/evidence/t514-s1.md)
and authorized the new frozen revision. Host ownership changes isolate
input. Worker handoff within Raw Console keeps the same reader.

## Archived plan for shared Lib/KVM migration, new NTCON and one text publication path

Owner-directed T514 scope. [Current](../states/CURRENT.md) owns admission.
Import the four complete trees from SoftPC 2aba1cd4cf815701db61c9da64a62774350c25e5 (S8 P66)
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
