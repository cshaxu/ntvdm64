# S23 P33: thread header and return instructions files121-125

Reference: raw XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 objects.
Follow the existing DIR order. Do not rebuild or modify original guest.

| File | IDs | Before points/lines | After | Disposition |
| --- | --- | --- | --- | --- |
| ntthread.h | X01351 | 1/3 | 1/3 | Two real boundary prototypes and shared completion code |
| out.c | X01352 | 1/1 | 0/0 | Restore original nonexcluded layout |
| ret.c | X01353-X01354 | 2/3 | 1/2 | Restore layout; minimal stack-width repair pending |
| sgdt.c | X01355-X01356 | 2/2 | 0/0 | Restore original nonexcluded layout |
| shld.c | X01357 | 1/1 | 0/0 | Restore original nonexcluded layout |

## X01351: declaration contract

The [preceding complete thread-provider review](s23-vector-thread-review.md)
establishes why abnormal native unwind cannot use original Unsimulate and why
DPMI completed instructions must enter the existing CPU retirement boundary.
This header adds only void ccpu386AbandonSimulate(jmp_buf *),
CCPU_COMPLETED_INSTRUCTION=2 and void ccpu386CompleteInstruction(void).
c_main and ntthread consume the shared header; DPMI invokes the completion
provider through its existing declaration. No new provider or state is added.

The [real compiler comparison](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0479-ntthread-header-review.json)
shows removing the unwind prototype produces C4013 and inferred int instead of
the actual void return. Its x86 emitted call remains identical because the
return is unused: this is explicit type-contract evidence, not a runtime crash
claim. Removing the completion constant also leaves the current selected CPU
dispatch and thread return without their shared identifier. Copying the
declarations or literal into consumers would duplicate this same ABI rather
than remove its necessity. Existing original declarations remain untouched.
Retain the three-line insertion as the minimum shared interface, pending owner
decision. Its implementation evidence is P32; do not use a header dependency
alone as proof that the underlying operations are necessary.

## X01354: RETF outer stack restoration

Original decoder CA/CB enters RETF, which obtains and validates the destination
stack, installs SS, restores SP/ESP and then applies the original immediate
parameter adjustment. XP selects the register write using operand width. The
remaining difference uses the destination SS B bit; original frame access,
validation, assignment branch and final change_SP/byte_change_SP remain.

Independent historical [Intel RET pseudocode](https://pdos.csail.mit.edu/6.828/2018/readings/i386/RET.htm)
restores SS:eSP; [the notation](https://pdos.csail.mit.edu/6.828/2018/readings/i386/s17_02.htm)
defines eSP from the stack B bit. AMD's
[Am486 manual](https://datasheets.chipdb.org/AMD/486_5x86/18497_1.pdf), printed
page2-226, also uses SS:eSP for both operand widths. The
[actual RETF original-condition control](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0481-ret-review.json)
fails two mixed-width cases in the36-case CALL/IRET/RETF fixture: operand16/SS32
retains the stale high half, while operand32/SS16 overwrites it. The current
condition passes. Those negative runs are reused historical evidence, not
fresh P33 negative executions.

The CPU owner must restore the stack before continuing guest execution. A host
shim cannot replace that operation without duplicating CPU semantics. Under
the documented historical interpretation, the original discriminator is the
specific mismatch; changing one predicate is the smallest repair. No new
branch, state or helper is needed. Modern SDM has different ESP wording:
historical notation and finite fixtures do not establish hardware or modern
x86 equivalence. This narrow residual remains pending owner decision with that
limitation, rather than claiming universal correctness or an application crash.

## Restoration and verification

Five standalone numeric line fragments are removed through complete original
nonexcluded layout restoration. Existing error branches retain their original
conditions; blank positions within excluded bodies preserve source locations.
No unsupported branch is enabled, original declaration omitted or algorithm
moved. All changed files have unchanged meaningful source; RET has205 matched
original meaningful lines with no diagnostic mapping mismatch. Line mapping
is verification, never a reason to retain an otherwise unnecessary difference.
Raw byte differences, excluded-body layout and nonerror statistics are reported
separately in the delivery receipt.

Run cached full build, dual publication/hash check, actual CCPU stack/fault/HALT/
DPMI tests and final-package Win31 enhanced fullscreen roundtrip/NESticle,
then commit and push. P32 Full28/28 at120files remains the last Full checkpoint;
next mandatory Full is130files. No unrelated Full rerun is required for this
ordinary batch. Final receipt distinguishes old negative controls, fresh tests,
source/package identities, per-file and cumulative/global counts.
