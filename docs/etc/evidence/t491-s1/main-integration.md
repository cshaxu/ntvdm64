# T491 main integration

## Scope and identities

Owner admits the complete T491 branch and transfers its breakpoint to main.
Main input:19bddc801df92cc8d09bce45f26ca7ce4f599071. Side input:
19f5c13cb013616ab5458aff468dd5d20f7d885a (168 commits absent from main).
The non-squashed merge preserves both histories and main S20/S21 fixes.
Only CURRENT, QUEUE and the evidence index had text conflicts; production
sources merged without conflicts. Both sets of evidence are preserved.
The independent worktree and its ignored evidence remain in place.

Owner subsequently transfers the [host-path repair](../drive-host-path/review.md)
for this joint delivery. Its independent cached product build and staging
passed; source hashes are recorded in its receipt. No subsequent host-source
change occurred. Final package:D5D36B27-D90B-45A2-9ED4-59657AE6EC8B.
All13 hosts are dual-published with26 matching hashes, recorded at
build/t491-main-integration/publication-joint.json. Only NTVDM's source-input
hash differs from the initial merged package A43C611E-A986-461F-8685-36E46F229ED6.
The path repair has no mirror changes, new consumer path parser or guest change.

## Mirror accounting and breakpoint

[Current census](main-integration-census.json):1417 non-guest files,878 byte
identical,1181 identical after evidenced exclusions,236 different;1757 points/
32632 changed lines. Against main:+5 points/-40 lines. ccpusas4:14/288 to14/285;
nt_emm:7/66 to7/15; nt_mem:4/11 to9/25. Guest1746/1746 unchanged.
This is not a decrease in both metrics. Raw newline, EOF and #line count.
[Register reconciliation](main-integration-register.json) retains matching IDs
and records six fully restored EMS points. All residuals remain in both lists.

Resume the existing16-item plan and [handoff](round-handoff.md), not a new audit.
Two-adapter LTO is admitted; CCPU stays /O2 without /GL. Original EMS lifetime,
address and publication repairs remain. A-03 W1/W2 and A-04 are diagnostic-only;
heartbeat H1-H4 rejected, spool withdrawn. No unbuilt candidate is applied.
No uniform UI speedup is claimed; preserve mixed performance measurements.

## Test-input repairs

The old O:/WINDOWS fixture is absent. The current installation is physically
O:/drivec/WINDOWS but registers the guest path C:/WINDOWS. Equal-length hive relocation must
use that registered guest root, not the host directory spelling.

WINPATH discover95 now reuses its existing read-only SystemRoot parser.
The shared probe allocator and Win95 copy helper use that result for hive
relocation, then rebase physical and registered paths in copied configuration.
FATADD uses the same allocator instead of a fixed three-character assumption.
No real installation or original guest binary is changed. WINPATH is published
only to assets/release through the addon manifest; nothing is added to O:/WINNT.

Tests cover registered-root discovery without mutation, missing hive rejection,
existing registry value-type preservation, DOS8.3 component lengths2..12,
length13 rejection, owner markers and refusal of wrong-owner/Git/link/active
process cleanup. Actual Win95 MCI playback is checked on an equal-root copy.

## Version-scoped acceptance

Initial merged-package passes remain tied to A43C611E. Retention is limited to
unchanged contracts: immutable media, the unchanged mouse fixture, unmapped
Windows startup/audio and compatibility-version behavior. The later repair
changes configured mapping roots; no configured-root conversion is reached
in those retained unmapped cases. No parent S21 or side-branch Full is counted.

Final D5D36B27 package passes post-publication real DOS native launch/cwd/return42,
real mapped LFN, WOW native launch/SOL Options/frontiers, console/input/font,
export ABI, RPC, native GUI, version rejection, DIR, EDIT/cooked return,
relaunch, isolation, retirement, TSR, nested handoff and DOS4GW/NESticle gates.
Win95 WAV/MIDI each pass two MCI rounds, 500/1000Hz output and the existing
exit-one boundary. This is not a normal-exit-zero claim. Final FATADD passes.
The [combined receipt](main-integration-result.json) records36 distinct gates:
26 final-package results and10 retained unchanged-contract results.

## Preserved failed attempts

- full1: missing old installation, before guest execution.
- full2/full3: unsupported equal-length path shape, before Win95 execution.
- full4: no Win95 startup witness in its bounded observation.
- control1: redundant physical staging rejected both inputs before guest.
- control2: S21 reaches desktop then times out; initial merged package passes.
  This alone does not establish a specific S21 defect.
- full5/full6: FATADD path precondition, then invalid mapped-install layout.
- full7: Win95 MCI open returns263 with inconsistent registered paths.
- full8: generated wrapper mistypes the historical WOW baseline directory.
- full9: all16 selected real gates pass, but its final selection audit rejects
  two environment-classification names not belonging to Full. Do not rerun
  these passed gates or describe the wrapper exit as a product failure.
- A diagnostic variable-length registry rewrite produces a guest registry
  error and is rejected. It is not the production/test repair. The final
  workflow keeps existing equal-length relocation and original guest bytes.

All raw logs remain under build/t491-main-integration. Imported patch/extract
whitespace is preserved as evidence, not applied as product code. No T/S closure
is implied by this integration; performance work continues from the handoff.
