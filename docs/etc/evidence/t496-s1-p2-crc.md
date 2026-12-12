# T496 S1 P2 — cabinet checksums during media preparation

Base 4179f7562. APPLY delegates final CAB generation to PREPARE-CABS before
it records SHA-256 identities or replaces files. No system version switch,
fixed CAB name or volume index is used in the scripts. No host, guest,
COMPAT95 or mirror code changed. Non-error mirror delta 0 points / 0 lines.

## Contract and implementation

On the supplied Me source, all 23 active Setup.CABS.CRC entries agree with
the low word of CRC-32/ISO-HDLC over the entire named cabinet. BASE2.CAB
has CRC32 CC73FB59, whose low word is decimal 64345. Independently computed
values for the P2 replacement give 38568. The two values are evidence for
this media only.

HASH --crc32 streams the file and emits eight hex digits. The default
SHA-256 mode still handles backup and restore. INI --comma-section supports
listing and replacing a comma-delimited value while preserving the remainder
of the document. PREPARE-CABS resolves packed PREDRV.INF through the scan,
checks original records, computes staged values, and passes modified INF
files through the same replacement list as LAYOUT. It then checks the
resulting CABs against the expected table before returning to APPLY.
Unresolved references, inconsistent source records and checksums invalidated
by the final repack fail staging. Cyclic checksums are not guessed.

## Evidence

Local root build/win9x-crc-p2. Cached tools/build.cmd and publish-addons
passed. Host package A9370029-5320-4E4F-87A8-225E0764A267 was staged from
the cached build and published to both host locations, 26 binary and four
manifest hash comparisons passed. Only HASH.EXE, INI.EXE and their manifest
changed in assets/release. No addon was published into the host runtime.

The audited unit checkpoint passed 878 runs including SPC486 and SPC386.
Additional cases cover the standard CRC32 vector and empty file, section
selection, comments, mixed line endings, missing section and malformed row.
The first negative media fixture exposed FINDSTR /X handling of LF-only TSV.
The corrected parser checks the allowed characters and row prefix before
comparing the full decimal value. controls2 passed all six cases, including
refusal of a bad source checksum.

| Isolated setup run | PREDRV handling | Members | CABs replaced and backed up |
| --- | --- | ---: | ---: |
| final95 | File absent | 1968 | 4 |
| media98 | No checksum section, file unchanged | 5584 | 5 |
| mediame | One changed row out of 23 | 5807 | 3 |

verify-win95-setup-media checked the prepared members and original compressed
streams, ran APPLY, checked the backup set, rejected altered backups and
altered current cabinets, and restored all original hashes with UNAPPLY.
For Me the test extracted PREDRV.INF again from the actual applied cabinet.
Node zlib.crc32 verified every source and final row independently. All other
INF bytes matched. Only the already affected MINI1, PRECOPY1 and BASE2
cabinets changed. This proves media consistency, not the cause of a previous
Setup prompt or a successful OS installation. End-to-end file copy is S2.
