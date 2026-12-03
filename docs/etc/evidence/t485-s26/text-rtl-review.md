# S26 file95: rtl/text.c

Source review complete; mechanical restoration awaits batch delivery.
Nonexcluded2points/3lines ->1point/2lines (-1/-1).
One original _USERK_ excluded arm retains its condition and #error. Restoring
its original extent removes the redundant line73 reset; matching original
code diagnostic mappings have0 errors. The complete original client
PSMGetTextExtent body is unchanged, including stack/heap threshold, prefix
removal, allocation failure and historical TRUE return after GDI measurement.

Only the explicit precompiled-interface include and its mapping remain.
tools/build/wow32/units.cmake compiles this as its own translation unit with
text-measure/precomp.h. That interface supplies the SDK types, original /Gz
prefix-function declaration and existing allocation/GDI leaves. The original
file assumes the enclosing USER precompiled environment; omitting the include
does not supply those types or declarations. No function is omitted from the
active original branch, and moving this interface into another shim does not
reduce the integration requirement. Residual pending owner disposition.

The existing wow_text_measure_failure_fixture compiles the real original
measurement/prefix bodies and checks254/255/256-character boundaries, failed
allocation, output zeroing, prefix removal and allocation/free pairing. It
also preserves the original return convention when the instrumented GDI
leaf returns FALSE. This is coverage inspection, not a new execution claim.

Evidence: build/t485-s26/p45/text.original.c, text.before.c,
text-mechanical-check.json and text-census. Original guest unchanged.

P45 delivery: cached full build, dual publication (26 hashes), six related control fixtures and real SOL Options passed. [Receipt](p45-result.json). Earlier pending statements above describe review-time state.
