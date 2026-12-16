# T499 S4 guest RAM transfer

## Decision

The [provider observations](t499-s3-s4-file-services.md) put 94% of the
observed DEM read time in acquiring and releasing guest buffers. A short
read preserves untouched bytes. Suppressing acquisition for output or
adding a second partial commit protocol would put that contract at risk.

The existing CCPU transfer is shared by leases and direct copies. Keep
the initial complete access check and its overflow, physical length, CPL
and V86 rules. Translate again at each page during the synchronous copy.
Use the existing wrap mask, type and physical pointer resolution. Physical
mapping and SAS types are page based. Each ordinary RAM chunk ends at
the page boundary or the end of the request. Keep the existing SAS
operations for everything else including ROM and video. No pointer
survives the operation. No change to DEM, guest drivers, startup policy,
boot media, SCANREG, FAT capacity or the guest ABI.

## XP mirror review

Baseline e0eaaa68c and XP SP1 a2f6d7c93. The first 1935 lines and all
error and line directives match the project baseline. The original file
ends at line 1960. Apply this delta to the [P192 snapshot](t495-s17-p192-scope.csv).
The [main register](t485-s1/s22-points.csv) and [residual register](t485-s1/s22-pending-decisions.csv)
both carry the X01101 change. The owner approved up to 30 added lines.

| ccpusas4.c point | XP delta before | Disposition |
| --- | --- | --- |
| X01062 | +5 / -0 | Keep declarations for mapping and lease owners |
| X11990 | +1 / -1 | Keep subtraction-based bounds for physical reads near wrap |
| X01083 | +2 / -0 | Keep external backing resolution before direct addressing |
| X01089 through X01098 | +10 / -10 | Retain privilege and width corrections in BIOS access |
| X01101 | +181 / -0 | Now +202 / -0. Keep lease ownership and bound RAM copies by page |

See the [BIOS review](t495-s17-p88.md) and [owner counterexamples](t495-s17-p183.md).
The XP byte loop supplies translation and device dispatch but has no
native lease lifetime and repeats the same RAM dispatch for each byte.
The new code adds one shared access flag calculation. No new dispatch
table, cache or callback. One of one files reviewed, all 14 points kept,
zero restored, zero pending decisions or unfinished investigations in
this scope. File total +199/-11 to +220/-11, zero added points. Project
source edit +27/-6 and fixture +17/-0. The high-linear fixture writes
across nonadjacent pages and repeats with a ROM second page. It retains
the missing-page and permission negatives.

## DOS read comparison

Private stages of assets/winnt.zip. DOS opens READ.BIN on drive C once using
3D00h. The file contains 4096 blocks of 4096 bytes filled with 55h.
The first word holds the zero-based block number and the final word its
bitwise complement. For every 3Fh read verify carry clear, AX=4096 and
both words. Record DOS 2Ch time immediately before and after the loop.
Use a fresh stage and file for each run, in order A B B A A B. No disk
cache flush. Other validation was running. Guest time is coarse and
elapsed wall time includes launch, private desktop observation and exit.

| Release | Loop ms | Observed process ms |
| --- | --- | --- |
| A e0eaaa68c | 440, 440, 550 | 3664, 3762, 3430 |
| B S4 | 110, 110, 60 | 3269, 3314, 3480 |

The two releases also differ in the nthook64 input. Repeat with identical
non-worker inputs and the same QPC instrumentation from S3. Link the
prior ccpusas4.c object for A and the production library for B. Check
the link maps. Correlate each of 4096 ReadFile calls requesting 4096
bytes with a successful DEM read and one acquire and release. All six
runs had exactly 4096 matches. Child times are included in DEM.

| Diagnostic | DEM ms | Acquire ms | ReadFile ms | Release ms |
| --- | ---: | ---: | ---: | ---: |
| A1 | 420.822 | 192.535 | 29.671 | 191.690 |
| B1 | 36.044 | 2.101 | 25.781 | 2.061 |
| B2 | 31.445 | 2.234 | 21.962 | 1.721 |
| A2 | 418.966 | 190.533 | 30.819 | 190.513 |
| A3 | 407.868 | 191.499 | 27.867 | 181.522 |
| B3 | 28.690 | 1.988 | 20.255 | 1.628 |

Median combined lease cost fell from 381.046 to 3.955 ms. Median DEM
time fell from 418.966 to 31.445 ms. ReadFile varies independently.
Do not extrapolate these results to boot or storage throughput.

A separate release probe requested 8192 bytes from a 4097-byte file of
55h into an A5h buffer. It verified the returned count and a subsequent
zero-byte EOF, then the complete prefix and untouched 4095-byte suffix.
Only successful verification creates the observed GOOD.OK marker.

## Delivery

MSVC cached tools/build.cmd succeeded on main. Staged and published the
complete 13-image host package 7DCFAFE2-3F8E-4F33-A601-B8F166827024
to assets/release and O:/WINNT/system32 via PublishTransaction.cmake.
All 26 SHA-256 comparisons matched before and after Full. See the
[release manifest](../../../assets/release/release-manifest.json)
and [gate timings and package identity](t499-s4-results.json).

The initial Full preflight lacked WOW32.DLL in the worker cache.
Collected the already built worker and WOW32 inputs in one private
directory and repeated with a fresh log. No product or fixture change.
Full passed 38/38 gates in 947.186 s including 1076 audited unit runs
across SPC486 and SPC386. The unit plan excludes 200 other cases.
Both CPU profiles ran the high-linear fixture. Standard guest media,
Win30, Win31, Win95, W9XFAT and LFN gates passed. No claim for new
Win98 or Me boot timing, S5 Setup, or resolution of capacity limits.
