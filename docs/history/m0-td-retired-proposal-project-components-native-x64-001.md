# Proposal — Native x64 launcher, frontend and monitor

> Archived planning record (2026-12-03): Historical planning; not currently queued or active.
> Former admissions, queue positions and future instructions below are historical.
> Scope and unresolved findings are retained; this move does not assert completion
> of unverified work. [Disposition index](m0-td-proposal-archive-reconciliation.md).

## Status and dependency

Owner originally placed this candidate at Queue head after native-worker/Hook
delivery. The revised delivered baseline retains one x86 NTVWM and both
Hook widths. Owner now admits this candidate; [Status](../states/CURRENT.md)
owns its only active packet and the
[migration plan](../etc/operations/t433-native-components-x64-plan.md) its
bounded sequence. This package migrates
run16.exe, ntcon.exe, ntmon.exe and, by the owner's latest expansion, the
single ntvwm.exe to x64-only builds without changing their roles.
NTSRV remains x86 during RUN16 migration. Owner subsequently plans a single
AMD64 NTSRV stage immediately afterward, before final integrated delivery;
NTVDM, WOW32.DLL and VDMREDIR.DLL remain x86 and both Hook widths remain
available. NTCON is the visible frontend, not the native worker. The planned
service stage requires its own admission and bounded original-source audit.
S6 has now received both: the owner approves the audited one-file/seven-expression
original adaptation and the corresponding finite native service implementation,
mixed-width verification and coherent publication. No further stage is admitted.

## Objective and boundary

- Preserve run16 classification/submission/direct-result semantics and CLI.
- Preserve NTCON's worker-neutral Console/Window, logical surface and single
  NTSRV-authorized I/O connection; preserve NTMON's service-only projection.
- Rebuild each selected static dependency and RPC client for its consumer ABI,
  with separate x86/x64 generated/object/library/CRT roots below build/.
- Retain NTSRV control authority, actual native child identity/waits/results,
  original x86 CCPU40/WOW execution and the established worker handoff.
- Keep all installed images at the existing product-relative system32 paths.
  Do not globally disable WOW64 redirection or silently change user search.

No x64 MVDM/WOW32/VDMREDIR, dual NTSRV or NTVWM, new scheduler/registry, frontend kind branch,
guest mutation or additional resident helper is selected. The preceding
package's approved installer mechanism is reused, not redesigned here.

## Source-first porting audit

At admission recheck actual link maps, not merely archive names. Existing maps
show run16 selects original vdm.c classifier/command/environment code,
csrutil.c capture and RTL environ/error; NTCON selects project Base bindings,
not those original bodies, and NTMON has neither closure. Historical x86
assembly being present in a library does not prove it is linked into a consumer.

Audit native SECTION_IMAGE_INFORMATION/syscall declarations, original
same-machine classification, pointer narrowing, task-ID versus HANDLE carriers,
private TLS PEB/TEB projections, environment sizes and capture ownership. Record
which bytes reach the public OS ABI and which remain private local structures.
Do not assume every ULONG is a pointer or every capture field is exercised.

Attempt unchanged original composition with an architecture-correct bounded
ABI facade first. If a source change is unavoidable, register the smallest
owner-correct diff and compare retained behavior. A large uncomposable slice
requires a reviewed alternative, not permission to write another classifier.
Run16 and both Hooks retain one discovery/recognition contract; no independent
resolver or extension-only parser. Reuse the preceding Hook64 ABI conclusions.

## Proposed implementation sequence

The migration plan records the owner's sequence: dependency/ABI audit and
design, NTVWM, NTCON, NTMON, RUN16, then the newly planned S6 NTSRV native
migration; S7 then verifies mixed16/32/64-bit BAT execution through run16-started
x86/AMD64 CMD and both Hooks. Final integrated delivery shifts to S8. This
test stage covers shared discovery, sequential/nested launches, real waits/
exit codes/ERRORLEVEL, redirection, Console/Window handoff and failure cleanup;
Win16 retains its existing startup-only/accepted-frontier boundary. No universal
BAT compatibility, helper or scheduler is implied. The service stage
keeps existing fixed32 RPC/receipt/task fields and native-width local resources,
preserving original BaseSrv algorithms. Its incremental original-mirror diff
should not exceed delivered RUN16's migration; compare changed files, code/
declaration lines and expressions before implementation, and request review
if exceeding that budget or changing an original algorithm is necessary.
The migration plan records the complete audit, stop and verification boundary.
Shared dependencies are rebuilt with the first selected consumer
and reused by identity, not introduced as another component stage. Each
component stage retains its own build/runtime/publication gate. Only Status admits an active S;
this proposal does not allocate or authorize simultaneous implementation.

## Acceptance

Prove actual image widths and independent object closures; x64 clients with
x86 NTSRV, authenticated resource transfer and version-mismatch negatives;
Hook32/64 context-only delivery to x64 run16; native32/64 and DOS/Win16
classification; native child real handles/exit codes; independent roots,
disconnect/failure cleanup, worker reuse and DOS/native bidirectional handoff.
Retain Console17/Window17 and independent WOW frontiers against the preceding
verified package. Seal/recover/publish one coherent ten-image set and verify
its hashes. Compiler/linker success alone is not runtime acceptance.

All generated/build/test products remain below build/; preserve other-session
changes. Admission/design changes no production source, process or deployed file.
