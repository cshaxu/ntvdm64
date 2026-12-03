# IOS resident TSR-table provider

Independently authored static VxD for the identity-bound Win95 launch profile.
Its Sys_Critical_Init hooks VMM Hook_V86_Int_Chain through Hook_Device_Service.
At the original IOS INT 2A registration it verifies the caller instructions,
handler relationship and original AH=52 query, then publishes its own resident
256-byte empty TSR table into IOS's cached pointer. Interrupts are disabled
only around the one-time data publication. All registers/flags and the
original service chain are preserved. Later calls never read discarded IOS
initialization code. Hook-install failure reports failure without publication.

The table supports this file-level profile with no recorded disk/IRQ TSRs;
it is not an inventory implementation for arbitrary real-mode TSR histories.
No IOS disk file or runtime instruction is changed. `ioscmp95.sys` separately
provides the DOS disk-vector view required by original IOS real-mode startup.

INT 2F/AX=1684, BX=7FE2 obtains the diagnostic entry point. Its result is
EAX=41525354, EBX=publication count, ECX=qualified caller, EDX=previous table
pointer, ESI=owned table, EDI=canaries intact. This is an observation ABI,
not a public general-purpose DOS7 service.

`build.cmd output-path` builds and copies this VxD only. With no argument it
uses the shared addon publisher and receipts. Canonical target:
`tools\build-addon.cmd ioscmp95`. No Microsoft build tools or guest source
are inputs to the assembler. Four-profile startup/file IO and package roundtrip acceptance passed;
see `docs/etc/evidence/win95-ios-tsr-external-study.md` for bounded research.
