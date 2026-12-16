# T499 S2 W9XFAT refresh and private boot sectors

[Baseline](t499-s1-baseline.md) and [measurements](t499-s2-results.json).
The installed WinMe C mapping now returns status 0, AX 0 and 55 AA on
the original single-sector BIOS request in the isolated native dispatch
harness. LBA 64 still fails with status 1 and AX AA00 because the directory
exceeds representable FAT16 capacity. The unchanged buffer after that
failure is not valid sector data. No physical disk was accessed. This is
a provider fix for the boot-sector dependency, not expanded disk capacity.

## Performance

x86 MSVC Release with Ninja and ccache. Use the S1 paths for lookup.
Index construction is excluded from the lookup-only medians. Candidate
medians in ms were 0.345, 0.774, 1.755 and 3.504. In a separate contract
the 8191 inserts and reverse case-changed lookups together used 15953
comparisons, including collisions.

Use eight directories D0 through D7, each with 128 files F0000000.DAT
through F0000127.DAT containing the directory and file index bytes repeated
1024 times. Run old/new, new/old and old/new with the same tree and
QueryPerformanceCounter. The scratch binaries count actual slot comparisons,
entries, refreshes, resizes and model copies, excluding sector and filename
copies. Time HeapAlloc separately. Start each request shape with a newly
initialized volume then issue three repeats. Cold refers to volume state,
not OS disk cache. Results contain three cold and nine repeat samples per
shape and version. Summary columns are LBA, count and min/median/max for
old cold, old repeated, new cold and new repeated in ms.

| LBA | Purpose | Repeated single before / after ms | Repeated four before / after ms |
| ---: | --- | ---: | ---: |
| 0 | MBR | 36.2953 / 0.0002 | unsupported gap |
| 63 | VBR | 36.4298 / 0.0002 | 37.3343 / 3.2500 |
| 64 | FAT | 35.6660 / 3.1388 | 36.3549 / 3.3166 |
| 316 | Root | 34.8821 / 3.1110 | 37.5341 / 3.2442 |
| 348 | Directory | 37.6650 / 3.3552 | 36.2803 / 3.3195 |
| 412 | Regular file | 35.6923 / 3.2420 | 36.8205 / 3.2340 |

All 132 paired statuses and output checksums matched, with byte-identical
concatenated final outputs. No median slowdown on this input. Tiny boot
timings include timer overhead. The earlier trial using LBA 380 (zero
payload) also matched all 132 pairs. Repeated dependent reads still enumerate
1032 entries for live changes. Work fell from 533028 comparisons and 9887376
bytes copied to 1086 and 582612. Identical scans skip chain rebuilding.
Allocation median 0.02645 / 0.01265 ms. No guest boot speedup is inferred.

## Verification and review

- Architecture. The DLL owns one scan-local index. The live volume, guest
  ABI, private writes and SYS dispatch remain separate. Only standalone
  MBR and VBR bypass refresh. Mixed requests still validate directory state.
- Complexity. Source counts before macro expansion, comments and strings
  excluded. Slot selection CC 7 to 6 plus probe helper 4. Refresh 6 to 10,
  transfer 12 to 15, scan and entry unchanged at 14 and 6. Total 45 to 55,
  maximum brace depth unchanged at 3. Expected linear matching on the tested
  data. Deliberately colliding names can still produce long probe chains.
- Defensive code. Index occupancy stays below half. Full path comparison
  decides each collision. Candidate-only edits preserve prior state on
  allocation, enumeration and chain failures. No cached directory lifetime.
  The first contract run exposed an obsolete VBR failure expectation. The
  test now asserts VBR success and FAT refusal on the same enumeration fault.
- Organization. One production C file and its existing contract. No new
  host provider, driver or production diagnostics. Tests cover capacity,
  mixed requests, shrink, delete, rename, reuse, collision, OEM aliases,
  isolation, failure and recovery. Both x86 unit and filesystem runs passed.
- Size. Production +72/-32, tests +82/-4. PE file and code each grew 512
  bytes, image size stayed 159744. One 4943688-byte volume plus one temporary
  allocation grew from 9887376 to 9920148 bytes total, excluding heap
  overhead. No retained index. OS working set was not measured.
- Measured performance. See timing table and raw data above.

The staged all-addon build also regenerated unrelated binaries. The
publication transaction required the complete set, so retained original
bytes and receipts for all except W9XFAT.DLL. Verified published DLL
and SYS against the manifest and source hashes. Runtime from original
guest archive plus published host images. Four isolated DOS cases passed
(normal, missing, duplicate, missing plus duplicate). The Win95 private
copy returned the protected-mode two-volume record, known exit one and no
surviving users. Original installation hashes matched. No user install
or shared runtime publication. Win98, WinMe guest and Setup verification
remain in S5. W9XLFN and DEM measurements remain separate.
