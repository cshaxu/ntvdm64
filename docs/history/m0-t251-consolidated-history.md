# m0-t251 historical record

Consolidated task record. Raw contemporaneous records are retained in the external documentation archive.

## m0-t251-closure-20260823.md

# M0 T251 Closure — Redirector lifecycle, mailslot and async boundary

## Closed scope

T251 establishes the smallest source-derived Redirector composition that can
be recovered without the absent historical `VDMREDIR` provider bodies or a
Bochs semantic change.

- `57:00/01/29/2A` now use one session-owned Redirector lifecycle route.
- Synchronous Direct named-pipe helper operations share that route and the
  existing opaque host-handle manager.
- The complete mailslot owner group `57:09..0F` follows retained
  `mailslot.asm`/`vrmslot.h`: PDB ownership, invented 16-bit identity,
  opaque host-handle token, checked guest buffers, `NetResetEnvironment`
  cleanup and source-shaped errors are all present.
- Async named pipes `57:23/24` have a source/ABI/failure closure, not a false
  feature claim.  Their current `ERROR_INVALID_FUNCTION` terminal is tested
  and records the two prerequisite owner seams: guest SFT opaque-token
  publication and selector-blind `int 5Ch` completion delivery.

## Evidence

- [S2 profile decision](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t251-s2-redirector-profile-source-recovery-decision-001.md.txt)
- [S3 ingress and synchronous helper closure](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t251-s3-redirector-ingress-named-pipe-closure-001.md.txt)
- [S4 source/ABI map](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t251-s4-async-mailslot-source-abi-map-001.md.txt)
- [S4 mailslot group closure](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t251-s4-p1-mailslot-lifecycle-closure-001.md.txt)
- [S4 async pipe boundary](../../docs/etc/evidence/historical-audits/documentation-archive/20260910/etc/evidence/m0-t251-s4-p2-async-named-pipe-source-boundary-001.md.txt)

The formal MSVC/Ninja `t251-s3-redir-ingress-fixture.exe` is rebuilt and run
outside the sandbox.  It proves lifecycle, synchronous helper behavior,
mailslot create/info/write/peek/read/delete/PDB-terminate and the exact async
failure terminal.  Documentation governance and `git diff --check` pass.

## Explicit transfer

T251 does **not** claim remote/network Redirector, NetAPI, NetBIOS/DLC,
VDM-window, or functional async named-pipe completion.  The async dependency
chain is a future cross-owner task: original guest SFT state must publish only
an opaque token, and a selector-blind machine seam must deliver `int5c.asm`'s
guest continuation before bx-vdm can restore the original serialized queue.
It may not be bypassed with a raw `HANDLE`, guest callback, CCPU worker, CSR,
or BaseSrv recreation.

## Delivery

Local reviewed commits are `5e20a6d2`, `e25a4192`, `d700e4fd`, `012f7b74`,
`722938fd`, and `76469c09`.  Remote delivery remains pending because this
execution environment rejected the configured push as sensitive egress; no
alternate push path was attempted.

