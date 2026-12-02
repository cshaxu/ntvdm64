# S24 final Full progress (not closure)

P39 final host package is built and published to both locations. The 32-gate
Full receipt is reconciled across retained passing attempts and the remaining
run. All18 remaining gates passed, including console-input-batch, actual
DOS4GW/NESticle menu rendering and Escape, request/worker retirement, two-session
isolation, and native/DOS relaunch. Current total: 31 passed, 1 failed.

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
