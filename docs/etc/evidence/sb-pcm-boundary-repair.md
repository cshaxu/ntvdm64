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
