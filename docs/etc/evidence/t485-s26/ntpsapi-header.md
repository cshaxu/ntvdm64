# S26 file40: ntpsapi.h

Pinned XP SP1 a2f6d7c93aa4f11efc51147566d5961c59a8ef89, public/sdk/inc/ntpsapi.h.
Original blob 3bf8c5fb976bba9e331743966b9d75c68cafad3e. Nonerror32/280 ->30/248; reduction2points/32lines.
Two original excluded arms retained;369 unique original logical line checks,0 mismatches.

## Ordered controls

| Point | Original line | Before removed/added | Single WOW restoration | Final disposition |
| --- | ---: | ---: | --- | --- |
| X07522 | 111 | 5/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(111): error C2011: '_JOB_SET_ARRAY': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12263): note: see declaration of '_JOB_SET_ARRAY' | residual pending owner decision |
| X07523 | 126 | 9/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(126): error C2011: '_PEB_LDR_DATA': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(140): note: see declaration of '_PEB_LDR_DATA' | residual pending owner decision |
| X07524 | 174 | 4/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(174): error C2011: '_CLIENT_ID': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(80): note: see declaration of '_CLIENT_ID' | residual pending owner decision |
| X07525 | 198 | 5/1 | WOW pass; default x86 worker C2373 | reduced to explicit NTAPI; pending owner decision |
| X07526 | 227 | 12/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(227): error C2011: '_NT_TIB': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12282): note: see declaration of '_NT_TIB' | residual pending owner decision |
| X07527 | 244 | 12/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(244): error C2011: '_NT_TIB32': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12303): note: see declaration of '_NT_TIB32' | residual pending owner decision |
| X07528 | 257 | 12/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(257): error C2011: '_NT_TIB64': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12322): note: see declaration of '_NT_TIB64' | residual pending owner decision |
| X07529 | 307 | 1/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(307): fatal error C1083: Cannot open include file: 'pebteb.h': No such file or directory | residual pending owner decision |
| X07530 | 332 | 4/1 | pass; x64 service restoration C2011 EXCEPTION_REGISTRATION_RECORD (reduced64-attempt1.log) | residual pending owner decision |
| X07531 | 389 | 0/1 | pass | restored; final batch pending |
| X07532 | 435 | 36/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(435): error C2011: '_PROCESSINFOCLASS': 'enum' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(339): note: see declaration of '_PROCESSINFOCLASS' | residual pending owner decision |
| X07533 | 476 | 22/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(476): error C2011: '_THREADINFOCLASS': 'enum' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(347): note: see declaration of '_THREADINFOCLASS' | residual pending owner decision |
| X07534 | 543 | 8/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(543): error C2011: '_PROCESS_BASIC_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winternl.h(243): note: see declaration of '_PROCESS_BASIC_INFORMATION' | residual pending owner decision |
| X07535 | 628 | 8/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(628): error C2011: '_QUOTA_LIMITS': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12458): note: see declaration of '_QUOTA_LIMITS' | residual pending owner decision |
| X07536 | 646 | 8/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(646): error C2011: '_IO_COUNTERS': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12501): note: see declaration of '_IO_COUNTERS' | residual pending owner decision |
| X07537 | 805 | 0/1 | pass | restored; final batch pending |
| X07538 | 878 | 1/1 | WOW pass; actual environ.c product build fails C4013/C2223 | residual pending owner decision |
| X07539 | 882 | 1/1 | src\mvdm-host\wow32\wow32.c(1454): error C2039: 'ProcessEnvironmentBlock': is not a member of '_OPENNT_SUPPORT_TEB'; src\compat\include\opennt_support_thread.h(35): note: see declaration of '_OPENNT_SUPPORT_TEB' | residual pending owner decision |
| X07540 | 887 | 10/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(890): error C2375: 'NtQueryInformationProcess': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(631): note: see declaration of 'NtQueryInformationProcess' | original signature restored except import marker; final batch pending |
| X07541 | 1001 | 10/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1004): error C2375: 'NtQueryInformationThread': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(645): note: see declaration of 'NtQueryInformationThread' | original signature restored except import marker; final batch pending |
| X07542 | 1013 | 9/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1016): error C2375: 'NtSetInformationThread': redefinition; different linkage; Windows SDK 10.0.22621.0/um\winternl.h(659): note: see declaration of 'NtSetInformationThread' | original signature restored except import marker; final batch pending |
| X07543 | 1149 | 10/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1149): error C2011: '_JOBOBJECT_BASIC_ACCOUNTING_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12845): note: see declaration of '_JOBOBJECT_BASIC_ACCOUNTING_INFORMATION' | residual pending owner decision |
| X07544 | 1160 | 11/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1160): error C2011: '_JOBOBJECT_BASIC_LIMIT_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12857): note: see declaration of '_JOBOBJECT_BASIC_LIMIT_INFORMATION' | residual pending owner decision |
| X07545 | 1172 | 8/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1172): error C2011: '_JOBOBJECT_EXTENDED_LIMIT_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12870): note: see declaration of '_JOBOBJECT_EXTENDED_LIMIT_INFORMATION' | residual pending owner decision |
| X07546 | 1181 | 5/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1181): error C2011: '_JOBOBJECT_BASIC_PROCESS_ID_LIST': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12883): note: see declaration of '_JOBOBJECT_BASIC_PROCESS_ID_LIST' | residual pending owner decision |
| X07547 | 1187 | 3/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1187): error C2011: '_JOBOBJECT_BASIC_UI_RESTRICTIONS': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12889): note: see declaration of '_JOBOBJECT_BASIC_UI_RESTRICTIONS' | residual pending owner decision |
| X07548 | 1191 | 7/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1191): error C2011: '_JOBOBJECT_SECURITY_LIMIT_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12897): note: see declaration of '_JOBOBJECT_SECURITY_LIMIT_INFORMATION' | residual pending owner decision |
| X07549 | 1199 | 3/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1199): error C2011: '_JOBOBJECT_END_OF_JOB_TIME_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12905): note: see declaration of '_JOBOBJECT_END_OF_JOB_TIME_INFORMATION' | residual pending owner decision |
| X07550 | 1203 | 4/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1203): error C2011: '_JOBOBJECT_ASSOCIATE_COMPLETION_PORT': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12909): note: see declaration of '_JOBOBJECT_ASSOCIATE_COMPLETION_PORT' | residual pending owner decision |
| X07551 | 1208 | 4/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1208): error C2011: '_JOBOBJECT_BASIC_AND_IO_ACCOUNTING_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12914): note: see declaration of '_JOBOBJECT_BASIC_AND_IO_ACCOUNTING_INFORMATION' | residual pending owner decision |
| X07552 | 1213 | 3/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1213): error C2011: '_JOBOBJECT_JOBSET_INFORMATION': 'struct' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(12919): note: see declaration of '_JOBOBJECT_JOBSET_INFORMATION' | residual pending owner decision |
| X07553 | 1298 | 13/1 | build\t485-s26\ntpsapi\include\ntpsapi.h(1298): error C2011: '_JOBOBJECTINFOCLASS': 'enum' type redefinition; Windows SDK 10.0.22621.0/um\winnt.h(13306): note: see declaration of '_JOBOBJECTINFOCLASS' | residual pending owner decision |

