# T491 S1 P3 — retain original scalar implementation

## Decision

Do not admit the current combined A-03 same-page word read/write candidate.
Keep production phyR and write_word unchanged. This is a disposition of the
measured candidate, not a claim that every possible scalar optimization is
wrong, or that the original scalar algorithm has a correctness defect.

The current original-first objective does not justify adding mirror differences
for a microbenchmark benefit without convincing supported-workload benefit.
The current read/write combination has mixed Win31 costs and insufficient
complete Win95 pairs. No new production optimization is proposed for approval.
No cache, persistent state, shim or alternate production path is introduced.

## Contract and identity

Base source is main 1e836df38; subsequent 790167745 changed documentation only.
The formal package remains D5D36B27-D90B-45A2-9ED4-59657AE6EC8B. All26 published
host hashes match that package after the experiment. Original guests are not
modified or rebuilt. Authored Win16 probes execute in owned installation copies.

The diagnostic candidate preserves high-byte-first access and falls back to
the original resolver at a4KiB boundary. Eligible word accesses resolve once
instead of twice. Current mapping entries address a page plus its byte offset;
the candidate assumes the mapping remains stable across the synchronous access.
Existing differential contracts cover current selected mapping cases, not an
arbitrary concurrent remapping guarantee. Complexity remains O(width), local
space O(1), persistent allocation delta0. It also adds a branch to low-address
accesses that already avoid the external resolver; the current low-address
read microbenchmark worsened. Neither that result alone nor a cross-page cost
alone determines the whole-workload decision.

Current CCPU compile/archive/link commands build an independent worker. Both
arms use the same EndPaint diagnostic frontend and current window_frame.c.
The52 staged-file checks pass; the only differing component input between arms
is ntvdm.exe. Package identity restamping also changes raw bytes and is not an
algorithm change. The observer cost is included, never subtracted from latency.
EndPaint/hash observations are not physical scanout measurements.

## Measurement results

Five alternating pairs per system were attempted. Failed samples are retained,
not replaced or paired with another round. The [structured results](main-scalar-guest.json)
contain every sample and per-pair changes; the [archive](main-scalar-guest.zip)
preserves protocols, logs, identities, traces and reviewed reference images.

Win31:8/10 samples have normal exit and all five complete-paint endpoints;
pairs1,2,4,5 are usable. Third-pair baseline and candidate both reached P0–P6
but exceeded the90s normal-exit limit. Their traces lack complete-close receipts
and were rejected. They are not performance samples.

| Win31 endpoint | Baseline median ms | Candidate median ms | Median paired change |
| --- | ---: | ---: | ---: |
| Startup | 6571.751 | 6453.275 | -1.83% |
| Open | 334.173 | 357.462 | +5.95% |
| Menu | 381.518 | 271.141 | -26.69% |
| Cancel | 348.887 | 277.796 | -20.14% |
| Close | 313.382 | 387.164 | +23.04% |

Positive changes are slower. Paired changes are computed per matched round;
they are not ratios of the separate medians. No statistical certainty or
general application-speed claim follows from this small sample.

Win95:10/10 runtime attempts passed the existing natural-retirement boundary
(known exit1, not normal0). Only6/10 matched all complete-paint endpoints;
only pair1 had both complete arms. The incomplete cases are pair2 baseline,
pair3 candidate, pair4 baseline and pair5 candidate. Do not count the runner's
final exit0 as all endpoint assertions passing: the final continuation records
incomplete results and continues only previously unexecuted attempts.

| Win95 sole complete pair | Baseline ms | Candidate ms | Change |
| --- | ---: | ---: | ---: |
| Startup | 18265.510 | 19034.919 | +4.21% |
| Open | 1096.710 | 1159.479 | +5.72% |
| Menu | 228.361 | 333.769 | +46.16% |
| Cancel | 500.639 | 537.361 | +7.33% |
| Close | 336.883 | 439.382 | +30.43% |

One pair cannot quantify a stable regression. It also supplies no evidence
for a speedup. Incomplete frames remain an evidence limitation on both arms,
not an established candidate-specific product bug.

## Failures and protocol corrections

The [earlier progress record](main-scalar-guest-progress.md) retains initial
Win31 failures and missing WAV preflights. After restoration, native preflight
reported private desktop ready, WAV2/MIDI1. An independent baseline exit trace
reached ExitWindows and naturally exited0; EXITRET remained65535, indicating
no recorded return from that call. It used180s for diagnosis and is not a
replacement performance sample. The earlier timeouts' root cause is unproved.
Win31 pairs1/2 ran under the earlier remote-session condition; pairs4/5 under
the restored local-session condition. Each pair retains its inputs, but pooled
absolute medians must not be treated as an environment-controlled causal proof.

Win95's first preparation failed before guest launch because the diagnostic
helper used -Source instead of the current -InstallSource parameter. Only the
build-owned diagnostic script was corrected. The next baseline ran but matched
none of the historical installation's complete-paint references.

Current baseline screenshots were inspected independently. The first review
showed Notepad before its taskbar button was painted. Fixed inter-operation
holds were extended from3s to10s in both arms before starting the final series.
The second review shows full desktop, Notepad plus taskbar button, File menu,
cancelled menu and restored desktop; all five hashes match coherent paints.
The existing clock mask [590,458,638,477] is unchanged. No taskbar, text or other
new area is masked. Response latency ends at the first matching full paint,
not at the end of the hold. Reference-collection runs are not timing samples.
Later mismatches are retained; references were not expanded to chase them.

## Delivery and remaining scope

This is diagnostic/evidence-only delivery. Candidate/observer builds and native
probe compile succeeded; formal build/publication/Full are not repeated for
unchanged production. Documentation governance is required before commit.
Production and mirror deltas are0 files,0 points,0 lines; the existing global
census remains1417 files,878 byte-identical,1181 equal after#error exclusions,
236 different,1757 points/32632 lines. All remaining mirror entries stay listed.

A-03's current combined candidate is dispositioned as not admitted. Retained
diagnostic evidence is not product code. This does not close T491 S1 or the
remaining16-item review. Future work should follow the existing plan rather
than add more variants to rescue this candidate. No running measurement is
left behind by this checkpoint.
