# S27 DIR 59-62: return and video boundary review

Source pin: `a2f6d7c93aa4f11efc51147566d5961c59a8ef89`, read with Git
`show` as original bytes. Current hashes exactly match P10 census; see
`result.json`. Main starting revision c744b5f3a. Original predicate restored in ret.c; parent also removed printer_.c diagnostic reset; no
builds, runtime tests, publication, staging or commits by this agent.

| DIR | File | Formal points | Non-error before / after | Conclusion |
| --- | --- | --- | --- | --- |
| 59 | ccpu386/ret.c | X01354 | 1/2 -> 0/0 | Restore original operand-size stack assignment |
| 60 | comms/printer_.c | X01524 | 1/1 -> 0/0 | Parent removed diagnostic-only reset under latest owner rule |
| 61 | cvidc/ev_glue.c | X01746-48, X01750 | 4/86 -> 4/86 | Retain actual selected-backend integration and CHAIN2 correction |
| 62 | cvidc/evidgen.h | X01751-53 | 3/8 -> 3/8 | Retain selection of original non-EDL external accessors |

Totals before 9 points / 97 lines; after 7 points / 94 lines (delta -2/-3).
Restore RETF original operand-size predicate. No new omission, introduced
exclusion, or transferred algorithm. Existing error directives are unchanged; printer_.c loses only #line 3.
Its following diagnostic physical positions shift +1, explicitly accepted by
parent under the latest owner rule, not represented as exact mapping. These are local totals;
parent owns synchronized global census and final acceptance.

## ret.c X01354

`CA/CB -> RETF -> tpop/check_SS -> load_SS_cache -> SET_SP/SET_ESP ->
change_SP/byte_change_SP` is the full instruction ownership chain. Frame element
width remains operand-size-selected by tpop; destination stack address width
is a different property. The only residual changes the write discriminator
after loading destination SS to that descriptor's B bit. No decoder, operand
read, validation, stack adjustment or fault path is replaced.

Re-examination rejects the earlier retention conclusion. Historical 386/486
SS:eSP notation alone does not establish that the exact XP operand-size
writeback is wrong. The old fixture expected destination SS.B and its two
negative cases therefore assume the very proposition under review. There is
no separately established product failure, modern-host ABI requirement, or
runtime integration boundary requiring this predicate change. The historical
manual-versus-modern-manual discrepancy weakens, rather than proves, the
necessity claim. Do not call a fixture's expectation a hardware fact.

Restore XP `GET_OPERAND_SIZE()` in the original assignment branch. Frame
read width and writeback now follow original XP; later immediate parameter
adjustment remains original `byte_change_SP`, selected by destination stack
address size. This audit does not claim full hardware conformance. The test
owner (parallel memory_thread agent) will revise the shared return fixture's
RETF expectation coherently with its separately restored IRET case. No test
was run by this agent; parent owns final compile and regression.

Reused and corrected evidence: `docs/etc/evidence/t485-s1/s23-thread-return-review.md`
and historical `r0481-ret-review.json`. Their fixture observations are real,
but their necessity interpretation is superseded here. Primary Intel RET
reference search was attempted; the vendor PDF endpoint was unavailable and
the interactive preview did not expose the operation text. No new vendor
proof is claimed from that failed read. Restoration follows original-first
policy because the burden for the extra predicate was not met.

## printer_.c X01524

Original begins `#if defined(NEC_98)` immediately followed by `#else`:
the rejected branch has zero lines. Existing policy requires its #error,
which inserts one physical line. `#line 3` is the sole nonexcluded difference
and restores following original diagnostic positions. It changes no
runtime expression, declaration, ABI, ownership or integration boundary.

Diagnostic displacement cannot prove this diff necessary under the owner's
clarified first-principles rule. Parent therefore removed the reset after
reviewing the alternatives; zero nonexcluded differences remain. Following
diagnostic lines shift by one. This does not affect runtime behavior or ABI.
Original NEC condition, mandatory #error and all original text remain intact.
No original blank lines were deleted to conceal the insertion. This explicitly
prioritizes the latest owner instruction over prior exact-line-mapping policy;
there is no claim that logical source positions remain identical.

## ev_glue.c X01746 / X01747

