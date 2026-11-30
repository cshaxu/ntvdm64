# S23 system/CGA complete-file review

P54 continues DIR files231-240 after delivered P53. Reference: pinned XP SP1
a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git blobs. Exact original/current
identities, initial stable IDs, removed IDs and residual measurements are in
[the point record](s23-system-cga-points.json). Original guest is unchanged.

## Restoration and residuals

| File under softpc.new/base | Before points/lines | After | Disposition |
| --- | --- | --- | --- |
| system/dummy_nt.c | 2/2 | 0/0 | Original nonexcluded bytes and positions |
| system/ica.c | 86/96 | 3/13 | PIC reset cancellation and DLL ABI retained |
| system/idetect.c | 16/16 | 0/0 | Original nonexcluded bytes and positions |
| system/illegalp.c | 8/8 | 0/0 | Original nonexcluded bytes and positions |
| system/qevnt.c | 3/3 | 0/0 | Original nonexcluded bytes and positions |
| system/rom.c | 27/27 | 0/0 | Original nonexcluded bytes and positions |
| system/timer.c | 88/88 | 0/0 | Original nonexcluded bytes and positions |
| system/timestrb.c | 6/6 | 0/0 | Original nonexcluded bytes and positions |
| system/unexp_nt.c | 2/2 | 0/0 | Original nonexcluded bytes and positions |
| video/cga.c | 54/55 | 1/3 | Two explicit void declarations retained |

All original exclusion guards and #error messages remain. Original excluded
body extents are retained with blank lines, removing external diagnostic
fragments. Meaningful code/directive comparison excluding numeric #line is
identical before/after for all ten files. No algorithm, lock, callback, I/O,
data table, function body or component ownership changed. Eight files match
all nonexcluded original bytes at original positions; two retain only the
following evidenced adaptations and their diagnostic mapping.

X03202/X03203: original ICW1 clears IRR/ISR/counts without notifying registered
devices. The production host_EOI_hook in host/src/nt_eoi.c forwards cancellation
(-1) to original device providers. MouseEoiHook in host/src/nt_mouse.c clears
bMseEoiPending and its lazy/event backlog only on cancellation; RTC and timer
have corresponding gates. Clearing only PIC state leaves those independent
device waits active, with no future EOI for the discarded IRQ. The retained
snapshot of IRR|ISR, existing recursive ICA lock and one eight-line scan notify
exactly the old controller-local requests after reset, preserving callback
requeue. test/mvdm-host/pic_reset_eoi_test.c exercises actual PIC plus timer,
RTC and mouse cancellation, empty/repeated reset, master/slave independence and
callback requeue. This is functional evidence, not justification from line
numbers. Moving the same algorithm into a shim would not simplify it.

X03255: tools/build/worker/exports.cmake exports call_ica_hw_interrupt through
_mvdm_public_ica_interrupt@12. VDMREDIR and WOW consume the DLL stdcall API;
internal ica_hw_interrupt retains its original C convention. The four-line
wrapper preserves these two real ABIs without changing the original provider
or fabricating a callback. Removing it leaves an unresolved public export;
aliasing directly changes stack cleanup. No additional layer is needed.

X03408: cga_init uses SetWritePointers/SetReadPointers; original egacpu.h maps
them to the direct setWritePointers/setReadPointers functions in ev_glue.c.
Those definitions return void, and the latter accepts IUH. evidgen.h declares
the Video function-pointer members, not these direct functions. The two local
prototypes express the actual selected CCPU provider ABI; implicit-int C calls
do not. Retain original symbol names and signatures with no new header, shim,
condition or copied algorithm. Prior S10's generic width rationale is not used.

## Counts and delivery

Tracked inventory-host-mirror-diffs.py (SHA256
7ae5f17e6f769460c01378730c41f71d74f440f95860e2eab7a46aaaeb320c1e)
recomputed all3086 source identities, with zero unresolved mappings and1746
guest originals exact. Raw-byte-sensitive non-guest totals:1340files,
797byte-identical,968nonerror-identical,372different;5402points/43625lines
(33241deleted/10384added). P54 delta:-288points/-287lines, deleted0/added-287;
nonerror-identical+8/different-8, total and byte-identical unchanged.
Reviewed240/429 files,3466/7321initialpoints including seven coupled points,
3855unreviewed. Pending586, approved0. Cumulative reduction including this verified batch is2893points/3454lines.
The commit containing the P54 receipt records delivery; audit is not S closure.

Cached full build PID16560 exited0; dual publication PID32628 exited0,26file
comparisons passed. Full runs use a separate package identity.
Do not claim completion until final-package results, governance, joint tool
review, commit and push have been recorded. The owner additionally requests
joint audit/commit of other-session tools/addon changes; these are separate
from mirror metrics and their configuration tests cannot be replaced by Full.

## Joint launch-tool review

