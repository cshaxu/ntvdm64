# S24 Full evidence and retained attempts

Current result: [P42](p42.md) reconciles Full33/33, with eight affected gates
passing on the published repaired driver and25 unchanged passes retained.
The failures below are historical evidence, not current open gate results.

## Historical P39 and P41 progress

[P41 Win30 test and cleanup delivery](p41.md) tracks the added gate and its
affected-test validation separately from the unresolved Win31 exit.

P39 final host package is built and published to both locations. The 32-gate
Full receipt is reconciled across retained passing attempts and the remaining
run. All18 remaining gates passed, including console-input-batch, actual
DOS4GW/NESticle menu rendering and Escape, request/worker retirement, two-session
isolation, and native/DOS relaunch. That receipt has31 passed and1 failed.
The owner-added Win30 enhanced gate brought P41 to32/33;
the then-open Win31 enhanced normal-exit failure is resolved by P42.

The failed gate is Win31 enhanced desktop/fullscreen normal exit on the new
frozen installation. All actual window/fullscreen handshake markers pass but
Run16 returns255. The older installation passed this gate; it differs in11
inputs, including KRNL386 and WIN386. No failure is waived and S24 stays active.

P39 corrects a type declaration without changing runtime argument widths.
The section comparison in the P39 receipt establishes identical executable
sections for all13 host images; extra ntvdm data differences are a debug-directory
timestamp. Resource differences are package identities. This justifies retaining
unaffected earlier gates, not attributing new results to an untested package.
The console registration gate was rerun on P39 and passed.

## Investigation after Full

- Replacing title-based window retirement with IsWindow on the saved HWND still
  returns255. This is not the root-cause fix and is not a delivered repair.
- DOSONLY=1 with the same image/input reaches the witness but times out on exit.
  This rules out attributing the entire failure solely to host reentry.
- A test-only witness writing a receipt after ExitWindows produces no such
  receipt; the failure is not its explicit post-ExitWindows INT21 termination.
- The removed patch31 included SFT stride overrides in both KRNL386 and WIN386.
  SFTCON previously proved startup and ordinary exit, not secondary DOS VMs.
  That compatibility boundary remains under investigation; no causal claim yet.

Raw evidence: build/t485-s24/p39/consolidated-gates.json, full,
win31-retirement, win31-internal-control, win31-exit-trace. The earlier attempts
remain in build/t485-s24/closure. Diagnostic candidates are not published.
No lib-nxvm, mirror, original guest or winnt.zip changes are authorized by this
investigation. The 36 active S24 dispositions remain resolved (35 implementations
and one retained finding), with7 machinery reductions; Q030 is withdrawn.

[Gate receipt](full-progress-gates.json).

The saved-task control (GetWindowTask/IsTask, then original HWND retirement)
also returned255 with the published host package. It does not establish a
shutdown-witness race. Its candidate is build/t485-s24/p39/round-task.asm and
its result is win31-task-retirement. Both source experiments were restored;
no test weakening or unproven production repair is included in this record.

The COMMAND wrapper diagnostic recorded real dispatcher inputs including DX,
but the instrumented run timed out rather than reproducing255. Its timing and
binary differ from publication and cannot replace final-package acceptance.
The copied diagnostic source and events stay under build/t485-s24/p39; they
are not release contents. Original guest files were not patched or rebuilt.

The concurrent documentation update reserves S25 for four XP production
contracts, shifts non-mvdm minimization to S26 and final reconciliation to S27.
Its Current, proposal and working-plan references were reviewed together;
S24 remains the sole active packet. No S25 implementation is included here.

## COMMAND return-code observation

The unchanged P39 image's termination breakpoint returns to preferred address
0055F9D1 in cmdGetNextCmd. Disassembly shows that this branch assigns
VDMInfo.ErrorCode to VdmExitCode before calling TerminateVDM. The longer
read-only diagnostic captured CMDINFO.ReturnCode=255, VDMInfo.ErrorCode=255
and VdmExitCode=255 together, followed by the observer's actual exit255.
Evidence: build/t485-s24/p39/return-long-events.txt and
win31-return-long/runtime/386-dosonly0.observer.txt. This rules out the
previous suspicion of an unassigned host default exit code on this occurrence;
it does not yet identify the guest program or cause that produced255.

The preceding shorter diagnostic reached all five roundtrip markers but timed
out; its later exitFFFFFFFF was test cleanup, not natural guest termination.
Keep that failed attempt under win31-return-break separate from the successful
capture. The diagnostic changes hardware debug registers temporarily and reads
the selected process; it does not patch host instructions or original guest
bytes. Timing is affected, so neither diagnostic is a final acceptance pass.

## Added Win3.0 enhanced acceptance

