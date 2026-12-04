# Retained historical audit evidence

Owner-directed directory retirement on 2026-12-03. Source snapshot:
`595425e0e64307e022f8f45673d5b2c889eb0da6`. These records describe their original dates,
source baselines, configurations and limitations; they are not a current
runtime, source, build or acceptance dependency unless explicitly named below.

## Selection and integrity

Retained 9084 former files: historical prose conclusions,
records referenced outside the retired directory, their direct document-linked
inputs, and the owner-requested guest I/O handoff. Retired 9775
unreferenced historical outputs (595.18 MiB) to Git
history. Selection by reference is conservative evidence preservation, not a
claim that every old test remains useful or every observation remains valid.

[Migration manifest](migration.csv) gives every old path, retained destination
or retirement disposition, byte count and original SHA-256. Recover a retired
record with `git show <source-commit>:<old-path>` using that manifest. There is
no duplicate backup directory or ZIP of the removed tree.

Historical Markdown is retained verbatim as `.md.txt`; executable historical
runners are retained as text too. Their embedded paths, PIDs, instructions and
hashes remain historical observations, not runnable guidance or current links.
Current documentation links to the relocated record, without pretending its
old section anchors are live. Use the manifest to resolve historical local
paths. This frozen-text boundary prevents old status/rules from becoming new
current authorities. No historical result is silently reclassified as passing.

## Current consumers and deferred work

The selected tabstop guest source, edit-object test sources and three diagnostic
source fixtures now live under `test/`; their consumers use those paths.
Task identifier governance and the package recovery program have their own
live documents under `docs/etc/operations/`. Four independent reports are
integrated into relevant chapters of `books/ntvdm-dos`.

- [Guest I/O candidate reconciliation](../../../history/m0-td-retired-proposal-preserved-guest-io-candidate-review-001.md)
- [Five runtime defects](../../../proposals/proposal-retained-runtime-bug-governance-001.md)
- [Original handoff](t479-s6-handoff/README.md.txt)
- [Historical Bochs BIOS matrix test](retired-tools/Test-SoftpcBiosOwnerMatrix.ps1.txt): already unusable because its old inventory was absent; see the [recorded limitation](../../../history/m0-t225-consolidated-history.md#verification-limitation).

The frozen records are evidence only. Do not execute their scripts, apply their
patches, or use their captured process IDs without a separately admitted task.
