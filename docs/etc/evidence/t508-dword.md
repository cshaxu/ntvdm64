# T508 S1 physical DWORD access

Owner-approved performance exception following the [T502 study](t502-runtime.md).
Base dc0d49deb. The only production edit is in
src/mvdm-host/softpc.new/base/ccpu386/ccpusas4.c. Pin a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
original blob 57aa76d5ef8fcdecee960896caac3cea4420c9c2. Reference
SoftPC 5fd3cba7a63d1518b58b416fb7259f650793445a, under src/app-softpc.
Diff each file against its own parent. The three inserted blocks
(7, 7, 6 lines including diagnostic resets) match byte for byte. SHA256
of concatenated insertions in source order is
13bf3e6e9c51362fa829217f38fbebe9ee63c7fd15c5eaeb91f75438eaa20501.
Preexisting text outside those hunks differs between projects.
No ongoing SoftPC dependency, new interface, compiler override, x87
change, or alternate physical mapping implementation.

## Contract and cost

The DWORD width is known at phy_r32 and phy_w32. After the split the
two word operations can also come from independent instructions. Combining
them downstream would lose fault, device and mapping semantics. Preserve
the original two word operations on every rejected address. While SAS
is initialized, its backing spans at least one page. The predicate checks
the masked address against the last legal four-byte start before indexing
the type array. The maximum start offset is 4092. A single page has one
type and one physical backing mapping. Only SAS_RAM reaches the four-byte
copy via c_GetPhyAdd. Unaligned access uses memcpy on little-endian x86.
Page crossings, ROM, video and other special memory retain original
dispatch. No cache, table, allocation, wait or extra state. No promised
atomicity. All changes remain inside the original CCPU translation unit.

## XP census

Run inventory-host-mirror-diffs.mjs with the T506 reference and revision
9780bbe45. All 3634 exclusions equal after translating the subsequent
source offsets. Zero unresolved. The counts below are before and after
with the fixed alignment and C1 subset accounting. The two identical
columns are raw and after proved exclusions. Templates use separate
pair accounting.

| Tree | Files | Raw identical | After exclusions | Differing | Charged points | Charged lines |
| --- | --- | --- | --- | --- | --- | --- |
| C1 | 196 | 55 | 55 | 141 | 201 | 980 |
| C2 | 1039 | 621 | 773 | 266 | 2706 to 2709 | 7122 to 7142 |
| C1+C2 | 1235 | 676 | 828 | 407 | 2907 to 2910 | 8102 to 8122 |
| Guest | 1746 | 1746 | 1746 | 0 | 0 | 0 |

C1 has 89 deletion-only files and 52 locally edited files. Lexical
2228/87661 including 86681 omitted lines. No delta. B and C1 remain
39575 and 54224 physical text lines. C2 adds 20 physical lines. The
template count stays 70/281. Registered totals including templates
2977/8383 to 2980/8403. New X12616 through X12618 map XP 621/630/898
to 596/612/887. Fifteen subsequent active coordinates advance by 20.
The 2910 active C1/C2 path and XP line keys and widths match both ways.

## Permanent coverage

Expand test/integration/ccpu/ccpu_bios_access_test.c under the existing
ccpu-shared-xp-sas-disk unit. Check wrapped aliases and a split at 1 MiB,
ROM write suppression and a mixed RAM/ROM write. Reverse the backing of
two external pages, exercise starts 4089 through 4096 and check the
actual bytes independently before changing one backing byte and reading
back. Preserve the existing exclusive memory end and overflow assertions.
These are equivalence checks. The original implementation should also
produce the same values. No timing threshold in correctness tests.

## RAM measurements

Optimized x86 builds with the T502 fixture narrowed to physical DWORD
operations on an aligned 16 KiB RAM range. Pin to logical CPU 14.
Compare dc0d49deb and the three insertions with the same remaining
objects. One warmup pair, then four alternating pairs at 20 million
operations each. Read sums and written contents agree in all pairs.
Median wall ns/op and median paired decrease follow.

| Profile | Operation | Before | After | Decrease |
| --- | --- | ---: | ---: | ---: |
| SPC386 | read | 20.40 | 2.98 | 85.45% |
| SPC386 | write | 13.41 | 3.31 | 75.53% |
| SPC486 | read | 20.31 | 3.11 | 84.51% |
| SPC486 | write | 13.38 | 3.31 | 75.28% |

These figures apply to the hot RAM loop only. No end-to-end speed claim.

## Large verification

t508s1a and its sealed follow-up both failed wow-controls at the first
real SetFocus in the standalone USER32 button probe. Both releases were
rolled back. Diagnostic builds on the interactive desktop observed error
87 with no active window and no focus. Explicit parent activation also
failed. Both invocation modes passed on a private desktop. The probe
now creates a process-specific desktop, restores its original thread
desktop and closes the owned desktop. Both the default and --actual-focus
runs passed with unchanged focus, subclass and click checks. The precise
external desktop condition was not established. No WOW product code changed.

The WOW controls runner supplies MVDM_OBSERVER_PRIVATE_DESKTOP and
requires the success marker from the fixture. The runner also includes
the focus probe source in its evidence hashes. t508s1b had already
started when the owner requested the shared script configuration.
Its wow-controls gate observed private_desktop=1 and passed. A fresh
delivery identity is required for the final script and fixture.

t508s1b completed its gates but correctly refused the changed inputs.
t508s1c refused publication over the uncommitted package. The shared
delivery entry now provides rollback RUN for interrupted publications
only. The unpublished t508s1c was refused. For t508s1b it checked both
destinations, manifest copies, addons and backup index before calling
the existing rollback and verifying restoration. No manual staging.
The shared delivery change selects all layers for the final run.

Large from all t508s1d passed 1103 unit runs and 44 gates,
including Console-17 and Window-17. Dual publication verified.
Product / addons / stage / publish / test in seconds: 25s / 26s / 9s / 6s / 534s.
Package manifest SHA256 3560ccecd5fdfba57a76727ffc49d54a45007ec9c462a1da071c197733486594.

Package 8CB26AFE-8D53-428E-B499-81FA387E1B0E. Both SPC386 and SPC486
reported CCPU_BIOS_ACCESS cases=191 failures=0. The WOW button probe
recorded private_desktop=1.
