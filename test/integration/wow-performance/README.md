# WOW multiwindow acceptance replay

This preserves the accepted performance handoff's real-window probe, rather than adding a replacement observer or simulated dialog. Source provenance: squash 787d4c175dce83b6464d6dbc1d0aac0e8f585f06, docs/etc/evidence/wow-performance-stage-handoff.md; original executable build used independent-tree build/base-advance-fd6871d65/partial-relations/timeline-probe.c. The probe preserves all executable tokens and line mappings (only its final empty line is removed); provenance.json records the original inputs. The visual observer now samples and hashes pixels in memory. The shared wow_probe_thread_snapshot.h remains in test/integration/observation.

Build from repository root (x86 compiler required):

```cmd
test\integration\wow-performance\build.cmd build\wow-performance
```

For a separate diagnostic run, use a different output root and add
`detail` as the second build argument. The diagnostic target derives
from the same archived observer at configure time. It requests a 1 ms
high-resolution wait for the 25 ms polling sites, samples process USER,
GDI and handle counts, then checks that focus advances within the dialog
after the visual interval. Exit 94 indicates timer failure, 95 resource
query failure and 96/97 invalid initial or subsequent focus. The focus
request may change close behavior. Compare only equivalent observers.
The 15 s visual interval and the ordinary acceptance target are unchanged.

For SOL startup attribution only, use the detail build with
`--case sol --rounds 2 --opening post`. Select a fresh tag per run.
This separate mode replaces the visual interval with a responsive-dialog
check and a count of 13 visible controls. It cannot certify paint.
Use `--opening delay` to shift the first command 600 ms later as a
controlled experiment. Neither mode samples the thread. For attribution
only, `--opening sample` samples the owned UI thread while waiting for
the dialog. `--opening pre` also samples before the first command for
600 ms. Keep both sampled runs out of timing comparisons.
Use QPC differences from dialog_command to dialog_found, ok_found,
dialog_visible and dialog_responsive. Discovery means first observation,
not creation or completion of paint. Exit 98 indicates a control count mismatch.

Use `--case sol --rounds 2 --opening settled` for a separate first-open
measurement. After main_responsive, the probe observes the SOL window
thread's cycle counter across three unchanged polling intervals, posts
WM_NULL, then requires renewed execution and three more unchanged intervals
before marking main_settled. Exit 99 means observation failed or timed out
(10 s). Only the first command waits. Report response to main_settled and
main_settled to command separately from command to visible. Keep post as
the early-input comparison. This measures a pause in execution on the
specific thread. Descheduling or unrelated waits can mimic idle. It cannot
prove message retrieval, completed paint or a particular instruction.

Pixel timing requires a paired release build and a fresh diagnostic output.
From the repository root in CMD, using the detail observer built above:

```cmd
tools\build-fixtures.cmd x86 wow-pixel-cost
set "cache=build\.ninja\msvc-x86-release"
test\integration\setup\prepare-wow-diagnostic.cmd build\pixel-run assets\release "%cache%\worker" "%cache%\wow32" "%cache%\wow32\diagnostics\pixel-cost\WOW32.DLL" isolated
node test/integration/wow-performance/verify.mjs --package-root build/pixel-run/WINNT --build-root build/wow-performance --case sol --rounds 2 --opening settled --tag cost --pixels
```

Use `post` with a new tag for the early-input case. The optional sixth
preparation argument `isolated` stamps all diagnostic copies together
under a new identity after verifying their inputs.
The runner checks the preparation receipt and map, compares the staged
DLL hash with its source and verifies its broker identity. This mode keeps
the preparation identity. The shared stage rejects conflicting brokers,
so run serially with no live broker of that identity. It records
diagnostic.json and requires nonempty pixels.bin via WOW_PIXEL_FILE.
The runner summarizes the binary records in pixel-cost.json after
worker retirement. Each dcSamples entry encodes the DC, object type,
whether WindowFromDC matched the SOL window, selected memory bitmap
and DIB flag at DC transitions. Alias time is part of argument time.
Stale counts test the prediction that the latest SetPixel result at
the same DC and coordinates still holds. Other drawing is unobserved.
No release manifest or acceptance timing is produced by this mode.

Replay on a coherent staged package with SOL.EXE and WINMINE.EXE:

```cmd
node test/integration/wow-performance/verify.mjs --package-root build/t485-s27/p21/runtime --build-root build/wow-performance --tag first
```

The three-case replay runs on the isolated suite desktop. Use --case sol, --case custom, or --case scores for a single private-desktop run. Add --visible to run the single case on the suite desktop without a second private desktop. The default observer is build/.ninja/fixtures-x64/console-startup-observer.exe, and --observer selects a compatible build. The runner uses the common runtime stage, manifest and cleanup functions. Each release case owns a distinct worker with nonzero instance selection. No shared installation or guest binary is modified.

Flows are SOL Options (13 controls), WINMINE Custom (8 controls), WINMINE Best Scores (12 controls). Source selects real menu items and real dialogs. Preserve output manifest, trace, probe/observer results and visual measurements. Hashes alone do not establish complete controls, Custom OK text/values or SOL clipping; successful process exit does not replace paint acceptance. New Tag is required on retries. Output and compiled probe stay under BuildRoot, not test/.

Runner derives from accepted relation-delta/integration/run-visible-case.ps1. Changes are explicit package/build/observer parameters, repository-relative shared helper, and removal of old worktree paths, optional unrelated desktop-population experiments and historical private-map profiling branches. Probe source and test decisions unchanged. This replay does not claim a speedup, and carries no diagnostic product DLLs. Original runners/hashes retained locally under build/t485-s27/p21/performance-inputs/original.

The 13 lifecycle fixtures remain the existing tools/build/wow32/lifecycle-tests.cmake targets (wow-lifecycle-{case}); no duplicate fixture framework is archived here. P21 orchestration builds/runs those separately. P21 rebuilt this archived probe and replayed all three flows successfully; original and replay runs retain separate manifests and output records.
