# Files63-66: EDIT original line positions

Four consecutive frozen-DIR files contain only diagnostic marker differences
outside their existing original error exclusions. Reuse the census conditional
arm parser to verify exact original guards and boundaries. Restore original
body heights with the existing #error and otherwise blank lines, then remove
the redundant #line directives. Compare every selected byte before writing;
no original algorithm, declaration, ABI, conditional or provider is changed.

| File / original blob | IDs restored | Nonerror before/after | Raw before/after | Original nonblank line checks |
| --- | --- | --- | --- | --- |
| editml.c /283d14308cd14c1a7896761b6f011b6894ab7ee0 |X07761-X07766|6/6 ->0/0|12/41 ->8/54|3687|
| editsl.c /2cbfe5583d5c8630cf4217239e53495b130bc24b |X07767-X07769|3/3 ->0/0|6/32 ->6/46|2453|
| edmlrare.c /bb891ff0a83c083b66da2c3b8814ba52790a65d7 |X07770-X07774|5/5 ->0/0|8/32 ->5/44|497|
| edslrare.c /46fb00a8ca54a7f43bacc8b43080275e53892116 |X07775-X07776|2/2 ->0/0|3/9 ->2/10|154|

The original paths are Source/XPSP1/NT/windows/core/ntuser/client followed
by each filename. The pinned XP SP1 commit is unchanged. LF/EOF match all
four originals; all logical-line checks pass. The six/three/three/one original
error arms remain, with no unresolved pairing. edmlrare's FE_SB/KOREA nesting
is preserved exactly; only the actual error-arm body is masked, not the
surrounding selected else branch.

All four files become only-error different, not byte-identical. Raw-byte
line increases reflect restored excluded-body heights and are explicitly
shown above, not misreported as byte equality. No retained functional point
or new pending decision remains. Sixteen whole restorations are verified in [P27](p27-result.json).

Evidence is build/t485-s26/p27: exact original blobs, restore-*.py using
the existing parser, *-line-map.json, and final-census. No Full run is claimed; the final package passed the targeted controls and SOL Options tests.
