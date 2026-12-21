# Proposal — Windows 3.1 window appearance

> Archived proposal: retained for historical rationale, not a current executable plan.

## Status and objective

The admitted implementation is now closed by owner direction; see the
[closure](m0-t445-window-style-closure.md). Retained planning below
is historical: final ownership is NTW16S32/64 DLLs plus thin W16Style.exe,
WOW32/native-Hook integration and20px type. The temporary caption-prefix
requirement is explicitly retired; application titles remain unchanged.

This proposal was admitted for ownership/API audit and design through
[Current Work](../states/CURRENT.md). It is no longer queued. Current Work
alone allocates the active packet; the sequence below remains its scope
reference, not permission to skip review or change live window behavior.

The audit/design stage is now closed with the
[source-backed installation design](../etc/evidence/m0-t445-s1-installation-design.md).
It fixes policy ownership, creation/teardown and the real-caption marker
contract; implementation and its runtime proofs remain subsequent work. The
owner subsequently inserts an isolated UI experiment before all product
integration; the working plan supersedes the closure record's stage numbers.
The owner then inserts accepted palette-repair delivery as S2: the standalone
experiment is S3, propagation S4, frame integration S5, menus/MDI S6 and final
acceptance S7. This changes sequencing, not the appearance contract.

Provide a coherent Windows 3.1-style visible window appearance for supported
Win16, Win32, and Win64 **window-program** presentations.  The result is a
user-interface policy, not a program classifier: DOS/text Console projection,
native Console ownership, worker lifecycle, program execution, and the guest
window's client pixels remain outside this candidate. This candidate concerns
application HWNDs only: it does not involve NTCON, Console surfaces, text
handoff, or the outer presentation of a complete Windows desktop running as
a DOS guest.

## Owner clarification and checked source paths — 2026-10-09

Win16, Win32 and Win64 window applications converge on host USER HWNDs.
Their appearance must therefore use one shared HWND non-client implementation,
not three family-specific renderers. The difference is how that implementation
is installed into the owning process.

The read-only source check establishes the following static paths; it is not
runtime appearance acceptance:

- WOW's [window creation binding](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_window_creation_binding.c)
  calls host `CreateWindowExA/W`. Its scoped `WH_CBT` hook binds WOW metadata;
  it is not an appearance hook.
- WOW's [dialog creation binding](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_dialog_creation_binding.c)
  calls host `CreateDialogIndirectParamA/W`. Dialog HWNDs must also reach the
  shared appearance installation path.
- [Native execution](../../src/ntvwm-exe/execution.c) installs nthook before
  resuming the native target. The [installer](../../src/common/native-hook/installer.c)
  selects `nthook32.dll` or `nthook64.dll` from the target's actual machine
  type. [Child creation interception](../../src/nthook-dll/create_process.c)
  also installs hooks in native GUI children, without requiring text frontend
  capabilities.
- Current `nthook_attach` intercepts only `CreateProcessA/W`; it does not yet
  install window subclasses or implement non-client appearance. The checked
  NTVDM launch path does not install nthook into the WOW host.

The proposed design is **one appearance implementation, two installation
entries**. Build the shared project-owned implementation for x86 and x64.
The WOW host links and invokes it directly at its project-owned window/dialog
boundary; native target processes use the same implementation through the
matching nthook DLL. Do not inject nthook into the WOW host merely to share
code. The owner explicitly selects `src/win16-style` as the specialist shared
source owner. Installation timing still requires proof; this admission does
not authorize a generic helper framework.

## Shared component — owner-approved placement

`src/win16-style` is a project-owned static library, built separately for x86
and x64 from the same sources. It creates no runtime DLL, EXE, thread, polling
loop or IPC channel. Its eventual production consumers are:

| Build | Linked consumers |
| --- | --- |
| x86 | WOW32.DLL and nthook32.dll |
| x64 | nthook64.dll |

The first implementation is an isolated experiment linked directly into an
authored Win32 GUI test program. It builds and runs without run16, NTSRV, WOW32,
either Hook, NTVDM, NTVWM or NTCON. Test source belongs under test/, outputs
under build/; the demo is not a new shipped runtime component. Only after owner
acceptance of experiment stability do the production consumers integrate it.

The library owns per-window installation/cleanup, title decoration, shared
non-client layout, drawing, hit testing and local visual state.
Consumers resolve their task/process policy and pass the effective per-window
enable decision. The library does not classify Win16/Win32/Win64 programs,
parse run16 options, propagate child-launch policy or maintain task records.

WOW32 supplies the policy of the actual owning Win16 task, not a worker-global
switch. The shared-source native Hooks carry the launch policy and apply its
native-window decision at their creation boundaries. Run16 and NTSRV retain
CLI/request and task-policy responsibilities; NTVWM only forwards required
launch context. The library has no NTCON, worker-base, service-client or
executable-private dependency; local USER/GDI operations remain in the owning
application process. No original mirror or guest code is moved into it.

