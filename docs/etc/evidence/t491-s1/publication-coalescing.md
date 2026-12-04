# Publication dirty-notification coalescing

## Ownership and change

Baseline99dd273f5. This zero-mirror adaptation change addresses the S-05/D-03 display publication boundary, not original VGA mode selection. src/compat/publication.c already owns source_pending under its critical section. Repeated signal calls previously rewrote TRUE and invoked SetEvent every time, although only one pending capture is retained. Signal now changes/wakes only on FALSE-to-TRUE. No generation, cache, manager, lock or state field is added.

Inspection also exposed a correctness gap in the public offer-plus-capture combination: publish_thread reset changed, claimed a copied pending frame, and left source_pending TRUE without a wake. Both inputs had been accepted but the source capture could remain stranded until another producer notification or retirement. When claiming a copied frame the publisher now rearms changed if source_pending remains. The existing cadence still applies before the next frame. Production graphics uses the source-capture path and text uses copied offers; the mixed-mode counterexample proves the publisher API contract, not occurrence in the measured desktop workload.

## Exact workload and evidence

[Five alternating paired results](publication-coalescing-results.json), [benchmark](publication-coalescing-bench.c.txt), [build command](publication-coalescing-build.cmd.txt). Both compile full publisher source with MSVC x86 /MT /O2. A counted SetEvent wrapper calls the real API. The test holds the actual publisher critical section so the consumer cannot consume the dirty epoch during1000000 producer calls; the lock is recursively acquired by each call. This deliberately isolates notification work, not normal thread scheduling or guest rendering. It then queues a copied frame, releases the lock and requires both the copied frame and source capture without another producer call. Baseline failed that two-input completion in5/5 runs (one send); candidate passed5/5 (two sends). The1s failure-observation timeout is excluded from notification-loop timing.

Baseline median529.3095ms [517.6254,541.8235]; candidate22.7894ms [22.6948,24.4077]. No end-to-end acceleration is claimed.

## Cost and complexity

For N signals and E newly dirtied epochs, signal calls and critical-section enter/leave remain N. Native SetEvent calls decrease from N to E while active; the controlled N=1000000,E=1 run measures1000000 to1. Inactive signals perform no SetEvent in either version. Source-pending stores likewise decrease from N to E, at the cost of one boolean branch per valid signal. Overall CPU work remains O(N); wake API work changes from O(N) to O(E), O(1) when the whole burst is coalesced. Added persistent and temporary storage:0; allocations unchanged. A workload where every signal is consumed before the next has E=N, so no wake reduction and an extra branch; its elapsed-time cost is not yet measured. Mixed copied/source pending work adds one necessary SetEvent per copied-frame claim with source still pending; this is the cost of fixing stranded capture.

Production delta: one B adaptation file +3/-1, two changed semantic locations; no mirror files, points or lines changed. External ABI and source/callback ownership are unchanged.

## Verification and remaining acceptance

The permanent publication_dirty_epoch_fixture includes actual production source with only SetEvent counted, asserts one wake for a million calls and delivery of both inputs. It is registered in the normal fixture build entry. Existing console graphics publication tests cover paint batching, deferred palette, repeated invalidation and final drain. Results are recorded after their runs finish. Full product/delivery and actual guest acceptance remain part of V-01; this local result does not satisfy them.

Verified: [actual-source fixture results and identities](publication-coalescing-verification.json). New dirty-epoch fixture passed5/5; the graphics-source fixture passed batching,200 invalidations and palette-late cases. The shared publisher fixture passed latest-of200,20ms cadence, idle/no-submit, explicit repeat, palette-only changes, deferred capture, forced drain, resume, sticky send failure and50 stop/join cycles with no handle leaks. Commands used the normal tools/build-fixtures.cmd x86 targets publication-dirty-epoch, console-graphics-publication and software-video-publisher. The first new-target invocation failed because the target was not yet in the CMD allowlist; after registration, the normal build passed. This was build admission, not a failed runtime contract.

The permanent fixture process times include startup/scheduling/teardown (one first-run2015ms outlier); notification-loop timings are separately recorded. No total-process time is substituted for operation latency. For reproducing diagnostic A/B, materialize baseline.c from99dd273f5:src/compat/publication.c and candidate.c from this repair's source, then use the retained benchmark/build command with paths adjusted to the independent checkout.
