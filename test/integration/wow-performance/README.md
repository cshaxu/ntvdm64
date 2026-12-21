# WOW multiwindow acceptance replay

This preserves the accepted performance handoff's real-window probe, rather than adding a replacement observer or simulated dialog. Source provenance: squash 787d4c175dce83b6464d6dbc1d0aac0e8f585f06, docs/etc/evidence/wow-performance-stage-handoff.md; original executable build used independent-tree build/base-advance-fd6871d65/partial-relations/timeline-probe.c. The probe preserves all executable tokens and line mappings (only its final empty line is removed); both local headers remain byte-identical to the P21 preserved inputs. provenance.json records both identities. The shared wow_probe_thread_snapshot.h remains in test/integration/observation.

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

Replay on a coherent staged package with SOL.EXE and WINMINE.EXE:

```cmd
node test/integration/wow-performance/verify.mjs --package-root build/t485-s27/p21/runtime --build-root build/wow-performance --tag first
```

The three-case replay requires an unlocked interactive desktop. Use --case sol, --case custom, or --case scores for a single private-desktop run. Add --visible to run the single case on the interactive desktop. The default observer is build/.ninja/fixtures-x64/console-startup-observer.exe, and --observer selects a compatible build. The runner uses the common runtime stage, manifest and cleanup functions. Each case owns a distinct worker with a fresh package identity. No shared installation or guest binary is modified.

Flows are SOL Options (13 controls), WINMINE Custom (8 controls), WINMINE Best Scores (12 controls). Source selects real menu items and real dialogs. Preserve output manifest, trace, probe/observer results and frames. Inspect frames for complete controls, Custom OK text/values and SOL clipping; successful process exit does not replace paint acceptance. New Tag is required on retries. Output and compiled probe stay under BuildRoot, not test/.

Runner derives from accepted relation-delta/integration/run-visible-case.ps1. Changes are explicit package/build/observer parameters, repository-relative shared helper, and removal of old worktree paths, optional unrelated desktop-population experiments and historical private-map profiling branches. Probe source and test decisions unchanged. This replay does not claim a speedup, and carries no diagnostic product DLLs. Original runners/hashes retained locally under build/t485-s27/p21/performance-inputs/original.

The 13 lifecycle fixtures remain the existing tools/build/wow32/lifecycle-tests.cmake targets (wow-lifecycle-{case}); no duplicate fixture framework is archived here. P21 orchestration builds/runs those separately. P21 rebuilt this archived probe and replayed all three flows successfully; original and replay runs retain separate manifests and output records.