The owner explicitly includes the other conversation's pending tool changes
in this delivery. The reviewed scope is win101-setup, win203-setup,
win31-setup and win95-launch, their README files and affected integration
tests. There is no additional addon source change in this batch.

Win1.01/2.03 now copy their package WIN.CMD and the existing assets PIF.EXE
into the installed PATCH directory. The launchers validate DOSONLY, generate
CONFIG.NT/AUTOEXEC.NT/WIN.PIF in WINCFG, preserve the SETVER device and existing
version-specific FILES values, and resolve run16.exe before shortening PATH.
They do not add enhanced-mode drivers or modify guest binaries. Win2.03
UNAPPLY removes the newly copied launcher while preserving unrelated files;
Win1.01 retains its documented whole-PATCH removal behavior.

Win3.1/95 choices default to zero; zero now enables multitask payloads.
Win3.1 asks DOSONLY before mode, with mode zero enhanced and one standard.
Standard mode disables both enhanced drivers. Configuration regeneration
and INI comment toggling retain their existing implementation.

The shared select-guest-launch.cmd had retained the old prompt order and
driver-choice meaning. It now translates its unchanged logical interface
(multitask zero off/one on, Win3.1 mode one standard/two enhanced) into the
new interactive choices. This prevents tests from silently exercising the
wrong driver configuration. The Win3.1 six-case and Win95 four-case profile
tests were updated correspondingly and passed in tool-win31.log and
tool-win95.log under build/t485-s23/p54.

The existing win101_setup_cmd_test.ps1 now also selects Version203 rather
than duplicating its fixture framework. Both versions passed APPLY, SETUP,
repeat application, rollback, and generated launcher checks. Launch choices
empty/0/1/0 and invalid9 verify DOSONLY transitions, SETVER, absence of VxDs,
the actual PIF target, staging cleanup and no PIF change on rejected input.
A native HASH.EXE launch stand-in exercises script orchestration only;
this is not Win1.01/2.03 interactive DOSONLY=1 runtime acceptance. Both
README files retain that limitation. The initial test's mistaken
STANDARD.PROGRAM assertion was corrected to the real PIF field PROGRAM;
the failed attempt remains under build/t485-s23/p54/realmode-*.

The direct Win95 APPLY/UNAPPLY four-profile test also needed the inverted
driver choice and the actual RMM.PDR.BAK recovery filename (its previous
assertion used RMM.PDR.W95LAUNCH.BAK). The final run passed all four profiles,
driver identities, exact SYSTEM.INI/RMM restoration, and refusal to overwrite
owner content. Its fixture uses the existing original RMM backup with SHA256
209f29406247807c4193bfc443661a003b69f9391c11bb0b4e4f8a60aefbe2b0;
the actual installation is read-only. Both earlier failed attempts are kept;
their missing-backup assertion was a stale test filename, not a product
rollback failure. See tool-win95-apply-final.log and input hashes under P54.
The archived win95-sound research script remains historical source evidence,
not a current Full gate; its old external candidate path is not reused here.
The concurrent APPLY/UNAPPLY change consistently names kernel, VMM and RMM
recovery files with .BAK in collision checks, creation, rollback and removal.
It no longer recognizes old .W95LAUNCH.BAK recovery names; existing prepared
copies from that version must retain their matching old removal workflow.
The new win30-setup directory is still being developed by its owning
conversation, with copied Win3.1 text visible at this audit checkpoint.
It is preserved outside this verified batch, not staged as a finished tool.

## Full input reconciliation

