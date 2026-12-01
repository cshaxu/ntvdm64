# Unified mouse release

Owner approved adoption on 2026-12-01 after isolated eight-configuration
feasibility acceptance. One authored `src/addon/mouse-drv/mouse.asm` builds
`assets/release/MOUSE.DRV`; split driver sources and release aliases retire.
No original guest was rebuilt or modified by this change.

The initially adopted build SHA256 was
`A322BEA0965AF7B2A0CF6B5955CEADD51B29A119D064FA99AC89BF30FBF54444`,
identical to candidate19, not a merge of successes from different candidates.
The P86 audit correction below supersedes this image; this table records the
candidate19 evidence, not a rerun of all eight modes on the corrected image.

| Configuration | Actual evidence | Guest exit |
| --- | --- | --- |
| Win1.01 | Setup; mouse Special / End Session / OK | 0 |
| Win2.03 | Setup0; mouse File menu and exit confirmation | 0 |
| Win3.0 real | Program Manager menu and confirmation; graphical Setup0 | 0 |
| Win3.0 standard | Program Manager menu and confirmation | 0 |
| Win3.0 enhanced | Program Manager menu and confirmation | 0 |
| Win3.1 standard | USER move/down/up plus actual File / Exit / OK | 0 |
| Win3.1 enhanced | USER move/down/up plus actual File / Exit / OK | 0 |
| Win95 | USER events; Welcome Close / Start / Shutdown / Yes | 1, approved boundary |

Evidence remains under `build/mouse-single`, indexed by `r19-result.json`
and `PROPOSAL.md`. Win31/95 use existing isolated installations, not fresh
Setup runs. Native private-desktop probes exercise the production guest input
path; this is not physical RDP acceptance or full product regression.
Real DOSX lifecycle passed16 checks (enable, disable, re-enable, explicit WEP).

The NE has absent resources, expected Windows version0 and NEINPROT. Win203
Setup rejects the previous modern empty-resource layout; Win31 accepts the
protected-compatible declaration. Loader-owned automatic data and internal
selector relocations replace the experimental writable-CS alias. Shared
cleanup restores registrations before freeing callbacks. No product-version
runtime special case or second mouse implementation is added.

All five patch packages consume only assets/release/MOUSE.DRV. Win30 no longer
chooses different mouse images for real/protected modes. Original media keeps
its existing adjacent .BAK workflow. This does not migrate already patched
user installations automatically; use the current package on clean media.

## Initial adoption checks

The initial NASM output and both publication locations had the candidate19
SHA256 above. Publication
keeps four addon driver entries (mouse, compat95, ntvdm64, insignia); split
mouse aliases are removed. Production addon build and both opt-in fixture
families compile. The NE audits accept the shared two-segment contract.

Seven formal-source probes passed with exit0: real-mode mock36 and real11,
protected mock62, nested callback67, previous-owner65, real DOSX16, and
32-bit register preservation. Initial fixture failures were retained in
build/mouse-release; tests now supply the COM-equivalent NE DS relocation,
query provider absence through the mock, and restore their own INT2F hook.
No production-code change was made to accommodate those fixture failures.

Win101/203 apply/unapply/setup orchestration passes. Win30/31 original-media
copy apply/unapply passes, including expanded mouse hash and original byte
restoration. Win95 unapply passes after updating its obsolete test-only
W95LAUNCH.BAK suffix to the actual adjacent .BAK contract. Addon publication
preflight/receipt rejection tests pass (build/mouse-release/publication2).
Documentation governance and git diff whitespace checks pass. No full host
regression claimed; host mirrors and other sessions' changes remain untouched.

## P86 complete-change audit

The IRQ9 wrapper restores the interrupted DS before chaining the previous
handler. On return, the unified mouse_call reads protected_mode through DS;
the former protected-only implementation did not read driver data there.
Consequently the return path must restore driver DS before using mouse_call.
Two instructions reuse the existing loader-relocated selector, inside the
existing saved-register frame. No new selector, state or alternate path is
introduced. The old handler still receives the interrupted registers.

The strengthened existing M31CTX fixture calls the production IRQ wrapper
with a foreign DS whose same-offset mode byte is zero. It checks exchange,
previous-handler DS, callback restoration through DPMI and final DS/register
preservation. Unfixed image exits1; corrected image exits0. The original
register test now explicitly selects protected execution instead of relying
on the default zero-initialized mode. This is a CCPU mock-provider regression,
not a claim that the synthetic interrupt itself ran under a Windows VMM.

Publication now rejects failure to retire a split mouse alias; the existing
publication test covers all four aliases and an intentionally locked alias.
Win30 documentation no longer advertises split drivers. Win31 package checks
verify the installed SYSTEM/MOUSE.DRV rather than requiring absent duplicate
mouse/README files in PATCH. All five APPLY tools consume assets/release;
media compression is checked against that image and unapply restores inputs.

The final source uses repository-required LF, so committed source identity
and build/publication receipts can agree. This does not change assembled bytes.
P86 host Full32 evidence remains separate from addon-specific final tests;
the final delivery receipt records identities and actual completed checks.

Final P86 image SHA256: `4D073378DF0CA58E9B494081018DFD94F3B300CAC8B26BD149019DA031A1A6B0`.
All15 addon manifest entries match their source and release hashes; mouse
build/assets/system32 copies match. Seven final COM probes pass. Win31
standard/enhanced and Win95 USER movement/down/up and exit pass; Win95 retains
accepted exit1. Five package apply/unapply checks restore original bytes,
Win30 three-mode generation and Win31 finalization/package shape pass.
The publication test rejects stale receipts, locked copies and locked aliases.
[Joint receipt](t485-s1/s23-p86-result.json) preserves host Full32 separately.
