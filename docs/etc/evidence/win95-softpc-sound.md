# Win95 Sound Blaster: SoftPC implementation import

Current delivery: the tested main-tree package is dual-published and the real
installation is reenabled with a backed-up two-byte hive change. A fresh copy
of that installation passed all40 MCI calls and both endpoint tones. See the
[delivery receipt](win95-softpc-sound-result.json),
[source census](win95-softpc-sound-census.json) and
[derivation/line-map review](win95-softpc-sound-derivation.json).
The chronological checkpoints below retain earlier pending states; they do
not supersede this delivery record. Known Win95 exit1 remains a limitation.


Owner directs importing the working adjacent SoftPC implementation and validating
one concrete candidate, superseding further independent timer experiments.
This is a side compatibility repair; it does not advance the ordered T485 audit.

Input: SoftPC commit `6d142b6a99132cb12d1f64e188ad334adcd54c6c`.
The exact PCM/sync closure is recorded in `src/lib-softpc/import.json` and checked
by the build. Existing lib-nxvm frontend imports remain unchanged. The DSP and
mixer derivation is from that same source. Standalone snapshot serialization is
not an NTVDM dependency. NTVDM's existing DMA, EOI and quick-event owners remain.

The initial successful port exposed a notification lock-order defect during
review: stream-lock to ICA-lock conflicted with ICA EOI to stream-lock. It is
superseded. The corrected adapter follows SoftPC's executor-wake contract through
existing CCPU SIGIO delivery. Background audio only raises the event; ordinary
CPU and HLT boundaries call the original host_sigio_event entry. RESET stays
first. No new audio timing thread or timeBeginPeriod experiment is retained.

Corrected candidate package: `65B7EFC7-8AF1-409A-9CC6-7EC42CDC9EAC`.
Raw worker SHA256:
`81068860E0FF73B04984EB4B0769D49D92123AD9A785167E5EDC87BB7384FE71`.
One targeted Win95 run for this corrected path completed ten playback rounds,
all40 MCI calls returned0, and strict endpoint observation passed. All47 accepted
first-tone windows peaked at500Hz; all48 second-tone windows peaked at1000Hz.
The earlier candidate's run does not count as validation of this correction.
The isolated guest copy was removed and owned processes ended.

Affected CPU regression passed: real CCPU conditional-transfer matrix2304/2304,
and extracted event consumers covering SIGIO normal/HLT, reset priority,
coalescing and reassertion during callbacks. The initial fixture-link failure
was resolved by retaining the real PCM dependencies, not replacing them with
no-op implementations. Original failed builds/runs remain preserved.

Evidence root: `O:/assets/win95-launch-investigation-20261129`.
Receipts: `softpc-sigio-receipt.json`, `softpc-main-integration.json`.
Package: `win95-softpc-sound-sigio-candidate.zip`.
Runtime: `build/win95-sound-softpc-sigio-dos0`.
These identify complete source and component hashes and retain test limitations.

Source applied to main on base `5e822267c` after clean apply-check. Nineteen
unrelated dirty files were hash-verified unchanged. This is source integration,
not final delivery: publication, source/mirror registration,
and applicable checks remain pending. Real installation is unchanged. Existing
Win95 exit1 boundary remains; normal exit0 and full pause/cancel coverage are
not inferred from playback success. Do not report the objective complete yet.

Current-main cached full build completed with exit0; log:
`O:/assets/win95-launch-investigation-20261129/main-softpc-build.log`.
The lexical census completed with no unresolved exclusions; semantic review
and original-relative source registration remain pending. This build result
does not change the tested candidate identity above or prove a new runtime run.

Derived-source provenance is recorded in
[win95-softpc-sound-derivation.json](win95-softpc-sound-derivation.json),
including pinned SoftPC input hashes and separate NTVDM adaptation descriptions.

The current-main package was staged through tools/stage-system32.cmd into
`build/win95-softpc-delivery/runtime` with exit0. All13 component hashes and
the common package ID `7A48A1EB-07B5-4D1E-97F5-AD5675465D4A` were verified.
The main-tree Win95 run uses the existing isolated frequency/lifecycle runner;
its receipt is separate from the earlier research-candidate acceptance.

The current-main package runtime completed with wrapper exit0:40/40 MCI
calls succeeded and the strict endpoint observer reported both tones PASS.
The owned q95 installation copy was removed. Final runner output, matrix,
raw lifecycle records and frequency windows are retained under
`build/win95-softpc-delivery/win95`; the consolidated receipt is
`build/win95-softpc-delivery/receipt.json`. Normal guest exit remains
separately unproven. Publication, registration reconciliation and commit remain
pending; these results do not imply deployment to the real installation.

Lifecycle source review (current imported implementation):

- StopDspTransfer removes the auto-init EOI hook, cancels its quick event,
  clears transfer size/queued/consumed state, cancels the delayed IRQ, clears
  the PIC request, and clears or closes the PCM stream. CleanUpWave invokes
  ResetDSP with the full-close flag. The ten repeated MCI open/play/close
  rounds exercise reuse, but do not independently prove every reset race.
