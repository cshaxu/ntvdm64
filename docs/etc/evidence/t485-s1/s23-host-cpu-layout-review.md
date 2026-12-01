# S23 P62 CPU, EMS and EOI original restoration

The [point record](s23-host-cpu-layout-points.json) preserves each pinned XP
object, input/output hash and initial point disposition. Final-package verification is complete; the commit containing the linked
receipt delivers this batch. No original guest or architectural dependency is changed.

| Ordered file | Nonerror before | After | Delta | Original exclusions |
| --- | --- | --- | --- | --- |
| 282 nt_cpu.c | 9/11 | 2/4 | -7/-7 | 10 unchanged |
| 283 nt_det.c | 19/19 | 0/0 | -19/-19 | 19 unchanged |
| 284 nt_ega.c | 7/7 | 0/0 | -7/-7 | 7 unchanged |
| 285 nt_emm.c | 17/70 | 7/66 | -10/-4 | 5 unchanged |
| 286 nt_eoi.c | 7/15 | 1/5 | -6/-10 | 8 unchanged |

For the first three files, every removed difference was an independent numeric line directive. Original
physical positions are restored by preserving excluded-body line extents;
the original conditions and error directives remain. No selected executable
token, function, data table or binding was changed. No artificial conditional
or second implementation was introduced. Nonexcluded original lines regain
their original positions directly.

Raw unmasked points/lines: nt_cpu19/113 to18/176; nt_det38/2384 to123/4460;
nt_ega14/526 to66/906. These include alignment within excluded bodies and do
not replace the primary nonexcluded statistics above. No claim of byte-exact
whole-file restoration is made for files retaining original error exclusions.

## Two necessary CPU layout bindings

X05194 and X05196 retain symbol addresses for GLOBAL_InNanoCpu and
GLOBAL_stackIsBig. The selected generated x86/prod/gdpvar.h defines them at
GDP offsets560+3 and3096+3, or563 and3099. The C-VID copy agrees. Original
nt_cpu.c hardcodes631 and4355. Reinstating those literals would publish
pointers into other storage, not the selected fields.

The actual include chain is host_def.h CpuH=cpu4.h, cpu4.h to cpu4gen.h,
then angle include gdpvar.h. The product include order selects generated
x86/prod before ccpu386 and cvidc. config.c calls InitNtCpuInfo after sas_init
under CPU_40_STYLE, explicitly publishing debugger register views. This is
layout/caller evidence; no reproduced runtime crash is claimed. Direct symbol
addresses avoid duplicating offsets or adding a provider or shim. These two
minimal residuals remain pending owner decision, not approved.

## Progress

286/429 files audited;5246 ordered+7 coupled=5253/7321 initial points examined,
2068 unreviewed. Pending723 audit+12 audio=735, original-audit approved0;
the separately added IRQ repair X08203 was previously approved and delivered.
Prior delivered reduction4482/5156; this batch49/47; combined4531/5203.
Non-guest1340files,797 byte-identical,
992 nonerror-identical,348 different,3764points/41876lines. Final build,
publication and applicable verification passed as recorded below.

## EMS complete-file review

X05224 declares the existing alias-span and guest-copy APIs. X05227 retains
three helpers that preserve original contiguous-RAM macros but use bounded
copy/move for aliased spans. X05232/34/36 propagate copy failure; X05238/40
also free the original temporary allocation before returning failure.
Current physical_mapping.c checks aliases for the current host context;
ccpusas4.c owns the bounded copy and move implementations. No outer provider
or new architecture dependency is introduced.

The original macros resolve only the first byte and then use memcpy/memmove;
that is insufficient when consecutive guest pages map to reversed or separate
host storage. The actual existing fixture original_external_memory_test.c
constructs this case. Historical controlled original restoration recorded
c0000005 versus adapted success, with five operation/failure checks in
artifacts/mvdm-audit/t483-remaining-reaudit/r1040-r1046-nt-emm-review.json.
Its historical result is not claimed as fresh P62 runtime verification.
Direct SAS forward byte-copy is not a substitute for overlapping memmove,
and existing chunked helpers carry failure/lease semantics; no equivalent
smaller original path was established. Retain these seven minimal boundaries
pending owner decision; do not infer blanket approval of other adaptations.

Four independent directives are eliminated. Six are relocated adjacent to
the associated adaptation and recorded as merged_ids, not restored functional
points. Original selected tokens and all allocation/overwrite/failure ordering
remain unchanged. Raw unmasked22/93 becomes12/102. Nonexcluded17/70 becomes7/66.
Independent line check covers all five final files with zero mismatches;
build/t485-s23/p62/line-check.json retains checked-line counts.

## EOI complete-file review

X05245 restores the original SoftPcEoi direct call to ica_eoi, eliminating
the temporary IS32 and copy-in/copy-out. In the selected MSVC Win32 ABI,
int and long are both 32-bit; the original synchronous provider writes the
same pointed-to line and does not retain it. No demonstrated width or
lifetime defect justified this adapter. Five other numeric line fragments
are restored to original positions. The existing slave_bios_eoi_test.c
exercises the actual original PIC/BIOS archives and this entrypoint.

X08203 remains the approved delayed-IRQ mask repair: DelayIrqQuickEvent
passes a bit mask; the original provider treated that mask as an IRQ number
when selecting a PIC. IRQ5's mask0x20 incorrectly selected the slave. The
current generic mask handling preserves master/slave/mixed-mask behavior,
without a driver-name or IRQ5 special case. Its prior proof and acceptance
are in s23-p1-delayed-irq.md and the associated receipt. It is not a new
pending owner decision. The maintained softpc-ica-lock fixture covers the
delayed-mask cases; fresh P62 verification is required after this restoration.
Raw unmasked final19points/143lines includes eight unchanged exclusions.

## P62 delivery verification

Cached full build0, dual26 hashes, Product8/8, real Win31 enhanced desktop/fullscreen
roundtrip and normal exit pass. Actual PIC/BIOS EOI, delayed IRQ/thread contracts
and external-memory alias fixtures pass. All3086 source hashes reconcile with
checkpoint280 plus P61/P62; original guest1746 unchanged.
[Delivery receipt](s23-p62-result.json) records identities and results.
