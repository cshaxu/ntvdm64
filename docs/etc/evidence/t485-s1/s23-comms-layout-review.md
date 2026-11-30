# S23 P35: communication source layout

Fixed reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git blobs.
Ordered files131-134; no guest changes or rebuild.

| File | Initial IDs | Before points/lines | After | Disposition |
| --- | --- | --- | --- | --- |
| com.c | X01365-X01479 | 115/115 | 0/0 | Restore original nonexcluded UART code and layout |
| printer.c | X01480-X01523 | 44/44 | 0/0 | Restore original nonexcluded parallel-port code and layout |
| printer_.c | X01524-X01531 | 8/8 | 1/1 | Seven directives removed; empty original NEC arm boundary pending |
| rs232_io.c | X01532-X01536 | 5/5 | 0/0 | Restore original nonexcluded serial BIOS code and layout |

The removed differences are standalone numeric line directives, not functional
repairs or modern ABI bindings. They are eliminated in complete-file passes.
Pinned original bytes are recovered outside the already-proved exclusions;
unused original declarations and algorithms remain. Existing error directives
retain their original conditional frameworks. Blank slots inside excluded
bodies preserve original positions without introducing new exclusion guards.
Build-owned per-file proofs assert unchanged meaningful source and error sets.
These changes neither implement nor remove UART/printer behavior.

## Empty original arm: X01524

The original printer_.c starts with an empty NEC_98 arm and an else containing
the retained implementation. The project requires the error directive to remain
inside that original arm. Unlike a nonempty excluded body, its original body
has no line slot for this directive. A generic fixed-position restoration was
rejected by its length assertion before writing the file. The final candidate
retains this error plus one reset after the else, and restores all other
nonexcluded original bytes and logical positions. No new condition is added.

This is explicitly a conflict between preserving the mandated empty-arm error
and exact diagnostic mapping, not evidence of a UART/printer functional defect
or evidence that original executable code is invalid. Merely removing the reset
does not change execution; it violates the separate mapping requirement. Moving
it before the guard would retain the same difference; placing it inside the
unselected arm cannot affect the selected arm. Restoring the original empty arm
would remove the mandated error protection. No additional source adaptation is
introduced to conceal this conflict. Keep this single residual pending owner
decision, not approved retention on diagnostic-line grounds. The other seven
line differences are fully restored, not deferred with this residual.

## Verification scope

Run cached full product build, dual publication/hash checks, and the existing
real Win31 enhanced startup/fullscreen/normal-exit path on the final package.
That path exercises startup with the current serial configuration; it is not
proof of physical UART or printer hardware behavior. Original selected source
equivalence is the direct evidence for this formatting-only change. No new
fixture or second implementation is needed. P34 Full28/28 remains prior evidence;
P35 does not claim a new Full run. The final receipt records measured raw and
nonerror deltas, source/package identities and actual test results.
