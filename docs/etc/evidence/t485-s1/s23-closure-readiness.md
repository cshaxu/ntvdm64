# S23 residual decision and closure readiness

This is a derived review summary of the existing S22 registers, not a second
decision ledger. Source remains P102 `4f87b48a2`; no product change, new test
or repeat Full is claimed. The complete ordered429-file review is delivered.
S23 is still active: owner disposition of qualified residuals remains open.

## Verified delivery and register coverage

- P102 cached full build, dual26 published hashes, XMS allocation138/0 and move8/0, Full32/32; commit pushed.
- Rechecked all3086 current source hashes and1746 exact original guest files.
- Rechecked all26 current publication hashes against the final receipt.
- All pending IDs exist in the main register with matching paths, nonempty evidence and minimum alternatives. No duplicate IDs.
- Every host file matches the sum of its pending points/lines plus the explicitly approved IRQ point. No omitted host residual exists in this arithmetic reconciliation.
- No host point is marked unreviewed or locally restored awaiting verification.
- These identity/coverage checks do not replace the per-unit semantic and original-negative evidence linked by each existing row. Nonempty prose alone is not evidence of necessity.

## Current scope

Non-guest1340files:799byte-identical;1067 identical/273 different after proved
original #error exclusions;2250points/39347lines (deleted32346,added7001).
Host1073files:899 nonerror-identical/174 different;1369points/6425lines.
Non-mvdm267files:168 nonerror-identical/99 different;881points/32922lines,
reserved for S24. Guest1746files are byte-exact and separate from these totals.

## Residual groups for owner review

Numbers below include already approved IRQ X08203, shown separately afterward.
The group names identify source areas, not an assertion that every row has
the same justification. The main/pending register retains each row and evidence.

| Source area | Different files | Nonerror points | Nonerror lines | Pending rows |
| --- | ---: | ---: | ---: | ---: |
| dbgdll | 4 | 25 | 76 | 25 |
| dos | 11 | 53 | 229 | 53 |
| dpmi32 | 13 | 108 | 628 | 108 |
| inc | 8 | 40 | 165 | 40 |
| oemuni | 2 | 44 | 161 | 44 |
| softpc.new/base | 56 | 412 | 1542 | 412 |
| softpc.new/host | 31 | 212 | 1332 | 211 |
| softpc.new/obj.vdm | 1 | 4 | 8 | 4 |
| vdd | 1 | 1 | 2 | 1 |
| vdmredir | 4 | 26 | 126 | 26 |
| wow32 | 42 | 438 | 2118 | 442 |
| xms.486 | 1 | 6 | 38 | 6 |

There are1372 pending rows representing1368 current points/6420lines.
Four consolidated historical rows carry zero additional size; they preserve
their link to retained sibling changes, not four more current differences:
X06587,X06594,X06620,X06687. Their parent-file totals are counted only once.
The one separately approved IRQ repair X08203 is1point/5lines.
The ten side-audio rows added by P102 correct missing registration only;
sound playback acceptance is not treated as blanket mirror-retention approval.

## Decision boundary

Proposed disposition: retain the currently registered qualified residuals
under their existing narrowly stated functionality, ABI and modern-host
integration evidence, close S23 using the unchanged P102 Full package, and
admit S24 in the existing non-mvdm DIR order. This does not approve new
differences, waive future minimization or transfer a missing proof into S24.
If an individual retained contract is rejected, reopen that named unit and
its direct consumers in S23; do not restart the completed host audit.
Until owner disposition arrives, do not relabel pending rows approved, close
S23 or begin S24 production edits. The overall T485 objective remains active.

## Evidence

- [P102 final-package receipt](s23-p102-result.json).
- [XMS and side-registration reconciliation](s23-xms-review.md).
- [Main point register](s22-points.csv).
- [Pending decisions, per-point evidence and minimum alternatives](s22-pending-decisions.csv).
- [Current file identities and census](s22-files.csv).
- [Ordered delivery evidence index](README.md).

## File-level residual index

