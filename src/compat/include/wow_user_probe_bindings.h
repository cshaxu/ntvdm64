#ifndef WOW_USER_PROBE_BINDINGS_H
#define WOW_USER_PROBE_BINDINGS_H
#include <windows.h>
#include <winternl.h>
VOID NTAPI ProbeForRead(CONST VOID *, SIZE_T, ULONG);
/* XP windows/core/ntgdi/gre/gdiplus/usermode.h:31. User-mode reads are
 * protected by the caller's existing SEH, not a kernel address-space probe. */
#define ProbeAndReadUlong(a) (*(ULONG *)(a))
#ifdef WOW_ORIGINAL_USER_PROBE
/* ADAPTER-WOW-046: original range/alignment policy; current process address
 * ceiling and native RtlRaiseStatus replace kernel environment only. */
NTSYSAPI VOID NTAPI RtlRaiseStatus(NTSTATUS);
#include "user_address.h"
#define NTKERNELAPI
/* XP base/ntos/inc/i386.h:1650; this owner is built only for x86 WOW32. */
#define PAGE_SIZE 0x1000
#define PAGED_CODE() ((void)0)
#undef ASSERT
#define ASSERT(condition) ((void)0)
#define MM_USER_PROBE_ADDRESS (host_maximum_user_address() + 1)
#define ExRaiseDatatypeMisalignment() RtlRaiseStatus((NTSTATUS)0x80000002)
#define ExRaiseAccessViolation() RtlRaiseStatus((NTSTATUS)0xc0000005)
#endif
#endif
