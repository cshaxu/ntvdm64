# IOS DOS vector view

Independently authored companion to `ioscmp95.386`. Load after `compat95.sys`.
The supported original IOS expects disk-vector slots at `0070:00B0` and
`0070:00B4`. NTDOS uses those bytes for LPT3/COM2 device-header data.
This driver validates the native device chain and refuses live SFT references
to either header before moving both headers into its own resident storage.
Forwarders retain the original strategy and interrupt routines. Only after
detaching the old headers does it reuse the now-owned slots for disk vectors.
The keyboard state at `0070:0106` remains untouched.

INT 2F/AH=13 exchanges the vectors through the DOS slots expected by IOS.
The COMPAT95 disk callback follows the current read vector through a
register/flags-preserving far bridge; the reboot bridge synchronizes the
restore vector before chaining. No original instruction is rewritten.

COMPAT95 supplies INT 2F/AX=E7A4, version 1: AX=4956, CX=1, ES=provider
segment, BX=read-vector offset, DI=restore-vector offset. It refuses the
request before initialization or after the RMD snapshot. The consumer checks
the version and initial native pointer relationship, without private offsets.
INT 2F/AX=E7A3, BX=4956 identifies this driver: AX=4956, ES=resident segment,
DI=status words, DX=LPT3 header, BX=COM2 header. Status words are version and
successful publication count. Failed initialization returns DOS status 810C
and leaves the device chain and vector slots unchanged.

`build.cmd output-path` builds and copies this SYS only. With no argument it
uses the shared addon publisher, including manifest receipts. Canonical target:
`tools\build-addon.cmd ioscmp95-sys`. Four-profile startup/file IO and package roundtrip acceptance passed;
research evidence is in `docs/etc/evidence/win95-ios-tsr-external-study.md`.
