# S23 P36: CVIDC CPU interface header

Ordered file135: src/mvdm-host/softpc.new/base/cvidc/cpu4gen.h.
Fixed XP SP1 object a5051d0914302d6e67145586e53ca33f9a90194e, from pinned
a2f6d7c93aa4f11efc51147566d5961c59a8ef89. Initial points X01537-X01745.
Nonerror difference209points/209lines becomes0/0; original raw difference
418points/627lines is measured independently from the excluded-body changes.

All209 nonexcluded insertions are diagnostic line directives. None is an
instruction implementation, ABI repair or modern-system boundary. No concrete
functional necessity supports retaining them. Restore the complete original
nonexcluded file layout rather than selectively retaining only called entries.
Keep all original CPU vector declarations, macros, conditions and unused members.
Preserve the209 already-proved error directives in their original arms; use
original vacant line positions within excluded bodies to maintain mapping.
No new exclusion condition, provider, shim, state machine or dependency appears.

The build-owned proof requires the preceding source hash, reads the pinned Git
blob, compares every nonexcluded original byte and position, and verifies
unchanged meaningful selected source and error-directive set. There is no
remaining nonerror adaptation or omission and no new pending decision.

## Actual consumers and verification

tools/build/worker/generated.cmake supplies this file to ntvdm-cvidc, marks it
as a configure dependency, reads cvidc_cpu_binding.inc and derives provider
symbols. The original inc/cpu4.h also includes cpu4gen.h. Thus absence of direct
compilation is not a reason to delete or ignore the source. Record before/after
hashes of the generated production binding, run cached full product build,
publish both destinations and verify all26 hashes, then run the existing real
CCPU CVIDC vector-binding fixture. No new test implementation is introduced.
The final receipt records actual results and source/package identities.

The fixture tests its explicit vector/SAS boundary assertions, not every VGA
mode or guest application. This is a formatting/layout restoration with selected
source unchanged. P34 Full28/28 remains prior evidence; the next mandatory Full
checkpoint is140 files. Original guest sources and binaries remain unchanged.