The experiment establishes the reusable component. The subsequent title-marker
delivery proves task policy and product installation separately; later rendering
integration reuses the experimental renderer. Do not create disposable parallel
implementations. Source-root admission does not admit product integration ahead
of the active sequential stage.

The common implementation owns caption/border/button drawing, palette, metrics,
DPI adaptation, non-client geometry and hit testing. Installation must preserve
the existing HWND and application client rendering. In particular, retain
[WOW's native window procedure](https://github.com/cshaxu/ntvdm64/blob/5644654d3ffaa78a4938d1fa7701b1ea94439395/src/compat/wow_window_words_binding.c),
its guest callbacks, metadata and message conversions. Messages outside the
proved appearance contract continue through the original window procedure;
system commands retain their native behavior. Review subclass ordering,
application procedure replacement, creation failure and `WM_NCDESTROY` cleanup
before selecting the exact mechanism.

Appearance state belongs to the target process/window and must remain usable
after run16 returns. It must not attach GUI windows to the text execution
handoff chain. Begin with standard captions and borders, then standard menus;
custom-drawn captions, menus and controls require an explicit support boundary,
not an assumption that every application can be restyled.

## Boundary to establish at admission

The three program families do not necessarily have the same window owner:

| Family | Candidate question |
| --- | --- |
| Win16 | Prove the WOW host HWND and dialog creation paths, existing procedure/metadata ownership, and the direct shared appearance installation boundary. |
| Win32 / Win64 window programs | Prove same-process nthook coverage of target and child HWND creation, including dialogs and later GUI threads, and the shared appearance installation boundary. |

Admission begins by tracing those ownership paths and the current title,
activation, sizing, menu, system-command, DPI and destruction flow.  It must
not assume that a process-creation hook already covers window creation.

## Required appearance contract

- The visible non-client presentation uses the agreed Windows 3.1 visual
  language: classic caption, border, system menu/minimize/maximize controls,
  menu treatment, active/inactive colors, metrics and resize feedback.
- Preserve the target's client area, input semantics, accelerators, focus,
  modality, sizing constraints, title updates, system commands and process
  completion.  A visual layer must not intercept or reinterpret arbitrary
  application messages beyond the proven presentation boundary.
- Apply the same user-visible policy to all supported Win16/Win32/Win64
  window-program paths.  Family-specific adapters are allowed only where the
  traced ownership boundary differs; the policy and acceptance criteria stay
  common.
- Respect current host DPI/scaling and accessibility/high-contrast constraints
  where the operating system exposes them.  Do not hard-code a pixel scale or
  make a Windows 3.1 look depend on a specific monitor or RDP session.
- Keep appearance in the application HWND's owning process. A hook is finite
  and same-process; it does not become a window registry, task
  observer, process-tree monitor, or lifecycle controller.
- Unmanaged/unsupported HWNDs retain native appearance rather than receiving
  a filename-, class-, or process-name-based special case.

## Opt-in and delivery boundary

Owner-renamed entrypoints are `run16 --win16-style` (Win16 windows
only) and `run16 --win16-style-all` (Win16/Win32/Win64 windows).
The previous names containing `-window` are not retained as aliases.
Both propagate along controlled launch chains, including through a native
intermediate that does not itself render the Win16-only style. Unrelated tasks
in a shared WOW worker must remain unaffected. Default non-inherited launches
retain native appearance.

The standalone UI experiment comes first, without these options or any product
integration. Once stable, product policy/propagation is verified through a visible
`(Win16 Style) ` title prefix on enabled windows. This is an enablement witness,
not proof of integrated retro rendering. Actual product rendering is enabled
only after that boundary is proven, reusing the experiment. The admitted
package's multi-S sequence and acceptance
matrix live in the [working plan](../etc/operations/t445-win31-window-style-plan.md);
[Current Work](../states/CURRENT.md) alone admits the next stage.

## Acceptance

- Representative Win16, Win32 and Win64 window applications launched through
  the supported product path present the same Windows 3.1-style non-client
  appearance while retaining their own client rendering and normal input.
- Caption/title changes, activation, focus, move/resize, minimize/maximize,
  system menu, keyboard accelerators, modal dialogs and close/exit remain
  correct for each family.
- Text Console applications, DOS/Win16 text paths, direct non-product native
  launches and unsupported HWNDs are unchanged.
- No NTCON or Console integration is introduced; no new persistent process,
  polling loop, observed-task store, process enumeration or guest/media
  modification is introduced.
- Affected width artifacts build and focused tests pass before the relevant
  serial product matrix and publication are attempted.
