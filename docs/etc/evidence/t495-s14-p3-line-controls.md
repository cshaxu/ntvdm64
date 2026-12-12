# T495 S14 P3 line-control review

Local review against NT b25bf989f, pinned XP a2f6d7c93aa4f11efc51147566d5961c59a8ef89
and SoftPC b6960bfb. The 1804 pure line-control hunks across 468 shared paths
produced 97 candidate directives in 36 files. All 97 are accounted for below.
The larger count includes placement differences and peer-only directives.

## Decisions

| File | Removed control | Retired point | XP blocks / lines | Peer blocks / lines |
| --- | --- | --- | --- | --- |
| base/video/ega_read.c | 714 | X11678 | 47/393 to 46/392 | 17/20 to 16/19 |
| base/video/ega_writ.c | 446 | X11726 | 33/366 to 32/365 | 13/13 to 12/12 |
| host/src/nt_sbdsp.c | 2233 | X11981 | 53/587 to 52/586 | 78/1134 to 77/1133 |

Each source lost one complete line and no other byte. Zero-context Git
comparisons ignore only CR at EOL and include exclusions. The two live
registers retire those three single inserts and move 28 subsequent physical
anchors. The non-error total moves from 5391/37383 to 5388/37380 by register
arithmetic. The population check below reuses unchanged file measurements.

Both EGA files repeat their enclosing !(defined(NTVDM) && defined(MONITOR))
guard. On the path reaching the exclusion, the prior controls 711 and 443
already advance to 714 and 446 at the deleted lines. The SEGMENTATION
errors stay at 715 and 447. In nt_sbdsp.c an unconditional #if 1 establishes
2230 three lines earlier. The next #if 0 cannot fire. A separate synthetic
#if 1 substitution verified 2234 in both copies. The following 2268 reset
remains. In keyba.c, omitting REAL_KBD hid a drift. With REAL_KBD enabled
the projected diagnostic moved from 2365 to 2369, so the control stays.

## Verification

MSVC 14.43 x86 isolated projections retain conditional and line directives,
blank other text and isolate one error per run. The case definitions come
from S14 P1 negative-final.json matched by path, error and position, with
at_dma.c 937 moved to 949 and EGG undefined for gfx_updt.c 3381.
These are conditional projections, not full unsupported builds.
Of 102 sites, 101 produced C1189 at the expected file and logical line.
98 moved immediately on removal. The keyboard alternate moved a further
one. Two EGA sites stayed fixed. The constant-false site is separate.

Across the cached SPC386 and SPC486 worker flag sets, ten full-source
preprocessing pairs for the four finalists matched on every nonblank output
line including file and logical position. Physical whitespace changed.
The three edited files compiled independently to eight objects covering
both CPU profiles and the separate audio test flags. No release or runtime
acceptance is inferred.

## Candidate ledger

Physical rows refer to b25bf989f. Each pair gives the projected logical error
line before and after isolated deletion. The keyboard row includes the
additional REAL_KBD projection. The synthetic case is labeled separately.

