# WOW window refresh cost in SOL Options

## Question and inputs

How much work does opening and holding a 13-control Win16 dialog cause, and
which repeated operations can be simplified? This is candidate evidence for
[the queued review](../../states/QUEUE.md), with no production adoption.

The [original evidence archive](wow-window-refresh-prestudy.zip) has SHA-256
`13d9bb093a2f34c78556e01f0e44da6f10eb7309c7956ab140339f19b876a640`.
It contains 124 entries including SHA256SUMS for the other 123. The archive
includes source hashes, two alternative patches, scripts, raw probe logs,
screenshots, fixture logs and tables. It contains no guest executables or
product DLLs. The workstation paths in the receipts describe the experiment.
They are not product dependencies.

Source revision `0611139e2ede5e3f69d3012d7787d06b37686f9f`, package copy
`t501s13j`, x86 WOW32, MSVC 19.43 and CMake 4.4.1. A is a rebuild of the
original source. B removes the second GetWindowInfo call per successful
capture. C adds reuse of a known class name. D adds attribution counters to
the original source and is excluded from speed comparisons.

## Procedure

Verify the archive and unpack separately from the build. Run `python analyze.py`
then `python summary.py` inside the extracted directory to recompute tables
from receipts. For a new live replay use the archived README, patches and
replay.ps1 in a clean workspace with matching tools and local inputs. Recheck
the paths, current sources and package before applying either patch. B and C
were individually checked for applicability. Neither was installed.

The isolated real-menu probe used a private desktop and a fresh staged package
identity per process. Opening measures dialog_command to dialog_visible in
performance-counter ticks. Recovery measures dialog_close_command to
parent_recovered. LOCAL_CHECK counts local attempts and capture calls between
before and visible. It omits additional native work in fallback transactions.

* Twelve A/C opens retained the 15-second observation without screenshots.
  Three further A/B/C opens retained it with screenshots. Each final image
  had 13 visible controls. The first frame reporting 13 visible controls still
  changed on the next frame in all three runs.
* Sixty supplemental opens ran in A/B/C/C/B/A order, ten per fresh process.
  Only the post-visibility no-capture observation was shortened to one second.
  All 75 opens passed owner, OK/Cancel, close and parent recovery checks.
  D's two additional observations are separate.
* Five processes each ran 36 interleaved triples of 6,500 samples on 13 real
  hidden child controls. Use `exact*.csv` only. The earlier micro trial used
  a different B path. Equality checks included movement, control ID changes,
  disabling and a rejected capture after destruction.

## Observations

| Median | A | B | C |
| --- | ---: | ---: | ---: |
| Capture routine, 6,500 calls (ms) | 10.452 | 9.823 | 9.862 |
| Supplemental first open, two per version (ms) | 333.55 | 311.93 | 290.40 |
| Supplemental repeat open, 18 per version (ms) | 69.63 | 95.67 | 70.70 |
| Repeat close and parent recovery (ms) | 46.20 | 58.14 | 50.57 |
| Repeat local captures | 2,293.5 | 2,721 | 2,494.5 |

Paired median routine savings were 4.68% for B and 6.06% for C against A.
C beat B in only 91/180 pairs. Both variants passed the chain, reacquisition
(15 cases) and required-root fixtures. The routine savings do not establish
an application speedup. B's slower repeat opens need investigation. The
window populations differed and repeats within a process are correlated.

The [older six-run study](wow-performance-relation-delta-integration.json)
included one opening with 274 attempts and 6,776 captures. A01's first open
had 126 attempts, 2,100 local captures, two fallbacks, five field commits
and 14 relation commits. Different packages and environments prevent
attribution of the historical difference to any single change.

### Steady interval

From the second visual snapshot through the last, A01 round one and both D
rounds each reported 798 accepted refreshes, 16,758 local captures, zero
fallbacks, zero observed field differences and zero relation commits. Each
pass sampled 21 windows. D intervals lasted 14,406 and 14,437 ms.

| D return or callback boundary | Refreshes per interval |
| --- | ---: |
| Lifecycle peek returning empty | 228 |
| Ordinary message bridge return | 228 |
| Lifecycle peek returning a message | 57 |
| SendMessage family | 57 |
| Pre-dispatch window refresh | 57 |
| DefWindowProc and scheduler-wait bridge | 0 |
| Unclassified remainder | 171 |

Only D reuses the probe's REUSE display slots for these counters. The archived
`diag.py` and README specify the slot order. Counts measure increments within
instrumented boundaries. They do not prove exclusive CPU attribution.
The first two rows account for 456 refreshes or 9,576 captures (57.1%).
Both were zero during D's first opening. Investigate opening and idle time
separately. Zero ordinary field changes cannot rule out title changes,
private WND/WW writes or synchronous sends during a peek.

## Interpretation and follow-up

Start with the smallest redundant query removal. Profile duplicate receiver
sampling, per-publication binding and title work, local list visits, scratch
allocation and high-water scans separately. Establish whether adjacent message
returns can share publication without an intervening guest read or callback.
Keep the [field ownership analysis](wow-performance-field-dependencies.md)
and [failed cache experiment](wow-performance-invalidation-audit.md) as
counterexamples to skipping publication based on unchanged geometry alone.
The measured savings cover the capture routine only. No memory savings,
remaining safe skip count or whole-application gain has been established.
