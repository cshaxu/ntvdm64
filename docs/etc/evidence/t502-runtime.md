# M0 T502 runtime performance

[Plan](../../proposals/proposal-softpc-runtime-performance-001.md).
Source baseline 8c2a55ca0. SoftPC 48618762 supplied four research leads,
not product code or timing evidence. No sibling dependency. Private builds
used the worker Ninja definitions and existing link order, MSVC x86 Release
with SPC386 and SPC486 selected separately. Each image passed the VDM TIB
check. Measurements below distinguish microseconds or nanoseconds per
call from milliseconds per process. Raw scratch paths are relative to build.

## Physical RAM and x87

Neither candidate can ship within the no-growth mirror budget.
ccpusas4.c splits each DWORD before the address owner can see its width.
Extending the mapping layer to guess the operation would break split
accesses. In fpu.c, cfpu_def.h expands the status reads directly. A
process-wide or thread-wide cache would span operations that change status.
No forced include, duplicate backend or new substitution was installed.

Private experiments linked one alternate unit at a time. The RAM path
was limited to ordinary same-page RAM after translation and wrapping.
Controls exercised noncontiguous pages, ROM mixtures, backing limits,
A20 and page crossings. The floating-point experiment shared status only
within the same result. Controls included 384 status/mask/rounding/pending
combinations and real load/store. All six profile/variant checks passed.

Logical CPU 14, one warm-up pair then four alternating pairs of 20 million
operations. Wall medians in ns and paired thread CPU savings follow.
These are aligned accesses in a 16 KiB working set or normal x87 results
including status setup, not a speedup estimate for Windows.

| Profile | Read | Write | PostCheckOUP | CheckOUPForIntel |
| --- | --- | --- | --- | --- |
| 386 | 23.12 → 6.40 (71.92%) | 17.46 → 5.73 (68.33%) | 75.96 → 27.29 (64.85%) | 76.72 → 26.86 (64.58%) |
| 486 | 23.66 → 5.96 (74.17%) | 17.62 → 6.20 (66.60%) | 75.97 → 27.45 (62.57%) | 76.84 → 27.82 (62.43%) |

See t502-ram/summary.json. All 32 measured pairs improved. Both rounds
leave B, C1, C2 and the guest unchanged.

## Font banks

The VGA reset selects bank zero twice. When both selectors agree,
copy the already gathered, padded 8192 bytes into the independent second
output. A change of glyph data must be observed at the next capture.
The attribute flag does not prove that the selectors agree. Distinct banks
still require separate plane reads. No cache spans two frames.

Tested the real projected provider with both profiles, every combination
of eight selectors and heights 1–32, a poisoned destination, invalid heights
0 and 33, and a changed glyph. All four profile/variant runs passed.
An initial variable loop bound slowed distinct banks by 9.6% on 386.
Rejected it. Fixed bound, logical CPU 2, height 16, one warm-up and
eight alternating pairs of 30000 calls (t502-font/constant/first.json).
Equal-bank wall medians in microseconds were 10.043 → 4.594 on 386 and
10.105 → 5.251 on 486. All 16 formal pairs improved. Mean process CPU
times were 8.789 → 4.362 and 8.984 → 4.557. Distinct wall medians were
10.122 → 9.535 and 10.092 → 9.774, with CPU 9.310 → 8.398 and
8.659 → 8.854. No consistent distinct-bank gain claimed.

## Compiler scope

PT adds /GL on c_page and c_tlb. PTM adds c_main to PT. The linker
already uses /LTCG. PT removed eight direct edges to phy_r32, PTM only
two further edges across the paging boundary. Private link cost in ms
for base/PT/PTM was 792/792/5717 on 386 and 810/816/5771 on 486.
Code section bytes were 1706202/1706762/1706954 and
1704938/1705274/1705514 respectively (t502-gl/audit.json).

The optional throughput fixture returned 3 before executing any guest
instructions. It omitted the thread initialization required by host_CreateThread.
Using the same setup as the thread lifecycle test allowed all 30 runs to
complete with the expected AX. Logical CPU 14, one warm-up and four ordered
rotations, 60000002 instructions each. Register-loop process medians in
ms, elapsed and CPU (t502-gl/m1/runs.json).

| Profile | Base | PT | PTM |
| --- | --- | --- | --- |
| 386 | 1233.1 / 1148.4 | 1242.3 / 1179.7 | 1258.6 / 1187.5 |
| 486 | 1260.1 / 1187.5 | 1171.7 / 1101.6 | 1196.0 / 1132.8 |

This loop does not exercise protected-mode paging. The opposite directions
and code size growth require real guest measurements before adoption.


## Window DOS EDIT

All 45 isolated launches passed the existing EDIT, Escape, Alt-F, X, MEM
and exit assertions. Only NTVDM varied within each set. The system32
manifest was refreshed for the private worker before short-path staging.
Mask 0xff0 was inherited and checked for each staged NTVDM. A process
handle was retained through exit. Exclude the first run per variant, then
alternate order for four measured rounds. Elapsed times cover the worker
lifetime. CPU is its kernel plus user time. The last column measures the
observer's direct completion milestone separately. Values in ms.

