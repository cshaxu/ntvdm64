# M0 T494 closure

The owner approved closure after S1–S3. The
[archived proposal](m0-t494-xp-mvdm-capability-and-footprint-proposal.md)
preserves the original goal and the
[admitted plan](../etc/operations/t494-xp-mvdm-capability-and-footprint.md)
records the work sequence. The queue has no unadmitted candidates and
no subsequent task was admitted.

| Subtask | Disposition | Evidence |
| --- | --- | --- |
| S1 | Completed the XP SP1 MVDM host source and provider inventory. | [Source-component closure](../etc/evidence/t494-s1-source-closure.md) and [symbol and export audit](../etc/evidence/t494-s1-closure-audit.md) |
| S2 | Delivered the four source-boundary repairs and verified the final package. | [Delivery](../etc/evidence/t494-s2-delivery.md) and [Full receipt](../etc/evidence/t494-s2-full-verification.json) |
| S3 | Delivered the approved ABI, build-input, HWND and native NT I/O cleanup. | [Delivery](../etc/evidence/t494-s3-delivery.md) and [Full receipt](../etc/evidence/t494-s3-full-verification.json) |

The accepted delivery commit is `912d71d7b`. The cached full build produced
package `A64F187C-A326-4982-9BF7-5C346231DA1D`. All 13 host image hashes
match at both publication destinations. Unfiltered Full passed 37/37
gates, including 597 unit executions, in 568.926 seconds. The S2
non-excluded mirror delta was +1 point and +8 lines. S3 added zero mirror
points or lines and removed 215 net lines of Compat C and header code.
The original guest and `assets/winnt.zip` were preserved.

The [display and RTL evidence](../etc/evidence/t494-s3-architecture-display-rtl.md)
records the host's unavailable physical 8-bpp mode and the OEM conversion
counterexamples supporting retention of the counted conversion/free family.
Closure accepts the verified scope; it does not establish parity for
unavailable capabilities or supersede prior retained guest limitations.

The build residual check passed at T closure. Only `.ccache`, `.ninja`
and `.tools` remain. Acceptance receipts are retained in the repository.