The owner additionally requires the same windowed-DOS/fullscreen roundtrip
under Win3.0 enhanced mode. The existing Full runner now selects
win30-enhanced using O:/w30 by default and an owned q30 copy. It reuses the
Win3.x preparation, launcher selection and handshake checks; ROUND30.EXE is
the same independent probe with a Win3.0-compatible expected-version header.
No original guest image is changed. Initial final-host-package execution is
under build/t485-s24/p41/win30-enhanced and is not yet counted passed.
The expanded set has33 gates. The initial Win30 failure is retained below;
the corrected witness now passes Win30, giving32 passed and the Win31 exit
failure remaining. The preceding32-gate records stay historical.

The first attempt and the separately captured win30-live attempt did not reach
W31BOOT or the DOS-window handshake. The latter captured the guest dialog
"UNRECOVERABLE APPLICATION ERROR / Terminating current application" in
build/t485-s24/p41/win30-live-frames/graphics-1.bmp. Observer timeout and cleanup
exitFFFFFFFF are not normal termination. Imported ordinals exist in the actual
Win30 KERNEL/USER providers, but that alone does not prove startup ABI
compatibility. No fullscreen-transition conclusion or product root cause is
established by these attempts. The later corrected-witness result below
supersedes their acceptance status without erasing the failures.

A subsequent single-variable control restored the copied WIN.INI's original
empty run= after the normal matrix preparation, leaving the package, launcher,
drivers and installed source unchanged. The sampled final frame shows the
actual Program Manager with Main, Accessories and Games groups:
build/t485-s24/p41/win30-shell-frames/graphics-3.bmp. This narrows the application
error to the independent witness's loading/startup path; it is not proof of
the required DOS roundtrip or normal exit. The control intentionally cannot
produce the omitted witness's handshake and therefore remains a diagnostic,
not a passing Full gate. Build-only entry-stage witnesses did not produce
their file marker and do not establish which instruction failed. An early
debugger-attach attempt encountered a host helper-thread access violation;
that altered run is excluded from guest-fault and acceptance conclusions.
Moving only the independent witness's NE header to offset0400 did not produce
the startup marker either (win30-pad); that layout hypothesis is not a repair.
The owned q30 copy was subsequently removed through the existing ownership
checker (pad-cleanup.txt). Repeated failure-cleanup refusals now include holder
PIDs, parent PIDs and image paths; the guard and removal policy are unchanged.
The later win30-late failure identifies the retained process as the console
owner observer (PID28308, parent20556), matching the observer's own receipt.
The matrix timeout killed only the parent observer. Its finally block now
terminates that owned process tree before the unchanged scope cleanup. The
win30-wait-event and win30-fatal failed runs subsequently reached ordinary
matrix-failure reporting, and q30 was absent after final cleanup. This proves
the exercised timeout cleanup, not the guest roundtrip.

The win30-late control launched the witness through Program Manager only after
matching the reviewed desktop frame; graphics-7 captures the Run command and
the application error. Delaying launch until shell readiness therefore did
not repair it. A build-only explicit-fatal MessageBox witness also produced
the generic application error, not its phase box; this does not distinguish
an earlier fault from an unavailable error-reporting API. An experimental
WaitEvent before InitApp did not produce BOOT and has been removed from the
shared test source. No production, mirror, original guest or release bytes
changed in those diagnostic attempts.

## WIN386 return instruction observation

The pre-dispatch INT21 diagnostic in
build/t485-s24/p41/int-return-events.txt captured real-mode AX=4cff at
1277:0655, with CS base00012770. The instruction matches the original
WIN386 final INT21 at file offset0853 (return offset0655 plus the0200-byte
MZ header). This is the ordinary teardown return, not the separate early
initialization-error instruction. Its data at CS:001c was ff0d0a00: the
exit byte was255 and the message buffer contained CR/LF only. The unchanged
original teardown selects255 when that buffer is nonempty. This identifies
the returning component, but does not yet identify the producer of the
message or prove that the exit is harmless. The enhanced exit gate remains
failed. Saved DOS-frame CS from the earlier termination callback is not used
as equivalent evidence: teardown had already changed that frame.

### Win30 timeout cleanup follow-up

The current child-handle cleanup was exercised with the independent witness
deliberately suppressed in a build-owned copy of the matrix runner. Evidence:
build/t485-s24/p41/win30-cleanup-negative. The matrix correctly failed with
`Observer did not complete its bounded observation`; the enclosing runner
returned1 and the owned q30 copy was removed without a holder refusal.
This is negative cleanup coverage, not another guest acceptance pass.

### Win30 witness repair and passed roundtrip

The native-unique diagnostic avoids the prior attach helper thread and records
the actual guest fault at KERNEL 0105:0f92, `rep movsb`, while copying the
module's file information. This maps to original O:/w30/SYSTEM/KRNL386.EXE
file offset bcd2. Its allocation at b98b reserves three times the declared
entry-table byte count, but expands the empty entry bundle to three WORDs.
The independent fixture declared only one byte. The later original KERNEL
source, wow16/kernel31/ldheader.asm, explicitly adds six null-entry bytes
(`bug #8414`); Win30's actual binary has no such addition.

