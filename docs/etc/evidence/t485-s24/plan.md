# T485 S24 - Queue and state ownership cleanup

Owner admitted this S on 2026-12-01. [Current](../../../states/CURRENT.md)
is the active authority. The next packet is S25 XP production interface repairs. Non-mvdm mirror
minimization follows at S26 and final guest reconciliation at S27. Preserve their scope and existing evidence.

## Scope and ordered delivery

Use the completed [source audit](../queue-state-audit.md) and
[production snapshot](../queue-state-production-files.csv). The
[item register](items.csv) preserves 37 numbered slots in finding order: 36 active dispositions and one owner-withdrawn Q030 slot; seven
machinery reductions plus the separately recorded correctness and obsolete-code
items. Repeated mentions of one shared fix are one item, not duplicate commits.
Retained mechanisms are not changes. Recheck current callers before each item;
record a disproved finding explicitly rather than making an unnecessary change.

Each P completes its whole ownership change, then cached full build, publication
to assets/release and O:/WINNT/SYSTEM32, relevant tests on that final package,
commit and push. No later item starts implementation before that delivery.
S closure runs the big five-step delivery including Full and reconciles every
row, remaining actual handoffs and source/package identities. Audit completion
is not implementation completion. Do not add queues or a parallel state machine.

Only non-mirror production code and its directly coupled tests/build bindings
are cleanup targets. Preserve original guest binaries and mirror semantics.
Read original callers as evidence; any necessary mirror edit must follow current
architecture and diff approvals rather than silently expanding this cleanup.
Retain required cross-thread/process handoffs, native message affinity, exact
completion identity and NTSRV lifecycle authority. Report each item's removed
mechanism, resource/error contract, tests, publication and commit/push state.

Other-session repository cleanup is already present in this shared worktree.
Preserve it and exclude it from product commits unless separately authorized;
never reset or stage all changes indiscriminately. No alternate worktree or
parallel build tree is created. Disposable build evidence stays under build;
temporary installations use O:/tmp under the existing cleanup policy.

## Starting state

S23 is owner-closed at P102; original S24 had zero source edits/deliveries.
S24 cleanup starts at 0/37 delivered and 0/8 machinery reductions delivered.
First P owns Q002's seven invalid-key early returns; mirror diff target is zero.

## Deliveries

- [P1 frontend event ownership](p1.md): build, dual publication and targeted acceptance passed; committed and pushed as a26fde97c.
- [P2 unconsumed input event](p2.md): cached build, dual publication, three native fixtures and Product8/8 passed; containing P2 commit.
- [P3 unused input close state](p3.md): cached build, dual publication, private Window and Window17/17 passed; containing P3 commit.
- [P4 presentation cancellation](p4.md): cached build, dual publication, cancellation/lifecycle fixtures and Window17/17 passed; containing P4 commit.
- [P5 synchronous activation](p5.md): cached build, dual publication, transport3/3, Window17/17, native/DOS parent return and graphics2/2 passed; containing P5 commit.
- [P6 partial registry clone](p6.md): cached build, dual publication, all22 allocation failures, deep clone, persistence/concurrency/rollback and Product8/8 passed; containing P6 commit.
- [P7 async completion storage](p7.md): cached build, dual publication, completion68/0 and Product8/8 passed; containing P7 commit.
- [P8 thread environment ownership](p8.md): cached build and dual publication passed; x86/x64 thread lifetime and final Product8/8 passed; containing P8 commit.

Owner update 2026-12-01: lib-nxvm and mirror code are read-only by default.
Every new change needs explicit approval; earlier small-diff blanket approval
does not apply. P1-P7 and the current P8 contain no changes to these roots.
- [P9 invocation-private drawing lock](p9.md): cached build, dual publication and private original-algorithm/GDI tests passed; containing P9 commit.
- [P10 network font ownership](p10.md): cached build, dual publication and five font fixtures passed; containing P10 commit.

## Owner scope adjustment: Q030

