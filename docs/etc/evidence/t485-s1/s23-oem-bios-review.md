# S23 P22: OEM process conversions and BIOS files 62-70

Fixed reference: XP SP1 `a2f6d7c93aa4f11efc51147566d5961c59a8ef89`, raw
Git blobs. This completes each current file, not the whole S23 audit.
Per-file blob identities, raw and nonerror counts are in the P22 census and
delivery receipt. Source proof files are under `build/t485-s23/p22`.

## OEM process.c

30 points/125 lines become29/121. X00509 restores three original blank lines
and removes independent `#line 564`. The existing excluded CreateProcessOem
body retains its error marker and original physical extent. No function,
conversion, allocation, error behavior or ABI changes in this batch.

The remaining29 points have the following functional evidence, rather than
line-number or unused-code justifications. They remain pending owner decisions.

| Stable points | Original limitation and actual boundary | Minimal residual |
| --- | --- | --- |
| X00500-X00508 | SearchPathOem serves COMMAND/DEM/WOW callers. Unicode character counts are not encoded OEM byte counts; DBCS output can exceed the original caller buffer. A query can also grow between calls. | Separate Unicode query capacity, checked allocation/growth and USHORT conversion bounds, byte-count result and prefix, actual destination capacity. Original RTL/Win32 conversion chain retained. |
| X00510-X00517 | GetEnvironmentVariableOem receives ANSI bytes but returns OEM bytes; empty values, growing queries, failed conversions and oversized Unicode intermediates need distinct handling. | Query and validate the intermediate buffer, return zero on allocation/conversion failure, preserve empty-value/error semantics, return encoded required/result length. |
| X00518-X00520 | ExpandEnvironmentStringsOem is consumed by nt_pif.c. Original converted output was freed without copying; the failure cleanup could treat caller storage as allocated output. | Check conversion failure, reset borrowed output ownership before conversion and copy the converted bytes with the inclusive-NUL result. |
| X00521-X00529 | GetShortPathNameOem's original WCHAR-based capacity/result miscounts OEM bytes; the demonstrated10-WCHAR/11-OEM case wrote a NUL beyond the real capacity and returned10. | Separate queried Unicode capacity, initialized-result check, encoded byte length/NUL and saturation/error handling. Original search and cleanup retained. |

Evidence: [original-versus-current OEM capability tests](../m0-t420-s37-oemuni-capability-review.md)
and actual-source fixtures `test/mvdm/oemuni/oemuni_family_fixture.c`,
`oemuni_failure_fixture.c`, `oemuni_dbcs_fixture.c`,
`oemuni_expand_failure_fixture.c`. P22 reruns the four existing selected
targets, not the unrelated obsolete PIF fixture collection. Final-package
Full includes real DOS/WOW LFN consumers. Numeric line anchors attached to
functional edits are bookkeeping, not independent retention evidence.

## BIOS files

| File | Before points/lines | After points/lines | Restoration |
| --- | --- | --- | --- |
| bios.c | 61/61 | 0/0 | All nonexcluded original bytes/positions |
| cmos_bis.c | 2/2 | 0/0 | Same |
| cntlbop.c | 8/8 | 0/0 | Same |
| emm_fncs.c | 27/27 | 0/0 | Same |
| equipmnt.c | 1/1 | 0/0 | Same |
| ill_bop.c | 5/5 | 0/0 | Same |
| mem_size.c | 2/2 | 0/0 | Same |
| reset.c | 142/193 | 2/4 | All independent line fragments; two CPU guards retained |

No restored function is silently removed for lack of callers. These files
already retained the complete nonexcluded code units; this batch restores
their original physical layout. Existing error markers remain in the same
original conditions. Proofs compare all meaningful lines and error-marker
multisets, and original nonexcluded bytes at their original positions.

### reset.c: X00688 and X00692

Both original guards exclude CPU30 only. The necessary CPU40 extension
prevents applying `HOST_BOP_IP_FUDGE` (-2) to direct BIOS continuation IPs.
Original BIOS_DATA definitions in current XP guest `dpmi/segdefs.inc` specify
shutdown09 as SS:SP restoration followed by IRET and0Ah as a far transfer
to the stored address. `reset.c` loads precisely those addresses. Selected
CCPU `c_main.c` updates IP before invoking BOP, then cancels its cached host
IP; it does not add two to the callback's newly set IP. Restoring either
guard therefore produces target-2 instead of the specified target.

The two existing guard changes, one replacement line each, are the smallest
local correction. No change to global BOP compensation, CPU interpreter,
guest binaries or new state/provider is needed. Both remain pending owner
decisions. Original statements and non-CPU40 behavior remain intact.

Historical T404 P14 named `enrm45/enrm50`. Current XP dxutil.asm no longer
contains those labels: that historical launch is NOT current guest runtime
coverage and did not prove the continuation even then. Current source
contracts above are the retention evidence. Full regression checks current
product consumers; it is not claimed to exercise both shutdown-code paths.

## Accounting and delivery

Local batch reduction247points/299lines;70/429 ordered files and782/7321
initial points reviewed,6539 remaining. Pending285, approved0. Guest1746
remain raw-original. Cumulative delivered reduction is509points/820lines.

Current census1340 non-guest files,800 byte-identical,842 nonerror-identical,
498 different;7706points/44894lines (deleted32335/added12559).
Cached full build0, dual26 hashes, four selected OEM fixtures and70-file
Full28/28 passed. [Final receipt](s23-p22-result.json).
