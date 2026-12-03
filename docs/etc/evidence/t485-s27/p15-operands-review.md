# T485 S27 DIR49-52 first-principles review

Fixed XP object commit a2f6d7c93aa4f11efc51147566d5961c59a8ef89. Review order c_oprnd.h, c_tsksw.c, c_xcptn.c, call.c. Supplemental review corrected call.c only; no tests, ledger, package or shared state modified. No compilation or runtime test launched. Existing evidence is supporting historical evidence, not a new test claim. Raw original files and unified diffs are adjacent. result.json includes object identities, exact before/after hashes and official point rows. Initial hashes matched P10; after the supplemental CALL correction its row was recalculated with the same raw-line and original conditional-arm exclusion algorithm.

| DIR | File | Raw points/lines before=after | Nonerror points/lines before=after | Restored |
|---|---|---|---|---|
|49|c_oprnd.h|12/43|9/31|0|
|50|c_tsksw.c|5/22|2/4|0|
|51|c_xcptn.c|18/42|11/22|0|
|52|call.c|12/40 -> 12/44|1/2 -> 1/6|0; corrected load contract|

Total reviewed 4 files / initial23 nonerror points /59 lines, final23/63. Delta0 points/+4lines. No new exclusion or conditional introduced. Existing original #error branches were left untouched. Every residual has a semantic reason below; diagnostic line numbers are not a retention reason. Existing #line directives sit inside necessary functional change blocks; no standalone line-only point exists in this four-file set. Unchanged statements retain original logical lines; CALL restores mapping at line204.

## DIR49 c_oprnd.h

Actual consumers: zfrsrvd.c D_E08/D_E0a/D_E0e/D_E5e fetch/store sites, c_main.c BT_OPSw/BT_OPSd; original c_page.c usr_chk_word, usr_chk_byte, vir_read_bytes, vir_write_bytes. These are CPU execution semantics, not an assumption imposed by a host-only test.

- X00977 (0/7), X00978 (1/3), X00980 (1/3), X00982 (1/3), X00986 (1/3): retain the one D_NPX_PAGES helper and its four calls. Responsibility: validate full memory operand with caller read/write and CPL rights, then access each mapped page. XP usr_chk_word validates only the first two bytes. At page offset 0xFFC an 8-byte operand crosses the page while its first word does not. XP vir_*_bytes with a nonzero physical mapping walks contiguous physical bytes; second virtual page need not be physically adjacent. Its zero-mapping fallback calls supervisor accessors, so merely forcing fallback does not perform required user access checks. Current last-byte usr_chk_byte and NO_PHYSICAL_MAPPING choose the existing transfer, no duplicated paging algorithm. Maximum operand108 spans at most two4KiB pages. Restoring any call recreates its concrete mapping/rights hole. Moving the same checks to a generic transfer would change nonoperand consumers and require carrying access metadata; not a smaller equivalent boundary.
- X00984 (0/2) and X00985 (2/0): paired original-span correction, not unrelated insertion/deletion. XP D_E5e checks94 for32-bit and106 for16-bit; unchanged F_E5e/P_E5e transfer108/94. A32-bit limit admitting94 but not108 incorrectly passes; a16-bit limit admitting94 but not106 incorrectly faults. The chosen constants match existing transfer and x87 save layout. No modern-host assumption is needed to demonstrate the contradiction.
- X00991 (1/1), X00992 (1/1): signed bit-string displacement. OPERAND.sng is unsigned; XP shifts produce positive8190 or536870908 for index-1 instead of-2 or-4. Current bounded unsigned arithmetic plus explicit subtraction produces signed displacement and reuses address_add for address-width wrapping. Restoring fails independently of a test oracle; the existing native x86 oracle additionally exercises actual BT/BTS/BTR/BTC. No second decoder is warranted.

Existing test sources inspected: ccpu_x87_page_fixture.c uses actual opcode bytes and production host_simulate, noncontiguous guest mappings, missing/read-only/supervisor pages; ccpu_bit_memory_oracle.c executes native x86 instructions rather than duplicating the production expression. Relevant retained evidence: s23-cpu-operand-review.md and S23P26 receipt. If these sources change later, rerun x87 page/span and bit-memory/fault cases, not just arithmetic units.

## DIR50 c_tsksw.c

- X01031 (0/2): c_debug.h provides the one shared debug_exception_pending declaration, same CPU state used by data/instruction matching, task switch and c_main. Retaining declaration follows the independently necessary event, not the reverse.
- X01034 (0/2): original TSS T-bit branch publishes DR6.BT and now marks a fresh event. Architectural requirement is one debug event before new-task first instruction while DR6 status remains until guest clears it. Sticky DR6 alone cannot distinguish a consumed event from the next execution, or a new occurrence on the same sticky bit. c_main retirement/resume dispatch consumes the event; c_cpu_continue clears pending without clearing DR6. Removing producer loses T-bit event; reverting the whole chain to DR6 dispatch repeats stale events. Current single assignment and existing state are the narrow producer, no independent scheduler.

