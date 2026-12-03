# S23 host graphics headers original-layout review

Continue the existing DIR cursor after P57 057e92ce4, final-package Full32/32.
Reference: fixed XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 raw Git objects.
The [point record](s23-host-graphics-headers-points.json) retains original and
current SHA256, original blob, initial points and measured final differences.
Count raw bytes including newline/EOF/#line; exclude only proved error bodies.

## File271: softpc.new/host/inc/nt_graph.h

Original blob92198e1fe89fba937cef0b5eada3ba5eb50604ef. X05073-X05080 are
eight one-line numeric #line insertions following compressed excluded bodies.
They preserve diagnostic mapping, not product behavior; line mapping alone
does not justify retaining a difference. Restore the original physical line
slots and remove those eight directives. SCREEN_DESCRIPTION, PAINTFUNCS,
INITFUNCS, graphics constants, macros and every selected declaration remain
unchanged. Eight error directives and their original conditional boundaries
remain unchanged. No new branch, callback, provider or shim.

build/t485-s23/p58/restore-layout.py asserts all nonblank/non-line-directive
lines unchanged and original physical line extent. The independent maintained
census functions in measure.py resolve all eight exclusions and measure
nonerror8points/8lines ->0/0. Raw16points/115lines ->10points/194lines includes
restored blank line slots inside excluded bodies; this is not functional growth.
No additional selected-source differences or pending decisions remain.

Source/layout verification passed; no post-change build/runtime/delivery claim.
This mechanical-only file accumulates under the existing batching rule.
Progress271/429,5080ordered+7coupled=5087/7321;2234initialpoints unreviewed.
Pending705,approved0. Delivered reduction4387/5044; local8/8; combined4395/5052.
Non-guest1340files,797byte-identical,984nonerror-identical,356different,
3900points/42027lines. Guest1746 unchanged. Last Full270,next280.

## Files272-273: nt_pif.h and nt_reset.h

Each file entered and completed individually. X05081/X05082 and X05083 are
numeric #line insertions only. Original physical layout restoration leaves
PIF_DATA, defaults and PIF APIs, plus reset/session/termination declarations
unchanged. No source token, ABI, provider or selected branch changes. The same
full-file source identity assertion and maintained census resolve all existing
exclusions; original line extent is restored and error directives preserved.

| File | XP blob | Nonerror before/after | Exclusions | Raw before/after |
| --- | --- | --- | --- | --- |
| nt_pif.h | 3887a74f2547a365b5764bff51488f75bdd0a725 | 2/2 ->0/0 | 2 | 4/218 ->47/338 |
| nt_reset.h | fff8b9beb338eca326a6969f3106c88bf9cd38e2 | 1/1 ->0/0 | 1 | 2/3 ->1/2 |

Raw PIF fragmentation is confined to blank slots in excluded bodies, not a
new nonerror difference. No pending residual remains in either file. These
are mechanical source checks, not post-change build/runtime acceptance.
Progress273/429,5083ordered+7coupled=5090/7321;2231initialpoints unreviewed.
Pending705,approved0. Delivered4387/5044; local11/11; combined4398/5055.
Global1340files,797byte-identical,986nonerror-identical,354different,
3897points/42024lines. Guest1746 unchanged. Last Full270,next280.

## File274: host/inc/sim32.h

XP blob41edf81a40eeaf76726c4e732439575515b76dca; exact SHA identities in
the point record. X05084/X05085 are two numeric #line insertions. Restore
original physical layout, preserving IMEMBLOCK, REG, VDMREG, the Sim32/SAS
declarations and both existing excluded bodies. Full-file meaningful-source
identity, error-text identity and original physical extent assertions pass.
Independent census resolves two exclusions, nonerror2/2 ->0/0; raw after4/22.
No remaining adaptation or pending decision. Source checks only; not built or
delivered yet. Progress274/429,5085ordered+7coupled=5092/7321;2229unreviewed.
Pending705,approved0. Local13/13; delivered4387/5044; combined4400/5057.
Global1340/797/987/353,3895points/42022lines. Guest1746 unchanged.

## File275: host/src/config.c

XP blobbdbea36390eae9f33be151a518c1dcebd7046cb3. X05086 is the existing
wow_registry.h include plus its original-line restoration. X05087-X05104
are eighteen standalone numeric #line points. Restore original physical line
slots throughout the complete file; retain 23 existing error exclusions and
all selected function bodies, constants, declarations and conditionals.
Nonerror19points/20lines ->1point/2lines, reduction18/18. Raw42/780 ->108/1292
includes blank restoration within excluded bodies; no extra nonerror point.

