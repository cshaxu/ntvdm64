#pragma once
#undef RtlOemStringToUnicodeString
#define WIN32_NO_STATUS
#include <windows.h>
#undef WIN32_NO_STATUS
#include <ntstatus.h>
#include <winternl.h>
#undef GetDiskSpaceInformation
#define NtCurrentPeb() (NtCurrentTeb()->ProcessEnvironmentBlock)

typedef struct {
    NT_TIB NtTib;
    UNICODE_STRING StaticUnicodeString;
    PWSTR StaticUnicodeBuffer;
    CLIENT_ID ClientId;
    NTSTATUS LastStatusValue;
    ULONG LastErrorValue;
    PVOID Vdm,WOW32Reserved;
    PPEB ProcessEnvironmentBlock;
} guest_teb_view;
guest_teb_view *compat_runtime_guest_current_teb(void);

#if (defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))) && !defined(__cplusplus)
#define try __try
#define except __except
#define finally __finally
#define leave __leave
#undef NtCurrentTeb
#define NtCurrentTeb compat_runtime_guest_current_teb
#ifdef CCPU
#undef h_addr
#undef PlaySound
#include "compat/include/thread_start_compat.h"
#endif
#endif
#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))
extern RTL_CRITICAL_SECTION IcaLock;
typedef struct {ULONG AlignmentRequirement;} FILE_ALIGNMENT_INFORMATION;
#define FileAlignmentInformation ((FILE_INFORMATION_CLASS)17)
#endif

#undef RtlOemStringToUnicodeString
NTSYSAPI NTSTATUS NTAPI RtlOemStringToUnicodeString(PUNICODE_STRING,PCOEM_STRING,BOOLEAN);
#include "../guest-fs/guest_file_nt_interface.h"
#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))
#define NtGetTickCount GetTickCount
NTSYSAPI NTSTATUS NTAPI NtAllocateVirtualMemory(HANDLE,PVOID*,ULONG_PTR,PSIZE_T,ULONG,ULONG);
NTSYSAPI NTSTATUS NTAPI NtFreeVirtualMemory(HANDLE,PVOID*,PSIZE_T,ULONG);
NTSYSAPI NTSTATUS NTAPI NtQueryInformationFile(HANDLE,PIO_STATUS_BLOCK,PVOID,ULONG,FILE_INFORMATION_CLASS);
NTSYSAPI NTSTATUS NTAPI NtFsControlFile(HANDLE,HANDLE,PIO_APC_ROUTINE,PVOID,PIO_STATUS_BLOCK,ULONG,PVOID,ULONG,PVOID,ULONG);
NTSYSAPI NTSTATUS NTAPI NtTerminateProcess(HANDLE,NTSTATUS);
NTSYSAPI VOID NTAPI RtlFillMemoryUlong(PVOID,SIZE_T,ULONG);
NTSYSAPI NTSTATUS NTAPI RtlOemToUnicodeN(PWSTR,ULONG,PULONG,PCCH,ULONG);
#endif
#ifdef MVDM_OEM_SCRATCH
NTSTATUS NTAPI compat_runtime_support_oem_to_unicode(PUNICODE_STRING,PCOEM_STRING,BOOLEAN);
#define RtlOemStringToUnicodeString compat_runtime_support_oem_to_unicode
#endif
