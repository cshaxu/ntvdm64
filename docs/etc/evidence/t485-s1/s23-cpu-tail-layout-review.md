# S23 P34: CPU tail layout files126-130

Fixed reference: raw XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Continue the existing DIR order; original guest sources and binaries unchanged.

| File | IDs | Before points/lines | After | Restored unit |
| --- | --- | --- | --- | --- |
| shrd.c | X01358 | 1/1 | 0/0 | Original shift implementation layout |
| sidt.c | X01359-X01360 | 2/2 | 0/0 | Both descriptor-table store entrypoint layouts |
| wbinvd.c | X01361 | 1/1 | 0/0 | Original selected cache instruction layout |
| xadd.c | X01362 | 1/1 | 0/0 | Original selected arithmetic instruction layout |
| zfrsrvd.c | X01363-X01364 | 2/2 | 0/0 | Original retained floating-point implementation layout |

All seven differences are standalone numeric line directives. They do not
repair instruction behavior, declare a modern ABI or provide a host integration
boundary. Diagnostic mapping alone cannot justify retaining them. Restore each
entire original nonexcluded layout, leaving existing proved error directives
under their original conditional framework. Original positions are preserved
with blank slots inside already-excluded bodies, without restoring unsupported
SPC486/SFELLOW execution or introducing an exclusion condition.

The per-file build-owned proofs read pinned original Git object bytes, require
the prior census hash, and compare every original nonexcluded byte and line
position. Meaningful selected source and the set of error directives are
unchanged. No unused declaration/function is deleted, algorithm moved, shim
added or alternative state machine introduced. The much larger excluded-body
raw diff remains independently reported, not concealed as functional recovery.

There are no remaining nonerror adaptations or omissions in these five files,
and no new pending decision. This does not certify every original instruction
algorithm against every possible guest; it proves the admitted mirror-layout
restoration and preserves the selected production behavior.

At130 complete files run cached full build, dual publication/hash verification,
existing FPU/layout targeted checks and Full against the final package, then
commit/push. Use the existing owned Win95 input and preserve its accepted exit1
boundary. A failed unchanged gate is retried alone with unexecuted gates;
retain earlier passing evidence and all failed attempts. The final receipt
contains actual per-file raw/nonerror deltas, global counts, source/package
hashes and delivery results. Audit completion does not itself prove delivery.
