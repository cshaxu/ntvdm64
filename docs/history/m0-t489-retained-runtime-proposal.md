# Retained scope — runtime issue review

Historical scope, owner-closed on 2026-12-03. The [final closure](m0-t489-closure.md) supersedes the earlier repair/admission intentions below. Original findings remain evidence, not an active repair queue.

## Status and owner request

On 2026-12-03 the owner directed the five defects below to a separate bug
governance candidate at the end of Queue. Evidence is relocated into docs.
Owner update2026-12-03 admits T489 S1 through CURRENT. No issue is claimed currently reproduced or fixed by admission.

## Required procedure

For each item, preserve the original negative/control evidence, establish
whether the symptom still occurs on the then-current package, identify its
source owner and distinguish a project defect from an immutable original guest
limitation. Repair demonstrated project defects in their existing owner and
verify both the failing case and unaffected controls. Record exact package,
configuration, observations and remaining limits. A non-reproduction alone
does not explain or close an attributed defect.

For original guest limitations, research a policy-compatible remedy. Do not
patch or rebuild original guest files, change runtime guest instructions,
silently truncate environments, fake success, or introduce allocator exceptions.
If no admitted remedy exists, obtain an explicit bounded disposition rather
than reporting a passing repair.

## Five scoped issues

The original debt statements and evidence links are reproduced below by the
directory-retirement migration. Their historical priority labels do not reorder
the candidate queue.

| Historical priority | Defect and evidence | Required boundary |
| --- | --- | --- |
| P2 | Native Shell nested catch-and-resume diagnostic can fail in Windows.Storage without the project adapter; exact internal cause remains unknown. Ordinary guest Shell and outer-unwind controls pass. | Preserve the diagnostic boundary; investigate on an admitted supported-call witness rather than normalize or suppress exceptions. [Actual adapter/direct controls](../../docs/etc/evidence/historical-audits/mvdm-audit/t483-b-c1-dependencies/p69-shell-provider-review.json). |
| P2 | Historical sevid019.c odd-target full-copy oracle fails28/56 cases: count is decremented before the leading byte is copied. Separate prefix and lifetime checks do not prove full-copy correctness. | Retain as independent video-copy debt, not a DOS4GW regression or a completed repair. Rebind the probe to current source before future investigation. [Source and controls](../../docs/etc/evidence/historical-audits/mvdm-audit/t483-remaining-reaudit/r0642-r0647-vram-copy-review.json). |
| P3 | Isolated DOS DIR prints malformed timestamps and `The parameter is incorrect.` for some fixture files on both the P26 baseline and P62 release. Launch/repeated DIR/exit passes; date rendering is not covered by that gate. | Retain as independent rendering/date-conversion investigation; no source attribution or guest workaround. [P62 control evidence](../../docs/etc/evidence/historical-audits/mvdm-audit/t483-c-layer-dependencies/s14-p62-lease-owner.json). |
| P1 | Confirmed original DOS4GW 1.97 long-PATH overflow: its unbounded copy overwrites the COMSPEC constant, then the environment-query stack return address; RETF at 0237:6F12 faults. Normal user environment and a synthetic 1023-character PATH reproduce it; shorter controls reach graphics. Separate R6009 and giant-environment COMMAND failures are not attributed to this chain. | Preserve the original guest; no CPU workaround, silent environment truncation or guest patch. Explicit caller-local short PATH is only a temporary workaround, not product acceptance. [Writer evidence and controls](../../docs/etc/evidence/historical-audits/mvdm-audit/dos4gw-nesticle-integration.md.txt). |
| P1 | Confirmed original guest COMMAND.COM bug: `rdata.asm::EndInit` releases INIT, yet later reads INIT-resident `EnvSiz` and `Alloc_error`. With a sufficiently large inherited environment an in-bounds copy can reuse that discarded area and overwrite DS:203C. The same guest binary was observed under low DOS and DOS=HIGH, and the current failure was directly traced in [S13](../etc/evidence/m0-t448-s13-uncertain-todo-audit.md#direct-guest-state-attribution-of-the-current-inherited-environment-failure). The same EnvSiz overwrite has also been observed during a long-PATH Win16 startup; see [WOW witness](../../docs/etc/evidence/historical-audits/mvdm-audit/s11-foundation-evidence/idle-comment-integrated/wow-env-attribution/review.md.txt). The original source, map and independent environment controls are preserved in [writer attribution](../etc/evidence/m0-t447-s3-control-source-audit.md#follow-up-environment-writer-attribution-and-class-collection-repair), [direct copy](../etc/evidence/m0-t420-s35-xms-capability-progress.md#direct-environment-copy-witness) and [DOS=HIGH evidence](../etc/evidence/m0-t423-s12-ntw32-backend.md#startup-failure-attribution-r125-r126). This is not an XMS allocation, host lease or DIV331 capacity defect. | Preserve the immutable guest and failing reproducer. No guest rebuild, binary/runtime patch, environment truncation, injected /E:, forced DOS=HIGH or allocator special case is authorized. Future remediation requires a separately approved policy-compatible design and ordinary-environment low-DOS regression; short-environment passes do not fix or certify this boundary. |

## Acceptance

Deliver a five-row disposition table with current reproducer/control results,
attribution, repair or explicit remaining boundary, and focused regression
evidence. Ordinary native Shell, DOS file listing, DOS4GW startup and Win16
startup controls must remain scoped to the changed owners. This package does
not absorb unrelated TODO items or reopen already accepted platform gaps.
