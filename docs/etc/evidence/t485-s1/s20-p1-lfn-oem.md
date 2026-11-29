# T485 S20 P1: counted OEM conversion

Question: does the final XP guest/host package preserve non-ASCII long names
through creation, rename and directory enumeration?

The original DOS and WOW guest entries both completed the file sequence,
but input byte82 (CP437 e-acute) enumerated as E9. Both x86 and x64 native
controls returned E9 from imported RtlUnicodeStringToCountedOemString for
U+00E9 while GetOEMCP=437/GetACP=1252. The product map confirmed NTDLL owned
this one API; adjacent OEM APIs already use compat's public Win32 provider.
This establishes the reached host binding mismatch, not a general claim
about all Windows versions or an original XP DEM bug.

The pinned XP base/ntos/rtl/nls.c:817 contract requires OEM conversion,
counted capacity without a terminator, explicit unmappable-character status
and caller-owned allocation/free semantics. Extend the existing compat
conversion helper and expose the missing counted entry; retain all DEM and
guest bytes. No new queue, global state, filename special case or outer-layer
dependency. Other conversion entry points preserve their terminator behavior.

[Receipt](s20-p1-lfn-oem.json). Cached full build passed; 13 host images
published to assets/release and O:/WINNT/system32,26 hashes verified.
x86/x64 unit tests cover OEM bytes, exact capacity, overflow, allocation,
empty input, terminator distinction and conversion errors. Final runtime1
DOS and WOW probes both pass create/write/rename/reopen/read/enumerate,
EOF18, search close, delete, missing2, directory cleanup and normal exit0;
enumerated OEM bytes match exactly. The independent shared COM/NE probe
and integration runner are committed, not original guest replacements.
This fixture explicitly requires CP437/850; no other encoding is claimed.

Self-review: the source change stays in existing B RTL ownership. Final
worker map selects softpc-win32-bindings:opennt_support_rtl.obj for the
counted entry. Failed pre-fix encoding checks remain recorded. The test
checks bytes and content, not merely API success or task balance. Product
build/publication precede final guest testing. No Full is claimed for this
ordinary P; S20 closure still requires it.

Non-guest census unchanged:1340 files,801 byte-identical,812 identical after
#error exclusions,528 different,8192points/45674lines. All baselines XP.
This P changes no mirror source and no guest/archive member; every census
delta is zero. S20 still owns concurrent LFN coverage, remaining error and
lifecycle review and final Full delivery. S21 audio and S22-S25 diff audit
remain planned; Win95 restart-to-DOS stays outside this T.
