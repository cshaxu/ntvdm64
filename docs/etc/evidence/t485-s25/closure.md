# T485 S25 closure

S25 completes the XP contract audit and the owner's reopened non-production
scope. The fixed production inventory is1873/1873 source-reviewed (P25); the
non-production inventory is1902/1902 in frozen DIR order. Current non-production
dispositions include179 verified repairs,151 retirements,63 archive inputs and
2 owner-accepted historical-boundary rows. The remaining1507 rows are separately
classified unchanged, support, manual or diagnostic inputs; these counts are
file dispositions, not executable test counts. No unresolved repair/review/
candidate/pending disposition remains.

Authorities: [production contracts](contracts.csv), [ordered production audit](ordered-audit.md),
[non-production inventory](nonproduction-inputs.csv), [detailed dispositions](nonproduction-audit.md),
and [final P63 receipt](p63-result.json). Existing completed reviews were reused,
not restarted. P63 records the correction to the earlier incomplete pending filter.

## Delivery and evidence

- Cached full product build: exit0;13 components published to assets/release
  and O:/WINNT/SYSTEM32;26 final hashes match after tests.
- Published package29DDA0F6-E4ED-438B-B087-C9C5A8317FAC; Full isolated package
  9067860F-F9B6-4CD2-81AF-5771F431F312. Every image differs only by its one
  package GUID. All13 compiler-input image hashes match the delivered P59 set.
- Final Full33/33, exit0. This includes Win3.0 enhanced, Win3.1 standard and
  enhanced, Win95 startup, DOS/WOW audio, Win31/95 WAV and MIDI, Solitaire
  Options, Console/Window COMMAND matrices, lifecycle and real NESticle menu.
  The original run passed; no complete Full rerun was needed.
- P59 INT31 repair and P60 TSR controls, P61 owner-approved Win95 enumeration
  disposition, P62 real VM reuse/native-command checks retain their own receipts.
  P63 additionally validates XP pipe parsing, palette output guards and actual
  Win95 hive/INI apply/undo plus failed-operation rollback. Original installed
  guest files are unchanged; tests use owned copies and original guest media.
- Final P63 edits are tests/tools/docs only. No production or mirror source
  change:0 non-error points/0 lines delta. Current non-guest mirror census is
  1340 files,798 byte-identical,1066 exclusion-adjusted identical,274 different,
  2255 points/39366 lines (32350 removed,7016 added). Original guest1746 exact;
  the previously approved RMM runtime binding remains separately registered.

## Boundaries preserved

Journal recording/playback is owner-approved unsupported behavior, not pending
migration. DIR481/1431 are closed by explicit owner acceptance after three
passing runs; historical intermittent error6 is retained, not called fixed.
Existing pure-host program-identity and native-output defects remain tracked in
[product debt](../../../states/TODO.md). Their diagnostic failure/exit evidence
is retained; this closure does not claim those independent product defects fixed.
Win95's approved exit-code1 boundary remains distinct from normal exit0.
Historical sound scripts are provenance records, not current Full entrypoints.

S25 closes after the final governance check, commit and push. T485 remains open;
S26 is the next planned non-mvdm mirror-diff audit, followed by S27 reconciliation.
Unrelated concurrent performance-proposal/evidence edits are preserved and excluded
from this delivery; they are not represented as a clean global worktree.
