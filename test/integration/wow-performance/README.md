# WOW multiwindow acceptance replay

This preserves the accepted performance handoff's real-window probe, rather than adding a replacement observer or simulated dialog. Source provenance: squash 787d4c175dce83b6464d6dbc1d0aac0e8f585f06, docs/etc/evidence/wow-performance-stage-handoff.md; original executable build used independent-tree build/base-advance-fd6871d65/partial-relations/timeline-probe.c. The probe preserves all executable tokens and line mappings (only its final empty line is removed); both local headers remain byte-identical to the P21 preserved inputs. provenance.json records both identities. The shared wow_probe_thread_snapshot.h remains in test/observation.

Build from repository root (x86 compiler required):

```cmd
test\integration\wow-performance\build.cmd build\wow-performance
```

Replay on a coherent staged package with SOL.EXE and WINMINE.EXE:

```powershell
pwsh -NoProfile -File test/integration/wow-performance/verify.ps1 -PackageRoot build/t485-s27/p21/runtime -BuildRoot build/wow-performance -Tag first
```

An active unlocked interactive desktop is required. Default observer is the existing build/.ninja/fixtures-x64/console-startup-observer.exe; -Observer permits the current compiled equivalent. It must support --environment-check2, --wait and --observation-timeout-ms. Each case uses existing isolated_package_cleanup.ps1 staging/manifest/cleanup and a distinct owned worker and fresh package identity, independent of shared manual-test brokers. No shared installation or guest binary is modified.

Flows are SOL Options (13 controls), WINMINE Custom (8 controls), WINMINE Best Scores (12 controls). Source selects real menu items and real dialogs. Preserve output manifest, trace, probe/observer results and frames. Inspect frames for complete controls, Custom OK text/values and SOL clipping; successful process exit does not replace paint acceptance. New Tag is required on retries. Output and compiled probe stay under BuildRoot, not test/.

Runner derives from accepted relation-delta/integration/run-visible-case.ps1. Changes are explicit package/build/observer parameters, repository-relative shared helper, and removal of old worktree paths, optional unrelated desktop-population experiments and historical private-map profiling branches. Probe source and test decisions unchanged. This replay does not claim a speedup, and carries no diagnostic product DLLs. Original runners/hashes retained locally under build/t485-s27/p21/performance-inputs/original.

The 13 lifecycle fixtures remain the existing tools/build/wow32/lifecycle-tests.cmake targets (wow-lifecycle-{case}); no duplicate fixture framework is archived here. P21 orchestration builds/runs those separately. P21 rebuilt this archived probe and replayed all three flows successfully; original and replay runs retain separate manifests and output records.