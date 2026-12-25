#pragma once
#define DY_OLDYIELD ((DWORD)-1)
#define HTW_IS16BIT 0x80000000u
#define GACF_31VALIDMASK 0xFFE4800Cu
#define VDM_TIMECHANGE 0x00400000u
#define VDM_WOWHUNGAPP 0x00800000u
#define NtCurrentThread() GetCurrentThread()
NTSYSAPI NTSTATUS NTAPI RtlAdjustPrivilege(ULONG,BOOLEAN,BOOLEAN,PBOOLEAN);
VOID WINAPI W32FreeTask(PVOID);
typedef struct {
    PVOID CurrentDirectories;
    PUNICODE_STRING ImageName;
    PVOID Environment;
} RTL_PERTHREAD_CURDIR;
static inline void RtlAssociatePerThreadCurdir(RTL_PERTHREAD_CURDIR *state,PVOID dirs,PUNICODE_STRING name,PVOID env) {
    state->CurrentDirectories=dirs;
    state->ImageName=name;
    state->Environment=env;
    NtCurrentTeb()->NtTib.SubSystemTib=state;
}
/* NTVDM exports use the C calling convention, unlike WOW32's /Gz default. */
#define VDDAllocateDosHandle __cdecl VDDAllocateDosHandle
#define VDDAssociateNtHandle __cdecl VDDAssociateNtHandle
#define VDDRetrieveNtHandle __cdecl VDDRetrieveNtHandle
#include "../xp-abi/abi/nt_vdd.h"
#undef VDDAllocateDosHandle
#undef VDDAssociateNtHandle
#undef VDDRetrieveNtHandle
