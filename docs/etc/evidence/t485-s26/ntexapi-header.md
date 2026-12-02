# S26 file38: ntexapi.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89,
public/sdk/inc/ntexapi.h blob b9bfabc459a343f84701fc619118f2e0a7940f95.
20nonerror points/302lines ->14/269; six points and33lines removed.
Three original unsupported branches retain error exclusions and original
physical extents.900 unique original logical-line checks have zero mismatch.

## Ordered decisions

| Point / original line | Before -/+ | Result and evidence |
| --- | --- | --- |
| X07499 /296 |3/1|Restore original EVENT_INFORMATION_CLASS. Only B duplicate collided.|
| X07500 /304 |4/1|Restore original EVENT_BASIC_INFORMATION; remove B duplicate and redundant NtQueryEvent declaration. Production consumers are C BaseClient/BaseSrv and F frontend_registry, whose basesrv.h already includes original nt.h. B has no implementation using either restored type.|
| X07501 /704 |6/1|Restore NtQuerySystemTime signature, omit only NTSYSCALLAPI via one line anchor; now1/1. Original full declaration fails C2375 against SDK winternl.h707. Reduced candidate passes.|
| X07502 /719 |8/1|Same for NtQueryTimerResolution, SDK winternl.h713; now1/1.|
| X07503 /969 |68/1|Pending: SYSTEM_INFORMATION_CLASS C2011 against SDK winternl.h377.|
| X07504 /1085 |9/1|Pending: SYSTEM_TIMEOFDAY_INFORMATION C2011 against SDK winternl.h310.|
| X07505 /1095 |13/1|Pending: SYSTEM_BASIC_INFORMATION C2011 against SDK winternl.h304.|
| X07506 /1117 |8/1|Pending: SYSTEM_PROCESSOR_PERFORMANCE_INFORMATION C2011 against SDK winternl.h252.|
| X07507 /1185 |76/1|Pending: SYSTEM_PERFORMANCE_INFORMATION C2011 against SDK winternl.h314.|
| X07508 /1262 |35/1|Pending: SYSTEM_PROCESS_INFORMATION C2011 against SDK winternl.h260.|
| X07509 /1304 |13/1|Pending: SYSTEM_THREAD_INFORMATION C2011 against SDK winternl.h286.|
| X07510 /1360 |6/1|Pending: SYSTEM_EXCEPTION_INFORMATION C2011 against SDK winternl.h318.|
| X07511 /1373 |5/1|Pending: SYSTEM_REGISTRY_QUOTA_INFORMATION C2011 against SDK winternl.h298.|
| X07512 /1581 |8/1|Pending: initial WOW control passed, but final full build fails in dem.c/demfcb.c/demdata.c/demdir.c with C2011 against SDK winternl.h326. Trial restoration withdrawn before publication; do not count restored.|
| X07513 /1600 |11/1|Pending: SYSTEM_LOOKASIDE_INFORMATION C2011 against SDK winternl.h322.|
| X07514 /1659 |9/1|Restore NtQuerySystemInformation signature, omit only NTSYSCALLAPI via line anchor; now1/1. Original declaration fails C2375 against SDK winternl.h694, reduced candidate passes.|
| X07515 /1877 |0/1|Restore original excluded-arm extent; remove anchor.|
| X07516 /1886 |0/1|Restore original excluded-arm extent; remove anchor.|
| X07517 /2140 |0/1|Restore original excluded-arm extent; remove anchor.|
| X07518 /2149 |0/1|Restore original excluded-arm extent; remove anchor.|

The eleven structural conflicts are with host platform SDK providers, not B
copies. Keeping both definitions fails actual product compilation. Replacing
the host SDK type universe, renaming imported structures or adding per-use
guards would transfer complexity rather than reduce this file. Existing
SDK declarations remain the shared host ABI provider. All14 residuals remain
pending owner decision, including the three reduced function points.

B retains only EVENT_TYPE in nt_event_declarations.h, needed by its existing
NtCreateEvent declaration. No B-to-C include, callback, duplicated algorithm,
new state or product behavior is introduced. Original NtQueryEvent and event
information declarations now come from C. The public native API/provider is
unchanged; no guest modifications or rebuild.

## Verification scope

build/t485-s26/ntexapi holds exact before/original headers,17 per-case WOW
compiles using actual production DEFINES/FLAGS/INCLUDES, reduced x86 WOW and
x64 service controls, and before/after measurement JSON. Baseline exit0;
restoring each point individually fails as above except X07512 (exit0).
Two event failures are eliminated by removing B duplication. Combined reduced
candidate passes both real contexts. Final production code additionally
restores excluded physical extents; final cached build/publication/targeted
verification is pending, not inferred from candidate success.

The temporary reduced-command generator initially rejected an unescaped
Windows regex replacement; fixed with a literal replacement callback before
any compiler invocation. No production or test result was affected.
No Full until all99 initial files. Main S25 remains untouched.

## Final-build correction before publication

P10 initial cached full build exited2. DEM translation units expose the SDK
SYSTEM_INTERRUPT_INFORMATION that the initial WOW control did not collide
with. The actual final build supersedes that narrow candidate conclusion.
Retain X07512 at its original8/1 scale; no new version guard or duplicate type.
Corrected file14points/269lines, six full restorations, three minimized points.
Build failure logs retained as p10/build-attempt1.log/.err/.exit. No failed
candidate was published. Corrected full build and remaining delivery pending.

## Final P10 verification

[Published package receipt](p10-result.json): cached full build and all targeted
tests above pass, including final excluded-arm extents. Fourteen residuals remain
pending owner decision. No Full or main integration claimed.
