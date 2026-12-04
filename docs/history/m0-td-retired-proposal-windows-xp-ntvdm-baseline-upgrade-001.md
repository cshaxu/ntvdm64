# Proposal — Windows XP NTVDM baseline upgrade

> Archived planning record (2026-12-03): Completed admitted scope.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Owner objective and status

Upgrade the project's NTVDM baseline to Windows XP, support audio and long file
names (LFN), update all guest components, and implement necessary modern-host
compatibility repairs. Admitted as M0 T485 under [Current](../states/CURRENT.md).

The source baseline for every batch is Windows XP SP1 (5.1.2600.1106), local winxpscodes commit a2f6d7c93aa4f11efc51147566d5961c59a8ef89, tree Source/XPSP1/NT. The three-way review compares OpenNT, the current project and this SP1 tree. English XP Professional SP3 x86 is the approved binary medium and runtime reference. Differences from SP3 alone do not justify changes to SP1 source.

## Scope

1. Inventory the present host and guest baseline against an identified Windows
   XP NTVDM edition, including all guest components, build and runtime bindings,
   interfaces, source and binary provenance, and compatibility differences.
   Use the pinned SP1 tree under the project owner's recorded T485 decision.
   Identify the source revision and the selected medium for each guest replacement.
2. Plan and implement the baseline transition across the runtime and all guest
   components as a coherent package. Record each component's selected XP
   counterpart, compatibility, deployment identity and any unavailable or
   excluded component; do not silently retain an incompatible mixed baseline.
3. Recover end-to-end audio capability and LFN behavior through their actual
   guest, worker and host owners. Identify supported interfaces and applications,
   preserve error and lifecycle semantics, and test real guest behavior.
4. Identify and repair modern-host incompatibilities from reproducible evidence,
   retaining original behavior and using the smallest justified host adaptation.
   Avoid application-name or path-specific workarounds.
5. Preserve existing DOS, Win16/WOW, graphics, input, worker, service and launch
   capabilities, and explicitly resolve migration, installation and rollback.

The [ordered migration ledger](../etc/evidence/t485-s1/README.md) covers existing mirror components in host, non-MVDM and guest order. Defer XP-only components to the next T unless a current batch demonstrates a necessary dependency. When XP splits existing product behavior into a separate shipped image, admit its product component and build target with that batch. H001 introduces ntvdmd-dll for NTVDMD.DLL.

The owner authorized direct use of the pinned XP source for this migration and its ordinary project deliveries. Record provenance once and carry that decision through all batches. Keep the separate guest media, archive membership and binary identity checks.

## Acceptance

Track the Full cadence against the 159 ordered directory batches. Record the cumulative batch count and package identity in each delivery receipt. For each delivery, run the cached full build, publish to both locations, run targeted tests, commit and push in that order. When a delivery reaches or crosses a multiple of ten batches, also run the Full suite on the published package before committing and pushing. At 24 delivered batches the owner requested an immediate Full checkpoint. The next scheduled checkpoint is 30/159. Record failed gates and verify the corrected package before claiming Full acceptance.

Ship the project-linked binaries built from the pinned XP source and approved host adaptations. Use the selected retail media for ABI and behavior comparisons. Record both hashes when comparing images. Byte equality is a delivery requirement only when explicitly requested for that component and baseline. For H001 the owner accepted the SP1 NTVDMD.DLL build and the SP3 debugger event comparison.

Bind all tests to the selected coherent package and guest identities. Cover
real DOS and Win16 applications, audio output and lifecycle, LFN creation,
enumeration, rename and error handling, long/non-ASCII paths, concurrency,
startup and shutdown, and regressions against the pre-upgrade baseline. Record
unsupported or unavailable components and missing source or media
without claiming the upgrade complete. Existing guest-immutability and source
rules apply unless the owner separately authorizes a specific change.


## Owner scope update: Win95 restart deferred

On 2026-11-29 the owner removes both Win95 restart-to-DOS obligations from
this package and places them at the end of [Queue](../states/QUEUE.md).
The [restart proposal](../proposals/proposal-win95-restart-msdos-investigation-001.md)
retains real localized Exit-to-DOS PIF creation and the separate interactive
DOS-return/re-entry transition, with prior evidence and constraints intact.
Neither is a T485 or S20 exit criterion; neither is claimed repaired.
General LFN support remains in S20. Audio support belongs to S21.

## S sequence and owner insertion

The original S1-S4 deliveries and S5 N001-N003 retain their identities. On
2026-11-26 the owner inserted H001-H036 audit repair before N004. The
[ROI-ordered working plan](../etc/operations/m0-t485-h-repair-plan.md) owns the
detailed sequence and complete file/point assignment; [Current](../states/CURRENT.md)
remains the sole active-packet authority.

S5 finishes its existing P4. Inserted S6-S13 repair and validate the H series.
S14 resumes N004-N012; S15 carries N013-N026; S16-S19 retain the original
G001-G097 groups; S20 focuses on LFN support, followed by S21 audio
support. Owner addition 2026-11-29 appends S22-S25 for a fresh XP mirror-diff
census, mvdm-host simplification, non-mvdm simplification, and guest/final
reconciliation respectively. The subsequent insertions schedule S24 queue/state cleanup, S25 XP production interface repairs, S26 non-mvdm simplification and S27 guest reconciliation and final coherent-package closure.
Win95 restart-to-DOS is queued separately. This renumbers only unstarted S
packets, does not redo delivered N001-N003, and leaves all 159 directory batch
IDs, membership, ordering and Full cadence unchanged. N004 requires the
repair restart gate; S6-S13 do not increase the delivered migration count.

Qualify H001 against the XP debug build graph, including daytona, nec_98, dirs and sources.inc. The six ancestor files booked in H001 have root scope. Retire obsolete paths after confirming XP ownership and updating users. Apply the same three-way reconciliation throughout. A later batch providing an indispensable interface may supply named files early. Credit each file once, record the lead delivery and reconcile the remainder at its normal turn. Independent XP components go to the next T. Report completed batches, files resolved and outstanding dependencies for each S. Apply the active delivery gates to code changes.
