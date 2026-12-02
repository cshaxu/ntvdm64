# KRNLEXEC.SYS

An independently authored DOS device driver for the NTDOS Windows guest
launch profiles. Build with `BUILD.CMD`; optional first argument copies the
built image to that filename. Publication uses `tools/publish-addons.cmd`.

Load after HIMEM and before SFTCON, SETVER or COMPAT95. Do not install it in
the global host CONFIG.NT: its recognition includes NT WOW KERNEL builds,
which must retain their normal host launch path outside a guest Windows VM.

Initialization follows the original NTDOS INT 21h trampoline into DOSCODE,
temporarily enables A20 through XMS when available, and requires one unique
EXEC instruction sequence. Operand relationships identify the one-shot
`SCS_Is_Dos_Binary` byte; neither its address nor a DOS version number is
hardcoded. Unsupported layouts or prior INT 21h hooks reject installation.

For EXEC 4B00h, a read-only probe requires a bounded MZ/NE image, the KERNEL
module name, library flags, no imports, the DOS bootstrap's NE-location
calculation, and EXITKERNEL/GETVERSION/INITTASK at their expected ordinals.
There is no filename or file-hash allowlist. Hashes used in test receipts
identify test inputs only. Matching files get the existing one-shot DOS
classification flag immediately before tail-chaining EXEC. The original
interrupt frame and PDB_Exit/INT22 target remain intact; no wrapper waits
across the child's lifetime. NTDOS consumes the mark before load errors.
The next DOS entry releases the consumed mark's Ctrl+C hook, including its
saved PSP copy only when it still points to this driver. Ctrl+C before
consumption cancels the mark and releases the same hook before forwarding.
A caller-provided classification flag is not owned by this driver. DOSONLY
is never changed. The executable file and NTDOS.SYS on disk remain untouched.

INT 2Fh AX=E7A2h BX=4B45h is a diagnostic query: AX=4B45h and ES:DI point
to four words (ABI=1, DOSDATA segment, flag offset, matched EXEC count).

Recognition is structural compatibility, not a security boundary. It assumes
the executable is not concurrently replaced between inspection and EXEC.
Windows 3.2 has no local test sample; recognition of its bootstrap remains
unverified. See the [delivery evidence](../../../docs/etc/evidence/krnlexec-release.md)
for tested configurations.
