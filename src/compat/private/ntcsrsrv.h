#pragma once
#include <nt.h>
#include <ntcsrmsg.h>
#include <ntrtl.h>
typedef struct { CLIENT_ID ClientId; HANDLE ProcessHandle; DWORD SequenceNumber; BOOL fVDM; LIST_ENTRY link; } CSR_PROCESS,*PCSR_PROCESS;
typedef struct { PCSR_PROCESS Process; CLIENT_ID ClientId; } CSR_THREAD,*PCSR_THREAD;
typedef ULONG CSR_REPLY_STATUS;
typedef NTSTATUS (*PCSR_API_ROUTINE)(PCSR_API_MSG,CSR_REPLY_STATUS *);
