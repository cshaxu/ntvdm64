# PCM device callback ownership repair

Owner direction2026-12-03 authorizes implementing and committing the reviewed
six-file candidate in the main worktree only. Base dc9c164ac32d354c2246e70e028050ff8bc6b3af.
The separate drive-mapping worktree and its33/33 evidence are not repair inputs
or validation evidence. Existing unrelated working changes are preserved.

B compat/sb_pcm previously included CPU/private NT headers and directly called
C2 DspServiceTransfer and cpu_interrupt. The DSP owner now supplies the existing
lib_audio_pcm_notify callback; CPU_SIGIO_EVENT and its argument remain unchanged.
The service wrapper keeps its ABI and is moved alongside DspServiceTransfer.
PCM close still removes the callback before clear/destroy. No new thread, queue,
CPU behavior or imported PCM source change is introduced.

The build removes private include roots from the B unit. The library checker
now includes the pinned lib-softpc A import in compile/header/prerequisite
checks; no source-unit exemption is added. Protected nt_sbdsp.c changes are
3points,+14/-1. The DMA fixture accepts the callback and rejects null binding.

Validation evidence is under build/sb-pcm-boundary. The scoped repair passes
build, worker boundary, DMA and four actual audio tests described below.
No shared runtime publication or S26 closure is claimed.

## Verification findings

Cached full build exits0. The x86 worker's117 A/B objects pass the expanded
library gate; six native graphs also pass (34,28,25,2,33,13 objects). The full
checker still fails in the unchanged WOW32 graph at wow_window_capture's
build-directory include root. This separate existing issue is not waived or
claimed repaired. Dumpbin on sb_pcm.obj lists only the eight PCM library calls
and compiler security-cookie references, with no CPU/DSP imports.

The real DMA fixture returns0. Its original printf completion marker resolved
to fprt.c's PROD no-op, so the test now uses fprintf(stderr). Rerun prints the
required12-case marker: paging, decrement/wrap, partial PCM, deferred completion,
cancel/reopen, MIDI parser and cleanup. The test also rejects a null callback.

Full-population mirror measurement has zero unresolved masks; all1746 guest
files remain byte-identical. Against HEAD the changed DSP file remains37 diff
points,529->542 changed lines (+13); its direct patch is3points,+14/-1.
Prospective commit census is1355 non-guest files,816 byte-identical,
1114 nonerror-identical,241 different,2018points/35003lines. The concurrent
uncommitted globals.h restoration is excluded from this commit's totals.
[Structured receipt](sb-pcm-boundary-result.json) records both populations,
source/package identities, test evidence and retained limitations.

Win31 WAV/MIDI and Win95 WAV/MIDI all pass against isolated package
8DC24D85-0BE8-449F-A296-35B2500F761B. Each verifies8 MCI operations, two reopen
rounds, and500Hz/1000Hz output endpoint observations. Win31 exits normally;
Win95 retains knownExitOne=true, normalExit=false. Source and all13 runtime
component hashes were rechecked after tests. Original installation copies are
owned and cleaned by the existing runners; no guest binary patch is added.

This is the owner-requested main-worktree source repair commit. Shared release
assets, other sessions' uncommitted changes and the private-drive worktree are
not part of it. The tested build also consumed the already-present unrelated
globals.h working change; the receipt identifies it and excludes it from the
commit census. This result does not close the ongoing S26 audit or claim the
independent WOW32 full-library issue is repaired.

## Main-worktree architecture acceptance (S26 P28 follow-up)

Owner requested independent review of67ff9c46f before accepting its B/C2 repair.
Review passes for this bounded change; it does not assert all B units are clean.

- B sb_pcm.c now includes only its own interface and the A PCM public interface.
  Its object imports eight PCM operations plus compiler cookies, no C2 CPU/DSP
  symbols. The production worker graph recheck covers117 A/B objects and passes.
  Removing profile_1 prevents private CPU header roots from returning silently.
- C2 nt_sbdsp.c owns DspWakeOutput and mvdm_sb_pcm_service next to the existing
  DSP algorithm. stubs.c host_sigio_event calls the same service symbol as before.
  PCM parameters/data conversion, output state, failure rollback and close
  semantics remain in B. No algorithm or equivalent complexity moved into a shim.
- The existing A-defined typed notification is a brief wake, not a forwarded DSP
  implementation. It can run synchronously during registration on the executor,
  or on the PCM worker during progress/error reporting, under the stream lock.
  DspWakeOutput raises the existing CPU_SIGIO event and signals the existing CPU
  wait; it does not reenter PCM, take DspLock, run guest code, or wait for executor
  completion. Actual DSP work remains on the CPU event-consumer path in C2.
- The callback has static code lifetime and NULL context, with no borrowed DSP
  pointer. set_notify(NULL) acquires the same stream lock and quiesces the old
  callback before clear/destroy. Task destruction joins the existing PCM worker;
  failed destruction retains its pointer for teardown retry. No queue/thread or
  competing lifecycle state machine was introduced by this change.
- A/lib-softpc is the already imported PCM library; adding it to the architecture
  table/checker documents its existing ownership, not an exemption for B-to-C.
  Generic buffering in A remains the real producer/audio-worker handoff.

P28 published the repair to both shared locations,26 image hashes verified.
Package FCCB8D18-EE71-47A5-8BDB-2BE655963969 uses exactly the same pre-stamping
ntvdm.exe input hash1895A0EE3531C6B979461F6142E7C04F55E0C3BC000C1713F4CEC9C1C36DC639
as the side-session audio package. The main review reran the existing12-case
real DSP/CCPU fixture successfully; logs are build/t485-s26/p28/pcm-review.log
and pcm-dma-review.log. Four Win31/Win95 WAV/MIDI results above remain evidence
for that audio source/worker; they are not relabeled as new P28 audio runs or a
P28 Full pass. P28 independently passes the changed WOW/control and SOL gates.

The repair's mirror cost remains0points/+13lines; P28's own audit reduction is
separate at-16points/-33lines. Updated s22 file hash and two expanded point
records preserve their IDs. The independent WOW32 generated-include-root gate
failure remains recorded, not waived by this scoped acceptance. No further
product edit or full-suite rerun is required for this documentation acceptance.
