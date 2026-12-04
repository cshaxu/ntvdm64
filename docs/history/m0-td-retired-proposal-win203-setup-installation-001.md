# Proposal — Windows 2.03 Setup patch package

> Archived planning record (2026-12-03): Owner-confirmed complete.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Status and owner objective

The owner requests `tools/win203-setup`: a Setup patch package that enables
Windows 2.03 to install and run on the project runtime. The owner authorized implementation in an independent worktree. The package is ready for manual acceptance; see the delivery record below.
Queue owns its current position; the active task remains unchanged.

## Source input

The independent delivery used owner-supplied Wang Windows 2.03 OEM media at
`O:\ewin203`. This records the existing investigation input, not an additional
product runtime root. The original media was not modified; exact executable
and installation hashes remain in the linked delivery evidence.

## Scope

1. Identify the user-supplied Windows 2.03 media and establish the current
   installation and runtime baseline; attribute actual failures before changing
   code or configuration.
2. Reuse applicable `tools/win101-setup` and `tools/win31-setup` mechanisms and
   released assets. Implement `tools/win203-setup` with CMD entry points and
   existing add-on tools; consume package materials from `assets`, not temporary
   build outputs. Do not assume drivers or configuration from another Windows
   version are compatible.
3. Prepare a user-selected installation workflow and installed launcher with
   only necessary configuration or independently authored adaptations. Preserve
   original media and guest binaries under the existing source policy; any new
   exception requires explicit approval. Do not change unrelated setup packages.
4. Verify original Setup completion, Windows 2.03 startup, display, keyboard and
   mouse interaction, representative bundled applications, normal exit and
   restart. Include basic missing/unsupported-input and repeated-application
   checks, and report exact supported media and remaining limits.

## Delivery and acceptance

At admission, define the bounded implementation and integration-test plan.
Completion requires a working end-to-end installation and interactive runtime,
not only script checks or an existing preinstalled image. Follow the current
cached build, applicable regression, asset/tool publication, manifest, commit
and push rules. Implementation status and the bounded validation results are recorded below.

## Independent implementation (2026-11-30)

Delivered on codex/win203-setup without changing the main active packet. Original
Setup, mouse menus, Notepad save, normal exit and restart passed. See
[delivery evidence](../etc/evidence/win203-setup.md). Owner acceptance and main
worktree integration remain pending; this does not close the main mirror task.
