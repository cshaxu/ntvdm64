#pragma once
typedef enum {NotificationEvent,SynchronizationEvent} EVENT_TYPE;
typedef enum {EventBasicInformation} EVENT_INFORMATION_CLASS;
typedef struct {EVENT_TYPE EventType; LONG EventState;} EVENT_BASIC_INFORMATION;
NTSYSAPI NTSTATUS NTAPI NtQueryEvent(HANDLE,EVENT_INFORMATION_CLASS,PVOID,ULONG,PULONG);