Original `gfx_updt.c` CHAIN2 selection calls `SetMarkPointers(4)` (3830).
Original glue switch supports only 0-3, so the previously selected pointers
remain. A simple-mode dirty marker cannot maintain the EGA dirty bitmap needed
by the CHAIN2 consumer. The additional arm reuses original unchained byte and
word markers; no new bitmap implementation is introduced.

`sevid001.c::S_2134_UnchainedMarkString` adds start and its second parameter,
shifts both endpoints by two, and marks the complete inclusive endpoint range.
The caller supplies a byte count. Restoring a direct string binding both marks
an empty span and can include the next group at a boundary. `chain2_mark_string`
converts the CHAIN2 start and inclusive last byte, skips count zero, invokes
that original marker and restores the two argument registers. This preserves
the source-span meaning rather than asserting that a particular adapter must
exist. Existing span/parity/final-aperture tests are relevant regression
coverage, not independent authority for the contract.

## ev_glue.c X01748 / X01750

`localfm.c` defines zero-initialized Cpu/Sas/Video carriers. Original
`support/main.c` calls `setup_global_data_ptr` and `setup_vga_globals` before
screen initialization. Original `accessfn.c` actually dereferences Cpu.Private
and public/SAS slots. No selected original initialization assigns these
carriers; restoring this file unconditionally therefore removes provider
assembly, not merely an optional added API. The single initialization call
binds original selected providers, not new CPU state or a second lifecycle.

Inspected generated `cvidc_cpu_binding.inc`: 154 public and 55 private slots
are mapped from original metadata; public SetSTATUS uses the finite adapter.
Original c_bsic.c::setFLAGS deliberately filters IF at CPL > IOPL and IOPL
outside CPL0. Host SetSTATUS is a low-flags restore, not execution of guest
POPF. Calling setFLAGS would lose required privileged state; c_setEFLAGS also
changes high flags. The finite original setters therefore remain necessary.
Original `qevnt.c::quick_tick_recalibrate` explicitly returns for zero
calibration; the selected backend has no instruction-jump calibration counter.
Its restart value stays with qevnt's existing qevJumpRestart, not duplicated
state. Sas overwrite and C_Video retain original algorithm ownership.

Original algorithms and declarations are otherwise intact. Merely moving
these 61 lines into compat would retain their complexity and invert ownership;
not a valid mirror minimization. Existing actual-library negative controls
and startup/provider tests in `s23-cvidc-glue-review.md` remain historical.

## evidgen.h X01751-53

`egacpu.h` CPU_40_STYLE declares original vglob direct accessors, then includes
evidgen.h. Unguarded original macros override those calls with generated EDL
vector procedures. Original `cpu/src/evid/vglob.c` states its external purpose
is avoiding EDL/C context changes for a single access. Its dirty-total setter
writes only the field. `sinit011.c` generated getter explicitly changes r20,
r21 and other shared context values. This distinction is in the original
implementations, not invented by a test.

Actual asynchronous route: `nt_event.c` WINDOW_BUFFER_SIZE_EVENT calls
`nt_mark_screen_refresh` outside the KEY_EVENT lock branch; `nt_graph.c` calls
`screen_refresh_required`; `gfx_updt.c` invokes the dirty-total setter. Original
generated accessor context mutation therefore cannot replace external direct
access harmlessly. Existing paired positive/negative accessor controls
corroborate this; they do not prove a new whole-guest crash.

The one CPU_40_STYLE guard preserves all declarations and all macro text;
latch access remains generated because original vglob explicitly excludes
latches. Moving its setter outside the guard avoids splitting the guard in
two. Rebinding every vector to direct functions adds mapping/prototype
machinery rather than eliminating complexity. Line resets are incidental
mapping, not the reason the provider selection is retained.

## Delivery and verification requirements

All four files have definitive conclusions: ret.c and printer_.c restored
(nonexcluded), two video files retain concrete integration/functional repairs.
The restored runtime predicate requires parent validation. Existing CCPU stack
profile and actual CVIDC vector/SAS/accessor/CHAIN2 tests provide targeted
coverage; parent owns final package gates. Unchanged video hashes permit reuse
of valid prior evidence. No fresh build, test pass, publication or commit is
claimed by this agent. The shared fixture owner has updated both IRET and
RETF writeback expectations by operand width, retaining RETF immediate
parameter release by target stack width.
