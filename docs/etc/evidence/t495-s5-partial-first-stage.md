# T495 S5: Win98 partial-drive first stage

On 2026-12-09 the Windows 98 Setup first stage was repeated on an isolated
copy of the previously incomplete mapped C drive, without `/IQ`. The isolated
media copy used the released `FATADD.SYS` SHA-256
`DFA8198F7032AE271E51F21893442C6197B114092769DCDD2A160011B2B4F448`.
Setup was configured for the WINDOWS directory on guest drive C: and the supplied unattended user data.

The observed Setup log recorded `CHKDSK=1`, `Chkdsk:Drive 'C:' returned 0`,
`[FileCopy]`, and `RootFilesRenamed=PASSED`. The private desktop displayed the
restart prompt; the observer reported `result=exited`, exit `0x0000042b`.
This proves the first-stage restart boundary, not the later Win98 desktop.
The isolated stage was automatically removed at exit before its disk could be
copied. The original user installation was not modified by this run.

The run summary and screenshots were retained under
`O:/tmp/t495-s5-diskcheck-betg4o/`; these are local, temporary evidence.
The product and test delivery is recorded in
[t495-s5-test-layout-delivery.md](t495-s5-test-layout-delivery.md): its
`full-fatadd` passing gate used the same FATADD hash, and the maintained unit
suite passed 601 executions. The Win95 FATADD scenario retains its documented
exit-code-1 boundary. The Full gates were completed across separate runs, as
stated in the P4 receipt; this is not a claim that a single Full run passed.