| Profile / variant | Wall median (range) | CPU median (range) | Completion median |
| --- | --- | --- | --- |
| 386 base | 3287 (3219–3538) | 1398 (1266–1781) | 3422 |
| 386 fonts | 3285 (3109–3306) | 1375 (1328–1563) | 3423 |
| 386 PT | 3201 (3118–3256) | 1508 (1453–1578) | 3352 |
| 386 PTM | 3344 (3162–3349) | 1508 (1438–1547) | 3492 |
| 486 compiler base | 3398 (3182–3520) | 1578 (1375–1594) | 3539 |
| 486 PT | 3299 (3123–3457) | 1477 (1453–1594) | 3454 |
| 486 PTM | 3435 (3225–3537) | 1570 (1422–1609) | 3594 |
| 486 font base | 3330 (3212–3472) | 1516 (1344–1656) | 3485 |
| 486 fonts | 3221 (3127–3369) | 1398 (1313–1469) | 3375 |

See t502/dos386, gl486 and dos486. Reject PT and PTM. PT raises 386
paired CPU by 7.41% despite improving the wall median. PTM also raises
386 CPU and costs about five more seconds to link. No new compiler switch.
The font fix earns its place through the consistent reduction in the actual
gather and preserved dual-slot semantics. Whole-application wall times
overlap. Do not extrapolate the microbenchmark to an entire desktop.

## Windows API runs

Use the deployed 486 CPU profile, separate private copies of W95C, W98C
and WMEC, same LFNAPI executable, drivers and guest configuration per pair.
The existing API verifier stages each copy under O:\tmp and checks the
protected installation hashes, API result, file content, Unicode mapping,
deletion and applicable capacity query. The private timing wrapper used
the original fixture build once and then checked hashes before each run.
Mask 0xff0, same staged process handle sampled from creation through the
first complete 128-byte API receipt with zero stage and error plus Unicode
success. Elapsed includes boot and driver initialization. CPU covers just
NTVDM. Excludes staging, post-receipt wait, teardown and archive copies.
The sampler checks every 20 ms and process CPU accounting is quantized.

Preflight 95/98/Me wall and CPU were 13500/9406, 38569/32984 and
57266/50875 ms respectively. The temporary copy of the 98 verifier had
a misdecoded UTF-8 directory literal. Rechecking the retained original
output with the correct assertion passed. The paired series used the
original verifier body byte-for-byte after fixture setup. Separate warm
filesystem runs alternate base, font, font, base. Two pairs per platform
are a compatibility and timing check, insufficient for a desktop speed claim.


| System | Base 1 | Font 1 | Font 2 | Base 2 |
| --- | --- | --- | --- | --- |
| Windows 95 | 13280 / 9234 | 12718 / 8844 | 12545 / 8797 | 12785 / 8672 |
| Windows 98 | 33957 / 28344 | 33764 / 28344 | 33998 / 28516 | 35029 / 29891 |
| Windows ME | 52058 / 45031 | 50043 / 43250 | 49654 / 42875 | 49431 / 43094 |

## Source ledger

Only the project-added original_text_video_copy body changes in production.
No original XP statement changes. nt_graph.c remains 2510 lines, 82740 to
82865 bytes, within the existing diff (10 removed and 10 added against HEAD).
The XP file measure remains 59 non-error points and 178 lines, raw 124/910
with zero unresolved exclusions. Reference blob c23e8c4069f3fce478dfa6cf0b77f9fc1061a6a9 as recorded in the
local t502-font/constant/mirror.log. C2 stays at 2707/7123 and C1 208/993.
Guest files unchanged. B 411 files, 39708 lines, 1728620 bytes and C1
197 files, 54601 lines, 1773477 bytes throughout. The two existing tests
grow by four lines and 300 bytes in total.

## Delivery

CMake and CTest 4.4.1. Large from C2 t502s1a. First run passed 42/43.
guest-lfn stopped at the environment guard before launching its guest.
The broker enumeration returned PID 10028 with an empty path. Window-17
native-eof recorded that PID as its own NTSRV under O:\tmp\n059. It was
gone at inspection. The guard has a retirement check for a disappearing
file but none for an absent image name. Preserve this test infrastructure
finding for the component review. No live broker was bypassed or killed.
Automatic rollback, preserved attempt-1 and sealed retry with the original
package 81475331-FA10-4FCB-862B-81B536C3C140. The first test interval
was 626 seconds. Sealed retry passed guest-lfn, bringing the total to
43/43 including 593 unit runs, Console-17 and Window-17. Both destinations
verified. Product, addon, stage and first publish took 66, 29, 8 and 8
seconds. Republish and supplemental verification took 6 and 72 seconds.
Manifest SHA256 3e639daf8d3c8eea5054f1ece196a188d2a5a912bc95a85246f7439670eb96a8.
