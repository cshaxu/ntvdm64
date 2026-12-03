# T485 S27 final reconciliation

Owner admission on 2026-12-03 expands the final check to every remaining mirror
difference, guest source/binary correspondence, assets/tools content and
references, and ledger consistency. S26 closure is preserved; prior approval
is disposition evidence, not proof that an adaptation remains necessary.

## Procedure and scope

1. Freeze current Git identity, source hashes, raw-byte diff census, published
   manifests and unrelated working changes. Compare tracked scope with the
   existing S22 register; do not allocate replacement IDs from scanner output.
2. Review every residual file in existing component order: mvdm-host,
   non-mvdm, mvdm-guest; within each, DIR path order and original line order.
   Reuse concrete valid compiler/ABI/runtime evidence after checking current
   providers and consumers. Restore harmless omissions; no artificial guards,
   no complexity moved to shims, no exemption for unused code or #line.
3. Verify all guest source objects against pinned XP SP1. Binary correspondence
   means authenticated original media, matching role/ABI and archive/deployment
   identities, not equality of source text to executable bytes. Preserve the
   approved SP3 Professional binary selection and specifically approved inputs.
   Do not modify or rebuild original guest binaries.
4. Check assets and each tools directory in DIR order: declared materials,
   actual publication, source provenance, copies/configuration references,
   installation/uninstallation/rollback, and tests against actual inputs.
   Preserve concurrent work; classify moving side-session inputs separately.
5. Reconcile S22 files/points/pending records with actual code and all earlier
   T485 outcomes. Record approved residuals and functional boundaries, distinguish
   historical corrections from source reductions and baseline/scope changes.

## Delivery and completion

Whole-file/coupled changes precede build. Substantive product batches use cached
full build, dual publication, targeted tests, commit and push. Test/tool-only
changes exercise affected code. Full follows the production-file and S-closure
rules; unchanged final-package evidence is reusable, not rerun without reason.
Existing S26 P47 Full33/33 is prior verified evidence, not automatic acceptance
of subsequent side-session changes. Final closure requires no unresolved
investigation, complete identity/ledger reconciliation and owner disposition
where required. T485 closure follows a requirement-by-requirement review.

## Admission checkpoint

Prior accepted baseline: 98b969526 (S26 closure); product P47 bfd82cade.
Prior non-guest census: 1407 files,869 byte-identical,1170 identical after
evidenced original #error exclusions,237 differing,1809points/33096lines.
Guest scope:1746 files. Fresh whole-tree census under build/t485-s27/admission-census confirms these
totals and all3153 registered identities/scales, with no unmatched exclusions.
Guest1746/1746 byte-identical. Semantic residual review:6/237 files,30/1809points
complete;231files remain. No product change at admission.

Initial archive scan finds75 files and no missing static NE modules. The
manifest has74 ordinary entries and one archive_only GRAFTABL.COM entry;
the latter is already approved and must be included in coverage checks.
Source and publication provenance for preserved-baseline entries remains to
be checked; archive hash agreement alone does not establish XP provenance.

Existing S22 registers remain the sole difference ledger. This record tracks
execution and evidence only; generated scanner IDs must never replace them.


## First file: dbgdll.c

DIR position1/237: src/mvdm-host/dbgdll/dbgdll.c, X00001-X00003.
Before/after3points/6lines; delta0/0; cumulative recovery0/0.
The entire source hash still matches the S23 failed /Gz experiment input.
Current dbg.c calls both notification functions through WINAPI pointers;
current ntvdmd target binds DbgDllInitialize@12 and imports the CCPU worker ABI.
Restoring the annotations alone breaks the required stdcall boundary. Applying
/Gz throughout the DLL instead produced real _setFS@4/_setGS@4 link failures;
those providers use cdecl, so export-name aliases are not a stack-cleanup fix.
The original experiment and current consumers support the same three minimal
annotations without additional adapters. Existing owner-approved retention
stands after this recheck; no new approval or repeated product build is needed.
No #error/#line or product modification. The next file is dbgdll/excptn.c.

[Admission receipt](admission-result.json) freezes census/proof hashes. Archive
coverage includes both manifest arrays:75/75 match in length/hash. This is a
completed identity check, not yet all75 entries' source provenance/role review.


## Second file: excptn.c

DIR position2/237, X00004-X00023;20points/66lines unchanged, delta0/0.
All20 raw XP differences inspected. The first19 replace px86 register fields
with existing live CCPU accessors, preserving low/high word composition;
FS/GS use actual segment loads. Current non-MONITOR stubs.c still returns0
from getIntelRegistersPointer, assigned to px86 at DLL attachment. Restoring
these field accesses would dereference that null pointer. Copying a register
snapshot would introduce synchronization and omit segment-load semantics.
The final WINAPI annotation matches dbg.c's BOOL(WINAPI*)(ULONG) caller.
This confirms the existing [complete review](../t485-s1/s23-excptn-review.md)
against current source rather than merely inheriting approval. No original
#error/#line changes, no new state or product modification. No new runtime
coverage is claimed for second-chance fault paths; static provider/ABI evidence
establishes necessity. Next file: dbgdll/module.c. Total2/237files and23/1809
points checked; cumulative recovery0points/0lines, global1809/33096 unchanged.

[P2 review](p2-review.md) and [receipt](p2-result.json) continue files3-6 and record preliminary deployment mismatches for classification.


## Owner clarification: first-principles necessity

Compilation/tests are corroborating evidence, not the definition of necessity.
Reconstruct original semantics and synchronization before judging the modern
host boundary. Check branch/ABI/caller/test assumptions, and repair an incorrect
local premise rather than preserve a diff solely to keep current tests green.
The first6 files have source/ABI rechecks recorded, but those checks must not
be read as a blanket proof that every surrounding design is irreducible.
The active cmdexec review specifically reopens the assumption that crossing a
native thread alone requires guest snapshots: trace actual data lifetime,
original reentry ordering and CPU mapping before concluding. Capture state
requiring finish/abort is not independent proof that capture is necessary.
No source or test expectation has been changed on that assumption.


### cmdexec first-principles correction, in progress

GetVDMAddr's non-MONITOR implementation calls Sim32pGetVDMPointer, which
calls c_GetLinAdd. c_GetLinAdd resolves the starting guest byte to physical
backing memory (with xtrn2phy when paging is enabled); it does not create an
expiring lease. Accordingly X00045/X00053's old expired-mapping explanation
is withdrawn as independent proof. Raw host pointer validity and contiguous
logical range accessibility are distinct questions.

Original cmdExec32 starts a host thread then waits in GetNextVDMCommand;
cmdCreateProcess increments the reentry count through a dedicated request,
converts inputs and creates a suspended child before resuming it. Cross-thread
execution alone therefore does not prove early mutation or expiry. Trace the
actual command-delivery ownership and paging guarantees before deciding how
much capture is necessary. Snapshot cleanup requirements are consequences of
that design, not independent reasons to preserve it. The file remains under
review; completion stays6/237, not7. No product/source change or runtime claim.

[P4 cmdexec review](cmdexec-first-principles.md) and [receipt](p4-result.json): delivered7/237files,45initial points; cumulative reduction3points/8lines. Current global1806points/33088lines. Next cmdkeyb.c.

[P5 files8-10](p5-review.md) and [receipt](p5-result.json):10/237reviewed,54initial points; unchanged product, global1806/33088. Next demgset.c.
