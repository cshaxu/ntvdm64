# S27 DIR63–67: generated video provider review

Read-only audit while P15 Full runs. No source, test, shared ledger, build, publication or commit was changed. Candidates below are not applied or validated products. Fixed XP commit: a2f6d7c93aa4f11efc51147566d5961c59a8ef89. Per-file blob IDs, SHA256, official point IDs and raw-byte metrics are in result.json. These five files contain neither #error nor #line; raw and nonexcluded metrics coincide. CRLF and trailing bytes remain counted.

|DIR|File|Before points/lines|Candidate points/lines|Reduction|
|---|---|---:|---:|---:|
|63|sevid000.c|63/136|32/70|31/66|
|64|sevid001.c|25/50|0/0|25/50|
|65|sevid004.c|3/6|3/6|0/0|
|66|sevid016.c|3/8|3/8|0/0|
|67|sevid017.c|8/24|8/24|0/0|
|Total||102/224|46/108|56/116|

## Actual production boundary, rather than fixture assumptions

The selected CCPU provider in base/ccpu386/ccpusas4.c reads video through read_pointers.b_read and read_pointers.w_read. phy_r32 explicitly performs two separate word reads; it does not call the generated DWORD reader. READ_POINTERS in base/inc/cpu_vid.h has no DWORD member. Its string member is registered by base/video/ega_read.c Glue_reads, but there is no selected CPU consumer. ev_glue.c read_dword_ev_glue and read_str_bwd_ev_glue have no callers. read_str_fwd_ev_glue has only the Glue_reads registration, without a consumer of that slot. EVID_READ_POINTERS registrations in evidfunc.c alone are not runtime roots.

The two generated string-reader pointers at VGAGlobals offsets 1332/1336 also have internal indirect references. Inspection of all sevid*.c references found these in generated Move families, not scalar byte/word providers. The old S23 bulk restoration already established that the selected SAS copy/fill providers use scalar loops instead of these generated bulk callbacks. The existing getters of move/fill callback tables are definitions without consumers. Restoring dormant original bodies preserves them rather than deleting them.

Therefore old direct-generated-entry fixtures cannot establish a production necessity for these DWORD/string adaptations. A direct fixture can detect defects in the original dormant routine; that does not establish that modern-host integration requires fixing it. The relevant product contract is the selected CCPU/SAS provider and its genuine scalar descendants.

## sevid000.c

Restore the 31 official controls listed in sevid000-restored-ids.json. Candidate file is sevid000.c.candidate.

* X01760, X01761, X01768, X01795, X01796 belong to generated DWORD readers. No production caller: actual 32-bit reads split into independent word calls. Restore original address/assembly code.
* X01762–X01767, X01797–X01810, X01815–X01818 belong to generated string readers. No product caller, including indirect Move references as explained above. Restore original code.
* X01759 and X01786 are cleanup-label gotos within word readers. They were necessary to preserve a parent activation only when the dormant same-file DWORD reader nested those WORD functions. Production calls WORD at top level. Original internal-label wrapper frees that WORD allocation and sets static LocalIUH to NULL; the top-level WORD activation immediately returns and has no surviving parent or subsequent local access. Restore original transfers. This conclusion is deliberately not generalized to scalar write wrappers below.

The remaining 32 controls retain actual scalar behavior. Shared plane backing has four bytes per plane-address cell; CHAIN2 mapping is 4*(a & ~1)+(a & 1), not the original compact CHAIN2-only representation. Odd word next-cell increments and shift constants must match that backing across actual mode changes. Mode1 compare/care accesses use low bytes of IU32 fields (1376/1380), rather than high bytes 1379/1383. CHAIN4 word results require the two byte-wide comparisons represented in the word result; the small scalar mask assembly remains. These are data/address semantics, not diagnostic line preservation.

Scope limit: original CHAIN2 mode1 updater maintains legacy comp0..3/dont_care0..3, while the generated reader uses VGAGlobals compare/care set by other mode updaters. The historical controls demonstrate bounded shared/uniform transitions, not arbitrary mode1 conformance. Do not turn these retained low-byte corrections into a claim that all producer-state transitions were verified.

## sevid001.c

All 25 controls are backward string-reader implementations S_2119, S_2122 and S_2123. Neither the backward glue nor generated bulk Move references give a selected product caller. Restore the entire fixed XP file: sevid001.c.candidate is byte-identical to sevid001.c.xp. This is original restoration, not withdrawal from the mirror or deletion of unused functions.

## sevid004.c

Retain X01844–X01846 (3 points/6 lines). Actual vga_prts.c takes the 3-bit rotate_count and calls setVideorotate; vglob.c assigns the IU32 field. On selected little-endian x86, offset 1404 contains the count 0..7 and offset 1407 is always zero. Generic scalar byte/word writes consume these three locations, so original 1407 prevents requested rotation. Changing only the three constants to 1404 preserves original state and algorithm and is smaller than duplicated state/setter adaptations.

## sevid016.c

Retain X01847/X01849 for shared-plane scalar addressing. Retain X01848 cleanup goto: the real table-selected S_2624 ByteWrite calls S_2625 in the same crules file. Both allocate LocalIUH and the child saves the parent in its own activation. Original separate internal-label wrapper does not execute ENTER_SECTION and has CopyLocalIUH=NULL; it frees the child and loses the saved parent. The real S_2624 caller's cleanup can no longer free its allocation. Staying inside the child activation with goto preserves its saved parent and ordinary cleanup. This is an actual nested scalar path, unlike the reader's unused DWORD parent.

## sevid017.c

Retain X01853/X01855/X01859/X01861 shared-plane scalar shifts. Retain X01851/X01854/X01857/X01860 internal cleanup gotos. Actual evidfunc table entries S_2630, S_2642, S_2648 and S_2660 invoke same-file helper activations. Original cleanup wrapper loses their parent LocalIUH; some word continuations also need the parent's arguments after byte work. The four gotos maintain the single existing activation and allocation protocol, without another state mechanism. Earlier bulk-only X01852/X01856/X01858 were already restored and are not resurrected.

## Validation and delivery requirements

No tests were run in this read-only batch and P15 results are not candidate verification. After the parent chooses/applies the two restoration candidates, compile the complete file batch and test actual CCPU/SAS byte/word/DWORD reads, stores and scalar-loop copy/fill, including CHAIN2 mode changes, odd/even addresses and nested scalar cleanup. Review direct-generated DWORD/string assertions: they may intentionally cover dormant functions, but their failures must not be reported as selected production regressions or used circularly to retain these diffs. Existing Win30 enhanced-mode full-screen and Win31 text transitions provide integration coverage of real consumers. No guest change is proposed. Retained controls remain pending owner under the existing ledger, not newly approved by this review.