The fixture now emits the complete two-byte empty bundle. No application
algorithm, host image, original guest or mirror changes. The final-package
unattached run at build/t485-s24/p41/win30-bundle passes all five roundtrip
markers, Program Manager/mode evidence, normal exit0 and owned-copy cleanup.
The observer reports window-input, fullscreen-text, returned-window-input,
second-fullscreen and same-window all1; matrix-results.json passed=true.
The auxiliary full-text frame has zero visible non-space glyphs with blank
font data. This is text/keyboard and surface-transition evidence, not a mouse
interaction acceptance. The owned q30 copy is absent after cleanup.

The native diagnostic also exposed a cleanup race: requesting
process-tree termination does not itself prove every descendant has exited
before the directory guard runs. Its failed cleanup is retained separately;
the subsequent owner-checked removal succeeded. The later negative test above
exercises the child-handle wait correction. No failure is waived.

## Corrected DOS termination-field observation

The preliminary PDB diagnostics incorrectly labeled SS:057e as exit_code.
Those field readings are invalid and must not support an exit-code conclusion.
The unchanged NTDOS.SYS instruction pairs identify separate exit_type at057f
and exit_code at0336. The corrected exit-code-chain diagnostic verifies the
original binary identity and both instruction patterns before sampling0336.
It observes KRNL386 termination with0000, then WIN386 termination with00ff,
WIN.COM with00ff, guest CMDINFO with00ff and host termination255. This narrows
the first observed255 to WIN386 termination; it does not establish why WIN386
chose that value. Evidence: build/t485-s24/p39/exit-code-chain-events.txt.
Like the previous hardware-breakpoint runs, this is diagnostic evidence with
altered timing, not a replacement for final-package acceptance.

## Win31 exit: KRNLEXEC return-stack lifetime

The follow-up on P41 host identity `46cac6152` traces the failure before
WIN386's final return. `build/t485-s24/p41/vmm-client-events.txt` records
VMM `Crash_Cur_VM` calling `Fatal_Error_Handler` with ESI=0. The latter selects
its default CR/LF message at800137ec. The saved V86 client is0000:0077,
EFLAGS00037207; it is executing interrupt-vector data, not valid program code.
This disproves treating255 as a harmless return-code difference. Partial DWORD
writes observed by the watchpoint are not independent valid message pointers.

The next read-only hardware breakpoint observes `load_CS_cache` when its
requested selector is zero. At host caller RVA00024d49 (RETF), the prior guest
instruction ends at0335:0839; the validated addon listing places `retf 2` at
KRNLEXEC offset0836. The current guest stack is1270:0384 and begins with zero
return words. The following VMM IRET also restores a zero CS. Evidence:
`build/t485-s24/p41/cs-origin-events.txt`, `cs-origin.c`, and the original
`build/.ninja/addon/krnlexec/krnlexec.lst`. Breakpoint overhead caused this run's
observer timeout; its control-transfer evidence is valid, but it is not a
normal-exit acceptance result.

KRNLEXEC's matching EXEC path pushes extra context and calls the original
INT21 handler, intending to resume cleanup after the child finishes. Original
NTDOS `msproc.asm:1313` takes the EXEC return CS:IP as the child's PDB_Exit and
INT22 target. The addon therefore substitutes its own continuation for the
original launcher's continuation. In this actual enhanced-mode teardown the
wrapper resumes without the original additional caller frame; its final RETF
then selects0000:0000. This is an addon return-lifetime defect, not evidence of
a CCPU permission-check or DPMI ownership defect.

A bounded single-variable candidate removes that post-EXEC wrapper and
tail-chains the original handler with the original interrupt frame. Only the
owned q31 copy receives the independently assembled `TAILKERN.SYS`; no original
guest, mirror, installed source or published asset changes. The unattached
run `build/t485-s24/p41/win31-tail-exec/runtime/matrix-results.json` reports
started=true, correct desktop/mode, normalExit=true, passed=true. All five
window/fullscreen markers pass and the actual exit is0. Candidate source and
runner are `tail-krnlexec.asm`, `tail-matrix.ps1`, and `tail-runner.ps1` in that
build directory. The candidate has not been published and cannot close the
final-package Full failure.

Before production delivery, complete the one-shot classification and Ctrl+C
hook lifecycle review: ordinary EXEC errors consume the flag in original
`msproc.asm:394`, but extended Ctrl+C dispatch can precede that consumption
(`msdisp.asm:634`). Removing the return wrapper must not abandon a stale mark,
misroute a nested Ctrl+C handler, or replace the removed stack dependency with
an unowned persistent callback. Existing mock tests model ordinary synchronous
DOS return and do not cover this VMM return-frame lifetime. Extend them and
retain real enhanced-mode shutdown coverage. S24 remains active; formal Full
remains32/33 until the final repair is delivered and affected gates pass.