The remaining include is an explicit C-to-B modern configuration boundary:
read_profile_int reads LPT_timeout; GetVDMSize reads size/wowsize from the original
WOW key. Without this include the generic RegOpenKeyEx/RegQueryValueEx and
RegCloseKey resolve to system Registry APIs and cannot observe NTVDM.REG.
Architecture rule21 requires the package overlay and deletion tombstones to
precede the read-only system baseline. compat/mvdm_shadow_registry.c owns
open_section and query_overlay_value; its query-value-ex wrapper chooses the
overlay then its existing read-only provider. Original caller default and
error paths remain unchanged. This is concrete integration-boundary evidence,
not a claim that native Registry crashes or that existing adapters prove their
own necessity. No new consumer/API, callback, global hook or duplicate algorithm.

Keep the one existing include at its current source boundary. Replacing a
blank line with the include would still cost one deletion plus one insertion,
the same two changed lines, while moving include ordering. That alternative
does not reduce either mirror metric. The adjacent #line is not an independent
retention justification; no standalone diagnostic-line difference remains.
X05086 stays pending owner decision, not approved. Prior registry fixtures
are test entrypoints, not newly run evidence for this local layout revision.

restore-config.py proves every nonblank/non-line-directive line is unchanged
and error texts identical, original extent plus exactly the two-line binding.
Maintained census resolves all23 exclusions. Source checks pass; no post-edit
build/runtime claim. Progress275/429,5104ordered+7coupled=5111/7321;
2210initialpoints unreviewed. Pending706,approved0. Local31/31;
delivered4387/5044; combined4418/5075. Global1340/797/987/353,
3877points/42004lines. Guest1746 unchanged. Last Full270,next280.

## File276: host/src/copy_fnc.c

XP bloba7e4382df393cfb1dc607074646bcf4a49ec5cb9. X05105-X05112 and
X05114-X05117 are twelve line-only points; X05113 mixes one count-expression
correction with a line directive. Restore original physical line slots and
all original selected bodies, keeping four original literal-if-zero exclusions.
Nonerror13points/19lines ->1point/2lines (-12/-17); raw13/52 ->7/54.
restore-copy.py asserts unchanged meaningful-source sequence and error texts,
and exact original physical extent. Independent census resolves all4 bodies.

Residual X05113 changes original DWORD-pointer subtraction to byte-pointer
subtraction. RtlFillMemoryUlong consumes bytes; the same count also advances
an unsigned-char pointer. The original XP expression therefore has the wrong
unit for both consumers. gfx_updt.c still calls fwd_word_fill for text scroll
clearing. Original RTL i386/movemem.asm documents and implements byte length.
Historical actual x86 negative control in
docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0998-r1004-host-small-review.json
shows aligned four-word fill cccc123412341234 versus corrected1234123412341234;
132-case digests original27e9010d versus corrected91153575, no guard failures.
The checked-in test/mvdm-host/original_external_memory_test.c retains the
132-case expected digest. These are reused evidence and a current test
entrypoint, not a new execution claim. Current one-expression fix corrects
both consumers rather than restoring the earlier two-expression repair.
No helper or second algorithm; retain this minimal functional fix pending
owner disposition. The line directive is removed, not justified by diagnosis.

Progress276/429,5117ordered+7coupled=5124/7321;2197initialpoints unreviewed.
Pending707,approved0. Local43points/48lines; delivered4387/5044;
combined4430/5092. Global1340/797/987/353,3865points/41987lines.
Source/layout checks passed; no post-change build/publication/runtime claim.
Original guest unchanged. Last Full270,next280.

## Files277-278: cpucstbs.c and fprt.c

Each file entered and completed separately. cpucstbs.c X05118 and fprt.c
X05119-X05125 contain only numeric #line additions. Restore original physical
line slots without changing meaningful source or existing error directives.
cpucstbs retains the original outer condition and A3CPU exclusion. fprt retains
all selected debug-output/standard-I/O wrapper bodies; it is not a floating
point printer. Unusedness is not used as a deletion reason.

| File | XP blob | Nonerror before/after | Exclusions | Raw after |
| --- | --- | --- | --- | --- |
| cpucstbs.c | b70c14339937f86b89e1a31ccc24ec019178ee48 | 1/1 ->0/0 | 1 | 6/42 |
| fprt.c | b0a4472bbf6a9069e7b6728745d2b9ff5fb5d357 | 7/7 ->0/0 | 7 | 24/186 |

Original physical extent, nonblank/non-line-directive sequence and error texts
all match; maintained census resolves every exclusion. No residual decision
in either file. Source checks only, not post-change build/runtime acceptance.
Progress278/429,5125ordered+7coupled=5132/7321;2189initialpoints unreviewed.
Pending707,approved0. Local51points/56lines; delivered4387/5044;
combined4438/5100. Global1340/797/989/351,3857points/41979lines.
Guest1746 unchanged. Last Full270,next280.

