# Win16 performance independent worktree

The owner requested a real independent Git worktree on 2026-12-02. This checkout is `codex/wow-multiwindow-performance`, based on `4a71661c70955f278d462aef3ceb570be8f57528`. Main-worktree product code and its concurrent S26 integration are outside this migration.

## Contents and selection

All 20,963 experiment files (3,366,157,115 bytes) were copied to `build/wow-dialog-candidates-20261202` and individually compared by SHA-256 before any recipe relocation. The complete inventory is `build/performance-migration-files.json`; the integration receipt is `build/performance-migration.json`.

The active source changes reproduce the corrected rowview candidate: scoped observation reuse, process-local observation selection, related menu/publication changes, and the measured PolyPatBlt record-layout repair. The native dialog-frame adjustment is selected through a dedicated precompiled-header facade and a small native binding; the historical dialog source remains unchanged. Required worker exports and WOW32 build units are included.

The prior demand-return, demand-identity, native-return-ablation, dirty-state and other experiments remain in the copied experiment directory with their original results. They are not silently combined into the active source candidate. In particular, native-return-ablation has demonstrated state-synchronization failures and is not an accepted repair.

[Performance evidence](wow-dialog-performance-20261202.md) and the [proposal](../../history/m0-td-retired-proposal-wow-multiwindow-performance-recovery-001.md) retain the measured outcomes and unresolved architectural requirements. Historical timings apply to their recorded binaries, not automatically to this newly integrated checkout.

## Reproduction and boundaries

`build/performance-relocation.json` records changed executable recipes. Their original bytes are retained under `build/performance-relocation-originals`; historical JSON receipts, logs, binaries and images are not rewritten. Recipes use the new worktree paths. Old paths within historical evidence describe provenance, not a requirement to execute from the main checkout.

`build/performance-worktree-check` contains a targeted compile/link check of the integrated source. Its build exit and logs determine that check's result. It is not a full build, runtime acceptance, or publication. Existing runtime evidence is preserved; the full end-to-end optimization goal remains open.

The original experiment directory and source-side documents are retained because another session is integrating changes in the main worktree, including a shared documentation index. No source-side reset, cleanup, commit, or publication was performed by this migration.

## Subsequent base and commit checkpoint

The owner subsequently advanced this independent checkout to fd6871d65. The [verified-repair checkpoint](wow-performance-commit-checkpoint.md) records the selected repairs and exclusions for local commits; the migration facts above describe the earlier base.
