# m0-t252 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t252-closure-20260823.md

# M0 T252 Closure — OpenNT guest SFT opaque-token publication

## Result

The required SFT token seam was already code complete.  No guest overlay,
adapter replacement, Bochs change or new handle manager is justified.

The retained OpenNT guest source keeps the original four-byte `sf_NTHandle`
layout.  Existing v2 imported DEM Open/Create returns a shared opaque token in
the original `AX:BP` order; original guest source stores it low-word then
high-word.  DEM consumers reconstruct the token in `AX:BP`; Redirector's
original `MapNtHandle` reconstructs it in `BP:BX`.  The existing session-owned
manager resolves and releases only that token, never a host `HANDLE` from
guest memory.

The NT4 VDD `VDD*NtHandle` helpers remain excluded as intended: they require
the unavailable SAS/flat guest-pointer product composition and would cast raw
handles.  No admitted BOP route needs them.

## Evidence and verification

[T252 S1 source/ABI audit](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t252-s1-guest-sft-opaque-token-audit-001.md.txt)
records every producer/consumer/lifetime group.  The formal Ninja shared
handle-manager and imported DEM-file fixtures were rebuilt and passed outside
the sandbox.

## Transfer

`57:23/24` no longer wait on an SFT-token feature.  Their only remaining
precondition is a selector-blind native guest-interrupt completion delivery
contract for the existing original `int5c.asm` ANR path.  That task may not
restore raw callbacks, CCPU, CSR/BaseSrv or guest-handle pointers.

Local commit `dcf37c61` is pending remote delivery under the same configured
egress limitation recorded by T251.

