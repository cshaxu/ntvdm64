# W9XFAT performance and disk correctness, W9XLFN and DEM profiling

Historical scope. [T499 closed](m0-t499-closure.md) by owner direction with capacity expansion excluded.

## Required scope

This single candidate owns all three outcomes. Closure requires separate
evidence for each, even if their causes are unrelated.

1. Eliminate quadratic W9XFAT path lookup, repeated whole-volume rebuilds
   and redundant large copies while preserving live mappings and FAT consistency.
2. Establish why the WinMe C: sector read failed and resolve the failure.
3. Deliver separate per-operation performance measurements and bottleneck
   analysis for [W9XLFN](../../src/addon/win9x-drv/w9xlfn/README.md) and
   [DEM](../../src/mvdm-host/dos/dem/demdisp.c).

## W9XFAT baseline

Reduce the cost of directory-backed FAT16 sector transfers in
[w9xfat.c](../../src/addon/win9x-drv/w9xfat/dll/w9xfat.c). Preserve live
host folder changes, guest drive mappings and the private disk boundary.

At c04b874ed, transfer_sectors calls refresh even for one sector. Refresh
allocates a 4,943,688-byte candidate, copies the volume, scans the directory
tree, resizes cluster chains and copies back on success. For each entry,
scan_slot searches existing paths linearly. Matching N existing paths once
each in slot order takes N(N+1)/2 comparisons for a dense volume.

The x86 MSVC /O2 diagnostic timed three passes per size with existing
synthetic paths of the form drive C and relative path WINDOWS/SYSTEM/F0000001.DLL. Median lookup
times for 1,024, 2,048, 4,096 and 8,191 entries were 22.70, 101.87, 435.99
and 1,872.80 ms. These exclude enumeration, copying and sector I/O.
Reproduce the baseline at admission.

The WinMe trace also recorded a failed C BIOS 80h LBA 0 single-sector
read (AX 0201h, status 1) after the slow SCANREG interval. Diagnose it
separately, including refresh failure and error propagation. Do not assume
the same cause or claim the earlier registry check as potential savings.

## W9XFAT implementation review

1. Measure refresh calls, entries, path comparisons, bytes copied, allocation
   cost and latency by request type. Separate metadata and data transfers.
2. Compare minimal lookup designs against current case-insensitive matching,
   slot reuse, ordering, aliases and cluster identity. Remove quadratic
   matching. Check collisions and rename, deletion and recreation.
3. Determine which requests actually need directory state. Avoid unnecessary
   traversal and copying where equivalence is proven. For dependent reads,
   verify host changes between consecutive requests remain visible. Preserve
   rollback on enumeration, allocation and capacity failures. Bound memory
   and release all per-volume state on teardown.
4. Keep FAT-specific changes local to W9XFAT where possible. Apply the
   [mirror admission rules](../rules/EXECUTION.md) before any host adapter
   or mirror change. Keep the guest ABI and supported DOS disk behavior.
   Exclude changes to SCANREG, registry flags and startup policy.

## C: sector read investigation

Preserve the original failing request and volume state before optimizing.
Trace BIOS drive-to-volume selection, request validation, refresh, directory
enumeration, slot and cluster allocation, sector generation, guest buffer
transfer and returned status. Identify the first failing step and propagate
its cause through the SYS and DLL boundary in diagnostic evidence. Compare
a minimal working volume with the failing installation. If the optimized
MBR path bypasses refresh, exercise the old failure independently with a
request that still needs the directory tree.

## W9XLFN and DEM measurement

Inventory the guest operations and actual provider entry points. Trace
real-mode DOS and protected-mode Windows callers separately, including
open/create, read/write, seek, close, metadata and time queries, enumeration,
rename and delete where supported. Include successful and failed operations.

For each provider, operation, workload and phase report invocation count,
cumulative elapsed time, path conversion count and host filesystem call
count. Break down conversions by direction and host calls by API. Count
actual calls including retries. Distinguish observed zeros from missing
coverage. Correlate nested calls so inclusive and exclusive time and shared
backend calls can be reconciled without double counting.

Use controlled workloads with known operation counts and isolated real
guest runs. Separate startup before and after protected-mode entry, desktop
background work and steady-state file operations. Compare instrumented and
uninstrumented runs on matching inputs. Keep diagnostic accounting out of
the normal release path. Apply the same mirror admission rules to both
providers.

## Acceptance

- Extend the [native contract](../../test/addon/win9x-drv/w9xfat/dll/fat-addon-contract.c)
  with deterministic scaling checks, reference sector bytes, live mutations,
  failure and retry, multi-volume isolation and near-capacity cases.
- Compare cold and repeated MBR, VBR, FAT, directory and data requests,
  including single and multi-sector transfers. Report all samples, medians,
  variation, work counts, peak memory and any regressions on equal inputs.
  Demonstrate reduced work in the real transfer path as well as lookup alone.
- Reproduce and explain the failed WinMe C read with an isolated fixture.
  Fix a confirmed provider defect with a regression or document an expected
  refusal with a positive control. Never forward raw I/O to host disks.
- Deliver separate W9XLFN and DEM tables with all four metrics, reproducible
  inputs, raw samples, instrumentation overhead and coverage limits. Check
  counts against the controlled workloads and rank measured costs. Identify
  redundant conversions or repeated host calls with supporting traces, or
  record where no such cost was demonstrated. Aggregate process I/O counts
  and W9XFAT timings alone cannot satisfy this requirement.
- Validate isolated DOS and Windows 95, 98 and Me consumers, including
  Setup and installed-system use. Verify private boot writes and unchanged
  original media. Follow project delivery and cleanup rules at admission.
