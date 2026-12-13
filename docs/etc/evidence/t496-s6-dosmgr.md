# T496 S6 P2 DOSMGR CurrentPDB

DOSMGR caches a pointer to the current DOS process segment (PSP) variable.
The guest expects DOS+330h, which overlaps the XP NTDOS DTA segment.
The adapter redirects only the cache to +332h. The real PSP value, adjacent
pointer and original instructions stay untouched.

## Evidence at 49152 KiB

Before the change a diagnostic worker sampled the allocation return address,
store instructions and actual cache. All three slots contained the expected
VM high linear base plus the DOS segment converted to bytes plus 330h.
Me had 11 fewer intervening bytes after the paired stores. The old 35h
check missed the slot entirely. The pre-check readiness lacked only bit 2.

| Installed copy | Distance | Slot | Original pointer | Ready before / after |
|---|---|---|---|---|
| 95 | 35h | C032553C | C1400DA0 | 3F / 3F |
| 98 | 35h | C032E53C | C2800DA0 | 3F / 3F |
| Me | 2Ah | C032F8C0 | C2800DA0 | 3D / 3F |

After the change all three reported stage 6 and zero faults at the check.
The allocation arguments must match. A unique DOS+330h store in the 12
candidate positions must immediately precede the DOS+323h store to the
next dword. The existing live pointer check precedes the single adjustment.
No version dispatch, kernel patch, new state or mirror change.

The new machine test failed on the old payload. Ten scenarios now cover both
ends, an interior position, both out-of-range edges, duplicate signatures,
wrong destination, wrong live pointer, wrong arguments and damaged second
store. Each runs twice, checking flags, code, neighbor, readiness and faults.
The original-image fixture relocates both stores together.

## Delivery

Cached addon build and verified isolated publication. Replaced only the
driver and its manifest in assets/release after checking other entries.
Released pdbcmp95.386 SHA256
62A6B868C6A561AAFCCB81115C8CDE8D4C7C465448A169372F421F18AEE3D748.
No addon deployment to the host install. No host or guest rebuild.

Independent copies with the uninstrumented S6 P1 runtime loaded that hash.
Desktop witnesses were 00A8h and 0124h on 95 and 98. Me halted with the
KRNL386.EXE memory / WindowMemSize message. No Me desktop or root cause
for that later failure is claimed. P3 retains integrated startup.
Local evidence under build/t496-s6/p2 includes before and diagnostic x98.txt
logs, published desktop witnesses and published/me/screen.png. All nine
temporary installations were removed. Observation ended by bounded cleanup.

The concurrent post-publication unit checkpoint in build/s17p20/units passed
all 886 runs (626 SPC486, 260 SPC386). PDB fixture and payload SHA256 values
matched the local rerun inputs B3D7339B and 28623455 (prefixes). No Full.
