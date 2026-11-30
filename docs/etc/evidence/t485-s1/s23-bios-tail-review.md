# S23 P23: BIOS files71-75

Reference: raw XP SP1 Git objects at
`a2f6d7c93aa4f11efc51147566d5961c59a8ef89`.
P23 census/receipt contains per-file blob identities, raw-byte and nonerror
measurements. Existing error bodies remain excluded; no new condition,
original guest change, algorithm copy or second execution path is introduced.

| File | Stable points | Before | After | Result |
| --- | --- | --- | --- | --- |
| rom_basc.c | X00778 | 1/1 | 0/0 | Original nonexcluded bytes and positions restored |
| rtc_bios.c | X00779 | 1/1 | 0/0 | Same; RTC implementation unchanged |
| slave_bs.c | X00780-X00782 | 3/4 | 1/2 | Two line fragments removed; EOI port correction remains |
| tape_io.c | X00783-X00805 | 23/24 | 1/2 |22 line fragments removed; descriptor declaration remains |
| virtual.c | X00806-X00808 | 3/9 | 3/9 | Three functional/integration residuals, pending |

## Residuals and minimum implementation

X00782 corrects the original D11 slave EOI from ICA1_PORT_1(A1h) to
ICA1_PORT_0(A0h). Original ica.c interprets A1h as mask data; writing20h
overwrites IMR and leaves ISR active. Sibling re_direct/int_287 already use
A0h. [Actual-object baseline/fixed evidence](../m0-t478-s34-bios-integration.md)
records15 failed assertions before and74 passing checks after. Preserve the
one-expression correction; no port-rewriting shim or fabricated EOI.

X00787 makes retrieve_descr_fields' limit output declaration sys_addr*,
matching the current ULONG* provider and source_limit/target_limit storage.
The CPU40 provider in compat/mvdm_softpc_descriptor_fields.c delegates to the
original CCPU descriptor decoder through the existing CPU interface; it
returns the full32-bit segment limit. A16-bit declaration does not describe
that ABI. This is a declaration consistency boundary, not a claim that every
current compiler turns the old declaration into an immediate runtime fault.
Changing the provider to16-bit instead would truncate limits; deleting the
declaration or duplicating descriptor decode is not a smaller correct repair.

X00806 supplies the existing noreturn invalid-instance function prototype;
it is directly required by X00808. B's provider uses the existing broken-owner
termination convention and does not retry, invent a VM or resume on corruption.

X00807 releases instance_ptr when a subsequent instance-data allocation fails.
The original loop releases each allocated child block but omits its separately
calloc-allocated pointer table before returning FALSE; ownership has not yet
been transferred to vrecs. One free closes that leak at the original rollback
point. Existing niddb-no-retry test intercepts actual object allocation symbols
and checks live allocation count through each failure and teardown.

X00808 bounds the guest virtualising byte and checks the selected instance
table before the last_virtual_byte early return. Original swap_NIDDB directly
indexes vrecs[vb] and dereferences vr_pinst_tbl; delete_NIDDB frees and clears
that table. Thus out-of-range/stale IDs cannot safely reach it, and an equal
last ID is not proof that the instance still exists. Current object fixture
covers stale, out-of-range and active-stale failures, plus valid multi-VM reuse.
Keep one validation at the input boundary, not a fallback VM or second state.

Numeric line anchors attached to these remaining functional insertions are
mapping bookkeeping, not separate retention reasons. Independent markers are
removed. All five residuals are proved/minimized but still pending owner
decision; auditing is not approval. virtual.c is reviewed but unchanged.

## Progress and verification

75/429 ordered files;813/7321 initial points examined,6508 remain.
Pending290, approved0. Delivered batch reduction26points/26lines; cumulative535points/846lines.
Non-guest1340 files,800 byte-identical,844 nonerror-identical,496 different,
7680points/44868lines (deleted32335/added12533). Guest1746 unchanged.

Required ordinary P delivery: cached full build, dual26 publication identity,
current PIC/D11, NIDDB rollback/identity and final-package Win31 enhanced
desktop/window-fullscreen checks, then commit/push. Last Full remains P22
28/28 at70files; no full rerun is warranted for this ordinary batch.

Cached build0, dual26 hashes and all named targeted checks passed.
[Final delivery receipt](s23-p23-result.json).
