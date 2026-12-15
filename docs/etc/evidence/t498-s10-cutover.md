# T498 S10 P3 — Windows 9x driver cutover

After the [Me repair](t498-s10-me-cds.md) passed paired DOS VM exits
and diagnostics, replaced the ten names in the independent release.
The [proposal](../../proposals/proposal-win9x-driver-consolidation-001.md)
maps every old name. The addon manifest holds full product and source hashes.

| Image | Bytes | SHA-256 prefix |
| --- | ---: | --- |
| W9XCORE.SYS | 13037 | 807C0EB2 |
| W9XCORE.386 | 9855 | 31020C77 |
| W9XFAT.SYS | 1954 | 4C17572F |
| W9XFAT.DLL | 137216 | C19CAC19 |
| W9XLFN.386 | 10630 | 443D6C3B |
| W9XLFN.DLL | 96768 | A2CF2973 |
| W9XTIMER.386 | 4928 | 15D50A0A |
| W9XTIMER.DLL | 82432 | A19ECDA9 |

## Producers and consumers

Built the new targets, qualified staging and cached builds, then used
PublishTransaction.cmake under assets/release. Retired all ten old files.
The other six drivers and twelve utilities were unchanged. Five flat
images matched rebuilds exactly. The three DLLs differed only at the
two PE timestamps. Pinned script line endings for reproducible input
hashes and exercised backdated inputs. Publication integration passed
input receipts, stale qualification, locked target and rollback checks.
No host release or shared installation changed.

One core DDB owns real-mode reservation and ordered RMM, IOS and PDB
initialization. Its image matches the tested prototype. Moved flat test
offsets out of production, compared four fixture payloads and removed
the redundant standalone entries. Retained guest device identities,
service IDs and protocol constants. Updated the pair lookup paths,
CMake producers, profile scripts, installation tools, fixture lists,
test staging and documentation. Old names remain in upgrade detection,
retirement, historical records, internal identifiers and test labels.

## Verification

After correcting moved fixture includes, FAT filename lengths and
publication test assumptions, all 34 addon unit groups passed. DOS JFT
migration exercised 25 opens and closes. Four private FAT runs covered
ordinary load, missing DLL, duplicate registration and both faults.
Launch selection, disabled profiles and installed LFN checks passed.
Setup media apply, repeat, extraction and unapply passed on copies
of Windows 95, 98 and Me with 1968, 5584 and 5807 files respectively.
These media tests preceded the final installed SETVER ownership fix.

Installed launch initially rejected the previous SETVER. Added its
known XP digest, then repeated launch and profile tests successfully.
The previous ten-file set and scripts could be replaced. Foreign
collisions, mixed sets and mismatched inputs were rejected. A read-only
INI blocked final replacement and exercised rollback and retry.
PREPARE prevents launch after interrupted staging. An abrupt power loss
was not simulated. The complete interactive Setup workflow was not run.
