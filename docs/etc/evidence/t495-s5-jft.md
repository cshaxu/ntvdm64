# T495 S5 resident JFT addon verification

## Question and scope

Can the Windows LFN path grow its DOS job file table without modifying NTDOS,
the worker, or original Windows instructions? The owner requires an external
addon and defers DOS version reporting and NLS changes. This record qualifies
the JFT work, not completion of Windows 98 installation.

## Design and ownership

COMPAT95.SYS owns a 4096-byte pool in existing guest resident memory. It does
not allocate a separate host heap or replace the original SFT/file backend.
Before LFN open it reserves two entries for the existing open/duplicate path.
Original DOS allocation is tried first; only error8 selects the pool fallback.
The PSP pointer/count are published after successful allocation and copying.
Verified original DOS blocks are released through original AH49; failure rolls
back the candidate without changing the old table. Unknown layouts are rejected.

LFNCMP95.386 registers the SYS mutable region with VMM instance management,
activates the private versioned callback and observes original process exit.
Retirement requires the captured VM, PSP, block and generation and an empty
table. Shrink refuses occupied truncated entries. Windows exit disables new
automatic growth; existing resident storage remains valid. This is qualified
Windows LFN/Win32 behavior, not general DOS/Win16 process-management replacement.

Initialization installs both hooks before registering the instance descriptor:
VMM retains that descriptor through initialization. Failures unwind installed
hooks; failed unlink keeps the provider resident. Maintained instruction tests
cover nine initialization and eight exit cases. No diagnostic JFT IOCTL ships.

## Publication identity

Canonical addon build and publish completed before the final tests. Publication
verified16 driver images and nine addon utilities, skipping unchanged outputs.
Only two binary assets changed:

| Artifact | SHA256 |
| --- | --- |
| COMPAT95.SYS | 70092B1F53B0E5D4E2E0F4C4FA54B87561FD2D177A485642035C966A5DD692A4 |
| LFNCMP95.386 | 0F26BB921F5C5F1256BEC1ECA09846CC5EB57F505C96E7988130DA6E9C79EE46 |

LFNCMP95.DLL remains D9CF075AA8E83F68104F90530B9B6DE76859733D20484E79D2292E4C321926EA.
Runtime tests use frozen host9A29D63A-DC01-4A6A-9F69-26174BBA640D.
No host publication, O:/WINNT update, guest archive update or mirror source
change is part of this work. Non-#error mirror delta: zero points/zero lines.

## Verification

The retained [machine-readable results](t495-s5-jft/verification.json) include
full checkpoint results and runtime identities, not just pass labels.

- Post-publication maintained checkpoint:605 executions passed,144.457 seconds,
  SPC486 profile. The checkpoint explicitly lists97 cases outside its selection;
  it is not a claim that all possible configurations were exercised.
- Published SYS real-DOS migration: original AH67 allocation,25 duplicate handles,
  migration, original MCB release, all closes and embedded-table restoration pass.
- Published SYS/VxD Win95 lifecycle:80 child completions,2240 opens, checked writes,
  normal exit37 and forced exit42, zero recorded child/exit failures. Host checks
  independently confirm all28 final file contents. Source installation hashes
  are unchanged and the isolated runtime is removed. Receipt-driven teardown is
  not a normal Windows shutdown test.
- Maintained instruction tests cover fragmentation, exhaustion, rollback,
  generation/stale-token rejection, shrink, original allocator errors, VM/client
  restoration, hook failures and instance-registration ordering.

Development results under build/t495-jft-implementation are deliberately distinct.
The first maintained Win95 run stopped after75 children/2100 opens with error37;
its old witness did not identify which parent API failed. Adding error-stage
reporting and clearing last-error before those APIs was followed by two passes,
then the post-publication pass above. This does not establish that initial
failure's root cause or prove it repaired; its receipt remains preserved.
Earlier unit attempts failed on an unelevated short-name operation and a test
buffer overlapping an enlarged instruction payload. The latter fixture was
corrected before the complete passing checkpoint; product code was not altered
to satisfy either failure.

Win98 maintained lifecycle also passed80 children/2240 opens, but used an
unshipped SYS fixture retaining old r186 startup.asm byte-for-byte (SHA256
241918E9BA446BD4B42CDC7552C82CA93EA94603A8EBDE87DDBD3509CF044E4C).
That is a frozen version prerequisite, not an accepted DOS7.1 implementation.
It neither validates an all-formal Win98 package nor a from-empty installation.

## Remaining work

Complete Win98 Setup and installed-desktop acceptance remains open. Version/NLS
work stays deferred. Do not reinterpret an installed-profile JFT stress pass as
Setup completion. Delivery commit/push and broader acceptance are separate from
the build/publication/targeted verification recorded here.

## Formal Win98 startup boundary

After JFT delivery470365455, the same isolated installed-profile runner was
executed with both published binaries and unchanged formal startup policy.
The [boundary receipt](t495-s5-jft/win98-formal-boundary.json) records original
WIN.COM printing: `This version of Windows does not run on MS-DOS 7.00 or earlier.`
The observer recorded no graphics handshake, process exit255 and no JFT receipt.
The runner therefore failed, rather than counting process completion as success.
Source hives/INIs were unchanged and the owned stage was removed. The separately
running O:/WINNT instance was neither used nor stopped.

Formal startup.asm registers WIN.COM as7.00; the frozen research prerequisite
registers7.10. This establishes the current official-package startup barrier,
not correctness or sufficiency of simply changing that version. Under the
owner's version/NLS deferral, this work does not promote the old experiment or
modify the original WIN.COM. Complete formal Win98 installation acceptance
remains unavailable until that prerequisite is admitted and verified.

The owner subsequently admitted a shared7.10 profile. See the
[version delivery](t495-s5-version710.md); the rejection above remains evidence
for the preceding7.00 package, not the new version profile.