| File | Physical row | Control | Error location | Decision |
| --- | ---: | ---: | --- | --- |
| base/bios/reset.c | 625 | 975 | 976 to 968 | retain |
| base/bios/reset.c | 781 | 1243 | 1244 to 1243 | retain |
| base/bios/reset.c | 786 | 1248 | 1250 to 1249 | retain |
| base/ccpu386/c_intr.c | 479 | 499 | 500 to 491 | retain |
| base/ccpu386/c_main.c | 763 | 775 | 776 to 780 | retain |
| base/ccpu386/c_main.c | 4313 | 4444 | 4445 to 4425 | retain |
| base/ccpu386/c_main.c | 4336 | 4492 | 4493 to 4506 | retain |
| base/ccpu386/c_mem.h | 40 | 41 | 42 to 41 | retain |
| base/ccpu386/ccpusas4.c | 255 | 258 | 259 to 253 | retain |
| base/ccpu386/ccpusas4.c | 1290 | 1313 | 1314 to 1317 | retain |
| base/ccpu386/cpu4gen.h | 1908 | 2988 | 2991 to 2985 | retain |
| base/ccpu386/cpu4gen.h | 1923 | 3013 | 3016 to 3010 | retain |
| base/ccpu386/cpu4gen.h | 1930 | 3025 | 3028 to 3022 | retain |
| base/ccpu386/cpu4gen.h | 1937 | 3037 | 3040 to 3034 | retain |
| base/ccpu386/cpu4gen.h | 1944 | 3049 | 3052 to 3046 | retain |
| base/ccpu386/cpu4gen.h | 1951 | 3061 | 3064 to 3058 | retain |
| base/ccpu386/cpu4gen.h | 1958 | 3073 | 3076 to 3070 | retain |
| base/comms/com.c | 552 | 756 | 757 to 737 | retain |
| base/comms/com.c | 625 | 1181 | 1182 to 1164 | retain |
| base/comms/com.c | 648 | 1241 | 1242 to 1236 | retain |
| base/comms/com.c | 663 | 1268 | 1269 to 1264 | retain |
| base/comms/com.c | 683 | 1299 | 1300 to 1295 | retain |
| base/comms/com.c | 707 | 1334 | 1335 to 1330 | retain |
| base/comms/com.c | 719 | 1357 | 1358 to 1353 | retain |
| base/comms/com.c | 742 | 1396 | 1397 to 1387 | retain |
| base/comms/com.c | 801 | 1500 | 1501 to 1478 | retain |
| base/comms/com.c | 893 | 1628 | 1629 to 1623 | retain |
| base/comms/com.c | 955 | 1702 | 1703 to 1698 | retain |
| base/comms/com.c | 973 | 1756 | 1757 to 1752 | retain |
| base/comms/com.c | 1010 | 1804 | 1805 to 1800 | retain |
| base/comms/com.c | 1050 | 1866 | 1867 to 1862 | retain |
| base/comms/com.c | 1064 | 1891 | 1892 to 1887 | retain |
| base/comms/com.c | 1506 | 2665 | 2666 to 2645 | retain |
| base/comms/com.c | 1549 | 2763 | 2764 to 2728 | retain |
| base/comms/com.c | 2024 | 3463 | 3464 to 3459 | retain |
| base/comms/com.c | 2312 | 3955 | 3956 to 3926 | retain |
| base/disks/diskbios.c | 436 | 858 | 859 to 858 | retain |
| base/disks/diskbios.c | 440 | 865 | 866 to 862 | retain |
| base/disks/floppy_i.c | 74 | 163 | 164 to 81 | retain |
| base/disks/floppy_i.c | 103 | 541 | 542 to 532 | retain |
| base/disks/floppy_i.c | 170 | 619 | 620 to 617 | retain |
| base/inc/bios.h | 292 | 314 | 315 to 299 | retain |
| base/inc/bios.h | 297 | 322 | 323 to 319 | retain |
| base/inc/bios.h | 302 | 328 | 329 to 327 | retain |
| base/inc/bios.h | 307 | 333 | 334 to 333, 338 to 337 | retain |
| base/inc/bios.h | 316 | 343 | 344 to 342 | retain |
| base/inc/debug.h | 26 | 27 | 28 to 27 | retain |
| base/inc/debug.h | 31 | 296 | 297 to 32 | retain |
| base/inc/equip.h | 27 | 64 | 66 to 29 | retain |
| base/inc/ica.h | 153 | 216 | 217 to 154 | retain |
| base/inc/ica.h | 158 | 251 | 252 to 221 | retain |
| base/inc/rs232.h | 60 | 280 | 281 to 272 | retain |
| base/inc/rs232.h | 163 | 454 | 455 to 443 | retain |
| base/inc/rs232.h | 167 | 481 | 482 to 458 | retain |
| base/inc/rs232.h | 315 | 681 | 682 to 676 | retain |
| base/inc/sas.h | 626 | 1073 | 1074 to 1050 | retain |
| base/inc/vgaports.h | 959 | 1976 | 1977 to 1972 | retain |
| base/keymouse/keyba.c | 346 | 352 | 353 to 346 | retain |
| base/keymouse/keyba.c | 2024 | 2364 | 2365 to 2365, 2365 to 2369 (REAL_KBD) | retain |
| base/keymouse/keyba.c | 2578 | 3080 | 3081 to 3084 | retain |
| base/keymouse/keyba.c | 2713 | 3345 | 3346 to 3299 | retain |
| base/keymouse/keyba.c | 2737 | 3410 | 3411 to 3373 | retain |
| base/keymouse/keybd_io.c | 1455 | 1884 | 1885 to 1553 | retain |
| base/keymouse/mouse.c | 160 | 282 | 283 to 199 | retain |
| base/keymouse/mouse.c | 404 | 576 | 577 to 574 | retain |
| base/support/ios.c | 959 | 1033 | 1034 to 1031 | retain |
| base/system/at_dma.c | 947 | 997 | 998 to 1003 | retain |
| base/system/ica.c | 269 | 305 | 306 to 281 | retain |
| base/system/ica.c | 844 | 916 | 917 to 921 | retain |
| base/system/ica.c | 1173 | 1353 | 1354 to 1340 | retain |
| base/system/ica.c | 1350 | 1814 | 1817 to 1589 | retain |
| base/system/ica.c | 1378 | 2043 | 2044 to 1869 | retain |
| base/system/timer.c | 434 | 484 | 485 to 450 | retain |
| base/system/timer.c | 439 | 490 | 491 to 489 | retain |
| base/system/timer.c | 1927 | 2248 | 2249 to 2248, 2253 to 2252 | retain |
| base/system/timer.c | 2122 | 2615 | 2616 to 2494 | retain |
| base/system/timer.c | 2234 | 2839 | 2840 to 2835 | retain |
| base/system/timer.c | 2238 | 2855 | 2856 to 2843 | retain |
| base/video/cga.c | 1121 | 1345 | 1346 to 1146 | retain |
| base/video/cga.c | 1171 | 1402 | 1403 to 1399 | retain |
| base/video/cga.c | 1175 | 1413 | 1414 to 1406 | retain |
| base/video/ega_read.c | 493 | 714 | 715 to 715 | remove |
| base/video/ega_vide.c | 650 | 717 | 718 to 694 | retain |
| base/video/ega_writ.c | 174 | 446 | 447 to 447 | remove |
| base/video/ega_writ.c | 208 | 485 | 486 to 484, 489 to 487, 493 to 491 | retain |
| base/video/gfx_updt.c | 3381 | 3438 | 3439 to 3435 | retain |
| base/video/gfx_updt.c | 3578 | 3724 | 3725 to 3724 | retain |
| base/video/gfx_updt.c | 3656 | 3818 | 3819 to 3816 | retain |
| base/video/gfx_updt.c | 3676 | 3842 | 3843 to 3838 | retain |
| base/video/gvi.c | 161 | 170 | 171 to 166 | retain |
| base/video/v7_video.c | 461 | 464 | 465 to 466 | retain |
| base/video/vga_mode.c | 319 | 366 | 367 to 366 | retain |
| base/video/vga_vide.c | 162 | 150 | 151 to 167 | retain |
| base/video/video.c | 3607 | 3744 | 3745 to 3721 | retain |
| host/inc/insignia.h | 94 | 101 | 102 to 101, 107 to 106 | retain |
| host/inc/nt_graph.h | 405 | 472 | 473 to 429 | retain |
| host/src/nt_sbdsp.c | 2383 | 2233 | 2234 to 2234 (synthetic) | remove |

