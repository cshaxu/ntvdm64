# S23 P79 host entry audit

Ordered file320: src/mvdm-host/softpc.new/obj.vdm/ntvdm.c.
Pinned XP blob c31ff248800686e36a844a8b2e7c65e26158c9fa.
[Raw identity and point evidence](s23-host-entry-points.json).

## Full-file conclusions

Mechanical diagnostic fragments are restored together to original retained
layout. The four original excluded branches remain; 268 matching original
lines preserve their diagnostic positions. Diagnostic positions do not justify
any functional difference.

- X06164: CpuEnvInit's original registry algorithm is retained. The explicit B
  header binds the native operations to the package NTVDM.REG overlay and
  admitted read-only native fallback. Removing it bypasses package values;
  src/compat/mvdm_shadow_registry.c provides the complete key open/enumerate/
  close lifecycle. It does not call an outer implementation. Relocating this
  binding to hidden forced includes would only conceal the same dependency.
- X06170: the existing prepare entry remains. F binds the monitor then invokes
  run_softpc/prepare and NtvdmActivateLifecycle before C CPU execution. The
  original main would conflict with product main and remove that lifecycle
  boundary. [P52 complete-chain review](s23-support-entry-review.md) remains
  applicable; original by-value argc and initialization algorithms remain.
- X06171: explicit NTAPI matches the included ntrtl.h DbgBreakPoint declaration
  under the actual x86 /Gd profile. Restoring cdecl changes the function ABI;
  changing all compilation defaults would affect unrelated original functions.
- X06175: restore the original explanatory comments and GetTickCount/size
  calculation. Omit only the assignment of the packed integer to TEB->Vdm,
  keeping an original-position blank. The worker binds this field through
  mvdm_monitor_bind_current_thread before run_softpc; dpmi32.h dereferences it
  for stack selectors, saved state and fault return addresses. Thus a packed
  kernel handshake cannot replace the pointer in this CCPU host. Delete the
  introduced MONITOR/#error wrapper entirely: this original span is unconditional
  and its residual stays counted, not disguised as an excluded branch.

All four residuals stay pending owner decision; original algorithms and ABI
consumers remain visible. No new storage, callback, queue or second state
machine. Guest code and binaries are unchanged.

## Local measurement and verification

Batch start17points/30lines; after restoring the unconditional span17/21;
after layout recovery4/8. Total -13points/-22lines. Raw17/44 becomes8/28.
Together with stubs.c, P79 is -21points/-28lines. Local global1340 files,
797 byte-identical,1007 nonerror-identical,333 different,2914points/40067lines.
Delivered remains318/429; local complete319-320 await cached build, dual
publication and mandatory Full320. Pending887; approved retains0. Cumulative
delivered reduction5360/6984; including unvalidated P79 candidates5381/7012.

## Final P79 delivery

Cached build0, dual26 hashes and Full32/32 passed on the final package.
[Receipt](s23-p79-result.json) supersedes local pending-delivery status above.
320/429 delivered; global2914points/40067lines; batch-21points/-28lines.
