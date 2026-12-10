# T495 S5 LFN API completion and delivery

Owner2026-12-10 requests completion and simplification, reusing DOS/Win32
providers. Delivery base6b0a13a52. The matching host/LFN package is published;
final verification passes. Selective commit excludes unrelated pending changes.
JFT growth, timer/version experiments and original guest changes are excluded.
The boundary is the current protected-mode hook, not shutdown-to-DOS.

## Current API disposition

| INT21 | Owner and behavior | Evidence/remaining boundary |
| --- | --- | --- |
| 7139/713A | Mapped parent/leaf mkdir and handle rmdir | Existing owner retained. |
| 713B/7147 | Unicode boundary over original DOS cwd/CDS/LCDS/TDB | Existing short spelling enters original OEM owner; no second cwd state. |
| 7141 SI0 / SI!=0 | Unified addon deletion via existing mapped DeleteFileW | Unicode single/wildcard paths; original DEM search owner/filter; original partial-success rule. |
| 7143 BL0/1 | Native attributes | AX/CX, writable mask and access-denied contract corrected. |
| 7143 BL2 | GetFileInformationByHandleEx(FileCompressionInfo) | Reads the mapped handle; no native-path reopening. |
| 7143 BL3..8 | GetFileTime/SetFileTime plus original DEM conversion | Date/time/hundredths marshaled; original rounding, UTC policy and write-time clamp retained. |
| 714E/714F | Original DEM table/filter owner via a wide-result binding | Both SI formats; first/next retain identical filters and PSP checking. |
| 714E volume-only0808 | Mapped volume query and native expression matching | Ordinary DEM entry without native cursor; EOF/close/PSP lifecycle retained. |
| 7156 | Existing native rename/alias owner | Destination alias and rollback retained. |
| 7160 CL0..2 | Original DEM Unicode full/short/long path functions | Deleted addon component-walking algorithm; CH80 forwarded; UNC bypasses drive-cwd query. |
| 716C | Mapped Unicode open plus original JFT/SFT | Shared path/header validation; reserved field now checked. |
| 71A0 | Mapped native volume query | Protected-mode LFN bit4000 enabled after matching-worker Win95 qualification. |
| 71A1 | Original DEM close/cleanup | No additional handle registry. |
| 71A6/71A7 | Original handle-info/time predecessor | Retained, not replaced by addon state or time algorithms. |
| 71A8 | Original generator via Unicode boundary | Explicit ANSI/OEM/Unicode ABI; restores temporary TEB descriptor. |
| 71A9 | No original dispatcher case | Server-specific capability remains unsupported. |
| 71AA | Unicode binding to original DOS/compat guest SUBST | No private mapping table or host-wide DefineDosDevice addon. |
| AH57 | Original DOS handle/time provider | Retained. |

## Responsibility and cleanup

`src/ntvdm-exe/vdd/lfn.c` is a thin binding to unchanged C2 providers. Search
metadata remains in the original DEM entry, never in DLL state. FindNext
respects filters even for a handle created by the predecessor; the handle's
0x4000 bit alone never identified its creator. Date conversion exports use
original algorithms. Attribute writes request only write-attributes access;
there is no unnecessary preliminary read. Request validation is shared.

DOS supplies per-drive cwd through the existing SYS callback. The DLL joins
that known cwd with relative input, then hands full/short/long path semantics
to original DEM, rather than copying its path/SUBST algorithms. UNC input
never becomes a local drive pathname. Original guest NLS owns byte/Unicode
conversion. Native pointers and handles do not cross the guest request ABI.

Compression size uses the documented
[Win32 handle information structure](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_compression_info).
No file allocation, compressed-size, timezone or wildcard algorithm was copied.

## Acceptance scope

Owner2026-12-10 explicitly states that LFN does not require Win98 integration.
Win95 is the required guest acceptance target. Win98 runs below are supplementary
research, not delivery gates. No DOS7.1 COMPAT95 or NLS launcher configuration is
published or required by the ordinary Win95 package. No shutdown-to-DOS, bare-DOS
LFN, server71A9 or complete Win98 installation claim is made.