## Ownership and reduction

X07529: missing file was not accepted as necessity evidence. Supplying the pinned original pebteb.h then fails C2011 for _PEB and _TEB against SDK winternl.h (peb.log). This external SDK boundary is independent of the project surrogate.
X07539: original macro accesses ProcessEnvironmentBlock, absent in the private TEB (actual WOW C2039). More importantly, compat/opennt_support_rtl.c NtCurrentPeb refreshes public standard handles/current directory/session into private TLS-owned parameters. Original base/ntos/rtl/environ.c replaces and releases Environment through this carrier; restoring a real host PEB access would change ownership. No extra field, wrapper or duplicate state is added just to preserve the macro.
X07538: initial WOW/service controls did not select the kernel RTL branch. Full cached product build DOES select it for original environ.c: PsGetCurrentProcess is unavailable (C4013/C2223). Trial restoration withdrawn before publication; retain original existing private PEB binding, pending owner decision.
X07540-42: full original declarations conflict with SDK C2375. Keeping original signatures and replacing only NTSYSCALLAPI with its following #line passes real WOW x86 and service x64 compile contexts. These remain three pending residuals, not complete restorations.
X07530: x86-only success was rejected as sufficient evidence after x64 service C2011. Final candidate removes that attempted restoration; original failed log preserved.
All other structure/enum omissions have individual actual SDK C2011 evidence in build/t485-s26/ntpsapi. No current adapter dependency is used alone as evidence.

## Verification boundary

Single-point controls and combined candidates are investigation evidence, not final product delivery. Final-source cached build, dual publication and targeted tests pending. No Full until99 files. Original guest/lib-nxvm/host unchanged.

First product build failed on X07538; build/t485-s26/p11/build-attempt1.log retained. No failed candidate was published. Final counts29/246 supersede trial28/244.

Second product build exposed X07525 C2373 in default-calling-convention x86 worker units; preserve original typedef with explicit NTAPI on the function pointer (SDK ABI), reducing old6lines to2. This is partial reduction, not whole restoration. Failed build-attempt2.log retained. Final30/248 supersedes earlier counts.

## Final P11 verification

[Receipt](p11-result.json): final cached build, dual publication and targeted tests
passed. Thirty residuals remain pending owner decision.
