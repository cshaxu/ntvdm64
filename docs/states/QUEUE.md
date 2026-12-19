# Queue

This is the authoritative ordered queue of unnumbered candidate packages.
Only [Current](CURRENT.md) admits an active task. The lifecycle, USER-object,
selected classic-DDE and sound/multimedia packages are owner-closed. Remaining candidates retain their relative scope; the table
ordinal is recomputed for the remaining rows. The [WOW32 program](../history/m0-td-retired-proposal-wow32-production-completion-002.md)
and its approved cross-package mappings remain inherited without dropped rows.

The [WOW32 minimum-diff admission governance](../etc/operations/wow32-queue-minimal-diff-admission-governance.md)
links every remaining WOW32 candidate to the OpenNT-only seam ledger and
classifies its admission gate. It does not reorder this Queue, admit work, or
turn static audit closure into product/runtime completion. Every candidate
proposal applies that rule before adding a mirror difference or adapter. The
active-packet transition does not change any candidate's proposed scope.

| Remaining stable order | Candidate implementation package | Proposal |
| --- | --- | --- |
| 1 | WOW window refresh and publication efficiency — remove duplicate USER queries, repeated local scans and needless work during dialog creation, message processing and idle time. | [Proposal](../proposals/proposal-wow-window-refresh-001.md) |
| 2 | Mirror difference necessity and removal — recheck all residual differences against SoftPC's production reachability and necessity criteria, restore originals and minimize justified changes. | [Proposal](../proposals/proposal-mirror-diff-necessity-001.md) |
| 3 | Component quality review and repair — apply seven quality criteria to every component and its tests, correct findings and verify each repair. | [Proposal](../proposals/proposal-component-quality-review-001.md) |
| 4 | A–F layer quality and architecture optimization — review shared ownership, actual dependencies and duplicated work across components and layers. | [Proposal](../proposals/proposal-layer-quality-architecture-001.md) |
| 5 | Whole-system architecture and performance optimization — lifecycle, end-to-end workloads, dependency and shared test review carried forward from the component and horizontal reviews. | [Proposal](../proposals/proposal-whole-system-architecture-performance-001.md) |

## Historical dispositions