The proposed original-mirror Unicode-delete patch was withdrawn at the owner's
request and never applied. Single/wildcard deletion stays unified in the addon,
using mapped DeleteFileW and original DEM enumeration. Failure before any delete
returns its error; a later failure stops enumeration and preserves original DOS
partial-success behavior. There is no private handle/cwd/mapping table.

## Final package and verification

Package9A29D63A-DC01-4A6A-9F69-26174BBA640D was coherently built and published to
assets/release and O:/WINNT/system32;26 host hashes match. Only the LFN pair and
its two addon manifest entries changed in addon publication. The transaction
verifies other entries but skips identical bytes. Experimental SYS files and
other sessions' FATCMP95 changes are excluded from this delivery commit.

Final evidence is in build/t495-lfn-final. Publication precedes final verification.
`verification2` passes the complete603-case maintained unit checkpoint and four
targeted integrations: DOS4GW/Nesticle, WOW SOL Options, Win31 desktop audio and
Win95 desktop WAV/MIDI/fullscreen/registered exit1. This is not complete Full.
The Win95 gate also exercises real mapped-file paging, rename/short-alias and
single-file deletion using the final advertised-capability driver.

Native DLL tests cover attributes/times/compressed size, filters, volume-only
searches, Unicode directory/SUBST/path/short-name boundaries, failed requests,
PSP ownership and cleanup. Source-provider projections test original algorithms;
test-owned PSP/table substitutes are not real-guest lifetime proof. Actual VxD
instruction tests cover the request ABI, returned registers, UTF16/page bounds,
packed-time routes and existing DOS-write source-page locking. These tests are
included in the final maintained checkpoint, not borrowed from older601 results.

Earlier candidate Win95 public-API witness passed24 requests/20 successes and
independent directory/content checks. Final mapped Win95 public-API evidence passes23 requests/19 successes, stage/error0
and independent Unicode-directory/content/deletion checks. Capability bit4000 is tested in the
native contract and final guest package. Original mirror diff for this work is0.

## Supplementary Win98 experiment

A stopped copy of O:/tmp/w98t194 retains its separately authored DOS7.1 SYS
SHA25666EB6E456121A2F5F0ADB50CAE79C3A31FFB7919B3AAA8B431C2782260AF1900 and
existing NLSFUNC/NLSSET launch configuration. Replacing only the LFN pair with
the final package passes the public API witness: guest4.10, stage/error0,
21 requests/18 successes, exact Unicode directory and bytes, deleted file absent.
The final all26-drive isolated run also verifies source hive/INI hashes unchanged.
This does not qualify the experimental resident-JFT/version lifecycle or make
Win98 a formal LFN dependency.

Earlier generated-profile attempts omitted the NLS startup environment and
reached original Registry Checker or timed out. Published COMPAT95 alone was
rejected by original Win98 WIN.COM's DOS-version check. These attempts are not
LFN regressions or successful Win98 installation evidence.

## Test-isolation incident and correction

One supplementary preserved-profile Win95 attempt retained ROOT.DOS pointing to
O:/drivec/WINDOWS. It was stopped when detected. Original IOS.LOG and four registry
files were written, and WIN386.SWP's timestamp changed. The six existing files
and timestamps were restored from the metadata-preserving prelaunch copy; hashes
were verified, no new source files were found, and after-attempt copies are kept
under build/t495-lfn-final/win95-api/source-recovery. This attempt is rejected.

The preserved-profile test now refuses host-absolute ROOT.DOS and preexisting
witness receipts before staging, maps every guest drive to owned directories,
and checks source hashes after execution. The original offending profile is a
negative control that fails before creating an output/runtime directory. Final
Win95 acceptance uses the canonical relocated private-drive runner and standard
installed-desktop gate. No other session's files were reverted or staged.

Machine-readable [delivery evidence](t495-s5-lfn-api-result.json) records the final
package, targeted gates, API results, scope and restored isolation incident.
