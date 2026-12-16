# T498 S12 P1 — Initial cost inventory

Independent tree d51b5abb1, [plan](../../proposals/proposal-execution-efficiency-001.md).
T497 S18–S24 are historical main-tree samples. They do not certify this tree.
Read the seven JSON files matching docs/etc/evidence/t497-s{18..24}-p1-result.json.
Sum unit.elapsedMs once per record, attempts[0].ElapsedMs for first integration,
and subsequent ElapsedMs and PreparationMs separately. Count successful Gate
names per package. Values below are milliseconds, rounded only in prose.

| S | Unit | First integration | Retry | Retry preparation | Failed gate |
| --- | ---: | ---: | ---: | ---: | --- |
| 18 | 326466 | 564326 | 479195 | 37823 | win31-standard |
| 19 | 336022 | 626163 | 269955 | 34517 | win95-desktop-audio |
| 20 | 349186 | 607271 | 0 | 0 | none |
| 21 | 306130 | 599316 | 0 | 0 | none |
| 22 | 289701 | 593890 | 0 | 0 | none |
| 23 | 284529 | 648058 | 268195 | 34613 | win95-desktop-audio |
| 24 | 297804 | 639697 | 248830 | 32408 | fatcmp95 |

All 11 integration receipts omit units after their separate checkpoint.
263 gate attempts include four failures. Each package has 37 distinct successes
and zero repeated successes. Retries cover failed and unreached work.
Retry elapsed sums to 1266.175 s, including 139.361 s preparation. Neither
number is a savings estimate. Investigate recurring audio failures separately.
The independent tree renamed several gates during driver consolidation.

## First candidates

- [Integration runner](../../../tools/audit/Invoke-ProductVerification.mjs) selects
  fixture builds by suite, prepares control inputs and only later validates
  OnlyGates. Reject invalid selections before launching builds. Trace positive
  dependencies before moving setup behind gate selection. Preserve missing
  input failures for consumers. Compare one audio retry with Full.
- [Unit checkpoint](../../../test/support/unit/verify-audited-unit-checkpoint.mjs)
  writes start and finish snapshots for eight lanes plus a final sorted result.
  Profile coverage recomputation before changing crash-visible progress.
  S24 secondary native CPU build took 61963 ms against 9298 ms execution.
  Inspect fixture target overlap and cache writers before parallel runs.
- Keep the four existing integration branches and nested desktop/audio split
  as the baseline. Model the unit lane dependencies separately. The alternate
  CPU has a separate worker cache but shared fixtures still need proof of
  isolation. Record critical path, CPU and peak scratch use per comparison.
- At T/S/P boundaries share the evidence index and immutable input identities.
  A qualifying closure Full already satisfies a coincident file checkpoint.
  T497's 30-file exception does not apply to T498. Record Codex tool-call and
  polling overhead separately when available. Historical traces are incomplete.

No deletions, waived gates, altered concurrency or measured speedup in this
initial sample. P1 remains open for caller and assertion-level inventory.