- PCM close removes its notification sink before clear/destroy. The background
  wake contains no transfer pointer or guest access; an already raised SIGIO
  services current DSP state and the zero-size guard rejects retired work.
  This is source-review evidence, not a completed cancellation stress test.
- PauseDMA/ContinueDMA retain the upstream limited contract: they set the
  paused flag; they are not general PCM suspension. DspSetRunning implements
  the standalone emulator suspension contract but has no NTVDM caller.
  Do not claim arbitrary guest pause/resume or snapshot coverage from its
  presence, and do not introduce standalone snapshot ownership into NTVDM.
- The startup observer recorded result=exited with exit=1. The existing
  Win95ExitBoundary switch in win31_runtime_matrix_test.ps1 explicitly accepts
  that boundary. Natural-retirement evidence has no surviving owned worker
  before scope cleanup. This proves retirement for this run, not exit0 or
  sound-specific causation of the existing exit1 behavior.

Publication coordination: the owner authorized coordination with the main
T485 audit chat. That chat will first commit its already verified P40 package;
this repair has not replaced those assets and will publish separately after
that commit. P40 Full results are not attributed to this new audio package.

Reproduction inputs are now checked in under test/integration/win95-sound.
The snapshot manifest preserves the exact tested source hashes and original
local input paths. The background build-inputs.cmd run completed with exit0.
Rebuilt MCI95T.EXE SHA256
DF409D0E9D8D6D944AED96778115FC8601A4B3EAEB7B00B6905480F11C7FEDD1
and ENVCOUNT.COM SHA256
1A207E93E44DDBAEC69CC8974F70DE0524A3B29C4D131C4E35CD90FC96DC014C
match the prior successful runtime inputs. No new playback run is claimed.
The runner retains its documented original local dependencies; the README
states prerequisites and accepted-exit limitations explicitly.

Publication completed after P40 commit/push 88b618e4e released the shared
window. The tested package 7A48A1EB-07B5-4D1E-97F5-AD5675465D4A was published
to assets/release and O:/WINNT/SYSTEM32. All26 component hashes match the sealed
manifest. Prior P40 components and manifest are preserved under
build/win95-softpc-delivery/prepublication; publication.json records each hash.
Current-main CPU regressions also completed with exit0, including the2304-case
conditional-transfer matrix with zero failures and SIGIO event consumers.
Logs: build/win95-softpc-delivery/cpu.log and cpu-exit.txt.

The actual O:/WINDOWS/SYSTEM.DAT now differs from the initial pre-disable backup
at12978 bytes. Whole-hive rollback is therefore inappropriate: it could undo
subsequent normal registry updates. Actual installation sound reenablement is
still pending an identity-bound value edit. The guest hive and launcher have
not been changed by this publication. Source registration/commit remains open.

Actual installation configuration recovery: the validated CREG candidate found
exactly one key with DeviceDesc Creative Labs Sound Blaster and HardwareID
*PNPB000. ConfigFlags at offset332943 was05000000 and is now04000000.
Only offsets332943 and324595 changed (device byte and its RGDB checksum).
PATH95 independently parsed the candidate and reported OLD_ROOT=`O:\WINDOWS`.
The initially over-strict parser rejected duplicate names in unrelated keys;
it was narrowed to reject ambiguity in the identified device's critical values.
No candidate or live write occurred on that rejected attempt.

After verifying no O:/WINNT/SYSTEM32 runtime process and rechecking the live
preimage hash, SYSTEM.DAT and PATCH/WIN.CMD were backed up under
build/win95-softpc-delivery/installation-backup. The enabled candidate and the
already tested compact-environment launcher were installed, preserving file
attributes. installation-changes.json records before/after hashes. No original
guest executable or driver was changed. The generated-hive recipe is retained
as test/integration/win95-sound/prepare-sound-enable.py; it writes a fresh
candidate only, checks checksums, requires the expected disabled value, and
asserts that no bytes outside that value/checksum changed.

A final verification is running from a newly isolated copy of O:/WINDOWS,
using the same sealed published package and existing observer. Its result
will be stored in build/win95-softpc-delivery/installed-copy. This new run is
needed to validate the current real installation state, rather than assuming
the previously tested q94 copy represents later registry updates.

The restored actual-installation copy run finished with wrapper exit0:
40 ordered MCI calls all returned0, the endpoint observer passed both tones,
and the isolated q95 copy was removed. The real SYSTEM.DAT and launcher still
match their installed candidate hashes after this isolated run. The matrix
retains knownExitOne=true and normalExit=false; normal exit0 is not claimed.
Current source population and P40-relative changes are recorded in
[win95-softpc-sound-census.json](win95-softpc-sound-census.json), after all3086
mirror source hashes were reverified. Guest1746files remain byte-exact.
