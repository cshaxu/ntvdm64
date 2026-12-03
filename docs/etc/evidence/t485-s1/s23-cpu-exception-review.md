# S23 P28: exception and far-transfer files97-100

Fixed raw reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Four complete files reach the100-file Full checkpoint. Original guest unchanged.

| File | Stable IDs | Before points/lines | After | Decision |
| --- | --- | --- | --- | --- |
| c_xcptn.c | X01036-X01047 | 12/23 | 11/22 | Restore X01037; keep evidenced stream guard and five conditional scopes pending |
| c_xfer.c | X01048-X01049 | 2/2 | 0/0 | Restore original nonexcluded layout |
| c_xtrn.c | X01050 | 1/1 | 0/0 | Restore original nonexcluded layout |
| call.c | X01051-X01057 | 7/8 | 1/2 | Restore six line fragments; keep target-stack-width correction pending |

## Exception ownership

X01036 guards the existing environment diagnostic enablement with a valid
trace_file. The actual trace.c defines a zero-initialized FILE pointer; PROD
has no debug trace initialization. Raw original check_exception_env enables
show_exceptions from CCPU_SHOW_EXCEPTIONS anyway, then original exception
functions call fprintf(trace_file). The one predicate preserves valid-stream
original diagnostics without creating a trace provider or silent exception
handler. This is a concrete unsupported stream state and callable path, not
an assumption that all original diagnostics are broken.

X01038-X01047 are five opening/closing scope pairs around existing original
host_exint_hook conditionals in contributory_exception,
contributory_idt_exception, DF, Int0 and PF. Fixed XP source has the same
missing braces as the earlier [scope investigation](../m0-t413-s5-exception-scope.md).
Only the first flag assignment is conditional without the braces;
c_cpu_continue is unconditional. Thus a false hook result or real-mode event
never reaches the original guest do_intrupt path. In Int0/PF another flag
assignment is also incorrectly unconditional. This is lexical C control flow,
not a macro-expansion conjecture.

The required behavior is: on true host ownership, reset the original flags
and continue; otherwise retain original vector/error/flags and let original
guest fault delivery execute. An adapter cannot repair the caller's missing
scope; changing the nonreturning c_cpu_continue contract would break its valid
callers. Five brace pairs are the minimal correction without changing original
statements. No second exception engine, callback, queue, dispatcher or global
DPMI bypass is introduced. Benign_exception already has correct original scope.

The [whole-file prior review](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0418-r0429-exception-review.json)
records27 actual-source boundary cases,101 original-negative assertion failures
and null/valid diagnostic-stream controls. These are retained historical evidence,
not described as freshly rerun here; that old builder is not used as a new XP
acceptance dependency. Current whole-chain tests exercise actual CPU faults,
DPMI handler ownership/rejection and published guest execution. The final
receipt distinguishes those current runs from historical negative controls.

One independent line fragment X01037 is restored; required line mappings stay
inside the brace adaptation blocks. Diagnostic drift is not the justification
for keeping any functional difference. The source proof verifies all meaningful
content, including the necessary original statement scopes, is unchanged by
this batch. Original error exclusions remain; their unselected bodies are not
re-audited or replaced with newly invented conditions.

## CALL target stack

X01053 changes only GET_OPERAND_SIZE to GET_SS_AR_X after original load_SS_cache.
The original chooses whether to write SP or ESP from operand size, but that
size determines frame item width, not the destination stack address width.
A16-bit call gate into a32-bit stack must load the full destination ESP;
a32-bit gate into a16-bit stack must preserve the unrelated upper ESP bits.
Original later spush operations already use the SS stack-width contract.

The one predicate correction reuses that original SS descriptor and all
original validation, parameter transfer and frame writes. It cannot be moved
into SET_SP/SET_ESP globally without changing their other legitimate callers.
No new stack implementation or extra mode tracking is needed. The actual
ccpu_stack_transition_test executes production CALLF/RETF/IRET with original
SAS and descriptor validation, combines both operand and stack widths, and
checks positive frames plus not-present/limit failures before commit.
The fixture observes the host exception boundary; it does not supply a
replacement CPU, descriptor validator or stack algorithm.

## Delivery

All four files keep meaningful source unchanged while restoring layout.
Two files have zero nonerror differences. Twelve residual points remain pending
owner decisions; audit is not approval. [P28 receipt](s23-p28-result.json)
contains raw and nonerror counts, pinned objects/current hashes, main population
and delta, publication identities, selected tests and mandatory Full results.
The main census includes newline/EOF/line mappings and excludes only the
already-evidenced original error bodies. Raw growth caused by padding those
excluded bodies is reported separately; it is not hidden or added to a different
alignment's total. No original guest is modified or rebuilt.

## Full isolation retry

The initial published-package Full passed guest-media, Win31 standard and
Win31 enhanced (including the DOS window/fullscreen roundtrip). Win95 stopped
before guest launch: another sound diagnostic owned O:/tmp/q95. Its owner
record named build/win95-sound-diag-enabled/dos1-multitask0. The existing copy
and cleanup guards correctly refused to overwrite or remove that installation.

The existing desktop test now accepts an optional ProbeInstallRoot, forwarded
by Full as Win95ProbeRoot. The same copy, path validation, hive relocation and
owner-checked cleanup implement both default and explicit destinations. No
alternate guest test or product path was added. This attempt selects q98;
the separately owned q95 is preserved. The sealed outer input remains q96.

The retry uses the unchanged published package. Its build-owned derivative of
the current Full runner changes only repository-root resolution and skipping
the three recorded passing gates. All remaining gate bodies are unchanged.
build/t485-s23/p28/retry-derivation.json records both runner hashes; initial
and retry gate records remain separate and are consolidated in the receipt.
Test entrypoint changes require the actual Win95 retry, not a new product
build or rerunning the three unaffected passes.
