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
