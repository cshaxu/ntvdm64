# m0-t232 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t232-closure-20260820.md

# M0 T232 Closure — Unified Host-Handle Manager

> **Superseded ABI conclusion:** M0 T234 replaces T232's initial 16-bit
> opaque-ID conclusion with a same-width 32-bit opaque-ID representation.
> This history record remains the closure of the prior cleanup work; see the
> active T234 packet in [Status](../states/CURRENT.md) for the correction.

## Outcome

M0 T232 closes on 2026-08-20. It replaces every active non-v1 DEM and
COMMAND private host-handle/token table with the adapter-owned
`bx_ntvdm_host_handle_manager`. This is the registered `BX-VDM-001` adapter
ABI divergence from the original OpenNT NT4 host-handle representation.

## Delivered Contract

- External Win32 `HANDLE` values stay host-private on both x86 and x64.
- Guest-visible values are opaque, nonzero 16-bit IDs with two indexes,
  monotonic allocation, idempotent publication, and explicit owned/borrowed
  cleanup.
- DEM preserves its historical `AX:BP` layout and rejects nonzero high-word
  input before lookup.
- COMMAND preserves its historical `BX:CX` layout, publishes a zero high
  half, and rejects a nonzero high half during launch/redirection lookup.
- No non-v1 product route or formal fixture retains a private
  host-handle/token table.

## Verification

- The full `build/M0-T232-S1/formal-r1` MSVC x64 `/MT` Ninja graph built
  successfully (82 incremental actions).
- Seven focused manager, DEM, and COMMAND fixtures exited zero; their exact
  results are recorded in [S3](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/t232-s3-command-unified-handle-migration-result-001.md.txt)
  and [S4](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/t232-s4-non-v1-handle-cleanup-result-001.md.txt).
- A source sweep verified that the remaining `HANDLE roots[26]` declarations
  are drive-root projection state, not a guest-token map.

## Boundary And Transfer

This is a representation/lifetime closure, not a DOS JFN/SFT implementation,
XMS allocation-handle implementation, or a claim of native DEM/COMMAND
concurrent execution. When a combined native session is admitted, it must own
and inject one instance of this manager. Future owner packages consume the
manager rather than recreate token tables.

Retained `bop-v1` comparison material and unrelated untracked S58 research
were intentionally excluded from this task.

