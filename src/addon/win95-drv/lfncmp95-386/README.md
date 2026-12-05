# LFNCMP95

Experimental static VxD for protected-mode INT21 AX716C in the NTDOS-backed
Win95 profile. It is not a complete LFN filesystem or DOS-return implementation.
No host core, original guest instructions or shared installation are changed.

To capture the original DOS predecessor for query version1, COMPAT95 loads
before IFSHLP. Its lfn.asm exposes the existing saved INT21
predecessor through INT2F AX=E7A5/BX=4C46/CX=1. The Unicode candidate now requests CX=2 for the registered LFNCMP95.DLL
callback at initialization; version 1 remains available for original-entry
consumers; no guessed addresses or duplicate DOS vector storage.
The old byte-path implementation failed with late ordering. The current
Unicode callback passes both early run45 and normal-order run46; that old
failure is not a current version2 ordering restriction.

The bridge validates VM-owned CS/DS descriptors and the supplied offset/extent,
then asks SelectorMapFlat for the base. It copies at most260 bytes, validating
and locking only the currently read page. Win32 committed allocations retain
NOACCESS/GUARD/read-permission checks. A PageQuery MEM_FREE result is accepted
only when CopyPageTable proves a present user-accessible mapping: allocation
metadata is not a universal description of DOS memory. Invalid/unmapped pages
are not faulted in as a substitute for validation.

A bounded V86 scratch buffer carries the Unicode request. IFSMGR BCSToUni
uses the guest character tables; nested execution enters the SYS callback,
which queries the original DOS PSP and dispatches the VDD. The existing DOS
JFT/SFT exports retain handle ownership. Returned
AX/CF and the native per-thread TCB_extErr field preserve observed Win32 error
codes. A busy guard rejects reentry; this is not verified concurrent/lifecycle
support. The copy itself does not require an extra mode-switch wrapper in the
qualified startup and Win32 cases.

DIOC1 returns ten DWORDs: LFN1, ready, requests, successes, failures, reentries,
busy, lastAX, lastCF, SYS callback entry (original DOS entry in pre-Unicode builds). ready means the hook is installed,
not that long-name operations passed. LFNCMP95_TEST_GATE enables diagnostic
activation/trace/bounds controls; these are absent from the ordinary driver.

Current main-tree acceptance is recorded in the [S17 review](../../../../docs/etc/evidence/t490-s17/review.md). Historical side-run numbers are not acceptance of this build. See the [VDD contract](../../lfncmp95-vdd/README.md) and the [test entrypoints](../../../../test/integration/lfncmp95/README.md).
