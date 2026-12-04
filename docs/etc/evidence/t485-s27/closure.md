# T485 S27 closure

The owner admitted self-directed completion of S27 and the T485 closure audit.
The final product delivery is **be411d9bc0ea52799b37b8c4ca33b49220a8823b**,
pushed to origin/main. The working tree was clean and HEAD/origin divergence
was0/0 before this documentation-only closure. No product, guest or test
implementation changes are made by the closure revision.

## Requirements resolved

| Requirement | Final evidence and outcome |
| --- | --- |
| Every remaining mirror difference | All237 frozen DIR files and1809 admission points completed. [Execution index](README.md) and [P27 file review](p27-review.md) identify original units, actual providers, boundary/failure evidence, restoration and minimized residuals. Compilation or tests alone were not treated as proof of necessity. |
| Current source and difference registers | Final3163 measured source hashes match the census, including1746 byte-exact guest files. [Main register](../t485-s1/s22-points.csv) and [residual inventory](../t485-s1/s22-pending-decisions.csv) have the same1722 live IDs/32591 lines. Approved differences stay registered; historical consolidated aliases are not additional live points. Six P27 complete restorations are delivered; two stale P26 labels were corrected without new source changes. |
| Guest originals and runtime materials | [Package audit](p27-package-tools.md) proves1746 original SP1 source identities and73 archive-member identities. P16 migrated AUTOEXEC.NT, CONFIG.NT and EGA.CPI; P20 retired the two authorized unused host tools. No original guest was modified or rebuilt. Approved SP3 media and individually preserved materials remain explicitly distinguished from SP1 source. |
| Assets/tools and addon consistency | P27 includes the owner-directed COMPAT95 consolidation, generic REG/WINPATH tools, full-width file-size fixes, owned-file-preserving UNAPPLY and corrected launcher inputs.17 published addon images comprise9 drivers and8 tools. The50-entry canonical source inventory matches; the per-component nested records comprise41 utility entries and11 driver entries, including repeated shared inputs. These are different counting scopes, not additive unique-file totals. |
| Tool behavior and publication inputs | Published GRP/LNK/WINPATH reject real oversized sparse files without truncation or unintended output. Normal read/update/undo tests pass. REG and relocation/profile suites retain their own evidence. Missing/changed header checks reject publication before modifying output. See [tool receipt](p27-package-tools.json), including initial failures and corrected retries. |
| Final host build and publication | Cached full host build exited0. Package81B6DFB4-B976-47CD-8766-EC9A5F375580 has13 host images matching at assets/release and O:/WINNT/SYSTEM32,26 checked hashes. Final addon canonical build/publication also exited0. |
| Runtime acceptance | [P27 receipt](p27-result.json) records14 targeted cases and Full33/33:25 unaffected gates retained for unchanged consumed inputs, plus8 Windows gates on the final addon inputs with pre/post identity checks. Win30 enhanced, Win31 standard/enhanced, Win95 fullscreen roundtrips and all four Win31/95 WAV/MIDI gates passed. Existing DOS/WOW audio, LFN, SOL and DOS4GW/NESticle gates remain included. |
| Delivery and governance | Explicit-path joint review included the authorized side-session changes. P27 commit/push completed with a clean tree. Documentation governance and diff checks passed; this closure runs governance again for its own documentation changes, without repeating unchanged Full. |

The [readiness report](closure-readiness.md) remains the pre-delivery checklist.
Its four remaining steps are resolved by the final Windows8/8 identity-checked
result, consolidated P27 receipt, delivery dispositions and pushed P27 commit.
No new permission queue is created: the current remaining-difference list
continues to contain every actual residual.

## Mirror census

Raw-byte-sensitive comparison against the fixed XP SP1 originals counts
newline, EOF and diagnostic-line differences. Only the4077 evidenced original
excluded branch bodies are removed from the non-error comparison.

| Metric | P26 | P27 final | P27 delta |
| --- | ---: | ---: | ---: |
| Non-guest files |1417|1417|0|
| Byte-identical files |879|879|0|
| Identical after exclusions |1186|1187|+1|
| Different after exclusions |231|230|-1|
| Non-error points |1728|1722|-6|
| Non-error changed lines |32623|32591|-32|
| Removed lines |26379|26368|-11|
| Added lines |6244|6223|-21|

S27 net reduction is87 points/505 lines against its recorded admission
population. Host residuals are1296 points/6277 lines; non-mvdm residuals are426
points/26314 lines. Guest1746/1746 remains byte-exact, with zero differences.
These are mirror-difference metrics, not edited source-line totals. Historical
OpenNT and intermediate XP snapshots with different scope or counting rules
are not subtracted to invent an overall migration saving.

## Preserved boundaries

- Known Win95 exit1 remains the explicitly accepted boundary, not normal exit0.
- Journal-hook recording/playback is owner-approved unsupported behavior.
- Original SP3 binaries are not represented as reproducible builds of the SP1
  source mirror. Archived host VCDEX retains its exact historical provenance;
  runtime staging overlays the current XP-built host provider.
- Win95 restart-to-MS-DOS, unrelated new XP components, broader performance and
  other queued runtime work remain outside this task. Queue order is unchanged.
- Shim installation/profile checks establish their stated configuration and
  rollback contracts; real desktop/audio evidence is reported separately.
  Physical speaker/microphone output and untested OS variants are not claimed.

All admitted S27 completion requirements are resolved. S27 closes and its
evidence supports the [T485 closure](../../../history/m0-t485-closure.md).
