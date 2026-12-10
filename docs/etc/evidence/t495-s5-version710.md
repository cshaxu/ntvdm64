# T495 S5 shared DOS7.10 startup profile

## Scope and design

The owner approved one COMPAT95.SYS reporting7.10 for its existing startup
programs, with added unit tests and Win95 verification before delivery.
NLS remains unchanged. This does not admit a second SYS or a global DOS-version
override for every application.

The existing NTDOS SETVER table registers WIN.COM, VMM32.VXD and WININIT.EXE.
Original Scan_Special_Entries in src/mvdm-guest/dos/v86/doskrnl/dos/msproc.asm
retains name matching and PSP version assignment. Only the three version bytes
and the existing AX3306 adapter's selected-version comparison/result change.
AH30 and AX3306 therefore agree on7.10. Unlisted applications retain original
DOS behavior, and existing SETVER table registration still rejects this driver.
No new loader detector, file parser, configuration option or version wrapper
is introduced. No original guest, host or NLS source changed.

## Build and publication

The canonical addon build and publication completed successfully. The sole
changed binary is assets/release/compat95.sys, still11502 bytes, SHA256
47F32796F095BE5335DAD85DBF9CDAA085E5EBF456FA2D5BE7EB7DEB777D8649.
Its bytes equal the prior isolated candidate used to test this design.
Publication source receipts were refreshed; other addon binaries are unchanged.
No O:/WINNT or guest-archive publication was performed. Mirror delta is zero
non-#error points and zero lines.

## Verification

The maintained COMPAT95 instruction fixture executes the real published handler
against a synthetic original-DOS predecessor. It checks the exact three-entry
version table, matching7.10, nonmatching7.00 and5.50, unrelated AX3305 chaining,
register preservation, original FLAGS and correct forwarding of saved IF.
This augments the existing instruction group rather than adding a redundant
standalone implementation.

The real-DOS integration expectation now requires0A07h for the selected names
in both AH30 and AX3306. Native, COMPAT95 and duplicate-SETVER configurations
cover12 cases in3 sessions. The ordinary control name retains its native result.
All cases passed with the published driver.

Full maintained checkpoint:605 executions passed, with97 unselected cases
explicitly inventoried in the checkpoint. Win95 post-publication runtime
verification and receipt are recorded in the [result file](t495-s5-version710-result.json).

## Limits

This bounded delivery verifies Win95 compatibility of the shared startup version
profile. It does not claim full Win98 installation, all Win95 editions, general
DOS7.10 API implementation or NLS completion. Earlier Win98 startup rejection
belongs to the preceding7.00 package. Further Win98 installation evidence must
identify this new driver instead of reusing old experimental startup results.

## Intermittent process-stress observation

The first published7.10 stress run completed28 children/784 opens, then
CreateProcess failed with error37 at iteration28. Completed child records had
no file/exit errors. Earlier7.00 JFT research also recorded an error37 after75
children, but lacked the parent-API field. This round's7.00 control completed80
children; a passing run does not explain either failure. The ordinary Win95
public API witness passed29 requests including22 successful operations and
expected negative cases, with exact Unicode filenames, bytes and deletion.
Keep the stress failure as unresolved; do not call it a fixed bug or infer
causation from the numeric equality with the child's normal exit code37.

The unchanged published7.10 repeat completed80 children/2240 opens,79 normal
exits37 and one forced exit42, with exact file bytes and zero child/exit errors.
Its owned runtime was removed. Together with the pre-publication identical-byte
candidate pass, this qualifies the exercised Win95 startup and file/process
paths. It does not turn the retained intermittent failure into a passing result
or extend qualification to untested editions. No tests were weakened or delays
added between launches to obtain the passing repeat.
