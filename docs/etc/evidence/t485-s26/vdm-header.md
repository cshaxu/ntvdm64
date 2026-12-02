# S26 file25: vdm.h

Pinned XP SP1; final5points/8lines->2points/4lines. No guest, lib-nxvm
or host mirror source edits. Evidence: build/t485-s26/vdm-header.

X07443 original46 removes NTSYSCALLAPI. Restoring it makes the actual DEM
object reference __imp__NtVdmControl, rather than the B local _NtVdmControl.
The B provider returns STATUS_NOT_IMPLEMENTED; original demsrch.c:1344 uses
that result to take its existing directory-enumeration fallback. The CCPU
product does not use the host kernel's V86 monitor. Retain this one marker
omission pending owner decision, without importing another provider or
globally changing NTSYSCALLAPI. Source and actual COFF symbol evidence agree.

X07444/445 original115/125 are added line anchors: restore original error-arm
extent and remove them. X07446 original126 changes i386 to _X86_; restore
the original condition. Actual pNtVDMState consumers have explicit SAS or
WOW/monitor-owned bases (vint.h, nt_eoi.c, timer.c, wow32.h, monitor_context.h).
Final DEM and entry compile under unchanged real product flags both pass.

X07447 original287 changes i386 to _X86_. Restoring it hides original
VDMICAUSERDATA and VDM_TIB; actual ntvdm.c entry compilation fails C2065 on
both at line248. The declared original layout remains needed by CCPU;
retain only SDK architecture selection, pending owner decision. A global
i386 flag would change other kernel-monitor selections and is not used.

Original candidate: DEM compile0, entry2; original-dem-symbols records
__imp__NtVdmControl. Final candidate: DEM0, entry0; dem-symbols records
_NtVdmControl. Two error arms and original physical/logical lines preserved.
The guarded-edit preparation rejected an ambiguous two-occurrence pattern
before writing; final edits addressed exact original lines46/287 instead.
No whole-product pass is claimed from these two compile controls.

File25 complete; cached batch build running.25/99files,126/881historical
rows plus4replacements:60delivered restorations,25local pending verification,
42pending decisions,3measurement corrections,755unreviewed.
Current797points/30034lines. Source reduction81points/2874lines;
measurement correction3points/12lines separately. Full only after99files.

P7 final cached full build exit0; independent dual13images/26hashes passed.
Package DE051E3E-5C42-4A38-828E-C1E3DC32239B, owned runtime O:/tmp/n1F1.
Relevant targeted tests running; no Full launched.

## P7 final verification

[Receipt](p7-result.json): final cached full build and actual published package
Enum84, real DOS redirector and DOS/WOW LFN tests pass. X07443 and X07447
remain pending decisions; neither compilation nor delivery approves retention.
