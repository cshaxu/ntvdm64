# S23 P72 resource, floppy and SAS review

[Exact original objects, hashes and point dispositions](s23-host-resource-floppy-points.json).
Fixed raw XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89.

| File | Nonerror before | After | Raw before | After | Exclusions |
| --- | --- | --- | --- | --- | --- |
| nt_rez.c | 1/4 | 1/4 | 2/6 | 2/6 | 1 |
| nt_rflop.c | 35/37 | 3/6 | 69/369 | 60/550 | 34 |
| nt_sas.c | 3/3 | 0/0 | 6/98 | 8/174 | 3 |

## Resource boundary

X05990 remains pending. Original rom.c's production loader passes ROMS_REZ_ID
to host_read_resource. The build embeds bios1/bios4/v7vga raw guest ROMs as
RCDATA through generated.cmake; the released winnt.zip contains no loose ROM
files. Original host_find_file searches a Windows system-directory file and
_open cannot read an embedded resource. B's mvdm_firmware.c supplies only the
GetModuleHandle/FindResource/LoadResource/copy boundary. C's ROM parsing and
all non-ROM read/write behavior remain original. No guest bytes change.

Restoring the file-only lookup would require new extraction or deployment
of external ROMs, not eliminate the boundary; it would add an artifact lifecycle
and change the package contract. Signed maxsize<=0 still returns0 before B's
unsigned capacity conversion. Retain the single four-line adaptation without
packing code merely to improve line counts. No new F/provider dependency.

## Floppy callback ABI

32 physical-layout/#line points disappear. Three remaining points are the
existing B thread header and two call-site tokens. Original fdc_thread returns
void, uses cdecl, and accepts PFDC_PARMS. Its loop breaks and returns normally
after command completion or reset: this is not a never-returning callback.
Native x86 CreateThread expects DWORD WINAPI(LPVOID). A cast does not repair
calling convention or result ABI. The actual selected compiler flags do not
force-include thread_start_compat.h; this include supplies its typed declaration.

The existing opennt_create_void_cdecl_parameter_thread selects A's typed
void-parameter trampoline and B's captured host-context enter/finally-finish.
Restore the whole FDC algorithm and declarations; retain only that established
ABI bridge. Replacing its call with the generic DWORD-return bridge would still
call a void function through the wrong return type. No extra wrapper, duplicated
algorithm, alternate queue or callback registry is introduced. The three
minimized points stay pending, not approved by this audit.

## SAS and raw alignment

nt_sas has no remaining selected-source difference. Original conditions and
all38 total #error boundaries are unchanged. Original physical spacing restores
line mapping and removes numeric directives; excluded interiors remain masked
only by their proven original conditions. Raw diff lines can rise because that
spacing is visible before exclusions. No functional token, omitted unit or
branch selection changes in either modified file; nt_rez is byte-unchanged.

## Verification and progress

Source review complete; cached build/publication and object-equivalence checks
pending. No new physical floppy acceptance is claimed. Existing thread ABI
tests may verify the shared boundary but cannot prove access to real media.
Reviewed306/429,delivered303;6035/7321 initial points reviewed,1286unreviewed.
Pending833,approved0. Local global1340,byte797,nonerror-identical999,different341,
3080points/41091lines (deleted33211/added7880). Batch-35/-34;
cumulative reduction5215points/5988lines. LastFull300,next310.

## Final delivery

[Receipt](s23-p72-result.json): cached build0, dual26 hashes and existing x86
thread lifecycle/alert/shutdown checks passed. Link-relevant COFF sections and
relocations unchanged: floppy49, SAS7. Source3086 hashes reconcile; guest1746 exact.
Reviewed/delivered306/429;6035/7321 initial points reviewed; pending833.
Batch-35points/-34lines; cumulative-5215/-5988.
Global1340/797/999/341,3080points/41091lines,deleted33211/added7880.
No physical floppy or new Full acceptance claimed; next Full checkpoint310.