## File279: host/src/nt_bop.c

XP blob032f570d1358f43bd5be1c041a73a244a29227c6. Complete22point review:
nonerror22/44 ->13/33 (-9/-11), raw54/198 ->60/245. Thirty-two excluded
bodies remain unchanged. Source identity assertion permits only the two
intentional original restorations below;682 unchanged source/conditional
lines retain original logical numbers, with0 mismatches. No new branch,
state machine, callback or autonomous implementation is introduced.

| Points | Disposition and concrete evidence |
| --- | --- |
| X05126,X05129,X05131 | Retain existing page-domain include/entry/activation. Original USER16 expects NT fixed shared page and flat/TEB selectors. Current compat page_domain_enter creates/selects the mappings; reenter cannot create them, and activate selects the WOW GDT. CPU operations use registered typed providers. Removing these calls leaves the unchanged guest without its required mapped view. |
| X05127 | Retain W32INITPROC WINAPI/BOOL shape: actual wow32.c W32Init(BOOL) builds with /Gz in tools/build/wow32/profiles.cmake, while worker uses cdecl default. Original pointer would use incompatible stack cleanup. |
| X05128,X05130,X05146,X05147 | Retain native GetProcAddress pointer typing. Mutex and ISV variables are FARPROC; WOW dispatch has its original MYFARPROC call shape. One matching cast for dispatch and no incompatible casts to FARPROC destinations. Historical actual C2440 negative control in r1005-r1014-nt-bop-review.json establishes compiler rejection; current declarations and DLL API remain the same. No blanket MYFARPROC rewrite. |
| X05133,X05135 | Restore original ULONG Command and VdmMapFlat fetch. Current sim32.c VdmMapFlat converts V86 address and checks xtrn2phy; c_GetLinAdd performs selected paging and c_GetPhyAdd resolves physical mappings. Adjacent DEM/XMS use the same API. No evidence requires a separate sas_load path in COMMAND. Runtime acceptance remains pending. |
| X05134,X05136 | Retain existing VM ingress declaration and call. Current B provider admits only services8/10 in virtual mode with an installed callback; CCPU CALLF establishes the guest VM before request submission, otherwise original dispatch continues. Declaration uses an original blank slot, eliminating an unnecessary extra physical line. |
| X05138,X05141 | Retain explicit !getVM mode selection: CR0.PE stays set in V86; Sim32 pm=true treats CS as a descriptor instead of segment-shift address. This is an address-mode contract, not an OS-name exception. |
| X05140 | Retain FreeLibrary and clear HMODULE. Original CloseHandle does not release a LoadLibrary reference. Historical94-case native loader control failed37 checks versus0 corrected; module is published only through successful existing load paths. |
| X05132,X05137,X05139,X05142-X05145 | Restore standalone line-directive differences; original physical line slots retain diagnostic mapping. |

All13 residual points remain pending owner decision. Historical controls are
reused evidence, not newly executed tests. Full final-file cached build and
affected final-package COMMAND/WOW/guest VM checks are required for this
substantive original restoration. No new source algorithm was added.

Progress279/429,5147ordered+7coupled=5154/7321;2167initialpoints unreviewed.
Pending720,approved0. Local60points/67lines; delivered4387/5044;
combined4447/5111. Global1340/797/989/351,3848points/41968lines.
Guest1746 unchanged. Last Full270,next280. Build/publication/tests/commit/push
for this batch are pending; no runtime pass inferred from P57.

## P58 final-package verification

Cached full build and dual-location publication completed with exit0 and26
matching host hashes. Final published images passed Product8/8, including
actual COMMAND and WOW callers, plus Win31-enhanced and Win95 DOS window /
fullscreen roundtrips. Both roundtrips preserve the input, full-screen text,
return-input, second-fullscreen and same-window witnesses. Win95 exit1 keeps
its existing accepted boundary; it is not a claim of normal exit0.
The earlier source-only/pending statements above describe the audit stage;
this final evidence supersedes their delivery status, not the residual-owner
decisions. Fifteen residuals remain pending. Original guest was unchanged.

Independent census verified3086 source hashes, zero unresolved mappings and
1746 byte-exact guest files. Non-guest1340files:797 byte-identical,
989 identical after proved error exclusions,351different;
3848points/41968lines (33240removed+8728added). Against P57:
files0, byte-identical0, excluded-identical+6, different-6,
points-60, lines-67 (removed-1, added-66).
Ordered progress279/429; cumulative reduction4447points/5111lines.
Last Full checkpoint270 remains valid for its package; next checkpoint280.
[Delivery receipt](s23-p58-result.json) records this package's targeted evidence.
