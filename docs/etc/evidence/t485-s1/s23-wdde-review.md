# S23 P85 DDE ownership review

Files352-353 in DIR order: wow32/wdde.c and wdde.h. Baselines are XP blobs
02166f930961ef50603e0dda676d190b4549b680 and
6cbfe7f6cfdff12bccfc922547bd9d8172addf07. No excluded branches.

wdde.c nonerror/raw25points/159lines becomes25/157: two redundant line
directives removed, not two whole points restored. SHA256 changes from
4d9ab420d6614bc8537b509a4cb9b2494c2dfe87f0788ac1e13ea6b0758b330d to
84d730b426d08a3643e051a3566fd3e1a9d625798ced32b332a980e66a1183d8.
894 matched original nonblank diagnostic mappings agree; meaningful source
lines are identical. Build-owned proof: build/t485-s23/p85/wdde.c-proof.json.
wdde.h remains4points/26lines, SHA256
85114841b76f1bbac0776b80376ee06b8b3a70b04d5730db33ea0ee67193df9c.

## Point decisions and original failure counterexamples

All remaining29 points are pending owner decisions, not approved retention.
No unconditional original function, declaration group or data table is omitted.

| Points | Remaining lines | Necessary behavior and evidence |
| --- | ---: | --- |
| X06528-X06529 | 2,2 | Return actual initiator-list acquisition. Original allocation may fail; unconditional reverse deletion for a reentrant same-HWND initiation would then remove the outer record. wmsg16 stores ownershipFlags and wmdisp32 stores dwTmp[3] and deletes only the acquired initiation. The original allocation/list is retained. |
| X06530-X06531 | 2,2 | Pass call-owned conversion receipts and record failure through DDECopyhData16. This function can acquire nested bitmap/metafile objects before the enclosing packet is complete; original success-only alias publication cannot roll back those objects. |
| X06532-X06535 | 7 each | Reject failed DIB/metafile allocation or DDEAddhandle/guest mark; release only the freshly acquired object not registered successfully. The original ignored BOOL result leaves allocations untracked or publishes a partial packet. Exact conversion fixtures exercise first/second marking and nested allocation failure. |
| X06536 | 5 (was6) | Close successful metadata branch and propagate metadata allocation failure. Avoid accessing released metadata on failed tracking; removed a duplicate line421 directive. |
| X06537 | 7 | Roll back only this conversion's aliases and outer guest packet before returning failure. Original returns a nonzero partial packet after nested conversion failure. |
| X06538-X06539 | 2,2 | Equivalent receipt/failure contract for DDECopyhData32; native and guest ownership remain distinct. |
| X06540-X06541 | 7 each | Reject failed native DIB/metadata creation or registration and release the newly allocated object once. |
| X06542 | 2 | Do not create a metafile after metadata registration has failed. Avoid extending failed conversion ownership. |
| X06543 | 7 | Reject failed native metafile conversion/registration; DeleteMetaFile is the correct provider, not GlobalFree. |
| X06544 | 5 (was6) | Do not write hMF into freed native metadata after failed registration; removed intermediate redundant line599. Original metadata assignment itself remains. |
| X06545 | 6 | Roll back acquired native aliases and enclosing native packet, preserving the original guest sender allocation. |
| X06546 | 6 | DDEAddhandle must undo its just-linked node if the existing CallBack16 mark operation is rejected. Returning TRUE in that case loses the guest-arena free notification contract. |
| X06547 | 55 | DDETrackhandle plus directional rollback reuse original DDEAddhandle/find/delete and original allocators. A receipt records at most metadata+metafile+packet (3), or DIB+packet (2), or EXECUTE packet (1). It is per-call scratch, not a second alias table. Actual PostMessage failure consumes the receipt; successful delivery keeps original ACK/free semantics. Rollback32 checks other associations before unmarking/freeing guest aliases and distinguishes metafile versus global memory. |
| X06548 | 2 | Empty-table delete returns FALSE. Original immediately dereferences phDDEFirst, which is null after last-node cleanup; idempotent failed-conversion cleanup must not fault. |
| X06549-X06550 | 2,2 | Propagate CallBack16 admission status, not guest return-value contents, through W32MarkDDEHandle. Existing wshell caller can ignore BOOL; DDEAddhandle consumes it. No duplicate marking algorithm. |
| X06551-X06552 | 2,2 | CopyData lookup requires HEADER bit. Payload bytes can themselves be a valid COPYDATA header in nested sends; matching only the pointer mistakes the outer payload for an existing header. Existing embedded-header tests exercise both directions. |
| X06553 | 12 | The maximum-three receipt layout above is used by original conversion owners, wmsg16 and wumsg post cancellation. Removing it loses exact failure ownership; moving it elsewhere just relocates the same C-private contract. |
| X06554 | 2 | HEADER discriminator shared by actual node creation and lookup in both directions; required by the nested payload/header counterexample. |
| X06555 | 2 | BOOL initiator declaration matches actual acquisition result and original list owner. |
| X06556 | 10 | Declarations for the same directional receipt/mark operations. All have production callers; no unused API or unrelated declaration was deleted. |

## Full chain and minimization choice

Actual consumers are wmdisp32's DDE input converters, wmsg16's DATA/POKE/
EXECUTE conversion, and wumsg's native PostMessage result/cancellation. A
successful in-memory conversion does not prove message delivery. Cancellation
must remove the allocations acquired by that operation without freeing an
independent conversation's resources. Original phDDEFirst remains the sole
alias authority. Restoring original silent failure handling would violate
these failure contracts, not merely fail to compile current adaptation.

One generic allocator hook cannot infer DDE message kind, owning direction,
peer association or the native post result. Moving these helpers into compat
would transfer the same original DDE-layout dependency/complexity, not simplify
it. Retain the existing narrow owner-local receipt and original algorithm.
No new helper, callback, table, queue, polling or runtime behavior is introduced.
Diagnostic mapping alone does not justify retaining any functional difference.

## Evidence limits and delivery

Existing tests inspected: wow_dde_alias_fixture.c (node allocation failure,
mark rejection, shared alias rollback, rejected post, EXECUTE),
wow_dde_conversion16_fixture.c and wow_dde_conversion32_fixture.c (exact
conversion bodies and failure ordering), wow_copydata_lifetime_fixture.c
(embedded headers in both directions). They are bounded ownership tests,
not proof of all guest DDE applications. Initiator acquisition necessity is
the explicit source/list counterexample above, not a claimed new runtime test.

The standard DDE runner builds alias/execute/conversion16/conversion32 and
checks complete expected markers. P84's previous passes retain their own
source identities. This P85 change is formatting only; final-code build,
dual publication and applicable tests remain pending for the cumulative batch.

## P85 delivery

Cached full build0, dual26 hashes, eight core cases and Full32/32 passed.
[Receipt](s23-p85-result.json) supersedes local delivery status above.
360/429 delivered; batch -18points/-20lines;43 residual rows pending.
