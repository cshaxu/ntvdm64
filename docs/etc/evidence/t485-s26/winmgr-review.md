# S26 file97: winmgr.c

Source review complete; delivery pending P45. Non-error differences fall from
5 points/361 lines to 2 points/353 lines (-3/-8). There are no excluded arms.
Matching retained original code has zero diagnostic mapping mismatches.

XP object: efd422a0aea67e344381fca2a73b11bcb107b42f, fixed SP1 revision.
Original SHA256: 26eee81fc51e3e0b9aa26ea969a0a079bea87dbe6e47e8d96ccc780050848fd0.

## Implemented simplification

The file previously compiled twice: relationship functions and GetWindowBorders
had mutually selected local guards. It now compiles once. GetWindowBorders still
reads the same synchronous wow_default_current border input; the other retained
functions use the existing relationship and host metric providers. Removed the
second product object, second navigation fixture object and unused geometry
precompiled header. No algorithm, capture lifetime or state machine was added.
Removed redundant line resets and an extra EOF blank line. Original retained
function bodies, including border calculation, are unchanged.

## Remaining complete units

- Original lines19-314, FindNCHit: original XP performs nonclient geometry and
  caption-icon hit testing against its own USER window objects. Product callers
  in the default/control composition currently call wow_default_find_nc_hit.
  That provider validates and retains the exact borrowed host window, brackets
  the synchronous native call and invokes DefWindowProcW(WM_NCHITTEST), not a
  recursive SendMessage. The native USER owns the actual frame and hit regions.
  Restoring only this unit compiles, but its object has an unresolved
  __HasCaptionIcon@4; the repository has only the original declaration, no other
  implementation. This is a coupled boundary, not evidence that unused code
  should normally be deleted.
- Original lines746-797, _HasCaptionIcon: reads XP's private icon properties,
  generic kernel icon identities and class icon object identity. Restoring both
  complete original units under the actual product compiler parameters fails
  on atomIconSmProp, atomIconProp, hIconSmWindows and hIcoWindows. Those are not
  omitted scalar values that can safely be zero initialized: the original
  algorithm distinguishes generic native icons from per-window/private class
  objects, including HMObjectFromHandle comparisons. Modern HWND ownership is
  not the XP kernel property/object domain. Providing a parallel private USER
  icon store merely to compile the code would duplicate ownership and would
  still not supply the modern window's real nonclient policy.

Thus the current two complete-unit omissions remain pending owner disposition.
This does not assert an XP defect. Header declarations alone or a copied private
layout cannot supply the missing native kernel object identity. The existing
single public API boundary remains the smaller valid implementation.

## Evidence and validation

build/t485-s26/p45 contains original/before bytes; winmgr-original-units compiler
trial (exit2, missing private icon fields); winmgr-find-only trial (exit0 and
unresolved-symbol dump); unified product-profile trial (exit0); final
winmgr-line-mapping.json (no errors) and winmgr-census3. Bounded trials are not
final product validation. P45 cached build, publication and related navigation,
view, drawing and text checks are required before delivery. Guest unchanged.

P45 delivery: cached full build, dual publication (26 hashes), six related control fixtures and real SOL Options passed. [Receipt](p45-result.json). Earlier pending statements above describe review-time state.
