# S23 P78 SIM32 ongoing audit

Whole-file source review is complete locally; final build/publication and
runtime verification remain pending. [Local point proof](s23-host-sim32-points.json).

Pinned XP blob c2582be9168102ddf2045a091cec57b48ab460a7. Initial34points/104lines;
local14/81 after mechanical restoration, reduction20/23. Four original error
branches and all selected nonblank/non-line-directive text remain unchanged;
368 matched original lines map correctly. Raw34/212 to27/263, including
excluded-body blank padding. No original function/body removed in this batch.

The regular per-file helper initially rejected the local non-CCPU error guard.
The maintained inventory already explicitly counts this project-added guard
and all omitted unconditional XP bytes. The build-owned helper now implements
that same nonexclusion rule; no mask or global baseline changed. The34/104
entry count agrees with the ledger. VdmFlushCache is not an original error
exclusion and cannot disappear from the audit merely because it contains error.

## Investigation and final local dispositions

- Added CPU40 descriptor/paging headers and direct CPU40 type/functions:
  inspect original CPU30 versus selected CPU40 ownership and current consumers.
- Sim32FlushVDMPointer optional overwrite slot: original sascdef initializes
  the slot null; ev_glue later binds c_sas_overwrite_memory. Distinguish valid
  pre-video calls from post-initialization callers before changing the guard.
- VdmMapFlat WINAPI, allocation/mode/selector/paging validation: existing
  live VDD ABI and BIOS mapping fixtures provide concrete evidence to review.
- VdmFlushCache unconditional XP block: old S7 rationale cites lack of a
  translated cache and potential device-visible zero writes. Current direct
  production caller found in dpmiselr.c264 requests8bytes of LDT memory.
  The old rationale alone is insufficient to establish that this caller
  requires deleting the original zero/restore loop. The selected c_sas_store
  calls bios_write_byte; c_sas_stores loops through that same linear-address
  service. Both slots are statically initialized in sascdef.c. Restore the
  complete unconditional XP body and remove the added non-CCPU error guard.
  The current direct production caller supplies8bytes, so the optional large
  translated-cache slot is not reached by it. No new guard is added on
  hypothetical grounds. Extend the existing actual CCPU BIOS fixture with
  protected-mode descriptor and nonidentity-paged8byte preservation checks.
- host_sas_init failure: compare original exit with current worker lifecycle
  owner and failure-return consumer, not merely the current adapter's needs.

References: docs/etc/evidence/t485-h-repair/s7-p12-sim32.md and historical
artifacts/mvdm-audit/t483-remaining-reaudit/r1242-r1248-sim32-review.json.
Those historical verdicts are inputs, not automatic retention approval.
The old whole-flush deletion decision is withdrawn. The restored block is
byte-identical to XP, including comments, buffer loop and large-size branch.
No replacement algorithm, queue or guest change is introduced.

The13 remaining points are individually mapped in the JSON necessity table:
selected CPU40 types/functions and their explicit headers; the existing optional
pre-video overwrite slot; WINAPI export shape; checked host VDD mapping; and
the existing session termination escape. The original CPU30 descriptor provider
cannot supply the selected CPU40 ABI. The existing BIOS fixture validates
absent pages, permissions, overflow, released allocations and both conversion
entrypoints. Existing product compile controls document unavailable CPU30
declarations and WINAPI C2373. Session escape is armed before host startup;
compat termination calls host_applClose before returning through that escape.
Direct CRT exit bypasses that current worker cleanup contract. None of these
boundaries introduces a new outer dependency. All remain pending owner decision,
not approved merely because they have been minimized. Final verification of
this source, including real DPMI execution, is still required.

Final local SIM32 is13points/38lines, reduction21points/66lines. This includes
restoring X06138 entirely; the initial20point/23line layout step is not counted
twice. Current whole batch: reduction50points/95lines; global2935points/40095lines,
1340files/797byte-identical/1007nonerror-identical/333different.
Cumulative local reduction5360/6984; delivered remains5310/6889 and313/429.
Five complete local files. Resolved initial points6161/7321;1160 unreviewed.
Pending881; approved retains0. No batch build/publication yet.

## P78 delivery

Cached full build, dual26 publication, Product8, actual CCPU BIOS125/0,
high-linear/callback and actual packed-painter checks passed. NESticle rendered
its actual menu and responded to Escape. [Receipt](s23-p78-result.json).
This supersedes the local pending-verification status above; prior source
review figures remain step-scoped, not extra delivery totals.
Batch-50points/-95lines; global1340/797byte-identical/1007nonerror-identical/
333different,2935points/40095lines.318/429 delivered,6161/7321 examined,
1160remaining; pending881. Cumulative reduction5360/6984. Full310,next320.
