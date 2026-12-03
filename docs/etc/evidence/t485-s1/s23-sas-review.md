# S23 P29: PIG boundaries and SAS files101-103

Reference: raw XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89 Git objects.
Continue the existing DIR cursor; original guest is unchanged.

| File | Stable IDs | Before points/lines | After | Disposition |
| --- | --- | --- | --- | --- |
| ccpupig.c | X01058 | 1/1 | 0/0 | Restore nonexcluded original layout; preserve original PIG condition and error |
| ccpupig.h | X01059 | 1/1 | 0/0 | Same; final numeric line marker had no following source |
| ccpusas4.c | X01060-X01101 | 42/387 | 14/288 | Restore28 independent markers, fold required mapping into existing adaptation, remove four test-only added helpers |

## Evidence and decisions

The read-only census and source mapping proof are under build/t485-s23/p29.
All1581 matched meaningful SAS original lines retain their original diagnostic
numbers. Existing original error branch bodies alone are excluded. No added
conditional exclusion hides omitted source. Diagnostic numbering does not
justify retaining a functional difference. The PIG files have no nonexcluded
difference; raw excluded padding is reported by the final receipt separately.

X01062-X01063 are declaration bindings for the retained physical mapping,
guest access/location/lease and host-context providers. They declare actual
types and function shapes, rather than copying declarations into the mirror.
Their necessity follows the provider contracts below, not merely a linker
dependency introduced by an earlier adaptation.

X01083 is the physical-to-host mapping boundary. Original nt_mem.c
VdmAddVirtualMemory updates VdmSetPhysRecStructs, while the standalone host
implements those mappings in compat physical_mapping.c. Ordinary Start_of_M_area
addition cannot represent external host pages, unaligned DIB storage, or EMS
aliases. The retained six-line numeric translation/resolution precedes original
normal backing. No second memory engine is introduced. The
[prior whole-source controls](../../../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0439-r0453-investigation.json)
link original SAS/nt_mem: deleting external resolution fails the external+1
pointer assertion; deleting alias translation fails the mapped alias assertion.
These are historical negative controls, not freshly rerun tests. The current
original-external-memory fixture rechecks reversed pages, EMS transfer, allocation
growth/shrink and GDI/guest DIB sharing. The physical-mapping fixture separately
checks the host provider, and is not claimed as real guest acceptance.

X01089/X01090/X01093/X01096-X01098 correct six original BIOS read/write
user-access predicates. CPL3 requires PG_U; CPL0 is supervisor. Original CPL0
selection reverses that test. The prior actual-CCPU negative control records
24 failures in90 cases when restoring the six original predicates. Current
ccpu_bios_access_test executes actual SAS, CPU paging and page tables with both
CPL values, byte/word/dword widths and PTE permissions. Fixing an adapter cannot
repair the permission bits already passed by this original caller.

X01091-X01092/X01094-X01095 preserve word/dword widths from biosDoInst in
protected and virtual-8086 fallback. Original bios1.asm returns AX/EAX; an IU8
cast discards the high bits before return. Existing source-body negative control
returns0x78 instead of0x5678 with original casts. It stubs translation and nested
execution, so is not a full nested-CPU test. The four cast replacements preserve
the original BIOS route and are smaller than replacing that route or compensating
at unrelated callers.

X01101 is the remaining explicit synchronous modern-host access boundary:

| Units | Actual consumers / reason original SAS alone is insufficient |
| --- | --- |
| range_valid, read, write | XMS preflight and lease provider. Original loads/stores may enter BIOS guest execution on translation failure and have no bounded Boolean failure result. Validate overflow, page permission and physical extent before copy; reuse xtrn2phy and original SAS. |
| ccpu acquire/release/copy | worker session memory operations and DEM directory copy. B owns slot/epoch/buffer lifetime; C alone performs SAS access. Wrong owner, stale epoch and failed commit must not release another lease or publish partial acquisition. |
| bound acquire/release wrappers | DEM and registered DPMI/input consumers. Resolve the current active host context synchronously; no outer-layer provider or retained guest pointer. |
| copy_from/copy_to/move | nt_emm, XMS and redirector copy consumers. Raw memcpy cannot traverse distinct guest physical pages or EMS aliases. Existing bounded chunks use the same lease path; overlapping move chooses backward traversal where required. |
| numeric location resolver, acquire/acquire_vm/release, copy_to_guest | DEM file/current-directory and DOS observer consumers; explicit VM high-linear offset is checked before use. Numeric segment:offset does not become an unchecked host pointer. Release clears its wrapper even on failed commit. |

The original SAS algorithms remain the only CPU memory providers. The added
boundary is not justified just by current callers: noncontiguous mappings,
translation failure/reentry, host-buffer ownership and guest/host pointer-width
separation are concrete standalone integration contracts. Replacing these with
an original unbounded pointer would not retain those contracts. Existing lease
fixtures distinguish synthetic memory/owner controls from actual CPU tests;
published Win31 and DOS4GW runs supply separate guest execution evidence.

## Removed autonomous helpers

The four added mvdm_guest_location_read_far, acquire_far, read_u16 and
copy_c_string functions have no production consumers or binary export contract.
A source-wide search finds only declarations, mutual helper calls and three
test sources. They are not original unused code: they are autonomous additions
to the mirror, so keeping them only to satisfy their own tests is circular.
Remove their bodies and declarations, without moving them into compat/shims.

The guest-location fixture now reads a bounded buffer through production
acquire/release and keeps write, zero-length, range, wrong-owner, cancellation
and failed-commit cases. Removed cases exclusively tested the deleted convenience
APIs. The DEM file fixture reads its known-length generated temporary path via
the same production lease, retaining file lifetime assertions. The obsolete
SAS observer stub is removed. No test implements a replacement string scanner
or far-pointer helper. Product algorithms otherwise remain unchanged.

## Verification and delivery

The entire three-file batch and direct test/declaration changes precede cached
full compilation. Ordinary P29 uses dual publication/hash checks, affected
SAS/CPU/lease/DEM fixtures and final-package Win31 enhanced roundtrip and
NESticle checks. P28 is the unchanged last ten-file Full checkpoint. The first
CMD launch used a slash-separated script path and terminated before executing
the build; its failure records are retained. It is not a compile failure.
The final receipt records actual results, pinned object identities, raw and
nonerror counts, global/cumulative deltas and pending decisions.