Inspected actual debug_task_switch fixture in ccpu_halt_reset_test.c: far JMP to386 TSS and actual IDT handler, with T bit set/unset and task execution count. Existing evidence s23-cpu-task-review.md / P27. No new chain defect found, but parent owns c_main review and its final event semantics must remain coordinated. No compilation needed for this unchanged file.

## DIR51 c_xcptn.c

- X01036 (1/1): valid trace stream predicate. In selected PROD, trace.c defines zero-initialized FILE *trace_file and debug initialization is in excluded non-PROD code. CCPU_SHOW_EXCEPTIONS alone originally enables fprintf(trace_file). Non-null stream is an actual precondition of the CRT call, not a preference for diagnostics. Current guard preserves original available-stream behavior, does not create a fake stream or alter exception dispatch. Restoring means an ordinary environment value can cause invalid FILE access on a real exception.
- X01038/X01039, X01040/X01041, X01042/X01043, X01044/X01045, X01046/X01047 (each0/2): five original if bodies in contributory_exception, contributory_idt_exception, DF, Int0, PF. The raw pinned XP source has no braces, so only first assignment is conditional and c_cpu_continue is unconditional. Current host_exint_hook explicitly returns FALSE absent a handler and forwards handler refusal. c_cpu_continue is nonreturning. Original thus never reaches guest do_intrupt on false or real-mode branch; this is C lexical control flow, independent of test assumptions. Brace pairs preserve original assignments, hook and guest dispatcher; adapter cannot fix a caller executing unconditional nonreturning continuation. Modifying c_cpu_continue to sometimes return would violate its other valid callers. Benign_exception already uses correct original scoping.

Retained historical 27-source-boundary cases support this, but no historical run is represented as freshly executed. Current owner-rejection and real guest fault cases are appropriate validation if edited. No new provider or state machine.

## DIR52 call.c — supplemental correction supersedes initial retention

Initial audit incorrectly accepted SS.B for pointer loading by extending the valid push-addressing rule. The fixture also preset expected high ESP bits using SS.B, so its success did not independently prove this adaptation. That argument is withdrawn.

Independent primary evidence: Intel SDM Vol.2A CALL MORE-PRIVILEGE, [253666-089, p.3-132](https://cdrdv2-public.intel.com/868140/253666-089-sdm-vol-2a.pdf#page=250), explicitly loads ESP from the TSS-derived pointer for both16- and32-bit call gates. The same behavior is in Intel's [2004 IA-32 manual p.3-71](https://www.scs.stanford.edu/nyu/04fa/lab/ia32/IA32-2A.pdf#page=111), independently of current implementation and tests. The available search extraction exposed the manufacturer pseudocode; direct PDF fetch failed and is not claimed successful. Only the relevant CALL semantics are used here, not a wholesale new CPU generation contract.

Complete producer/consumer chain:
1. Original c_prot.c get_stack_selector_from_TSS selects two-byte or four-byte pointer reads using286/386 TSS type, not call-gate width. The word is zero-extended into IU32.
2. CALL validates new SS and stack capacity, preserves original old-frame/parameter handling, then loads target SS.
3. It must load this complete new pointer into ESP. Existing XP operand predicate truncates16-bit-gate loads, while the local SS.B predicate truncates16-bit-stack loads. Both can leave unrelated old-privilege ESP high bits.
4. Original spush/change_SP/GetStackPointer already distinguish frame element size (gate operand size) from addressing/update width (SS.B). Loading ESP once does not override those later semantics. On B=0, later SP arithmetic retains the TSS-loaded high bits, not the old privilege's high bits.

X01053 now replaces the four-line original conditional with SET_ESP(new_sp), followed by #line204. No new helper, state or branch. Nonerror1point/2lines ->1/6 (+0/+4), raw12/40 ->12/44. Parent explicitly authorized the narrow candidate under the existing small single-point increment permission. The accompanying line directive is diagnostic bookkeeping after the semantic correction, not its justification.

CALL is not IRET/RETF: return instructions source a saved pointer from their operand-width return frame, whereas this CALL transition sources it from the task-state segment. Therefore neither blanket SS.B substitution nor blindly copying a return's original predicate is valid reasoning.

The memory_thread agent is the single shared fixture editor. Required independent expected behavior: both TSS widths, both gate widths, both SS.B values; old ESP high bits differ from TSS; frame contents/parameter copy checked separately from pointer load; original not-present/limit faults preserved before commit. No new runtime pass claimed. Parent owns builds and product tests.

## Delivery handoff

Only call.c changed after supplemental review. Parent must run the corrected shared targeted fixture on final product sources and coordinate the cumulative batch. The other three files remain unchanged and do not warrant repeated standalone tests. result.json has old/new hashes and metrics; initial call.c.diff is historical starting state, call.c.final.diff is the new candidate. Formal shared ledgers remain untouched for parent integration.
