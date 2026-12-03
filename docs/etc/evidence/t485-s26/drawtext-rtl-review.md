# S26 file93: rtl/drawtext.c

Source review complete; mechanical changes await the next substantive batch.
XP blob0e96779bab9c64ac44fad85d6a597ab021247659.
Nonexcluded17points/20lines ->2points/4lines (-15/-16).
Raw26points/254lines includes16 original excluded arms, all matched; no new
exclusion condition. Restored original arm extents remove16 redundant resets;
one reset was part of the retained functional point. Mapping mismatches0.
All active original text layout, ellipsis, prefix and line-break bodies remain.

The first residual is the explicit drawing precompiled-interface include and
its original diagnostic mapping. The original file assumes USER compilation
context; the current standalone translation unit needs its declared native
GDI, text, client-context and resource providers.

The other residual is original line1194, SYSTEM_FONT charset acquisition.
Actual product-profile restoration compiles0, so compilation failure is not
claimed. Its object refers to the original global ghdcBits2. clglobal.c retains
that zero-initialized HDC definition; the current source contains no assignment
to that global. Other bitmap/state-drawing contexts use different scoped DCs
through their own interface macros, not this global. Therefore raw restoration
would query a null DC rather than the original system-font DC.

The actual provider wow_edit_capture_context creates a compatible DC, selects
SYSTEM_FONT, calls the existing native GdiGetCharDimensions with TEXTMETRICW,
restores the selected object and deletes the DC. Failed measurement prevents
publishing the context. The original DrawText system-font fallback already
uses this captured tmSysFont for height/width/overhang. Reading its tmCharSet
uses the same measured font without retaining a DC or adding another state
owner. Substituting the incoming drawing DC is not equivalent on the original
fallback path where that DC's selected font is unusable. The one-line captured
charset expression remains pending owner disposition.

Evidence: build/t485-s26/p45 original/before bytes, register-before.json,
mechanical-check.json, candidate1-census, original-charset.log/exit and
original-charset-symbols.txt. No guest changes or fresh runtime claim.

P45 delivery: cached full build, dual publication (26 hashes), six related control fixtures and real SOL Options passed. [Receipt](p45-result.json). Earlier pending statements above describe review-time state.
