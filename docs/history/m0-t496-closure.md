# M0 T496 closure

The owner confirmed all manual acceptance and closed the shared Windows Setup task. This record
supersedes earlier open-stage notes in the [installation plan](../proposals/proposal-win95-setup-installation-001.md).
The review baseline is 68463a66d5. No active stage or automatic continuation
remains. The separately queued driver consolidation proposal is unchanged.

## Evidence and limits

- [S1](m0-t496-s1-closure.md) covered three prepared media copies, artwork,
  cabinet checksums and recovery. The S2 file-copy and S3 deployment
  criteria cannot be inferred from media preparation or installed copies.
  No separate all-system acceptance is claimed for those stages.
- S4 commits d63ddfdb85 and 585cee9287 delivered the installed memory
  request and DOS version selection. [S5](m0-t496-s5-closure.md),
  [S6](m0-t496-s6-closure.md), [S7](m0-t496-s7-closure.md) and
  [S8](m0-t496-s8-closure.md) record XMS, IOS, DOSMGR, memory ownership,
  disk and paging work. [S9](m0-t496-s9-closure.md) records input and
  display on a cold boot of the tested installation.
- S10 commit d0714a0b31 distinguishes drive warnings in desktop experiments.
  Their endpoint was opening a window. [S11 host work](../etc/evidence/t496-s11-p7.md)
  and [addon follow-up](../etc/evidence/t496-s11-p8.md) have separate
  acceptance records. No experimental A20 mask shipped.
- [S12](m0-t496-s12-closure.md) verified the shipped MLTITASK.386 refresh
  and recorded 1068 unit runs and 37 cumulative integration passes with
  identical runtime manifests across the initial run and retry. The
  Windows 3.0 pointer shadow and selection observations are retained.

## Disposition

On 2026-12-15 the owner confirmed completion of all acceptance by
manual testing. This closes the remaining acceptance scope, including
S2 file copy, S3 deployment and the S13 Windows 95, 98 and Me fresh
installation, desktop interaction, shutdown and cold boot criteria.
No stage remains pending.

The source for this final verdict is the owner's confirmation in the
closure conversation. No separate automated S13 run, per-machine timings
or package hashes are inferred from that confirmation. The S12 observations
remain historical evidence and do not imply a separate pointer fix.

Documentation only. No build, publication or guest run was repeated.
The residual check still reports the same 11 non-cache directories as
the [T495 preservation review](m0-t495-closure.md#retained-local-materials).
The shared handoffs, prior test evidence and installation inputs remain
protected. Repository-wide build cleanup has not passed.