The first Full attempt could not start Win3.1 because O:/w31 was absent.
O:/W31-o matches every file hash in P53's original-install manifest, but its
PROGMAN.INI still refers to O:/W31/*.GRP. Rebasing the current directory
name therefore misses the original installed paths. Both modes timed out
without the guest readiness marker; those failures are retained.

The owned O:/tmp/q30 source copy is additionally rebased from the evidenced
original O:/W31 root using existing rebase-guest-paths.cmd. The user's
installation is unchanged. On the same final package, the standard-mode
retry passes guest startup, desktop/mode recognition and normal exit.
The enhanced retry starts its Win16 witness and creates WINDOW.BIN, but
does not complete the fullscreen handshake before timeout; this remains a
failed gate, not proof of a repaired product defect. A serial retry will
follow the currently running remainder to avoid concurrent runtime load.
Remaining Full gates are still pending. Win95
startup/fullscreen roundtrip passed again after the selector correction;
guest-media and other unchanged passing gates are retained, not rerun.

Subsequent tail run passed all28 outstanding gates. With guest-media, Win95
and the standard-mode retry,31/32 Full gates now have passing evidence.
The serial enhanced retry still timed out before its Win16 witness started.
Its PIF/config/autoexec/SYSTEM.INI/WIN.INI/DOS-probe/Windows-probe hashes all
match the successful P53 case. Paired PE inspection shows identical .text,
.data and .reloc sections for all13 host images; ntvdm .rdata differs by two
bytes and package resource UUIDs differ. This does not support blaming the
source-layout restoration for a changed execution algorithm.

The first capture attempt lacked its optional surface EXE and aborted;
the owned q31 copy was subsequently removed after all references retired.
The existing window_surface_snapshot.c was then compiled against the current
lib-nxvm context layout, with its required include root and C11 mode. The
enhanced-capture2 run saves actual guest pixels: surface-23.bmp shows
Sound Blaster's configuration/hardware error requesting driver reconfiguration,
before desktop/probe startup. This is the current concrete failure boundary.
COM1/COM2 dialogs were separately identified and ignored by the existing
test inspector. No Sound Blaster error was dismissed or driver disabled.
The passing WAV/MIDI gates remain separate evidence, not coverage of this
failed initialization. Product code has not changed during these diagnostics.

Owner-directed installation-name restoration preserves both installations:
new O:/W31 became O:/W31-NEW (218 files), and old O:/W31-O became O:/W31
(226 files). All 444 pre/post file hashes match; the local receipt is
build/t485-s23/p54/install-rename.json. The new installation has no
SNDBLST2.DRV or Wave/MIDI driver entries; the old one retains its sound drivers.
The enhanced-restored attempt uses a fresh owned q31 copy of the restored
O:/W31 with the same P54 package. Its read-only surface-40 capture again shows
the Sound Blaster configuration/hardware error before the desktop witness.
This rules out directory-name restoration alone as a sufficient remedy;
it does not identify which driver initialization check failed. No sound
driver was removed or error dialog dismissed to obtain acceptance.

Read-only original-driver analysis is saved in p54/sb-driver/review.json:
SNDBLST2.DRV SHA256 4a2e3892145047d7a2b8a1e4df35a4681cd3d6b2dde73669c4f14cc89a182afb.
Segment2:0951 calls012c; a nonzero result records generic resource0010.
012c checks DSP reset/version through01c9 and IRQ delivery through024c;
its0356 DMA-check callee simply returns zero. The IRQ test sends F2h ten
times and requires exactly one increment of its data byte0077 per command.
These are static paths, not proof of which branch failed in this run.
The enhanced-sb-state attempt again times out. Its non-atomic read-only
sb-state.json records BasePort0220, SbInterrupt5, bSBAttached1,
bDspReset0, DelayIrqLine0 and all delay handles zero. This does not prove
timely interrupt delivery. A subsequent diagnostic read of all guest RAM
failed on uncommitted pages; no product/guest memory was written. The next
diagnostic reads bounded pages individually and records only the matched
original driver state, not unrelated memory contents.

The bounded-page diagnostic succeeds: sb-driver-state2.json finds a relocated
driver code copy at physical00281d40, data selector156f and data linear0001f940.
Its data handle at007c is also156f, deferred error0010 matches the captured
dialog, and IRQ probe counter0077 is zero. Another unrelocated file-image
match retains selector033d and is not interpreted as live driver state.
The zero counter does not distinguish a pre-IRQ DSP-check failure from an
IRQ timeout: retain both possibilities until a transition trace selects the
actual failing branch. The diagnostic does not establish atomic timing.

## Final environment reconciliation and acceptance

The temporary diagnostic replaces only the existing DSP translation unit in
an isolated package. Its own initialization marker is observed104 times,
each successful, while no DSP reset/read/write wrapper is reached. The real
InitDevices chain calls PrepareWaveInitialization then FindWaveDevice before
allowing port access. Direct native WinMM enumeration records zero WAV output
devices (one MIDI device); therefore FindWaveDevice cannot succeed. This is
before the original driver's IRQ test, not evidence of a new IRQ regression.
Diagnostic file logging changes timing and is not acceptance evidence.

During the P53 comparison, Windows Remote Audio reappeared. P53 then passed
desktop startup, both fullscreen transitions, returned-window input and normal
exit. P54's unchanged formal package was immediately retested with Remote Audio
present and passed those same checks. The original zero-device failure remains
recorded, and P53 was not forced to run without its endpoint. No claim is made
that the two releases were compared under an identical zero-device interval.
No production sound code, original guest, driver configuration, or SB/MIDI
entry was changed to obtain the passing result.

The final enhanced result is enhanced-audio-restored/runtime/matrix-results.json;
the roundtrip witness has all five fields equal to1. Together with the preserved
31 gates this completes final-package Full32/32 without rerunning successful
gates. The P53 comparison is diagnostic context, not P54 acceptance. Original
failed attempts and non-atomic snapshots remain under build/t485-s23/p54.
The temporary trace source/build registration was removed from the maintained
test graph and archived there; existing native capture facilities were reused.
The receipt records renamed installation identities, source/package hashes,
actual gate outcomes and the launch-tool configuration-test limitations.
