# Win3.1 windowed DOS display continuity

Closed in T492 S7; see the [delivery evidence](../etc/evidence/t492-s1/s7-window-continuity.md).

The owner admits a host repair for intermittent loss of the KVM window while
starting and exiting DOS programs from an enhanced-mode Windows 3.1 DOS
window. Preserve the last complete frontend-owned frame during temporary
release of graphics storage and during the associated binding handoff.
Actual Console return and failed presentation still retire the frame.

The [current work packet](../states/CURRENT.md) and
[T492 follow-on plan](../etc/operations/t492-follow-on-plan.md) specify
the isolated comparison, cleanup and acceptance scope.
