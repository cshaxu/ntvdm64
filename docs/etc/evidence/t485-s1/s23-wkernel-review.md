# S23 P86 kernel profile and output boundaries

File364 in DIR order: src/mvdm-host/wow32/wkernel.c.
XP object b4d4ab3b84029490cdb9c57315f048c5bcf3c90d at fixed revision
a2f6d7c93aa4f11efc51147566d5961c59a8ef89.
Before SHA256 91b1859464723cd83637674bdb3f48230d00f674809dcbcff5786eefc5da2a49;
after c38dda55bd04edefa30bddfafa66aac806b295f269e171b249dcf0ea67d53e90.
Nonerror14points/36lines ->10/34; raw14/79 ->15/106. One original DEBUG
exclusion unchanged.636 retained original nonblank mappings verified. Source
lines other than whitespace/#line unchanged; raw excluded extent is reported,
not counted as an invented exclusion. Proof: build/t485-s23/p86/wkernel.c-proof.json.

## Complete point disposition

| Initial point | Conclusion | Remaining points/lines |
| --- | --- | --- |
| X06584 | Retain shared SYSTEM.INI filename selection, pending | 1/10 |
| X06585 | Retain write-profile filename binding, pending | 1/2 |
| X06586 | Retain string-reader buffer, with X06587 mapping consolidated | 1/2 |
| X06587 | Mapping consolidated into X06586; not fully restored | 0/0 counted with X06586 |
| X06588 | Retain string-reader filename binding, pending | 1/2 |
| X06589 | Original excluded-body extent restored; marker removed | 0/0 |
| X06590 | Original excluded-body extent restored; marker removed | 0/0 |
| X06591 | Retain integer-reader buffer, pending | 1/2 |
| X06592 | Retain integer-reader filename binding, pending | 1/2 |
| X06593 | Retain signed capacity, with X06594 mapping consolidated | 1/2 |
| X06594 | Mapping consolidated into X06593; not fully restored | 0/0 counted with X06593 |
| X06595 | Retain nonpositive capacity rejection, pending | 1/8 |
| X06596 | Retain bounded flush, pending | 1/2 |
| X06597 | Retain package Windows-directory binding, pending | 1/2 |

Twelve initial IDs remain pending, representing ten actual residual blocks;
the two linked marker IDs do not duplicate the primary block's size. No
diagnostic-line argument is used to justify the functional adaptations.

## Necessity and minimization

The three private-profile APIs must use the package's guest SYSTEM.INI.
Original bare-name Win32 profile calls resolve host INI mappings; the
independent test preparation evidence t484-s4-network-profile-preparation.md
records why merely passing the original SYSTEM.INI filename does not select
the private file. compat/mvdm_softpc_firmware.c owns the existing temporary
copy, handle, host-context registration and disposal. The mirror helper only
selects that file for an exact case-insensitive basename; other filenames
retain the original route. Write reuses its existing scratch buffer; readers
use stack buffers: the string reader still examines szLowercase after the
native call for XP's CrossTalk/Maximizer and QTWVideo compatibility handling,
so that buffer cannot be overwritten with the shadow path. The integer reader
has no existing filename scratch buffer. No new provider, state or queue is introduced.
Replacing all three call sites with a broad API macro would change unrelated
profile behavior; moving this same selector elsewhere would only transfer the
same complexity. test/session/softpc_media_resource_fixture.c checks the shared
provider's identity, capacity, reuse and disposal. No new test run claimed here.

WK32GetModuleFileName originally calls strlen after GetModuleFileName or the
task-alias query without proving a terminated buffer. On native failure the
buffer can remain unchanged; a one-byte non-NUL buffer at a protected page
boundary makes that read invalid. The signed16 capacity may also be zero or
negative. Existing wow_module_filename_boundary_fixture.c extracts this exact
production thunk, uses real GetModuleFileName and PAGE_NOACCESS, and checks
invalid module/one-byte, zero, negative and short valid output. Original
strlen is not an acceptable flush bound on failure. The retained guard and
capacity-sized flush preserve return/cleanup without adding an output scanner.
These are functional bounds repairs, not differences needed merely to compile.

WK32TermsrvGetWindowsDir serves the guest Windows-root request. The original
GetWindowsDirectoryA names the host installation; this product installs guest
media at the selected package root. NtvdmGetWindowsDirectoryA is the existing
compat system_root provider; it does not depend on an outer product component.
test/compat/system_root_test.c and the media-resource fixture test exact root,
required capacity and small-buffer behavior. Original short-path conversion
and return processing are retained. No guest binary is changed or rebuilt.

All code units outside the existing DEBUG exclusion remain. This local review
restores formatting only. Cached build/publication/targeted validation remains
pending with the cumulative P86 batch; no residual is owner-approved here.

## P86 delivery

Cached full build0, dual26 hashes, eight core checks and Full32/32 passed.
[Receipt](s23-p86-result.json) supersedes local delivery status above.
370/429 delivered; batch -77points/-94lines;42 residual blocks pending.
