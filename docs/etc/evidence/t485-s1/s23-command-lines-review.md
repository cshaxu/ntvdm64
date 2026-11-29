# S23 command-file re-audit

Reference: XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Original objects and hashes are registered in s22-files.csv.

Owner rejects diagnostic line drift as a retention reason and requires all
already reviewed files be re-audited: restore original code whenever doing so
does not break MVDM integration on the modern host. The initial claim that
cmd.h's eight line directives and cmddisp.c's final directive must remain is
withdrawn. These are not pending owner decisions.

## cmd.h: X00027-X00034

Before8points/8lines. Recover the complete original retained text and original
physical line positions. Within each of nine already excluded bodies, retain
its existing #error and enough blank lines to occupy the original body's line
extent. Remove all eight external #line directives. Original guards and live
alternatives are byte-identical at their original line numbers; the #error
directives are unchanged. This changes neither supported selection nor the
failure of deliberately selecting an excluded configuration.
After0nonerror points/0lines. This is exclusion-only, not byte-identical.

## cmdconf.c: X00035-X00038

X00035 adds system_root.h and line12 mapping,2lines. X00037 replaces the
system-Windows-directory query by NtvdmGetWindowsDirectoryA,1removed/1added.
The complete caller stores achSysRoot then generates the guest SHELL path
around original645, as well as COUNTRY and startup paths. Restoring the
original query targets the modern host installation instead of the standalone
package containing the original COMMAND. compat/system_root.c derives the
root from the loaded executable and provides the existing directory-shaped
buffer/length contract. C consumes a B API; no task knowledge moves inward.
These two residuals therefore have an actual modern-host integration reason,
not merely a source-line rationale. Keep them pending owner disposition.

X00036 and X00038 redundantly set line182 and line788. Remove both; compare
every remaining source line's bytes and logical number before/after, including
the excluded error locations. All match. Before4points/6lines, after2/4.

## cmddisp.c: X00039-X00041

Before3points/3lines. Restore original retained bytes at original physical
line positions, keep the sole excluded DBG body's existing #error plus its
original line extent, and remove all three line directives. Every nonexcluded
line is byte-identical to XP at its original physical line; no dispatch logic
or conditional selection changes. After0nonerror points/0lines.

## Reproducible checks and accounting

The raw-object reconstruction uses only the previously proved excluded-body
ranges, not a new exclusion mask. Assert exact original bytes outside those
ranges, identical physical positions, equal original/current line counts and
unchanged #error text/count. Proof is in
build/t485-s23/excluded-line-slots-proof.json. cmdconf's line-counter proof
separately verifies unchanged remaining bytes and logical numbers.

Completed8/429 initial differing host files,41/7321 initial points;
27 functional/ABI/boundary residuals pending,0 approved retains,14 restored
points (one resource-format point and13 command-line points). Initial
unaudited7280. Cumulative reduction14points/33lines; non-guest current total
1340files,802byte-identical,815nonerror-identical,525different,
8189points/45636lines. This batch delta0/0/+2/-2/-13/-13.
Do not call exclusion-only files byte-identical or claim runtime retesting.
This batch changes no functional token or input binding. The installed P1
package remains unchanged; mandatory ten-file/S-closure delivery still applies.
