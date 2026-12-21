# T512 S1 P3 — Host mirror retention and possible V86 reuse

## Decision and scope

The owner requested archival of the size investigation and identified a
possible future hardware-assisted backend using Windows Hypervisor Platform
(WHP) in place of the historical V86 monitor. Preserve the option to recover
original monitor-side paths. This is a design consideration, with no decision
on a backend, processor mode, ABI or reuse of any particular routine.

At d7556da47 the [file census](t512-s1.md) and [function census](t512-s1-functions.md)
describe the current release. Neither establishes the minimum source needed
for equivalent behavior. Withdraw the preliminary 200,000 / 150,000 line
targets and the proposed savings by category from consideration as execution
criteria. They overlapped, counted ordinary whitespace and presumed that
inactive implementation could be discarded. No change to C2 governance,
profile support, source, build or publication is authorized by this record.

## Recheck of the six proposed reductions

1. **Physical padding.** Of 411,357 physical lines, 107,652 are blank.
   On each text path in the [P1 ledger](t512-s1.csv), scan split lines for
   a trimmed prefix of `#error Excluded`. Count consecutive whitespace-only
   lines immediately following it, stopping at the first other line.
   There are 136 nonempty runs across 61 files, totaling 14,623 lines,
   14,274 before `#endif` and 349 before `#else`. This pattern does not
   classify the remaining 93,029 blank lines. It cannot justify removing
   80,000 to 100,000 lines.
   T485 S23 P43 commit e818d3235 restored physical source positions.
   Comparing its parent, that commit and this snapshot for
   [yoda.c](../../../src/mvdm-host/softpc.new/base/debug/yoda.c) shows
   67 / 9,518 / 9,518 lines, 11 / 9,466 / 9,466 blank and 4 / 0 / 0
   numeric line directives. The parent used 35, 39, 67 and 9519 as
   anchors. The scan finds 9,447 lines after exclusions in this file.
   The later December 11 [coding rule](../../rules/CODING.md) supersedes
   padding. Any separate corrective work needs actual diagnostic mapping
   checks before changing coordinates.
2. **Conditional exclusions.** Earlier work already removed bodies of
   proved unsupported arms while retaining the original guard and an
   explicit error. Whitespace below an error contains no original logic.
   The 183 inactive definition candidates (9,538 lines) are a separate
   observation from the release preprocessing stream. They include legacy
   disabled source such as [wmmedia2.c](../../../src/mvdm-host/wow32/wmmedia2.c) line 39.
   This count does not prove a missed exclusion, universal inaccessibility
   or a further 20,000 to 40,000 lines of savings.
3. **Files without an observed edge.** P1's 126 paths (7,434 lines) include
   86 extensionless files, profile and documentation material. Only five
   have C, header or assembler extensions: dpmi32/debug.c, base/cvidc/fm_c.h
   and host/link/nt_uis.h under softpc.new for the latter two, wow32/wnman.h,
   and wow32/i386/fastwow.asm. The eight procedures in
   [fastwow.asm](https://github.com/cshaxu/ntvdm64/blob/714fba1764778a8557dab19d38e8df514013c551/src/mvdm-host/wow32/i386/fastwow.asm) explicitly
   reference monitor context, VDMTIB and CurrentMonitorTeb. This is a useful
   reference for a future review. It does not demonstrate WHP compatibility.
   Prior cleanup and absence from a current link are compatible findings.
4. **Functions, data and declarations.** The 1,017 object-only names can
   involve inlining and archive selection. Of these, 35 have prior SPC386
   map evidence. Never treat absence of a standalone entry or a recorded
   runtime hit as a deletion proof. Trace exports, assembler entry points,
   indirect callbacks and guest-visible contracts separately.
5. **Headers and platform abstractions.** Include records and preprocessed
   lines cannot measure the need for macros, packing, shared structures,
   alternate backends or generated consumers. Preserve the current boundary.
6. **Comments, old alternatives and repeated definitions.** Ordered
   omission could describe a pure deletion textually. It proves neither
   equivalent control flow nor equivalent layout. Preserve design history,
   provenance and configuration context. Replacing or consolidating
   definitions can introduce local changes.

## Follow-up boundary

The T501 S3 ordered XP subset exception applies only to non-mvdm (C1).
Extending it to C2 for items 4–6 would require a separate decision.
Keep current C2 full-file accounting and explicit exclusions. If a future
WHP design needs a removed arm, consult the pinned XP source and exclusion
ledger, review the complete condition, map monitor dependencies and verify
both the existing software path and any new path. No claim of permanent
non-support follows from this release inventory.
