#pragma once
#include "wow_registry.h"
#ifdef _WINTERNL_
typedef struct {
    ULONG TitleIndex,Type,DataOffset,DataLength,NameLength;
    WCHAR Name[1];
} KEY_VALUE_FULL_INFORMATION,*PKEY_VALUE_FULL_INFORMATION;
#define KeyValueFullInformation 1
NTSTATUS NTAPI ntvdm_shadow_nt_open_key(HANDLE *,ACCESS_MASK,POBJECT_ATTRIBUTES);
NTSTATUS NTAPI ntvdm_shadow_nt_enumerate_value_key(HANDLE,ULONG,ULONG,PVOID,ULONG,PULONG);
NTSTATUS NTAPI ntvdm_shadow_nt_close(HANDLE);
#define NtOpenKey ntvdm_shadow_nt_open_key
#define NtEnumerateValueKey ntvdm_shadow_nt_enumerate_value_key
#define NtClose ntvdm_shadow_nt_close
#endif
