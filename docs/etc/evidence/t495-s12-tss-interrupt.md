# T495 S12: full TSS ESP on interrupt stack switch

## Scope and contract

Baseline26fb12a10. Owner approved importing the audited one-line correction
and real-instruction regression, then explicitly selected Small delivery:
full cached build, dual publication, all units, commit, push. No integration
tests are authorized or claimed for this packet. Both SPC386/SPC486 are required.

The selected XP CCPU c_intr.c loads the new SS before calling set_current_SP.
For SS.B=0 that helper changes only SP, retaining the previous ESP high half.
The TSS pointer must instead replace full ESP; SS.B determines subsequent
stack addressing. The 286 TSS reader zero-extends its SP; the 386 TSS reader
loads all32 bits. Existing CALLF already follows this contract.

Only this call changes to SET_ESP(new_sp). Descriptor/space/IP checks, old
stack capture, frame push order, fault paths and ordinary stack helpers stay
unchanged. IRET/RETF restore frame-defined widths and are not substituted.
No Compat code, new API, allocation, guest-version condition or fallback.
The complete CPU profile is protected interrupt privilege stack transition;
stack and fetch/control participate. Scalar and RMW/string instruction groups
are unaffected because neither their decoders nor shared helpers change.

## Source and minimality

Read-only reference: SoftPC commit a79c6ccffda27646a63dc5a8d48444fd205a8d55,
not its unrelated uncommitted work. Same setter and location are retained;
no adjacent dependency or unrelated CALL change is imported. The existing
XP owner is directly composable; a new shim would add an unnecessary owner
and cannot justify leaving the incorrect register load in place. The bounded
registered mirror correction is necessary. No replacement implementation is
introduced; existing SET_ESP supplies the operation.

Instruction contract: [INT operation](https://www.felixcloutier.com/x86/intn:into:int3:int1)
loads ESP from NewESP independently of gate/stack widths. This evidence is
separate from the neighboring project's test results.

## Real instruction controls

The maintained stack-transition unit now executes CD80 through the production
c_main decoder, INTx and do_intrupt, with the existing D6FE unsimulate instruction
at the destination. Only host exception observation and explicit no-intercept
software INT hooks are test seams. Production SAS, descriptor validation and
push implementation are linked. The map check includes c_intr.obj.

Matrix:2 TSS widths x2 gate widths x2 SS.B widths x3 outcomes=24 new cases.
Each positive case checks full ESP, CPL/CS/SS/EIP, flags and all five frame
items at the SS.B-selected address. Old ESP=A5A58000, new TSS32 ESP=18000,
TSS16 SP=8000. Negative cases check nonpresent SS and insufficient stack
space, including unchanged old context at the original fault boundary.
Existing48 CALLF/RETF/IRET checks are retained:72 assertions per CPU run.

Both original-code profiles fail exactly four positive SS.B=0 cases with
ESP=A5A57FF6 or A5A57FEC; other68 checks pass. The first attempt used an old
void software-interrupt seam and timed out. That invalid fixture is not CPU
failure evidence; the unit-local BOOL hook returns FALSE so INT reaches its
original owner. [Audit](t495-s12-tss-interrupt/audit.json) retains valid negatives.

## Delivery and limits

Full cached tools/build.cmd completed successfully. Initial staging used the
archive container instead of its WINNT root and was rejected. Publication's
first preflight rejected lowercase system32 versus actual SYSTEM32. Neither
failure changed a destination. Corrected staging and transactional publication
succeeded; [receipt](t495-s12-tss-interrupt/publication.json) verifies26 hashes.
Final complete checkpoint passes866/866; both profiles pass all72 stack
assertions, including the24 new real-INT cases. The existing runner still
reports194 cases outside the unit selection; they are not claimed as passes.
[Unit receipt](t495-s12-tss-interrupt/unit-checkpoint.json) records actual compile
profiles and source identities. Preparation 1.216s,
cached unit builds 204.634s, execution 81.590s,
wall elapsed 238.928s; parallel lane times are not wall sums.
Package0E250990-6006-4B9B-93B0-F9C30BA420F5 has26 matching destination hashes.
Only ntvdm.exe's unstamped input changes;12 other inputs remain identical to
S11. Existing fixture duplicate-symbol link warnings reflect its documented
host seams, not an alternate CPU implementation. Integration is deliberately
not run. [Closure](../../history/m0-t495-s12-closure.md) records Small delivery.
No new assertion covers V86/error-code delivery, page faults, hardware interrupt
acknowledgement, guest desktop behavior or a full install. Those remain limits,
not inferred passes from the CPU unit matrix.

## Diff accounting

Production:one mirror file,+1/-1, net0; Compat0, original guest0. New register
X10552 is in both existing ledgers. Source line count and #line mapping do not
change; all11 excluded branch records remain. Byte-sensitive non-guest census:
1418 files;857 byte-identical unchanged; non-error-identical1150 to1149;
differing268 to269;3935 to3936 points;35925 to35927 changed lines. Batch delta
+1 point/+2 lines. All1746 guest files remain byte-identical; unresolved0.
See [before](t495-s12-tss-interrupt/census-before.json) and
[after](t495-s12-tss-interrupt/census-after.json). No whole-repository audit is
claimed: this packet reviews one new correction and preserves prior dispositions.
