#pragma once
#include <winternl.h>
#include <assert.h>
#undef ASSERT
#if DBG
#define ASSERT assert
#else
#define ASSERT(expression) ((void)0)
#endif
ULONG __cdecl DbgPrint(PCH,...);
VOID NTAPI DbgBreakPoint(void);
typedef enum { WaitAll, WaitAny } WAIT_TYPE;
NTSYSAPI NTSTATUS NTAPI NtWaitForMultipleObjects(ULONG,HANDLE*,WAIT_TYPE,BOOLEAN,PLARGE_INTEGER);
NTSYSAPI ULONG NTAPI RtlGetCurrentDirectory_U(ULONG,PWSTR);
NTSYSAPI NTSTATUS NTAPI RtlSetCurrentDirectory_U(PUNICODE_STRING);
NTSYSAPI ULONG NTAPI RtlGetFullPathName_U(PCWSTR,ULONG,PWSTR,PWSTR *);
NTSYSAPI NTSTATUS NTAPI RtlMultiByteToUnicodeN(PWCH,ULONG,PULONG,PCCH,ULONG);
NTSYSAPI NTSTATUS NTAPI RtlUnicodeToMultiByteN(PCHAR,ULONG,PULONG,PCWCH,ULONG);
NTSYSAPI NTSTATUS NTAPI RtlEnterCriticalSection(PRTL_CRITICAL_SECTION);
NTSYSAPI NTSTATUS NTAPI RtlLeaveCriticalSection(PRTL_CRITICAL_SECTION);
NTSYSAPI NTSTATUS NTAPI NtAlertThread(HANDLE);
NTSYSAPI NTSTATUS NTAPI NtQueryPerformanceCounter(PLARGE_INTEGER,PLARGE_INTEGER);

#define RtlProcessHeap GetProcessHeap
#define NtCurrentProcess GetCurrentProcess
NTSYSAPI NTSTATUS NTAPI RtlInitializeCriticalSection(PRTL_CRITICAL_SECTION);
NTSYSAPI NTSTATUS NTAPI RtlDeleteCriticalSection(PRTL_CRITICAL_SECTION);
NTSYSAPI BOOLEAN NTAPI RtlFreeHeap(PVOID,ULONG,PVOID);
NTSYSAPI BOOLEAN NTAPI RtlDosPathNameToNtPathName_U(PCWSTR,PUNICODE_STRING,PWSTR *,PVOID);
NTSYSAPI NTSTATUS NTAPI RtlIntegerToChar(ULONG,ULONG,LONG,PCHAR);
NTSYSAPI PIMAGE_NT_HEADERS NTAPI RtlImageNtHeader(PVOID);
NTSYSAPI NTSTATUS NTAPI NtProtectVirtualMemory(HANDLE,PVOID *,PSIZE_T,ULONG,PULONG);
NTSYSAPI LARGE_INTEGER NTAPI RtlExtendedLargeIntegerDivide(LARGE_INTEGER,ULONG,PULONG);
NTSYSAPI LARGE_INTEGER NTAPI RtlExtendedIntegerMultiply(LARGE_INTEGER,LONG);
static inline void InitializeListHead(PLIST_ENTRY list){ list->Flink=list->Blink=list; }
static inline BOOLEAN IsListEmpty(const LIST_ENTRY *list){return list==list->Flink;}
static inline BOOLEAN RemoveEntryList(PLIST_ENTRY item) {
    PLIST_ENTRY prev=item->Blink,next=item->Flink;
    prev->Flink=next;
    next->Blink=prev;
    return next==prev;
}
static inline PLIST_ENTRY RemoveHeadList(PLIST_ENTRY list) {
    PLIST_ENTRY first=list->Flink;
    RemoveEntryList(first);
    return first;
}
#ifndef ARGUMENT_PRESENT
#define ARGUMENT_PRESENT(p) ((p)!=NULL)
#endif
static inline void InsertTailList(PLIST_ENTRY end,PLIST_ENTRY node) {
    node->Blink=end->Blink;
    node->Flink=end;
    end->Blink=node;
    node->Blink->Flink=node;
}
static inline void InsertHeadList(PLIST_ENTRY list,PLIST_ENTRY node){InsertTailList(list->Flink,node);}
#if defined(_M_IX86) || (defined(_M_X64) && defined(MONITOR))
typedef struct { SHORT Year,Month,Day,Hour,Minute,Second,Milliseconds,Weekday; } TIME_FIELDS;
NTSYSAPI BOOLEAN NTAPI RtlTimeFieldsToTime(TIME_FIELDS *,PLARGE_INTEGER);
NTSYSAPI VOID NTAPI RtlTimeToTimeFields(PLARGE_INTEGER,TIME_FIELDS *);
#endif
