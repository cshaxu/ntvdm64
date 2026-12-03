# Compact worker observation delta candidate

## Hypothesis and scope

Follow-up to the [algorithm audit](wow-performance-algorithm-audit.md) at
b33cdeb83. The local precheck already records changed observations, but the
accepted relation path submits every local row. Select only changed rows for
the existing atomic worker update, preserving host names and preparation for
all local rows. Do not change guest bytes, worker implementation, identity,
retirement, or client graph publication. Only WOW32.DLL differs in package
input hashes; the coherent package manifest records all 13 host components.
The candidate replaces two objects using the current Ninja link graph.
Product source remains unchanged; source diffs are retained in the receipt.

## Algorithm and resource accounting

Let L be local rows, K detected changed rows, and R_K the union of relation
paths reachable from selected roots. A sorted-order merge selects K rows in
O(L+K), without hashing or persistent indexes. Worker preparation/commit
handles K instead of L. Validation remains O(H+K+R_K), H=65536; the full
boundary still contains O(L) native capture/name work. It is not globally O(K).
A temporary array adds K*sizeof(observation) bytes; worker update/link/resolved
arrays shrink from L to K. Overall asymptotic scratch is still O(H+L), because
K<=L. Allocation count rises by one per relation transaction; peak bytes need
measurement and are not guaranteed lower when K approaches L. No retained
cache or additional identity owner is introduced.

## Verification

Candidate build and 13 actual-source lifecycle fixtures passed, including
unchanged worker graph/rollback/generation checks and callback/terminal/hook
witnesses. All 12 visible ABBA dialog runs passed; all 46 changed frames were
reviewed. Custom labels, values and OK text, Scores rows/buttons, and SOL
controls are complete. Two runs per variant/dialog are small samples.

| Dialog | Open ms, accepted/candidate | Complete controls ms | Close ms |
| --- | --- | --- | --- |
| SOL Options | 413.09 / 433.22 | 687.5 / 679.5 | 201.69 / 174.27 |
| Custom | 225.94 / 205.06 | 336 / 359.5 | 114.64 / 86.81 |
| Best Scores | 176.73 / 170.05 | 414 / 297 | 116.07 / 102.61 |

First-complete frames are upper bounds, not exact paint-completion timestamps.
SOL frames show late option/focus changes after initial complete paint; input
was not controlled throughout observation. The close comparison therefore
needs qualification and a private-desktop repeat, not automatic attribution.

Successful opening relation-row submissions fell SOL 410/480 to 28/28,
Custom 122/122 to 15/15 and Scores 173/173 to 24/24. SOL accepted transaction
counts were 27/26 and candidate 27/27; other cases retain 11 and 14. These are
submitted observation counts, not all reads or CPU work. They demonstrate
selection works, but do not prove end-to-end performance improvement.

## Private-desktop counterexample

Four unswitched isolated desktop runs, ABBA with three dialog rounds each,
all 12 passed. No screenshots or visible-desktop input; same 15-second
observation period. This measures response/CPU, not complete paint. Medians
(n=6 each, correlated rounds within processes):

| Metric | Accepted | Candidate |
| --- | --- | --- |
| Open until visible, ms | 237.05 | 324.27 |
| Opening game-thread CPU, ms | 211 | 242.5 |
| Close through parent response, ms | 91.24 | 89.44 |
| Closing game-thread CPU, ms | 86.5 | 86 |

One candidate repeat increased opening client graph traversals to 229 versus
145 in the corresponding first baseline repeat, and native captures to 12344
versus 6979. Other candidate samples have near-baseline counts but different
CPU times; this observation does not establish the cause. First and repeat
opens must stay separate in further analysis. A hypothesis is shifted reads
from prepared rows to retained relation targets, but that path has not yet
been timed/counted and cannot be reported as the root cause. Callback/message
volume and scheduling/native-call cost also remain possible contributors.

## Disposition and next measurement

Retain the reproducible candidate and all gains/counterexamples. Do not call
it a pure performance gain or integrate it merely because row counts dropped.
Next use matched diagnostic binaries to split selection/copy, worker prepare,
relation traversal (prepared versus retained targets), atomic commit and host
name/publication costs. Include call counts and thread CPU for the same
operation boundaries; do not sum inclusive nested timers. Determine whether
extra callbacks or work redistribution explain the SOL opening result before
changing another layer. The accepted fb9384bfe repair remains committed.

[Structured evidence and source diffs](wow-performance-relation-delta-candidate.json).

Subsequent [matched cost and integration decision](wow-performance-relation-delta-integration.md) retains the local gain without discarding this counterexample.
