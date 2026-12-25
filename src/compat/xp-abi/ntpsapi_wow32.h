#pragma once
#include <winternl.h>
#ifndef MAXULONG
#define MAXULONG MAXDWORD
#endif
typedef struct {
    NTSTATUS ExitStatus;
    PVOID TebBaseAddress;
    CLIENT_ID ClientId;
    ULONG_PTR AffinityMask;
    LONG Priority,BasePriority;
} THREAD_BASIC_INFORMATION;
#define ThreadBasicInformation ((THREADINFOCLASS)0)
NTSYSAPI NTSTATUS NTAPI NtOpenThread(PHANDLE,ACCESS_MASK,POBJECT_ATTRIBUTES,CLIENT_ID *);
