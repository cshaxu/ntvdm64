# Retained scope — directory-backed guest drives

Imported source-scope record for T490 S1. Historical independent task numbers
remain provenance, not the main active task. CURRENT owns admission.

## Owner objective and admission

The owner requests directory-backed guest drive letters, for example
`[Drives]` with `C=O:\drive_c`, replacing the guest view of the same host drive
letter. The owner subsequently selects the directory returned by
`compat_system_root_w()` as the location of `ntvdm64.ini`, and authorizes an
independent worktree and implementation. [Current](../states/CURRENT.md) owns
the admitted packet. This is its retained proposal, not another queued task.

## Required behavior

- Read the package-root INI for each new worker. An absent file or absent
  section preserves the existing drive view.
- The selected Windows INI reader supports ANSI and UTF-16LE with BOM.
  Unsupported UTF-8/UTF-16BE/UTF-32 BOMs fail initialization explicitly rather
  than silently losing the section. Unicode paths use UTF-16LE.
- Resolve configured directories in the host view and replace those guest
  drive letters. Never fall back to the original same-letter drive when a
  configured target is invalid or unavailable.
- File, directory, enumeration and relative-path operations must agree on
  the drive view. Retained current-directory handles must not bypass it.
- Keep workers independent; retain overrides throughout worker lifetime and
  clean up owned resources on normal and failed startup and process exit.
- Keep the host, launcher, service and native host-program drive views intact.
  Do not use global SUBST or alter original guest Windows/media.
- Verify actual guest results and exit codes, including Windows and nested
  worker boundaries identified in the active packet. Include the drive which
  hosts internal runtime resources; initial C-only success is insufficient.

## Configuration contract

For the current package layout `O:\WINNT\system32\ntvdm.exe`, the selected
`compat_system_root_w()` returns `O:\WINNT`; put the configuration at
`O:\WINNT\ntvdm64.ini`:

```ini
[Drives]
C=O:\drive_c
```

Create the backing directory first. A guest open of `C:\DATA.TXT` then names
`O:\drive_c\DATA.TXT`; a missing mapped file stays missing even if the original
host C drive contains it. Unconfigured letters retain their existing view.
The configuration is captured when a worker starts; editing it does not reload
an already-running worker. Native host programs retain the host namespace.

If a configured letter covers guest startup files, supply those files in the
mapped tree yourself or retain the resulting startup failure. The product
does not copy files, rewrite SHELL or restore access to the covered drive.
With mapping enabled, the guest resolver supports drive-letter, rooted and
relative DOS paths. Explicit guest UNC and device-namespace paths are rejected
with ERROR_NOT_SUPPORTED instead of bypassing the configured drive view.
This is a directory-backed drive view, not a raw-sector disk implementation.
This describes the configuration contract; delivery status remains in Current.

## Selected mechanism under verification

The product uses a shared guest filesystem resolver and explicit per-worker
contexts. Configured guest drive names resolve to immutable host directory
roots; mutable current directories and private SUBST definitions belong to
selected guest VM contexts. OEM, COMMAND and LFN boundaries enter the same
provider. The host process device map is unchanged.

Owner correction 2026-12-02: no automatic runtime-file copies, SHELL rewriting,
package-name exceptions or guest-to-host fallback. If the configured view lacks
COMMAND.COM, NTDOS.SYS or another required guest-path input, preserve original
failure behavior. The owner supplies whatever files they want in the mapped
folder. Runtime24-26 automatic boot-media experiments are withdrawn, including
their cleanup machinery; they are not part of the requested feature.
## Retired experiment and current evidence

The earlier anonymous process-device-directory experiment is retained as history,
not selected production architecture. Its MIDI and internal-resource failures
motivated the explicit filesystem boundary. Native-only observations from that
experiment do not establish the current resolver's acceptance.

The [central filesystem review](../etc/evidence/private-drives/central-filesystem-review-zh.md)
and [VM context evidence](../etc/evidence/private-drives/vm-filesystem-context-zh.md)
record current boundaries, package-specific tests, negative controls and open
work. The [original investigation](../etc/evidence/private-drives/native-investigation.md)
retains the retired experiment. [Current](../states/CURRENT.md) remains the only
active packet and acceptance authority. No full-goal completion, shared
publication or commit is claimed by this proposal.
