# M0 T499 S1 baseline and diagnosis

Admitted by owner direction on main ad28b1b50. W9XFAT matches c04b874ed.
The [scope](../../history/m0-t499-proposal-w9xfat-volume-refresh-001.md) also requires
provider profiling and real consumer validation after this baseline.

## P1 controls

MSVC 19.43 x86 Release /O2, Ninja and ccache. An isolated native harness
included the original DLL source with print-only diagnostic counters in
refresh. No installed code, raw disk access or guest writes. Fill slots
1..N with drive C and relative path WINDOWS/SYSTEM/F%07d.DLL in index order. Query each once
in order with QueryPerformanceCounter. The sum of returned indices equals
the number of comparisons by inspection of the original scan_slot loop.

| N | Comparisons | Three elapsed samples in ms | Median ms |
| ---: | ---: | --- | ---: |
| 1024 | 524800 | 21.092, 20.898, 19.640 | 20.898 |
| 2048 | 2098176 | 61.915, 67.549, 73.845 | 67.549 |
| 4096 | 8390656 | 285.425, 327.341, 349.785 | 327.341 |
| 8191 | 33550336 | 1365.116, 1346.291, 1614.783 | 1365.116 |

For dispatch use a private request and 64 KiB buffer, a single fixed C
mapping, FindFirstFileW and the actual short-name filter. Substitute only
the directory backing the root. INT 13h AX=0201h CX=1 DX=0080h selects
MBR LBA 0. CX=2 DX=0180h selects FAT LBA 64. Both requests are valid.

- One five-byte file needed one cluster. Both requests passed in 2.720
  and 1.655 ms. MBR bytes 510–511 were 55 AA.
- Read-only WinMe C mapping snapshot by enumeration on 2026-12-16 yielded 3938
  non-root slots, 22 root entries, 530313934 logical bytes including
  directory records. Rounded to 16 KiB clusters this needs 34774. Only
  32234 are allocatable. Enumeration and root capacity passed. The first
  refusal was resize_chains reaching next_cluster 32236. Both requests
  failed in 304.882 and 273.689 ms, status 1, AX AA00. The live state
  stayed at one node and next_cluster 2. No sector generation or guest
  payload copy followed the failure. SYS vdd_call reads status at +14
  and sets carry. That last boundary was checked statically.
- This reproduces the symptom with current metadata. The original guest
  snapshot and complete historical trace are not established as identical.
  No SCANREG time is attributed to W9XFAT.

## Review

Architecture and file scope are limited to measurement and admission.
No product or fixture code, branch complexity, guard or binary size change.
The failure control verifies rollback at the observed counters. S2 must
test full rollback, preserve live data and distinguish capacity-dependent
reads from a private boot-sector read. These single dispatch timings are
diagnostic and do not establish a speedup.
