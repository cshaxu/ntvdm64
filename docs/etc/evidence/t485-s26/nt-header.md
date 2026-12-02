# S26 file36: nt.h original-first audit

Source: pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
public/sdk/inc/nt.h, blob44268dc13f0d6a201611989fd0d662a685e8314c.
Before14nonerror points/40lines; after10/34. Two existing IA64 exclusion
arms remain;44 unique original lines have correct logical positions.

## Controls and findings

Controls under build/t485-s26/nt-header use actual product DEFINES, FLAGS
and INCLUDES extracted from build.ninja: x86 WOW wow32.c, x86 CCPU ntvdm.c,
x64 service srvvdm.c. Baselines compile0. Each named original-restoration
control below fails with exit2; final three production contexts compile0.
These are compiler evidence, not final linked/runtime acceptance.

| Point / original line | Before -/+ | Finding and disposition |
| --- | --- | --- |
| X07483 /27 |2/5|Keep pending guard and SDK bindings. guard-{wow,entry,service} fail: modern SDK minwindef.h uses NT_INCLUDED to suppress winnt.h, leaving WPARAM/LPARAM and other host types undefined. no-support loses host architecture/types; no-devioctl lacks DEVICE_TYPE consumed by B ntioapi. Moving these includes merely to conceal the mirror dependency is not a reduction.|
| X07484 /59 |1/1|Restore ntkeapi.h. Initial ntkeapi-wow failed because B duplicated KSYSTEM_TIME and KPROFILE_SOURCE and lacked KIRQL. Remove those B declarations, retain only original ntdef.h:1484 UCHAR KIRQL alias, import full exact original ntkeapi. Final three contexts pass. No B algorithm used the two copied types.|
| X07485 /62 |1/1|Pending omitted ntamd64: ntamd64-service demonstrates duplicate SDK CONTEXT, KNONVOLATILE_CONTEXT_POINTERS and RUNTIME_FUNCTION.|
| X07486 /65 |1/1|Pending omitted nti386: nti386-wow demonstrates SDK CONTEXT, exception registration, TEB/fiber accessor redefinitions.|
| X07487 /73 |0/1|Restore original physical extent, remove redundant line anchor.|
| X07488 /79 |4/1|Pending omitted ntseapi, ntobapi, ntimage, ntldr. Separate controls demonstrate SDK GENERIC_MAPPING/LUID/SID enums, OBJECT_INFORMATION_CLASS and NtWaitForSingleObject linkage, IMAGE_DOS_HEADER/OS2/VXD, LDR_DATA_TABLE_ENTRY collisions respectively.|
| X07489 /84 |1/1|Pending omitted ntxcapi: SDK EXCEPTION_RECORD and 32/64 counterparts collide.|
| X07490 /88 |1/1|Pending omitted ntpoapi: SDK SYSTEM_POWER_STATE/PowerActionNone collide.|
| X07491 /90 |1/1|Pending omitted ntmmapi: SDK MEMORY_BASIC_INFORMATION and 32/64 counterparts collide.|
| X07492 /92 |2/1|Pending omitted ntelfapi/ntconfig: SDK EVENTLOGRECORD/EVENTSFORLOGFILE/PACKEDEVENTINFO and CM_SERVICE_NODE_TYPE/LOAD_TYPE/ERROR_CONTROL_TYPE collide.|
| X07493 /98 |0/7|Pending scoped NTSYSAPI save/clear/restore for original ntrtl/nturtl. no-rtl and rtl-import fail actual WOW/CCPU contexts with C2375 RtlUniform, RtlCharToInteger, RtlInitString/AnsiString/UnicodeString. Local providers live in compat/opennt_support_rtl.c; original declarations remain included for consumers. No global import override.|
| X07494 /100 |1/1|Pending omitted nxamd64: actual service compilation reports duplicate SDK TEB/fiber accessors.|
| X07495 /111 |0/1|Restore original extent, remove redundant line anchor.|
| X07496 /122 |1/1|Restore original closing comment; different opening guard does not justify a comment deviation.|

The host SDK already owns these public ABI types and imports. Replacing its
entire header universe would affect unrelated host Win32 consumers; duplicating
or renaming its types is not a smaller adaptation. The ntkeapi result separates
that boundary from project-created duplication: where the latter was the only
obstacle, restore the original rather than preserve the omission.
The ten residual points remain pending owner decisions, not approved retention.

## Imported dependency

public/sdk/inc/ntkeapi.h, blob cb5ab0a2b3aa251d5b52d8f4f4100e5b79e2f005,
SHA256621c404d1bccfc5cc637f215bba169ee88a25d76a6b34068a521660c74561abe.
Full original bytes including unused declarations and notices retained.
Zero mirror difference; no kernel behavior or guest modification. B receives
no C include or callback. Existing production consumers obtain C declarations
through original nt.h. This adds one exact dependency, not a 100th initial
audit file and not a new original point number.

## Evidence and limitations

build/t485-s26/nt-header contains before.h, original-headers, per-case source,
commands/logs/exits, measure-final2/{files,points}.json, line-proof.json and
support-before.h. Final closing-comment restoration follows compile controls;
the final cached product build must cover it before delivery.

The first control runner's final restore command had a mixed slash path and
failed; individual case compiles were valid. This was detected from git diff,
the header reset from verified before.h, and the command corrected before any
build or publication. The production candidate and final controls contain no
leftover nxamd64 experiment. Failed runner logs remain evidence, not acceptance.

Final cached build, dual publication and relevant targeted tests pending.
No Full until all99 files. No main-worktree integration or shared publication.

## Final P9 verification

[Published package receipt](p9-result.json): cached full build and all targeted
tests above pass, including final comment restoration. Ten residuals remain
pending owner decision. No Full or main integration claimed.