Retain the existing implementation; withdraw this round's simplification
recommendation. Slot P15 remains indexed but requires no code change or empty
P commit. It is excluded from cleanup-delivery and machinery-reduction counts.
The initial remaining-five to remaining-four adjustment changes scope only.
After the independently delivered P9, actual machinery progress is four of
seven delivered, three pending (Q026, Q043, Q058). No pending item is counted
as complete because Q030 was withdrawn. Historical P receipts keep their
then-current counts; Current and this register carry the revised scope.
- [P11 GDI alias retirement](p11.md): cached build, dual publication, native GDI/DIB and final Product8/8 passed; containing P11 commit.
- [P12 registry output validation](p12.md): cached build, dual publication, lock/shutdown and original embedding33/0 passed; containing P12 commit.
- [P13 identical setter branch](p13.md): cached build, dual publication and three native/CCPU window fixtures passed; containing P13 commit.
- [P14 invocation-owned tracing](p14.md): cached build, dual publication, six scope/trace fixtures and Product8/8 passed; containing P14 commit.
- [P16 failed-start rollback](p16.md): three creators share synchronous cleanup; cached build, dual publication, six x86/x64 fixture runs and Product8/8 passed; containing P16 commit.
- [P17 Monitor input mode](p17.md): cached build, dual publication, six cleanup combinations and actual Monitor session passed; containing P17 commit.

- [P18 standard-stream cleanup](p18.md): cached build, dual publication,19 ownership/EOF cases and Product8/8 passed; containing P18 commit.

- [P19 unreachable frontend cleanup](p19.md): cached build, dual publication, instance lifecycle and two final-package native cases passed; containing P19 commit.

- [P20 production snapshot consolidation](p20.md): cached build, dual publication, three service fixtures and final Monitor session passed; containing P20 commit.

- [P21 native result lookup](p21.md): cached build, dual publication, five service fixtures and four final-package native cases passed; containing P21 commit.

- [P22 connection failure cleanup](p22.md): cached build, dual publication, five rollback cases and Product8/8 passed; containing P22 commit.

- [P23 DOS observation retirement](p23.md): cached build, dual publication, DOS/native lifecycle fixtures and Product8/8 passed; containing P23 commit.

- [P24 worker wait release](p24.md): cached build, dual publication,16 real wait lifecycles and Product8/8 passed; containing P24 commit.

- [P25 unused delivery journal](p25.md): cached build, dual publication, original lifecycle, receipt/protocol fixtures and four native cases passed; containing P25 commit.

- [P26 session facade cleanup](p26.md): cached build, dual13, four affected fixtures and Product8/8 passed; containing P26 commit.

- [P27 fixture-only SoftPC units](p27.md): cached build, dual13, CPU/Console/font and four final-package native cases passed; containing P27 commit.

- [P28 cleanup ownership](p28.md): cached build, dual13, real session failure fixture and seven final-package native/DOS cases passed; containing P28 commit.

- [P29 unused environment installer](p29.md): removes the uncalled worker wrapper; original Base environment projection remains.

- [P30 native joins](p30.md): retains necessary thread handoffs and checks completion before releasing borrowed state.

- [P31 request execution flow](p31.md): removes unreachable startup fallback and flattens preflight while preserving ownership.

- [P32 publication/member cleanup](p32.md): checks successful thread release and removes inert presentation/loop branches.

- [P33 launcher entry cleanup](p33.md): removes test-only wrappers and uses explicit borrowed seed ownership.

- [P34 launcher cleanup](p34.md): removes unreachable undo bookkeeping and consolidates final cleanup.

- [P35 input watcher join](p35.md): require confirmed thread completion before releasing borrowed input state.

- [P36 class capture retained](p36.md): current production callback chain disproves fixture-only removal; not a code simplification.

- [P37 task-close completion](p37.md): replaces auxiliary waiter/ready event with one native completion callback.

Owner update: all stopped side-session changes are included in the unified review and delivery; see [integrated review](integration-audit.md). This supersedes the earlier exclusion of other-session files from this batch.

- [P39 XP console registration declaration](p39.md): Full caught a stale B parameter type; correction and compile-time assertion are in delivery.
