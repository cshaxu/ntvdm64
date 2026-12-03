# S26 file96: userrtl.h

Source review complete;6points/15lines ->3points/11lines (-3/-4).
Four original excluded arms retain their conditions and #error; restored
extents remove four redundant resets. Matching code mappings have0 errors.
No original active declaration or GDI alias was removed in this batch.

## Residuals

- Original line29: finite user.h declarations and direct host-pointer rebasing
  replace the complete native USER client precompiled environment. Original
  client/usercli.h rebasing uses kernel desktop pSelf and gHighestUserAddress.
  Current consumers traverse already borrowed host WND links; these are not
  kernel desktop addresses. Applying a second native desktop relocation to
  those objects would violate the existing page-domain ownership. The four
  direct macros express that boundary; no new copy or registry is introduced.
- Original line32: w32p.h is the private win32k driver header, not a public GDI
  declaration set. Its original inline thread locks access kernel W32THREAD
  ptlW32 and invoke kernel thread providers including PsGetThreadWin32Thread.
  The actual user-mode help compilation cannot use those kernel objects.
  Restoring the pinned header gives W32THREAD/W32PROCESS/W32PID conflicts and
  missing kernel lock fields. Required public drawing declarations already
  remain in the original client arm below; no omitted drawing body is justified
  by this header decision.
- Original line34: the private ntuser.h syscall surface needs internal command,
  window-info and thread-state contracts. Actual help compilation fails on
  those declarations. The borrowed WND interfaces used by this unit are the
  existing typed native boundaries, not direct XP win32k service invocations.
  Restoring the whole kernel/client environment would require changing those
  ownership boundaries; duplicating it merely to retain the include is not a
  smaller implementation. This remains a specific header-integration residual,
  not permission to delete unrelated original functions or declarations.

The original client precomp.h was read from the fixed XP object. Its ntosp.h,
bugcodes.h, internal arc.h/arccodes.h and profiles.h dependencies were fetched
as original bytes for bounded trials. The initial missing-header failures are
not the retained evidence: after supplying those dependencies the actual
profile fails on ARC/kernel contract types. No product source was changed by
these trials. This does not claim that the original native USER build is broken.

Evidence: build/t485-s26/p45/userrtl.original.c, userrtl.before.c,
userrtl-mechanical-check.json, userrtl-census, help-{ntuser,w32p}.log and
help-client-direct-deps3.log. The earlier client-deps wrapper accidentally
overwrote the two initial exit-marker files; rely on the preserved compiler
diagnostics, not those markers. Later client-deps2/3 wrappers record only
their own exit. All three residuals remain pending owner disposition.

The paired help/navigation fixture covers direct parent/owner traversal.
Final batch build and targeted verification remain pending; guest unchanged.

P45 delivery: cached full build, dual publication (26 hashes), six related control fixtures and real SOL Options passed. [Receipt](p45-result.json). Earlier pending statements above describe review-time state.
