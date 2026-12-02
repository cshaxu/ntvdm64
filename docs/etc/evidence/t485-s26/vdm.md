# S26 seventh file: vdm.c

Pinned original base/win32/client/vdm.c blob3286f88c2d8079d5e789bde9e866e4f6773dc243.
Initial X07333-X07348:16nonerror points/234lines. Current candidate14/126,
net-2points/-108lines. Final-code build/publication/targeted testing passed; see [receipt](p2-result.json).

## Ordered dispositions

| ID | Original line | Initial lines | Action and necessity of residual |
| --- | ---: | ---: | --- |
| X07333 |21|7|Remove redundant ntrtl include already supplied by nt.h. Residual6lines bind the selected host declarations instead of original basedll/apcompat private BASE DLL headers. Original basedll includes base.h, ntcsrdll, ntcsrsrv, winuserp and basesxs and defines BASE DLL global state. This executable/DLL closure uses its own process-support and registered BASE transport, not the XP kernel32/CSRSS initialization ABI.|
| X07334 |25|15|Remove discarded VDM_TAG definition. Keep finite declarations, zero heap-tag binding, native status conversion and classifier selection; remaining14lines. MAKE_TAG discards its argument, so VDM_TAG itself is not a dependency.|
| X07335 |275|1|Restore original excluded MIPS arm line extent with blanks after existing #error; remove redundant #line275. No original exclusion boundary changed.|
| X07336 |327|76|Remove duplicate LPC/transport includes, repeated FULL_INFO_BUFFER_SIZE and added comment. The vdm.h original already provides the buffer macro. Remaining72lines include the original-layout decoder and command-state reader supplied by C to B through the existing transport contract. They map eight distinct CSR message shapes and preserve synchronous length/error validation. No new state or callback.|
| X07337 |453|1|Remove redundant #line453; the original body after #line327 already has the correct extent.|
| X07338 |793|4|Keep WOW startup-noop distinction. Real caller wow32/wkman.c skips execution of a queued wowexec command and calls ExitVDM with the existing startup-noop token. BaseDecodeVdmRequest preserves that completion type for the registered transport; normal WOW task exits keep their original task identifier. Removing the distinction would merge two differently owned completion paths.|
| X07339 |1193|1|Preserve original OLD_CFG_BASED excluded-arm extent and delete redundant #line. No newly excluded code.|
| X07340 |1194|101|Restore the entire original ordinary BaseGetVDMKeyword, including registry/environment algorithm, unchanged. The fact that production uses package configuration is not evidence for deleting this function. Rename the B package provider OpenNtBaseGetVDMKeyword and adapt only the two actual call sites; see child points below.|
| X07341 |2252|3|Remove redundant cast and #line. The typed support PEB already exposes DesktopInfo. Original PRTL_USER_PROCESS_PARAMETERS cannot describe that finite support object; retaining a one-line typed access is smaller than changing its complete ABI or casting it to the wrong layout. Remaining2lines.|
| X07342 |2340|4|Keep classifier-only boundary after failed shared-object experiment described below. Original function remains unchanged.|
| X07343 |2403|4|Keep commands-only boundary for Hook separation. Config generator now locates the actual function rather than requiring an incidental mirror #line marker; generated logical source line remains2403.|
| X07344 |2505|3|Remove redundant #line, keep exact package-image boundary. Original lowercase system32/ntvdm substring cannot delimit arbitrary standalone package image names or paths with spaces. Existing bound image length supplies that boundary without replacing original argument construction. Remaining2lines.|
| X07345 |2695|4|Keep isolation of original GetShortPathName implementations; host Kernel32 supplies the APIs. Original XP implementation consumes private APPCOMPATFLAG/KACF_OLDGETSHORTPATHNAME state. Enabling it in the Hook trial fails C2065. Body remains present, not deleted.|
| X07346 |3067|4|Simplify environment selection to not-classifier. Current command profile already selects environment; environment-only profile remains supported. No new profile.|
| X07347 |3376|4|Keep original GetLongPathName API body outside selected client subsets. Together with X07345 this avoids replacing the modern host Kernel32 API/provider with the retired BASE DLL implementation; no deletion.|
| X07348 |4008|2|Closing boundary for X07347; no separate runtime mechanism.|

X08290 and X08291 (children of restored X07340) are the explicit package configuration calls at original
2465 and2468,each-1/+1. They remain pending decisions. The restored original
registry function is not renamed or globally redirected. The B implementation
retains its existing immutable input, TLS binding, bounds and32MB reservation;
only its name and corresponding tests change. Original environment expansion
inside the restored registry function is retained even though not selected by
the product launch path. No original guest changes.

## Failed consolidation is evidence, not delivery

Initially combining classification and command bodies reduced the trial to
12points/111lines. Full build exposed an independent x64 Hook classification
consumer in tools/build/hook/CMakeLists.txt. Enabling the other bodies produced
C2065 for KACF_OLDGETSHORTPATHNAME. Restoring its subset boundary allowed x64
products and Hook to link. x86 nthook32 then failed LNK2019 for
NtvdmBaseClientCallServer because taking classifier symbols from the merged
client object also pulled in command-provider requirements. Adding the command
transport to Hook would expand its dependency closure, not simplify it.

The merged-object experiment and its build-profile edits were withdrawn.
Original classifier/command/environment object separation remains. These
failures provide actual compilation/link evidence for the subset boundaries;
they are not attributed to an original algorithm defect.

Another build failure came from a test projection anchored on the removed
DIVERGENCE comment. The generator now uses BaseDecodeVdmRequest's real symbol
and an explicit test preamble, still extracting the production body. Logs:
build/t485-s26/p2/build{,2,3,4}.{log,err,exit}. Final build4 exited0; rejected experiments are not shipped.

## Measurements and verification

build/t485-s26/vdm/measure4 uses the unchanged inventory algorithm with its
iteration restricted to this file. Two existing exclusion arms pair exactly;
unresolved0. Restored registry body and key function logical line anchors were
compared to the fixed original. Temporary trial metrics are not final delivery.
Whole-population receipt rehashed all3086 sources; only this file changed against
P1 census. Current non-mvdm876points/32802lines; cumulative-5points/-118lines.
Cached full build4 exit0;13images dual-published with26hash checks. Eight ABI
fixtures pass; actual published COMMAND exits0 with expected output. Original
server lifecycle passes and BASE dispatch passes140assertions. Original classifier
passes through its existing runner, including DLL rejection and suffix policy.
x64/x86 base-vdm-config both report failures0. Full remains due after ten files.

Two initial test invocations omitted fixture setup: lifecycle requires original
media at its working directory; classifier requires runner-generated suffix files.
Corrected setup reuses existing fixtures, without production changes or weakened
assertions. Earlier failed attempts remain under build/t485-s26/p2.
