# T485 S22 closure

The fresh XP mirror census and ordered register are complete.
[Method and register links](s22-census-method.md),
[delivery receipt](s22-final-result.json).

Fixed XP objects resolve all1340 non-guest mirror files and1746 guest originals.
The two component README registers are explicitly metadata. Guest originals
are all byte-exact. Non-guest counts are801 byte-identical,812 identical after
valid branch exclusions,528 different,8202points/45664lines. No mirror source
changed. The previous8192/45674 becomes8202/45664 by metric reconciliation,
not code growth. All20 changed metric rows retain before/after evidence.

The existing census tool now covers all tracked mirror file types, raw Git
objects, validated branch masks, byte-sensitive diffs and deterministic
component/DIR/line order. Current hashes and baseline objects are recorded.
New local guards cannot hide original unconditional omissions. Original
diagnostic errors remain source. One stale nt_event.c CSV row is reconciled
with its already delivered S16 P10 change. Pending decisions start empty;
8202 semantic review points remain unreviewed for S23/S24, not approved.

Self-review: source reads are pinned and read-only, output requires a fresh
build-owned directory, no original code is mutated, and no source/build/runtime
dependency is introduced. Pairing aliases affect only exclusion matching;
changed condition guards and line directives remain measured. This lexical
inventory does not certify necessity, runtime correctness or final minimality.

Delivery uses the unchanged runtime2 package from S21: cached build exit0,
dual26 publication hashes and Full28/28. Fresh hash and unchanged-input checks
are recorded in the receipt. The owner's no-unchanged-Full-repeat rule forbids
repeating that complete suite; only the new census and documentation checks
are run in S22. The commit containing this record delivers S22 and admits S23.
T485 remains active through semantic minimization and S25 reconciliation.