Paths are relative to src/mvdm-host; order is the existing DIR order.
| File | Points | Lines | Pending rows |
| --- | ---: | ---: | ---: |
| dbgdll/dbgdll.c | 3 | 6 | 3 |
| dbgdll/excptn.c | 20 | 66 | 20 |
| dbgdll/module.c | 1 | 2 | 1 |
| dbgdll/segment.c | 1 | 2 | 1 |
| dos/command/cmdconf.c | 2 | 4 | 2 |
| dos/command/cmdenv.c | 3 | 16 | 3 |
| dos/command/cmdexec.c | 15 | 65 | 15 |
| dos/command/cmdkeyb.c | 1 | 5 | 1 |
| dos/command/cmdmisc.c | 6 | 27 | 6 |
| dos/dem/dem.c | 2 | 4 | 2 |
| dos/dem/demgset.c | 4 | 27 | 4 |
| dos/dem/demhndl.c | 13 | 54 | 13 |
| dos/dem/demlfn.c | 1 | 6 | 1 |
| dos/dem/demlfn.h | 1 | 2 | 1 |
| dos/dem/demsrch.c | 5 | 19 | 5 |
| dpmi32/data.c | 1 | 32 | 1 |
| dpmi32/dpmi32.c | 4 | 8 | 4 |
| dpmi32/dpmi32.h | 8 | 18 | 8 |
| dpmi32/dpmiint.c | 34 | 224 | 34 |
| dpmi32/dpmiint.h | 3 | 6 | 3 |
| dpmi32/dpmimemr.c | 4 | 25 | 4 |
| dpmi32/dpmimscr.c | 1 | 2 | 1 |
| dpmi32/dpmiselr.c | 8 | 51 | 8 |
| dpmi32/i386/dpmi386.c | 4 | 131 | 4 |
| dpmi32/int21map.c | 19 | 48 | 19 |
| dpmi32/modesw.c | 18 | 59 | 18 |
| dpmi32/precomp.h | 1 | 7 | 1 |
| dpmi32/stack.c | 3 | 17 | 3 |
| inc/dbgexp.h | 1 | 6 | 1 |
| inc/demexp.h | 3 | 13 | 3 |
| inc/doswow.h | 1 | 6 | 1 |
| inc/memapi.h | 5 | 10 | 5 |
| inc/softpc.h | 26 | 122 | 26 |
| inc/suballoc.h | 2 | 4 | 2 |
| inc/vdmredir.h | 1 | 2 | 1 |
| inc/vrnmpipe.h | 1 | 2 | 1 |
| oemuni/file.c | 15 | 40 | 15 |
| oemuni/process.c | 29 | 121 | 29 |
| softpc.new/base/bios/reset.c | 2 | 4 | 2 |
| softpc.new/base/bios/slave_bs.c | 1 | 2 | 1 |
| softpc.new/base/bios/tape_io.c | 1 | 2 | 1 |
| softpc.new/base/bios/virtual.c | 3 | 9 | 3 |
| softpc.new/base/ccpu386/c_bsic.c | 1 | 10 | 1 |
| softpc.new/base/ccpu386/c_bsic.h | 1 | 2 | 1 |
| softpc.new/base/ccpu386/c_debug.c | 3 | 6 | 3 |
| softpc.new/base/ccpu386/c_debug.h | 1 | 2 | 1 |
| softpc.new/base/ccpu386/c_main.c | 47 | 195 | 47 |
| softpc.new/base/ccpu386/c_oprnd.h | 9 | 31 | 9 |
| softpc.new/base/ccpu386/c_tsksw.c | 2 | 4 | 2 |
| softpc.new/base/ccpu386/c_xcptn.c | 11 | 22 | 11 |
| softpc.new/base/ccpu386/call.c | 1 | 2 | 1 |
| softpc.new/base/ccpu386/ccpusas4.c | 14 | 288 | 14 |
| softpc.new/base/ccpu386/fpu.c | 1 | 4 | 1 |
| softpc.new/base/ccpu386/iret.c | 1 | 2 | 1 |
| softpc.new/base/ccpu386/localfm.c | 1 | 3 | 1 |
| softpc.new/base/ccpu386/ntthread.c | 5 | 36 | 5 |
| softpc.new/base/ccpu386/ntthread.h | 1 | 3 | 1 |
| softpc.new/base/ccpu386/ret.c | 1 | 2 | 1 |
| softpc.new/base/comms/printer_.c | 1 | 1 | 1 |
| softpc.new/base/cvidc/ev_glue.c | 4 | 86 | 4 |
| softpc.new/base/cvidc/evidgen.h | 3 | 8 | 3 |
| softpc.new/base/cvidc/sevid000.c | 63 | 136 | 63 |
| softpc.new/base/cvidc/sevid001.c | 25 | 50 | 25 |
| softpc.new/base/cvidc/sevid004.c | 3 | 6 | 3 |
| softpc.new/base/cvidc/sevid016.c | 3 | 8 | 3 |
| softpc.new/base/cvidc/sevid017.c | 8 | 24 | 8 |
| softpc.new/base/cvidc/sevid018.c | 5 | 16 | 5 |
| softpc.new/base/cvidc/sevid019.c | 3 | 6 | 3 |
| softpc.new/base/dos/emm_mngr.c | 1 | 3 | 1 |
| softpc.new/base/inc/gvi.h | 1 | 2 | 1 |
| softpc.new/base/inc/ica.h | 1 | 2 | 1 |
| softpc.new/base/inc/mouse_io.h | 2 | 6 | 2 |
| softpc.new/base/inc/sas.h | 1 | 2 | 1 |
| softpc.new/base/inc/sndblst.h | 1 | 1 | 1 |
| softpc.new/base/inc/timeval.h | 1 | 2 | 1 |
| softpc.new/base/keymouse/keyba.c | 24 | 81 | 24 |
| softpc.new/base/keymouse/keybd_io.c | 3 | 11 | 3 |
| softpc.new/base/keymouse/mouse_io.c | 46 | 193 | 46 |
| softpc.new/base/support/main.c | 1 | 7 | 1 |
| softpc.new/base/support/terminat.c | 1 | 3 | 1 |
| softpc.new/base/system/ica.c | 3 | 13 | 3 |
| softpc.new/base/video/cga.c | 1 | 3 | 1 |
| softpc.new/base/video/ega_prts.c | 1 | 2 | 1 |
| softpc.new/base/video/ega_read.c | 1 | 8 | 1 |
| softpc.new/base/video/ega_vide.c | 1 | 13 | 1 |
| softpc.new/base/video/ega_writ.c | 1 | 4 | 1 |
| softpc.new/base/video/egawrtm0.c | 4 | 8 | 4 |
| softpc.new/base/video/egwrtm12.c | 10 | 20 | 10 |
| softpc.new/base/video/gfx_updt.c | 58 | 138 | 58 |
| softpc.new/base/video/v7_ports.c | 1 | 2 | 1 |
| softpc.new/base/video/v7_video.c | 2 | 4 | 2 |
| softpc.new/base/video/vga_mode.c | 3 | 6 | 3 |
| softpc.new/base/video/vga_prts.c | 2 | 6 | 2 |
| softpc.new/base/video/video.c | 16 | 32 | 16 |
| softpc.new/host/inc/cfpu_def.h | 14 | 24 | 14 |
| softpc.new/host/inc/host_cpu.h | 3 | 4 | 3 |
| softpc.new/host/inc/host_def.h | 2 | 4 | 2 |
| softpc.new/host/src/config.c | 1 | 2 | 1 |
| softpc.new/host/src/copy_fnc.c | 1 | 2 | 1 |
| softpc.new/host/src/nt_bop.c | 13 | 33 | 13 |
| softpc.new/host/src/nt_cga.c | 6 | 33 | 6 |
| softpc.new/host/src/nt_cpu.c | 2 | 4 | 2 |
| softpc.new/host/src/nt_emm.c | 7 | 66 | 7 |
| softpc.new/host/src/nt_eoi.c | 1 | 5 | 0 |
| softpc.new/host/src/nt_error.c | 4 | 8 | 4 |
| softpc.new/host/src/nt_event.c | 37 | 143 | 37 |
| softpc.new/host/src/nt_fulsc.c | 11 | 45 | 11 |
| softpc.new/host/src/nt_graph.c | 17 | 159 | 17 |
| softpc.new/host/src/nt_hosts.c | 1 | 2 | 1 |
| softpc.new/host/src/nt_keycd.c | 2 | 4 | 2 |
| softpc.new/host/src/nt_mem.c | 3 | 9 | 3 |
| softpc.new/host/src/nt_mouse.c | 7 | 61 | 7 |
| softpc.new/host/src/nt_msscs.c | 5 | 83 | 5 |
| softpc.new/host/src/nt_pif.c | 5 | 17 | 5 |
| softpc.new/host/src/nt_reset.c | 2 | 4 | 2 |
| softpc.new/host/src/nt_rez.c | 1 | 4 | 1 |
| softpc.new/host/src/nt_rflop.c | 3 | 6 | 3 |
| softpc.new/host/src/nt_sbdsp.c | 37 | 529 | 37 |
| softpc.new/host/src/nt_sbfm.c | 3 | 6 | 3 |
| softpc.new/host/src/nt_sbmid.c | 1 | 4 | 1 |
| softpc.new/host/src/nt_sbmxr.c | 4 | 14 | 4 |
| softpc.new/host/src/nt_unix.c | 1 | 2 | 1 |
| softpc.new/host/src/nt_vga.c | 2 | 11 | 2 |
| softpc.new/host/src/sim32.c | 13 | 38 | 13 |
| softpc.new/host/src/stubs.c | 3 | 6 | 3 |
| softpc.new/obj.vdm/ntvdm.c | 4 | 8 | 4 |
| vdd/mscdex/vdd/vcdex.c | 1 | 2 | 1 |
| vdmredir/vrica.h | 1 | 2 | 1 |
| vdmredir/vrnetapi.c | 14 | 60 | 14 |
| vdmredir/vrnmpipe.c | 9 | 50 | 9 |
| vdmredir/vrremote.c | 2 | 14 | 2 |
| wow32/precomp.h | 2 | 12 | 2 |
| wow32/walias.c | 1 | 12 | 1 |
| wow32/walias.h | 4 | 13 | 4 |
| wow32/wcall16.c | 5 | 66 | 5 |
| wow32/wcntl32.c | 33 | 75 | 33 |
| wow32/wcommdlg.c | 10 | 24 | 10 |
| wow32/wdde.c | 25 | 157 | 25 |
| wow32/wdde.h | 4 | 26 | 4 |
| wow32/wdib.c | 1 | 2 | 1 |
| wow32/wdos.c | 2 | 4 | 2 |
| wow32/wgdi31.c | 1 | 5 | 1 |
| wow32/winsockp.h | 3 | 20 | 3 |
| wow32/wkernel.c | 10 | 34 | 12 |
| wow32/wkfileio.c | 6 | 18 | 6 |
| wow32/wkgthunk.c | 2 | 4 | 2 |
| wow32/wkman.c | 20 | 109 | 22 |
| wow32/wkman.h | 1 | 4 | 1 |
| wow32/wmdisp32.c | 79 | 407 | 79 |
| wow32/wmdisp32.h | 2 | 4 | 2 |
| wow32/wmsg16.c | 38 | 179 | 38 |
| wow32/wmsgcb.c | 5 | 25 | 5 |
| wow32/wmsgem.c | 3 | 6 | 3 |
| wow32/wmsglb.c | 3 | 6 | 3 |
| wow32/wole2.c | 4 | 31 | 4 |
| wow32/wow32.c | 14 | 77 | 14 |
| wow32/wow32fax.c | 5 | 32 | 5 |
| wow32/wowhooks.c | 39 | 169 | 39 |
| wow32/wparam.c | 3 | 16 | 3 |
| wow32/wsdata.c | 19 | 177 | 19 |
| wow32/wsext.c | 3 | 9 | 3 |
| wow32/wshell.c | 1 | 4 | 1 |
| wow32/wshimdb.c | 4 | 16 | 4 |
| wow32/wspool.c | 2 | 6 | 2 |
| wow32/wstruc.c | 3 | 6 | 3 |
| wow32/wuclass.c | 7 | 22 | 7 |
| wow32/wuclip.c | 17 | 75 | 17 |
| wow32/wudlg.c | 5 | 23 | 5 |
| wow32/wuman.c | 5 | 22 | 5 |
| wow32/wumsg.c | 32 | 138 | 32 |
| wow32/wumsg.h | 1 | 2 | 1 |
| wow32/wuser.c | 2 | 11 | 2 |
| wow32/wuwind.c | 12 | 70 | 12 |
| xms.486/xmsblock.c | 6 | 38 | 6 |