## Small delivery

The owner selected Small for P3. The cached x64 and x86 build passed.
The first transaction rejected the case of the staging path before copying.
Using the actual SYSTEM32 directory name succeeded. All 13 component hashes
and both manifests matched at assets/release and O:/WINNT/system32 before
and after unit acceptance. Package 4287128D-58BD-4593-A0C6-2348FA15A8EA
passed 874 unit cases across SPC486 and SPC386. The checkpoint separately
lists 198 cases outside its selection. No integration runs were requested.
The [delivery receipt](t495-s14-p3-result.json) records hashes and suite counts.

## Full mirror population

All 3164 source paths match the P2 census33 set. Each pinned XP blob ID
was checked against a2f6d7c93aa4f11efc51147566d5961c59a8ef89. SHA256 checks
matched 3161 unchanged files. All three changed bases matched P2 before the
one-line deletions. The same exclusion proof applies as no branch changed.
No migration, addition or removal of files occurred. All 1746 guest files
remain byte-identical. The two project README registers are metadata.

| Non-guest population | Before | After | Delta |
| --- | ---: | ---: | ---: |
| Files | 1418 | 1418 | 0 |
| Byte-identical | 857 | 857 | 0 |
| Identical after exclusions | 1054 | 1054 | 0 |
| Different after exclusions | 364 | 364 | 0 |
| Remaining points | 5391 | 5388 | -3 |
| Remaining lines | 37383 | 37380 | -3 |
| Raw intervals | 11626 | 11623 | -3 |
| Raw changed lines | 160713 | 160710 | -3 |
