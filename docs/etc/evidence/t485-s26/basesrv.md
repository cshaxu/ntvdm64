# S26 eighth file: basesrv.h

Original XP blob3026b6f8ea3b1ff542bae79250fd21c6402d9d52.
Two nonexcluded points/four lines become two points/three lines. X07349
removes the duplicate ntlpcapi include because nt.h already supplies it;
the original ntos include remains omitted. X07350 retains the existing B
provider header and original logical line38 anchor. No #error branch exists.

Actual profile36 srvvdm.c compilation controls under build/t485-s26/basesrv:
current0; omit-redundant-lpc0; original-ntos2; without-adapter2. The original
header was supplied from the pinned local XP source directory, not merely
declared unavailable. It imports the kernel umbrella and produces C2011
_SECURITY_CLIENT_CONTEXT duplication and C2061 PROCESSOR_IDLE_TIMES/PerfStates.
No new declarations or replacement kernel ABI were introduced.

Without the provider header, the actual source reports missing Ldr prototypes
and C2039 CsrClientThread on the selected support TEB. This is not solely an
adapter-created need: original ntcsrsrv.h reads the CSRSS private TEB client
record. Standalone NTSRV dispatch instead authenticates and builds a local
CSR_THREAD, binds it for the synchronous request, then restores its predecessor
(src/ntsrv-exe/opennt/source/base_service.c). Original lifecycle tests cover
nested binding restoration. Redirecting the real modern TEB to that old layout
would not supply the authenticated request record. Existing B resources also
preserve owned handles; no outer callback or new state was added here.

Both residuals remain pending owner decisions. Moving this header earlier to
replace ntos.h would allow original ntcsrsrv.h to overwrite the thread macro;
that is not an equivalent reduction. No full source branch was excluded.

Only a redundant reference was removed. This may accumulate with the next
substantive batch; it is not yet a published change. The first control script
misdirected echo's numeric exit text as a file descriptor; corrected spacing
and all four reruns produced the exit values above. Final lexical measurement
is measure2, not the initial blank-line trial (which remained two/four).

## Final P3 verification

[Receipt](p3-result.json): cached full build0, dual13images/26identity checks,
five early/late completion controls and original server lifecycle pass,
Full33/33 against final package. No main integration; residual decisions
remain pending. Earlier verification-pending text above records the audit stage.
