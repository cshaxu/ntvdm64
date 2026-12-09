# T488 S1 read-only reconciliation result

Owner2026-12-03 reports working multitask payloads and directs read-only
verification unless a demonstrated gap merits repair. No production, test,
addon, guest or publication source was changed in this review.

## Conclusion

All10 frozen candidate files have current owners and retained behavior or
stronger successors. No missing candidate feature or useful lost test was
identified. Do not apply the archive. Retain it as historical evidence only,
not as a pending repair. This is a bounded candidate comparison, not proof of
all possible guest I/O behavior.

The decisive historical delivery is a7024b666 (T481 S2 P1, preserve VM input
handback and terminal cleanup). Later3a651e0b7 adds per-VM OEM validation;
eb1acd565 consolidates tests into test/. dbc446b98 relocates guest I/O ownership
to compat and622eb101f binds CPU services. Current source was traced after
these commits; existence of those commits alone was not the acceptance test.

## DIR-order file dispositions

Paths in the first column are historical; current paths are repository-relative.

| # | Historical file | Disposition and current evidence |
| --- | --- | --- |
| 1 | src/addon/ntvdm64-386/ntvdm64.asm | Integrated in same file: per-VM return word/repeat, post-registration INT15/16 hooks, BIOS character acceptance before consumption, INT16 peek/read and standard/extended translation, per-command physical reset, hidden split-cursor handling. No old patch needed. |
| 2 | src/ntvdm-exe/softpc/include/mvdm_vm_executor.h | Superseded owner split: seven-DWORD BIOS ingress contract in compat/include/mvdm_vm_input.h; three-DWORD generation/codepage return contract in compat/include/mvdm_vm_guest_io.h. Current bridge calls those providers. |
| 3 | src/ntvdm-exe/softpc/include/mvdm_vm_io.h | Superseded: batch key acceptance and unread return declarations live in compat/include/mvdm_vm_input.h; F header retains frontend I/O assembly. |
| 4 | src/ntvdm-exe/softpc/include/mvdm_vm_wake.h | Integrated under compat/include/mvdm_vm_wake.h: exact-generation copied append, explicit peek/consume, retirement/reset. |
| 5 | src/ntvdm-exe/softpc/mvdm_vm_executor.c | Integrated lifecycle: finishing rejects new input before retirement joins callbacks; mvdm_vm_input_return precedes provider destruction and completion. Make/release pairing moved to compat/mvdm_vm_input_bop.c and input-job owner; BIOS return moved to compat/mvdm_vm_guest_io.c. Current F11/F12 handling extends the old candidate. |
| 6 | src/ntvdm-exe/softpc/mvdm_vm_io.c | Superseded by compat/mvdm_vm_input.c: wrapped FIFO copied in order, ownership transferred only on success; batch enqueue capacity/event checks before committing records. Current compat I/O and F frontend wrapper use this provider. |
| 7 | src/ntvdm-exe/softpc/mvdm_vm_notification.c | BOP dispatch moved to compat/mvdm_vm_bridge.c:17 uses real BIOS ingress;18 returns BIOS word and repeat. IRQ notification remains compat/mvdm_vm_notification.c. No success stub found on this production chain. |
| 8 | src/ntvdm-exe/softpc/mvdm_vm_wake.c | Integrated under compat: append overflow/allocation checks, exact VM/generation, peek versus consume, unread-buffer free on retire/reset. |
| 9 | test/ntvdm-exe/softpc/mvdm_vm_notification_test.c | Integrated and expanded: failed generation preserves input; no duplicate return; physical make/release and modifier cases;40-record ordering, append/peek, VM isolation/reuse/reset; conversion failure retains record; F1 and F11/F12 modifiers. Existing CMake target uses current executor/compat providers; converter and broker boundaries are substitutes, not real PIC/guest coverage. |
| 10 | tests/observation/win31_vm_unread_input_child.c | Retained under test/integration/observation, expanded beyond z/sequence/repeat/F1 to extended/OEM and two-VM/two-round roles. Current verify-win31-identity.ps1 checks real child reports and BIOS peek/read; source retained, not an orphaned name match. |

## Validation and limits

Archive patch matches5e2a78c7cf87d2264f377b1d86c2843c27eabddbbf6fa0b9d5fa06e15ea38170.
Base commit exists;20 evidence hashes match, resolving four inert .ps1.txt
archive names. The immutable archive manifest is not rewritten.

Rebuilt only the existing mvdm-vm-notification-test target in x64 and x86 cached
trees; both builds and both CTest runs pass. Inputs and logs are in result.json
and build/t488/reconciliation. The fixture compiles actual input/I/O providers
with its existing ResetEvent failure seam and converter/broker substitutes.
It does not claim physical input, real PIC or a new end-to-end guest run.

Historical T481 S2 closure records ordered >15-word/peek/repeat/F1/F11,
two-VM reuse, CP437 OEM, cancellation and shutdown evidence, with explicit
limits; see docs/etc/operations/m0-t481-multitask-completion-plan.md, S2 closure.
Those results are historical, not freshly rerun. The owner's current manual
acceptance and unchanged T487 product acceptance remain separately recorded.
No source gap was found that justifies replaying guest integration or Full.
Mirror delta0 files/points/lines; product and published package unchanged.
