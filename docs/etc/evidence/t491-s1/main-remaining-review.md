# T491 S1 P4 — remaining disposition reconciliation

This review follows P3 at d699c5976. It reuses valid existing contracts rather
than restarting the sixteen-item investigation or repeating unchanged tests.
It does not claim that every possible timing or device risk has been disproved.

## A-04 decision

Keep the production atomic event-take implementation. The acquire-read fast
path remains an unadmitted diagnostic candidate. Current c_main.c is byte-equal
to the source recorded in the existing conditional-disposition review; the
candidate has not entered the product by accident.

An empty acquire read avoids a locked operation but can observe before a later
raise. A nonempty read cannot consume ownership; the retained atomic take still
decides the winner. This is a local cost optimization, not a repair for the
separate quick-arm interval. Source interleaving preserves the event bit, while
actual supported-guest latency harm from that interval remains unproved.

The [existing study](event-empty-read.md) already records local savings,
contested-consumer contracts, a diagnostic product link, mixed Win31/Win95
measurements and the owner's stop direction. That direction requires a new
discriminating hypothesis before renewed measurements. There is no new such
evidence here. Do not add per-instruction checks, a state machine, or repeat the
same benchmark merely to obtain another favorable result. Heartbeat H1–H4 stays
rejected. No new patch or approval request is necessary for this disposition.

## Sixteen-item reconciliation

Six entries correspond to delivered implementation work, eight to explicit
nonimplementation/unchanged decisions, and two to contracts/acceptance. These
are checklist entries, not sixteen distinct patches; some share one change.

| Item | Current outcome | Evidence and boundary |
| --- | --- | --- |
| S-01 | Contract/identity foundation verified | [Integration](main-integration.md); exact package and version-scoped gate records retained. |
| S-02 | Adapter validation simplification delivered | [Thread review](thread-admission-review.md); original COM/spool speculation is not promoted to a product defect. |
| S-03 | Canonical per-page EMS lifetime delivered | [Production](canonical-ems-production.json), [reuse](ems-production-reuse.json); no whole-guest speedup inferred from semantic restoration. |
| S-04 | No quick-arm rewrite | [Interleaving](quick-arm-interleaving.md), [escape boundary](quick-escape-contract.json); no lost-bit claim, actual worst-case guest latency unproved. |
| S-05 | No generation state or speculative reentry repair | [Display contract](display-application-contract.json); controlled injection is not observed product reentry. |
| S-06 | H1–H4 excluded | [Owner decision](heartbeat-approval.md); not a dependency of other repairs. |
| D-01 | Direct owner lookup delivered | [Owner mapping](owner-mapping.md), [integration](main-integration.md); retired software-alias claims are not current architecture. |
| D-02 | Keep original VGA owner | [Display review](scalar-display-review.md); size equality does not preserve callback/layout side effects. |
| D-03 | Keep existing service responsibilities | [Timer contract](timer-service-contract.md); more calls also advance device state, not free speed. |
| A-01 | Native address restoration and two-adapter LTO delivered | [LTO](adapter-lto.json), [guest evidence](adapter-lto-guest.json); original CCPU stays O2 without GL. |
| A-02 | Native EMS backing delivered | [EMS production](canonical-ems-production.json); no duplicate alias index/cache. |
| A-03 | Current combined candidate not admitted | [Current guest decision](main-scalar-guest-decision.md); mixed/insufficient benefit, original production scalar path retained. |
| A-04 | No production change in this round | Existing study and decision above; not a proven guest-state fix. |
| A-05 | Bounded frontend validation simplification delivered | [Production receipt](display-validation-production.json); [original resize decision](resize-original-disposition.json) retains original predicate and rejects a geometry cache/whole-apply skip. |
| A-06 | No blanket deadline rewrite | [Service contract](timer-service-contract.md); any future specific consumer issue needs its own evidence and admitted patch. |
| V-01 | Integration acceptance retained with exact scope | [Full receipt](main-integration-result.json):36 distinct gates,26 final-package and10 initial-package unchanged-contract results. Later P2–P4 introduce no production changes. |

## Current-state checks

The [machine-readable reconciliation](main-remaining-review.json) records the
seven unchanged original-conditional source hashes, each gate's retained raw
receipt and current publication hashes. The initial merged Win95 control has
one failed baseline and one passing merged result; it is the merged result that
supports the retained gate, not both. Win95 exit1 is never relabelled normal0.

Git comparison from integration51fabe030 through this review has no changes in
src, tools/build, assets/release or assets/winnt.zip. P2 changes only the test
fixture's retired callback bindings; P3 changes evidence. Both publication
locations still match all26 formal package hashes. No new product Full is run:
unchanged accepted gates remain version-scoped, as required by the retry rule.

P3's two Win31 diagnostic timeouts and four Win95 incomplete-paint samples remain
explicit. The former were not reproduced by the later exit-trace run, but their
cause is unproved. The latter limit performance inference, not proof of a newly
isolated production fault. This reconciliation does not call them repaired or
erase them. No uniform whole-application speedup is claimed for T491.

No new production or mirror changes:0 points/0 lines. Existing global census
remains1417 non-guest files,878 byte-identical,1181 equal after exclusions,
236 different,1757 points/32632 lines. Current source and package invariants
are preserved. This report completes the current candidate-disposition review;
it is not itself an S/T closure record or permission to apply archived candidates.
