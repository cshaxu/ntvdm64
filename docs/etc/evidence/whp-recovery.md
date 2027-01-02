# WHP recovery and executor observations

## Question

Can the NTVDM64 research worker be reconstructed from a remote checkout,
and what did the historical NXVM comparison actually demonstrate?

## Rebuild

The remote verification used a depth-one clone of NTVDM64
`research/whp-monitor-x64` at `7b93221081b3e68d97be2f4e951579200828eac7`.
The clone had no local Git alternates, test.ini, build graph or scratch
outputs. The [receipt](whp-rebuild-7b93221081.json) identifies the exact
tree and five outputs. The original CRLF file had SHA-256
`4ad2b18e84d61c2aae60f5047550dc9dc226032f1616095e1036105af6b50132`.
The Git copy uses LF and has SHA-256
`d5ac360806fa90779c68698a5252d93fd7955d168279e0319a611ee0c6eaf7bc`.
The PE hashes identify this build. Link timestamps and paths may vary.

Run `research\whp\rebuild.cmd` and then `python -B research/whp/check.py --probes`
from a new dedicated checkout. Four AMD64 images were identified. Six probe
binaries matched the historical hashes. Register writeback and synthetic
VDMFAT 622/330 checks passed. The Windows matrices in the receipt are
checks of saved observations. No new interactive run was performed.

## Execution boundary

The historical WHP139 log indexed in the [input ledger](../../../research/whp/recovery/inputs.sha256) contains eight occurrences of each of these
observations, counted separately by exact record. The diagnostic replay
and the worker ran on different virtual processors. This test copied low
memory excluding VGA and did not transfer the complete processor state.

| Observation | Result in all eight samples |
| --- | --- |
| Unmodified executor replay from 0070:0000 | Status 3 (unsupported). Reason 99 is an unchanged sentinel. |
| Diagnostic replay with an INT 6 observer | Fault at 0070:0472. Status 0 describes the observer run. |
| Worker at the same address | Bytes C4 C4 50, the DOS BOP. |

The diagnostic result does not establish DOS program completion. A future
executor must explicitly account for BOP handling, interrupt delivery and
DPMI before any Windows qualification. The results apply only to the tested NTVDM64 configuration.

## Timing

Medians recomputed from the five samples per mode in the NTVDM64 P141
[VGATEST table](../../../research/whp/nxvm/evidence/samples.tsv) include service and worker startup.

| Mode | Median seconds |
| --- | ---: |
| CCPU40 | 1.4025 |
| WHP with batching | 1.4384 |
| WHP without batching | 5.3608 |

Removing batching took 3.73 times as long on this workload. This ratio
does not compare NXVM and WHP in a standalone processor benchmark.

## Supporting evidence

The [recovery inventory](../../../research/whp/recovery/README.md) links
the Win95 observations, ABI reports, historical gate ledger and trace
counts. The [executor study](../../../research/whp/nxvm/README.md)
documents the replay setup and its limits. The [rebuild instructions](../../../research/whp/README.md#rebuild-the-current-research-binaries)
cover the current toolchain. No external archive is required to run these
checks. The [selection register](whp-originals/decisions.tsv) lists all 175
inputs by the same relative paths as the [SHA-256 ledger](../../../research/whp/recovery/inputs.sha256).

## Original records

The register marks 106 files as original. From this directory, append
the input path to "whp-originals/" to locate its exact bytes. Verify the
SHA-256 of each original against the corresponding ledger entry.

* Four CPU logs and eight Win95 traces preserve individual observations.
* The 36 setup event streams and 40 runner logs include failed attempts.
  The 17 guest screenshots show individual frames only.
* The [whp187 results](whp-originals/whp186/current/whp187/Full/completed-gates.json)
  cover 64 historical gates. They do not validate a later build.

The 17 represented inputs have four whitespace-normalized ABI reports
and 13 diagnostic deltas in the recovery inventory. The 52 omissions
cover 34 build projections, ten machine-specific launch scripts, four
build files or logs and four local runtime records. Their hashes remain
for provenance. Paths inside logs describe the original test machines.
None of these records is an input to the worker build.

## Earlier x64 SoftPC work (T391 and T392)

These experiments predate the WHP worker. They document host ABI pitfalls
and a software CPU trial. They do not establish WHP behavior. The original
notes and audit script below are inert text. Historical paths and proposed
build steps have no role in the current build.

### Recovering the trial

The 37 tracked source changes in snapshot
`0104456409c70bf74cbadf3f2c312f4cd0a564ac` match the source tree in
`4dc3922693557a46f5e269cc6d385524da4c25cd`. In a full checkout, inspect
the original trial and its exact boundary note with

```sh
git show 4dc3922693 -- src
git show 4dc3922693:docs/etc/operations/m0-t392-s1-x64-direct-source-diff-boundary-001.md
```

The packed GDP layout placed fields at offsets 8 and 12. An eight-byte
native pointer at offset 8 overlaps the next field. Generated C-VID rules
also addressed slots directly through r1, bypassing accessor macros.
The trial covered 31 SEVID and three SINIT files plus three supporting
sources. All four baseline COMMAND cases timed out before configuration
completed. The trial commit still reported a failing matrix. The overlap
alone cannot explain every timeout. See `a4c926d9d6` for aliased slots,
`f26f5246d2` for the revert and `1c23fd4ca7` for subsequent cleanup.

### Reading the historical evidence

The [original ledger](whp-x64-history/m0-t391-s6-x64-mirror-diff-disposition-ledger-001.tsv)
contains 75 distinct IDs (69 MVDM-HOST and 6 MVDM-SUPPORT). Its rows
classify 14 mapping cases, 36 generated or typed overlay candidates,
2 typed overlay candidates and 23 semantic reviews. The
[scope note](whp-x64-history/m0-t391-s6-x64-diff-scope-reconciliation-001.md.txt)
and [method](whp-x64-history/m0-t391-s6-x64-mirror-diff-disposition-method-001.md.txt)
describe 73 rows and 34 generated or typed candidates. Their exact
revision relationship is unknown. Use the TSV for its own counts only.
The [generator](whp-x64-history/Generate-X64MirrorDispositionLedger.mjs.txt)
used historical divergence tags and a separate OpenNT comparison tree.
Its classifications were provisional. The [build proposal](whp-x64-history/proposal-mvdm-x64-build-carrier-rule-engine-001.md.txt)
considered generated transformations. T392 required visible source edits.

The [text stride proposal](whp-x64-history/proposal-softpc-text-cell-stride-presentation-001.md.txt)
identified a four-byte writer versus two-byte consumer in the old text
path. The [COMMAND witness](whp-x64-history/m0-t391-s7-second-command-native-marker-001.md.txt)
checked an x86 child marker and outer exit. Neither qualifies the x64 trial.
These seven files preserve the original bytes. The remaining untracked
material comprised the boundary note already in Git, 99 local diagnostic
text files and seven object files. The latter two groups were discarded.