The owner closed the [file access and XP review](CURRENT.md#recent-m0-closures).

[Windows 9x driver consolidation and naming](../proposals/proposal-win9x-driver-consolidation-001.md)
was integrated into main and [closed by the owner](CURRENT.md#recent-m0-closures) after the Full stability review.


The owner closed the CPU profile and XP mirror review and the shared Windows Setup task. See [Current](CURRENT.md#recent-m0-closures) for acceptance limits.

The owner closed [XP MVDM capability expansion and footprint reduction](CURRENT.md#recent-m0-closures)
after its inventory, source-boundary delivery and ABI cleanup.

On 2026-12-08 the owner cancelled three candidates: [Guest Windows / host bidirectional launch routing](../history/m0-td-retired-proposal-win31-bidirectional-launch-routing-001.md),
[Host-rendered Win32 applications inside guest Windows](../history/m0-td-retired-proposal-win31-host-window-presentation-001.md),
[Hardware-virtualized guest CPU acceleration](../history/m0-td-retired-proposal-hardware-virtualized-guest-cpu-001.md).

The following dated admissions and queue removals are historical. They do not
describe the current active task or add candidates to the table above. See the
[proposal archive index](../history/m0-td-proposal-archive-reconciliation.md).

The owner confirms the Windows 2.03 Setup patch package is complete and removes
it from the queue. Its [proposal](../history/m0-td-retired-proposal-win203-setup-installation-001.md)
is retained for traceability, not pending work.

The owner cancels the Windows 1.01 host-application launch candidate and removes
it from the queue. Its [proposal](../history/m0-td-retired-proposal-win101-host-application-launch-001.md)
is historical planning material, not pending work.

The external system launch loader candidate was removed from the queue.
Its proposal remains as historical planning material; it is not pending.

The owner accepts the original WOW32 and VDMREDIR PE runtime imports from
NTVDM and removes their elimination candidate from the queue. Its
[proposal](../history/m0-td-retired-proposal-worker-runtime-import-boundary-001.md) is
retained as historical planning material and is not pending.

The owner split the former multitasking frontend/VxD candidate into the host
frontend foundation followed by the guest driver and NTVDM bridge. The split
retains the remaining candidates' relative order. The host foundation is delivered in its
[host foundation record](../history/m0-td-retired-proposal-host-common-frontend-foundation-001.md). The guest driver work was delivered within [closed multitask task](CURRENT.md#recent-m0-closures), with explicit retained boundaries.

On 2026-10-29 the owner moved further SOL Options and related WOW multi-window
performance optimization out of the active task and directed its candidate to
the end of the queue at that time. This does not waive the active task's correctness or test
obligations, including the separately observed native-return error 1400.

Earlier original-recovery admissions and queue reorderings are retained in
the planning history linked below. The table above is the current
queue order; historical positions do not add or reorder pending work.

The owner confirms the former third candidate, Windows 3.1 ordinary-Setup
post-copy protected-mode transition recovery, is complete and directs its
removal. Its [proposal](../history/m0-td-retired-proposal-win31-ordinary-setup-protected-mode-transition-001.md)
is retained for traceability, not pending work. The owner reordered the remaining
candidates and added the Windows XP NTVDM baseline upgrade; this planning
update does not change the active packet.

[Prior planning and unresolved audit-family mapping](../etc/operations/queue-planning-history.md)
are retained as supporting history, not additional queued or admitted tasks.
The [closed broker proposal](../history/m0-td-retired-proposal-cross-process-broker-closure-001.md)
also remains linked for requirement traceability; it is not a queued candidate.

The guest multitasking bridge task is closed; see [closed multitask task](CURRENT.md#recent-m0-closures). Remaining candidates retain their relative order.

The original-code recovery package is closed and its results are integrated
into main; its dedicated worktree has been deleted. The
[current status and closure links](CURRENT.md) retains the findings and
limitations for traceability. It is not an additional queued task, and its
historical inventory coverage does not create pending work. The candidates above retain their current scope and order.

The mirror-diff audit/minimization and component ownership task is
[closed](CURRENT.md#recent-m0-closures). Its [proposal](../history/m0-td-retired-proposal-unconnected-mirror-diff-cleanup-001.md)
is historical; retained decisions remain explicit. Remaining candidates keep their order.

The former windowed DOS text candidate was handled by [closed multitask task](CURRENT.md#recent-m0-closures); it is not a separate queued task.

The guest multitask I/O completion candidate was handled by [closed multitask task](CURRENT.md#recent-m0-closures). Its explicit unresolved boundaries remain in TODO, not a duplicate queued task.

The restart-to-MS-DOS investigation is [closed with evidence](CURRENT.md#recent-m0-closures).
Owner update 2026-11-29 moves its unresolved implementation out of the XP
baseline upgrade to the admitted XP capability scope.
No successful repair is claimed.
The implementation-minimization review is closed with [its closure](CURRENT.md#recent-m0-closures).

The unified CMD-only build/release candidate is admitted through [Current](CURRENT.md).
Its [proposal](../history/m0-td-retired-proposal-unified-build-cmd-release-001.md) is no longer pending; the remaining order is unchanged.

The redundant queue/state-machine cleanup is admitted through Current; its standalone candidate is no longer pending.

Owner correction2026-12-03: WOW multi-window performance is accepted and closed, not a remaining candidate. Preserved guest I/O reconciliation is owner-closed. Retained runtime bug governance is owner-closed. Windows95 Setup installation is now admitted through [Current](CURRENT.md). The remaining order is unchanged.

The mapping and Windows95 Setup task is [closed](CURRENT.md#recent-m0-closures) after final audit and Full35/35. Its Windows95 Setup work does not close the independent restart-to-MS-DOS candidate; remaining order is unchanged.

The owner closed the admitted DOS restart investigation with its bare WIN
boundary accepted. It is not requeued; the remaining candidates retain their order.
See the latest closure linked from [Current](CURRENT.md).

The Win3.1 performance candidate is [owner-closed](CURRENT.md#recent-m0-closures).
It is not requeued; the four remaining candidates keep their order.

The owner admitted project-wide script cleanup on 2026-12-05. The audit, script
retirement and PowerShell and Python migration are [closed](CURRENT.md#recent-m0-closures).
The remaining queue order is unchanged.
